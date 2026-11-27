/**
 * @file      hook.c
 * @brief     Sample bare-metal application for the Waveshare RP2040-Zero.
 * @details   Demonstrates the full `nil` Cortex-M0+ bringup stack by driving
 *            the onboard WS2812B RGB LED (GPIO16 via PIO0) and sampling the
 *            onboard BOOTSEL button (QSPI_SS_N via an SRAM-resident critical
 *            section) paced by a 1 kHz Cortex-M0+ SysTick interrupt.
 *
 *            Controls:
 *              - Short press BOOTSEL : Cycle through 5 RGB animation modes
 *              - Long hold BOOTSEL   : Smoothly ramp LED brightness up/down
 *
 * @copyright  (C) 2026, Manoel Augusto de Souza Serafim
 *             All rights reserved.
 *
 * @author     Manoel Serafim
 * @email      manoel.serafim@proton.me
 * @github     https://github.com/manoel-serafim
 */
#include "scheduler/hooks/hook.h"
#include "hal/cmsis/rp2040.h"

/* === Application Constants === */
#define FRAME_PERIOD_MS         (16U)
#define LONG_PRESS_MS           (500U)
#define FLASH_DURATION_FRAMES   (6U)
#define BRIGHTNESS_MIN          (12U)
#define BRIGHTNESS_MAX          (220U)
#define BRIGHTNESS_STEP         (3U)
#define HUE_WHEEL_MAX           (1536U)

typedef enum
{
    MODE_RAINBOW      = 0U,
    MODE_OCEAN_BREATHE = 1U,
    MODE_HEARTBEAT    = 2U,
    MODE_EMBER_FIRE   = 3U,
    MODE_CYBER_STROBE = 4U,
    MODE_COUNT        = 5U
} led_mode_t;

/* === Initialized Globals (.data) === */
static uint8_t  g_brightness      = 72U;
static int8_t   g_brightness_dir  = 1;
static uint16_t g_lfsr_state      = 0xACE1U;

/* === Zero-Initialized Globals (.bss) === */
static volatile uint32_t g_ticks_ms;
static uint8_t           g_mode;
static uint16_t          g_phase;
static uint8_t           g_ember_smooth;

/* === PIO0 WS2812B 800 kHz Program (T1=2, T2=5, T3=3 => 10 cycles/bit) === */
static const uint16_t k_ws2812_pio_program[4] = {
    0x6221U, /* 0: out x, 1 side 0 [2] */
    0x1123U, /* 1: jmp !x, 3 side 1 [1] */
    0x1400U, /* 2: jmp 0 side 1 [4]     */
    0xA442U  /* 3: nop side 0 [4]       */
};

/* === 64-Step Full-Cycle Raised Sine LUT (0..255) === */
static const uint8_t k_sine_lut[64] = {
    128U, 140U, 152U, 165U, 176U, 188U, 198U, 208U,
    218U, 226U, 234U, 240U, 245U, 250U, 253U, 254U,
    255U, 254U, 253U, 250U, 245U, 240U, 234U, 226U,
    218U, 208U, 198U, 188U, 176U, 165U, 152U, 140U,
    128U, 115U, 103U,  90U,  79U,  67U,  57U,  47U,
     37U,  29U,  21U,  15U,  10U,   5U,   2U,   1U,
      0U,   1U,   2U,   5U,  10U,  15U,  21U,  29U,
     37U,  47U,  57U,  67U,  79U,  90U, 103U, 115U
};

/* === 64-Step Cardiac Heartbeat Envelope (lub-dub ... pause) === */
static const uint8_t k_heartbeat_lut[64] = {
     16U,  48U, 120U, 210U, 255U, 220U, 140U,  72U,
     36U,  24U,  20U,  24U,  56U, 130U, 192U, 168U,
    108U,  60U,  34U,  22U,  18U,  16U,  16U,  16U,
     16U,  16U,  16U,  16U,  16U,  16U,  16U,  16U,
     16U,  16U,  16U,  16U,  16U,  16U,  16U,  16U,
     16U,  16U,  16U,  16U,  16U,  16U,  16U,  16U,
     16U,  16U,  16U,  16U,  16U,  16U,  16U,  16U,
     16U,  16U,  16U,  16U,  16U,  16U,  16U,  16U
};

/**
 * @brief  Cortex-M0+ SysTick interrupt handler (1 kHz tick).
 */
void SysTick_Handler(void)
{
    g_ticks_ms = g_ticks_ms + 1U;
}

/**
 * @brief  Initialize Cortex-M0+ SysTick to fire every 1 ms at 125 MHz.
 */
static void systick_init(void)
{
    SYSTICK->CSR = 0U;
    SYSTICK->RVR = (RP2040_SYS_CLK_HZ / 1000U) - 1U;
    SYSTICK->CVR = 0U;
    SYSTICK->CSR = SYSTICK_CSR_CLKSOURCE_BIT |
                   SYSTICK_CSR_TICKINT_BIT |
                   SYSTICK_CSR_ENABLE_BIT;
}

/**
 * @brief  Release IO_BANK0, PADS_BANK0, and PIO0 from reset and start SM0
 *         to drive the onboard WS2812B LED on GPIO16 at 800 kHz.
 */
static void ws2812_init(void)
{
    const uint32_t reset_mask = (uint32_t)(RP2040_RESET_IO_BANK0_BIT |
                                           RP2040_RESET_PADS_BANK0_BIT |
                                           RP2040_RESET_PIO0_BIT);

    RESETS_CLR->RESET = reset_mask;
    while ((RESETS->RESET_DONE & reset_mask) != reset_mask)
    {
    }

    /* Configure GPIO16 pad for fast 4 mA digital output and route to PIO0 */
    PADS_BANK0->GPIO[RP2040_ZERO_WS2812_PIN] = PADS_BANK0_DRIVE_4MA |
                                               PADS_BANK0_SLEWFAST_BIT;
    IO_BANK0->GPIO[RP2040_ZERO_WS2812_PIN].CTRL = IO_BANK0_FUNCSEL_PIO0;

    /* Halt SM0 and load the 4-instruction WS2812 program into PIO0 memory */
    PIO0->CTRL = 0U;
    for (uint32_t idx = 0U; idx < 4U; ++idx)
    {
        PIO0->INSTR_MEM[idx] = (uint32_t)k_ws2812_pio_program[idx];
    }

    /* 125 MHz / (800 kHz * 10 cycles/bit) = 15.625 => INT=15, FRAC=160 */
    PIO0->SM[0].CLKDIV = (15U << PIO_SM_CLKDIV_INT_LSB) |
                         (160U << PIO_SM_CLKDIV_FRAC_LSB);

    /* Wrap from instruction 3 back to instruction 0 */
    PIO0->SM[0].EXECCTRL = (3U << PIO_SM_EXECCTRL_WRAP_TOP_LSB) |
                           (0U << PIO_SM_EXECCTRL_WRAP_BOTTOM_LSB);

    /* Join TX FIFO (8 deep), shift left MSB-first, autopull every 24 bits */
    PIO0->SM[0].SHIFTCTRL = PIO_SM_SHIFTCTRL_FJOIN_TX_BIT |
                            (24U << PIO_SM_SHIFTCTRL_PULL_THRESH_LSB) |
                            PIO_SM_SHIFTCTRL_OUT_SHIFTDIR_L |
                            PIO_SM_SHIFTCTRL_AUTOPULL_BIT;

    /* Map side-set (1 pin) and set (1 pin) to GPIO16 */
    PIO0->SM[0].PINCTRL = (1U << PIO_SM_PINCTRL_SIDESET_COUNT_LSB) |
                          (1U << PIO_SM_PINCTRL_SET_COUNT_LSB) |
                          (RP2040_ZERO_WS2812_PIN << PIO_SM_PINCTRL_SIDESET_BASE_LSB) |
                          (RP2040_ZERO_WS2812_PIN << PIO_SM_PINCTRL_SET_BASE_LSB);

    /* Execute `set pindirs, 1` (0xE081) then `jmp 0` (0x0000) before enabling */
    PIO0->SM[0].INSTR = 0xE081U;
    PIO0->SM[0].INSTR = 0x0000U;

    PIO0->CTRL = PIO_CTRL_SM0_CLKDIV_RESTART_BIT |
                 PIO_CTRL_SM0_RESTART_BIT |
                 PIO_CTRL_SM0_ENABLE_BIT;
}

/**
 * @brief  Transmit one 24-bit RGB color frame to the WS2812B LED (GRB order).
 */
static void ws2812_write_rgb(
    uint8_t r,
    uint8_t g,
    uint8_t b)
{
    const uint32_t grb = ((uint32_t)g << 24) |
                         ((uint32_t)r << 16) |
                         ((uint32_t)b << 8);

    while ((PIO0->FSTAT & PIO_FSTAT_TXFULL_SM0_BIT) != 0U)
    {
    }
    PIO0->TXF[0] = grb;
}

/**
 * @brief  Sample the onboard BOOTSEL button safely from SRAM.
 * @details On the RP2040-Zero, BOOTSEL pulls QSPI_SS_N (flash chip select) low.
 *          This routine executes entirely out of SRAM (.ramfunc) with interrupts
 *          masked, briefly tri-states QSPI_SS_N via OEOVER, reads SIO->GPIO_HI_IN,
 *          and restores normal QSPI flash control before returning to XIP code.
 * @return NIL_TRUE if BOOTSEL is pressed, NIL_FALSE otherwise.
 */
__attribute__((noinline, section(".ramfunc")))
static bool_t bootsel_read(void)
{
    volatile uint32_t * const qspi_ss_set = (volatile uint32_t *)RP2040_IO_QSPI_SS_CTRL_SET;
    volatile uint32_t * const qspi_ss_clr = (volatile uint32_t *)RP2040_IO_QSPI_SS_CTRL_CLR;
    volatile uint32_t * const gpio_hi_in  = (volatile uint32_t *)RP2040_SIO_GPIO_HI_IN_ADDR;
    uint32_t                  sampled;

    __asm__ volatile ("cpsid i\n\tdsb\n\tisb" ::: "memory");

    /* Force QSPI_SS_N output driver off (OEOVER = 0b10 -> Hi-Z) */
    *qspi_ss_clr = IO_QSPI_OEOVER_MASK;
    *qspi_ss_set = IO_QSPI_OEOVER_DISABLE;

    /* Allow pull-up / 1 kOhm button pulldown RC to settle (~10 us at 125 MHz) */
    for (volatile uint32_t settle = 0U; settle < 200U; ++settle)
    {
    }

    /* BOOTSEL is active-low on QSPI_SS (bit 1 of SIO->GPIO_HI_IN) */
    sampled = *gpio_hi_in;

    /* Restore normal QSPI flash peripheral control (OEOVER = 0b00) */
    *qspi_ss_clr = IO_QSPI_OEOVER_MASK;

    __asm__ volatile ("dsb\n\tisb\n\tcpsie i" ::: "memory");

    return ((sampled & SIO_GPIO_HI_IN_QSPI_SS_BIT) == 0U) ? NIL_TRUE : NIL_FALSE;
}

/**
 * @brief  Scale an 8-bit color channel by an 8-bit brightness factor (0..255).
 */
static uint8_t scale8(
    uint8_t value,
    uint8_t scale)
{
    return (uint8_t)(((uint32_t)value * (uint32_t)scale) >> 8);
}

/**
 * @brief  Convert a 1536-step hue angle (0..1535) to full-saturation RGB.
 */
static void hue_to_rgb(
    uint16_t hue,
    uint8_t *out_r,
    uint8_t *out_g,
    uint8_t *out_b)
{
    const uint8_t sector = (uint8_t)(hue >> 8);
    const uint8_t rem    = (uint8_t)(hue & 0xFFU);

    switch (sector)
    {
        case 0U:
            *out_r = 255U;
            *out_g = rem;
            *out_b = 0U;
            break;

        case 1U:
            *out_r = (uint8_t)(255U - rem);
            *out_g = 255U;
            *out_b = 0U;
            break;

        case 2U:
            *out_r = 0U;
            *out_g = 255U;
            *out_b = rem;
            break;

        case 3U:
            *out_r = 0U;
            *out_g = (uint8_t)(255U - rem);
            *out_b = 255U;
            break;

        case 4U:
            *out_r = rem;
            *out_g = 0U;
            *out_b = 255U;
            break;

        default:
            *out_r = 255U;
            *out_g = 0U;
            *out_b = (uint8_t)(255U - rem);
            break;
    }
}

/**
 * @brief  Advance 16-bit Galois LFSR pseudo-random generator.
 */
static uint8_t lfsr_next_byte(void)
{
    uint16_t lsb = (uint16_t)(g_lfsr_state & 1U);

    g_lfsr_state = (uint16_t)(g_lfsr_state >> 1);
    if (lsb != 0U)
    {
        g_lfsr_state = (uint16_t)(g_lfsr_state ^ 0xB400U);
    }
    return (uint8_t)(g_lfsr_state & 0xFFU);
}

/**
 * @brief  Compute the next RGB frame for the currently active animation mode.
 */
static void render_frame(
    uint8_t  flash_frames,
    uint8_t *out_r,
    uint8_t *out_g,
    uint8_t *out_b)
{
    uint8_t r = 0U;
    uint8_t g = 0U;
    uint8_t b = 0U;

    if (flash_frames > 0U)
    {
        *out_r = scale8(255U, g_brightness);
        *out_g = scale8(255U, g_brightness);
        *out_b = scale8(255U, g_brightness);
        return;
    }

    switch ((led_mode_t)g_mode)
    {
        case MODE_RAINBOW:
        {
            g_phase = (uint16_t)(g_phase + 6U);
            if (g_phase >= HUE_WHEEL_MAX)
            {
                g_phase = (uint16_t)(g_phase - HUE_WHEEL_MAX);
            }
            hue_to_rgb(g_phase, &r, &g, &b);
            break;
        }

        case MODE_OCEAN_BREATHE:
        {
            g_phase = (uint16_t)(g_phase + 1U);
            const uint8_t wave   = k_sine_lut[(g_phase >> 1) & 0x3FU];
            const uint8_t accent = k_sine_lut[((g_phase >> 2) + 16U) & 0x3FU];
            r = scale8(accent, 96U);
            g = scale8(wave, 210U);
            b = (uint8_t)(32U + scale8(wave, 223U));
            break;
        }

        case MODE_HEARTBEAT:
        {
            g_phase = (uint16_t)(g_phase + 1U);
            const uint8_t env = k_heartbeat_lut[g_phase & 0x3FU];
            r = env;
            g = scale8(env, 14U);
            b = scale8(env, 24U);
            break;
        }

        case MODE_EMBER_FIRE:
        {
            const uint8_t target = (uint8_t)(80U + (lfsr_next_byte() >> 1));
            g_ember_smooth = (uint8_t)(((uint32_t)g_ember_smooth * 3U + (uint32_t)target) >> 2);
            r = g_ember_smooth;
            g = scale8(g_ember_smooth, 76U);
            b = scale8(g_ember_smooth, 8U);
            break;
        }

        case MODE_CYBER_STROBE:
        default:
        {
            g_phase = (uint16_t)(g_phase + 1U);
            const uint8_t step = (uint8_t)(g_phase & 0x1FU);
            if ((step < 3U) || ((step >= 6U) && (step < 9U)))
            {
                r = 0U;
                g = 220U;
                b = 255U;
            }
            else if (((step >= 16U) && (step < 19U)) || ((step >= 22U) && (step < 25U)))
            {
                r = 255U;
                g = 0U;
                b = 180U;
            }
            else
            {
                r = 6U;
                g = 4U;
                b = 14U;
            }
            break;
        }
    }

    *out_r = scale8(r, g_brightness);
    *out_g = scale8(g, g_brightness);
    *out_b = scale8(b, g_brightness);
}

/**
 * @brief  Application hook entry point called from reset_.
 */
void hook(void)
{
    uint32_t last_frame_ms = 0U;
    uint32_t press_start_ms = 0U;
    uint8_t  debounce_cnt = 0U;
    uint8_t  flash_frames = 0U;
    bool_t   btn_stable = NIL_FALSE;
    bool_t   long_hold_active = NIL_FALSE;

    ws2812_init();
    systick_init();

    for (;;)
    {
        const uint32_t now = g_ticks_ms;

        if ((uint32_t)(now - last_frame_ms) < FRAME_PERIOD_MS)
        {
            __asm__ volatile ("wfi");
            continue;
        }
        last_frame_ms = now;

        /* Sample BOOTSEL from SRAM with 2-frame (~32 ms) debounce */
        const bool_t raw_pressed = bootsel_read();
        if (raw_pressed != btn_stable)
        {
            debounce_cnt = (uint8_t)(debounce_cnt + 1U);
            if (debounce_cnt >= 2U)
            {
                debounce_cnt = 0U;
                btn_stable = raw_pressed;

                if (btn_stable == NIL_TRUE)
                {
                    press_start_ms = now;
                    long_hold_active = NIL_FALSE;
                }
                else if (long_hold_active == NIL_FALSE)
                {
                    /* Short press released: advance RGB animation mode */
                    g_mode = (uint8_t)(g_mode + 1U);
                    if (g_mode >= (uint8_t)MODE_COUNT)
                    {
                        g_mode = 0U;
                    }
                    g_phase = 0U;
                    flash_frames = FLASH_DURATION_FRAMES;
                }
            }
        }
        else
        {
            debounce_cnt = 0U;
        }

        /* Long hold: smoothly sweep brightness between min and max */
        if ((btn_stable == NIL_TRUE) && ((uint32_t)(now - press_start_ms) >= LONG_PRESS_MS))
        {
            long_hold_active = NIL_TRUE;
            int32_t next_b = (int32_t)g_brightness + ((int32_t)g_brightness_dir * (int32_t)BRIGHTNESS_STEP);
            if (next_b >= (int32_t)BRIGHTNESS_MAX)
            {
                next_b = (int32_t)BRIGHTNESS_MAX;
                g_brightness_dir = -1;
            }
            else if (next_b <= (int32_t)BRIGHTNESS_MIN)
            {
                next_b = (int32_t)BRIGHTNESS_MIN;
                g_brightness_dir = 1;
            }
            g_brightness = (uint8_t)next_b;
        }

        uint8_t r = 0U;
        uint8_t g = 0U;
        uint8_t b = 0U;
        render_frame(flash_frames, &r, &g, &b);
        if (flash_frames > 0U)
        {
            flash_frames = (uint8_t)(flash_frames - 1U);
        }

        ws2812_write_rgb(r, g, b);
    }
}
