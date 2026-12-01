/**
 * @file      hook.c
 * @brief     Multi-sequence USB HID application for the Waveshare RP2040-Zero.
 * @details   Enumerates the RP2040-Zero as a Full-Speed USB 1.1 HID Keyboard +
 *            Consumer Control + Vendor WebHID device, supports up to 10 colored
 *            sequences stored in flash (`0x10008000`), cycles the armed
 *            sequence on single `BOOTSEL` click (updating WS2812B LED color),
 *            and executes the armed sequence on double `BOOTSEL` click.
 *
 * @copyright (C) 2026, Manoel Augusto de Souza Serafim
 *            All rights reserved.
 *
 * @author    Manoel Serafim
 * @email     manoel.serafim@proton.me
 * @github    https://github.com/manoel-serafim
 */
#include "scheduler/hooks/hook.h"
#include "scheduler/hooks/nil_config.h"
#include "hal/cmsis/rp2040.h"
#include "hal/usb/usb_hid.h"
#include "macro.h"

/* === Application Constants === */
#define NIL_HOOK_FRAME_PERIOD_MS      (16U)
#define NIL_HOOK_DOUBLE_TAP_WINDOW_MS (350U)
#define NIL_HOOK_DEFAULT_BRIGHTNESS   (9U)
#define NIL_HOOK_REBOOT_DELAY_MS      (40U)

typedef enum
{
    NIL_HOOK_PENDING_NONE           = 0U,
    NIL_HOOK_PENDING_COMMIT_CFG     = 1U,
    NIL_HOOK_PENDING_ERASE_CFG      = 2U,
    NIL_HOOK_PENDING_TRIGGER_MACRO  = 3U,
    NIL_HOOK_PENDING_REBOOT_BOOTSEL = 4U,
    NIL_HOOK_PENDING_COMMIT_DUMP    = 5U,
    NIL_HOOK_PENDING_ERASE_DUMP     = 6U
} NIL_HOOK_pending_action_t;

typedef void *(*NIL_ROM_table_lookup_fn)(uint16_t *table,
                                         uint32_t code);
typedef void (*NIL_ROM_void_fn)(void);
typedef void (*NIL_ROM_flash_erase_fn)(uint32_t addr,
                                       uint32_t count,
                                       uint32_t block_size,
                                       uint8_t block_cmd);
typedef void (*NIL_ROM_flash_prog_fn)(uint32_t addr,
                                      const uint8_t *data,
                                      uint32_t count);
typedef void (*NIL_ROM_reset_usb_boot_fn)(uint32_t gpio_mask,
                                          uint32_t disable_mask);

typedef enum
{
    NIL_HOOK_MACRO_END      = 0U,
    NIL_HOOK_MACRO_KEY      = 1U,
    NIL_HOOK_MACRO_CONSUMER = 2U,
    NIL_HOOK_MACRO_TEXT     = 3U,
    NIL_HOOK_MACRO_DELAY_MS = 4U
} NIL_HOOK_macro_op_t;

typedef struct
{
    NIL_HOOK_macro_op_t op;
    uint8_t mod;
    uint8_t key;
    uint16_t arg;
    const char *text;
} NIL_HOOK_macro_step_t;

static const NIL_HOOK_macro_step_t NIL_HOOK_macro_windows[] = {
    { NIL_HOOK_MACRO_KEY,      NIL_USB_HID_MOD_LGUI, NIL_USB_HID_KEY_R, 0U,   NULL             },
    { NIL_HOOK_MACRO_DELAY_MS, 0U,                   0U,                400U, NULL             },
    { NIL_HOOK_MACRO_TEXT,     0U,                   0U,                0U,   "www.core.onl\n" },
    { NIL_HOOK_MACRO_END,      0U,                   0U,                0U,   NULL             }
};

static const NIL_HOOK_macro_step_t NIL_HOOK_macro_linux[] = {
    { NIL_HOOK_MACRO_CONSUMER, 0U,                    0U,                NIL_USB_HID_CONSUMER_AC_HOME, NULL         },
    { NIL_HOOK_MACRO_DELAY_MS, 0U,                    0U,                900U,                         NULL         },
    { NIL_HOOK_MACRO_KEY,      NIL_USB_HID_MOD_LCTRL, NIL_USB_HID_KEY_T, 0U,                           NULL         },
    { NIL_HOOK_MACRO_DELAY_MS, 0U,                    0U,                200U,                         NULL         },
    { NIL_HOOK_MACRO_TEXT,     0U,                    0U,                0U,                           "core.onl\n" },
    { NIL_HOOK_MACRO_END,      0U,                    0U,                0U,                           NULL         }
};

static const NIL_HOOK_macro_step_t NIL_HOOK_macro_macos[] = {
    { NIL_HOOK_MACRO_KEY,      NIL_USB_HID_MOD_LGUI, NIL_USB_HID_KEY_SPACE, 0U,   NULL         },
    { NIL_HOOK_MACRO_DELAY_MS, 0U,                   0U,                    400U, NULL         },
    { NIL_HOOK_MACRO_TEXT,     0U,                   0U,                    0U,   "safari\n"   },
    { NIL_HOOK_MACRO_DELAY_MS, 0U,                   0U,                    800U, NULL         },
    { NIL_HOOK_MACRO_KEY,      NIL_USB_HID_MOD_LGUI, NIL_USB_HID_KEY_L,     0U,   NULL         },
    { NIL_HOOK_MACRO_DELAY_MS, 0U,                   0U,                    150U, NULL         },
    { NIL_HOOK_MACRO_TEXT,     0U,                   0U,                    0U,   "core.onl\n" },
    { NIL_HOOK_MACRO_END,      0U,                   0U,                    0U,   NULL         }
};

/* === Initialized Globals (.data) === */
static volatile uint8_t NIL_HOOK_led_brightness = NIL_HOOK_DEFAULT_BRIGHTNESS;

/* === Zero-Initialized Globals (.bss) === */
static volatile uint32_t NIL_HOOK_ticks_ms;
static bool_t NIL_HOOK_has_cfg;
static bool_t NIL_HOOK_has_dump;
static volatile uint8_t NIL_HOOK_armed_slot;

static uint8_t NIL_HOOK_web_stage_buf[NIL_CFG_BLOCK_SIZE];
static uint8_t NIL_HOOK_dump_stage_buf[NIL_DUMP_BLOCK_SIZE];
static volatile uint8_t NIL_HOOK_web_last_cmd;
static volatile uint8_t NIL_HOOK_web_last_seq;
static volatile uint8_t NIL_HOOK_web_last_status;
static volatile uint16_t NIL_HOOK_web_read_offset;
static volatile uint16_t NIL_HOOK_web_dump_read_offset;
static volatile uint8_t NIL_HOOK_web_trigger_slot;
static volatile NIL_HOOK_pending_action_t NIL_HOOK_pending_action;
static volatile uint32_t NIL_HOOK_reboot_req_ms;

/* === PIO0 WS2812B 800 kHz Program (T1=2, T2=5, T3=3 => 10 cycles/bit) === */
static const uint16_t NIL_HOOK_ws2812_pio_program[4U] = {
    0x6221U, /* 0: out x, 1 side 0 [2] */
    0x1123U, /* 1: jmp !x, 3 side 1 [1] */
    0x1400U, /* 2: jmp 0 side 1 [4]     */
    0xA442U  /* 3: nop side 0 [4]       */
};

/**
 * @brief   Cortex-M0+ SysTick interrupt handler (1 kHz tick).
 */
void SysTick_Handler(void)
{
    NIL_HOOK_ticks_ms = NIL_HOOK_ticks_ms + 1U;
}

/**
 * @internal
 * @brief   Initialize Cortex-M0+ SysTick to fire every 1 ms at 125 MHz.
 */
static void NIL_HOOK_systick_init(void)
{
    SYSTICK->CSR = 0U;
    SYSTICK->RVR = (RP2040_SYS_CLK_HZ / 1000U) - 1U;
    SYSTICK->CVR = 0U;
    SYSTICK->CSR = SYSTICK_CSR_CLKSOURCE_BIT |
                   SYSTICK_CSR_TICKINT_BIT |
                   SYSTICK_CSR_ENABLE_BIT;
}

/**
 * @internal
 * @brief   Release IO_BANK0, PADS_BANK0, and PIO0 from reset and start SM0
 *          to drive the onboard WS2812B LED on GPIO16 at 800 kHz.
 */
static void NIL_HOOK_ws2812_init(void)
{
    const uint32_t reset_mask = (uint32_t) (RP2040_RESET_IO_BANK0_BIT |
                                            RP2040_RESET_PADS_BANK0_BIT |
                                            RP2040_RESET_PIO0_BIT);

    RESETS_CLR->RESET = reset_mask;
    while ((RESETS->RESET_DONE & reset_mask) != reset_mask)
    {
    }

    PADS_BANK0->GPIO[RP2040_ZERO_WS2812_PIN] = PADS_BANK0_DRIVE_4MA |
                                               PADS_BANK0_SLEWFAST_BIT;
    IO_BANK0->GPIO[RP2040_ZERO_WS2812_PIN].CTRL = IO_BANK0_FUNCSEL_PIO0;

    PIO0->CTRL = 0U;
    for (uint32_t idx = 0U; idx < 4U; ++idx)
    {
        PIO0->INSTR_MEM[idx] = (uint32_t) NIL_HOOK_ws2812_pio_program[idx];
    }

    PIO0->SM[0U].CLKDIV = (15U << PIO_SM_CLKDIV_INT_LSB) |
                          (160U << PIO_SM_CLKDIV_FRAC_LSB);
    PIO0->SM[0U].EXECCTRL = (3U << PIO_SM_EXECCTRL_WRAP_TOP_LSB) |
                            (0U << PIO_SM_EXECCTRL_WRAP_BOTTOM_LSB);
    PIO0->SM[0U].SHIFTCTRL = PIO_SM_SHIFTCTRL_FJOIN_TX_BIT |
                             (24U << PIO_SM_SHIFTCTRL_PULL_THRESH_LSB) |
                             PIO_SM_SHIFTCTRL_OUT_SHIFTDIR_L |
                             PIO_SM_SHIFTCTRL_AUTOPULL_BIT;
    PIO0->SM[0U].PINCTRL = (1U << PIO_SM_PINCTRL_SIDESET_COUNT_LSB) |
                           (1U << PIO_SM_PINCTRL_SET_COUNT_LSB) |
                           (RP2040_ZERO_WS2812_PIN << PIO_SM_PINCTRL_SIDESET_BASE_LSB) |
                           (RP2040_ZERO_WS2812_PIN << PIO_SM_PINCTRL_SET_BASE_LSB);

    PIO0->SM[0U].INSTR = 0xE081U;
    PIO0->SM[0U].INSTR = 0x0000U;

    PIO0->CTRL = PIO_CTRL_SM0_CLKDIV_RESTART_BIT |
                 PIO_CTRL_SM0_RESTART_BIT |
                 PIO_CTRL_SM0_ENABLE_BIT;
}

/**
 * @internal
 * @brief   Transmit one 24-bit RGB color frame to the WS2812B LED (GRB order).
 */
static void NIL_HOOK_ws2812_write_rgb(uint8_t r,
                                      uint8_t g,
                                      uint8_t b)
{
    const uint32_t grb = ((uint32_t) g << 24) |
                         ((uint32_t) r << 16) |
                         ((uint32_t) b << 8);

    while ((PIO0->FSTAT & PIO_FSTAT_TXFULL_SM0_BIT) != 0U)
    {
    }
    PIO0->TXF[0U] = grb;
}

/**
 * @internal
 * @brief   Sample the onboard BOOTSEL button safely from SRAM.
 */
NIL_ATTR_NOINLINE
NIL_ATTR_RAMFUNC
static bool_t NIL_HOOK_bootsel_read(void)
{
    volatile uint32_t *const qspi_ss_set = (volatile uint32_t *) RP2040_IO_QSPI_SS_CTRL_SET;
    volatile uint32_t *const qspi_ss_clr = (volatile uint32_t *) RP2040_IO_QSPI_SS_CTRL_CLR;
    volatile uint32_t *const gpio_hi_in = (volatile uint32_t *) RP2040_SIO_GPIO_HI_IN_ADDR;
    uint32_t primask;
    uint32_t sampled;

    NIL_IRQ_SAVE(primask);
    __asm__ volatile ("dsb\n\tisb" ::: "memory");

    *qspi_ss_clr = IO_QSPI_OEOVER_MASK;
    *qspi_ss_set = IO_QSPI_OEOVER_DISABLE;

    for (volatile uint32_t settle = 0U; settle < 200U; ++settle)
    {
    }

    sampled = *gpio_hi_in;
    *qspi_ss_clr = IO_QSPI_OEOVER_MASK;

    __asm__ volatile ("dsb\n\tisb" ::: "memory");
    NIL_IRQ_RESTORE(primask);

    return ((sampled & SIO_GPIO_HI_IN_QSPI_SS_BIT) == 0U) ? NIL_TRUE : NIL_FALSE;
}

/**
 * @internal
 * @brief   Render solid armed-slot color on WS2812B (blinks softly while executing).
 */
static void NIL_HOOK_render_slot_led(uint8_t slot,
                                     bool_t executing,
                                     uint32_t now_ms)
{
    uint8_t r = 255U;
    uint8_t g = 0U;
    uint8_t b = 0U;

    if (slot == NIL_DUMP_SLOT_INDEX)
    {
        r = 255U;
        g = 255U;
        b = 255U;
    }
    else if (NIL_HOOK_has_cfg == NIL_TRUE)
    {
        const NIL_CFG_block_t *const cfg = (const NIL_CFG_block_t *) NIL_CFG_FLASH_ADDR;
        if (slot < cfg->slot_count)
        {
            r = cfg->slots[slot].r;
            g = cfg->slots[slot].g;
            b = cfg->slots[slot].b;
        }
    }

    uint32_t scale = (uint32_t) NIL_HOOK_led_brightness;
    if ((executing == NIL_TRUE) && (((now_ms >> 6) & 1U) == 0U))
    {
        scale = scale >> 2;
    }
    else if ((slot == NIL_DUMP_SLOT_INDEX) &&
             (NIL_HOOK_has_dump == NIL_FALSE) &&
             (((now_ms >> 9) & 1U) == 0U))
    {
        scale = scale >> 2;
    }

    NIL_HOOK_ws2812_write_rgb((uint8_t) (((uint32_t) r * scale) >> 8),
                              (uint8_t) (((uint32_t) g * scale) >> 8),
                              (uint8_t) (((uint32_t) b * scale) >> 8));
}

/**
 * @internal
 * @brief   4-bit nibble lookup table for IEEE 802.3 CRC-32 (0xEDB88320).
 */
static const uint32_t NIL_HOOK_crc32_nibble_lut[16U] = {
    0x00000000U, 0x1DB71064U, 0x3B6E20C8U, 0x26D930ACU,
    0x76DC4190U, 0x6B6B51F4U, 0x4DB26158U, 0x5005713CU,
    0xEDB88320U, 0xF00F9344U, 0xD6D6A3E8U, 0xCB61B38CU,
    0x9B64C2B0U, 0x86D3D2D4U, 0xA00AE278U, 0xBDBDF21CU
};

/**
 * @internal
 * @brief   Compute IEEE 802.3 CRC-32 over a byte buffer using a 16-entry LUT.
 */
static uint32_t NIL_HOOK_crc32(const uint8_t *data,
                               uint32_t len)
{
    uint32_t crc = 0xFFFFFFFFU;
    for (uint32_t idx = 0U; idx < len; ++idx)
    {
        crc ^= (uint32_t) data[idx];
        crc = (crc >> 4) ^ NIL_HOOK_crc32_nibble_lut[crc & 0x0FU];
        crc = (crc >> 4) ^ NIL_HOOK_crc32_nibble_lut[crc & 0x0FU];
    }
    return (uint32_t) (~crc);
}

/**
 * @internal
 * @brief   Validate a 4096-byte NILC v3 multi-sequence configuration block.
 */
static bool_t NIL_HOOK_validate_cfg_bytes(const uint8_t *raw)
{
    const NIL_CFG_block_t *const cfg = (const NIL_CFG_block_t *) raw;

    if ((cfg->magic != NIL_CFG_MAGIC) ||
        (cfg->version != NIL_CFG_VERSION) ||
        (cfg->slot_count == 0U) ||
        (cfg->slot_count > NIL_CFG_MAX_SLOTS) ||
        (cfg->active_slot >= cfg->slot_count))
    {
        return NIL_FALSE;
    }

    for (uint8_t s = 0U; s < cfg->slot_count; ++s)
    {
        const uint32_t end = (uint32_t) cfg->slots[s].step_start + (uint32_t) cfg->slots[s].step_count;
        if (end > NIL_CFG_MAX_STEPS)
        {
            return NIL_FALSE;
        }
    }

    const uint32_t computed_crc = NIL_HOOK_crc32(&raw[16U], NIL_CFG_BLOCK_SIZE - 16U);
    if (computed_crc != cfg->crc32)
    {
        return NIL_FALSE;
    }

    return NIL_TRUE;
}

/**
 * @internal
 * @brief   Return total configured slot count (1 when unconfigured).
 */
static uint8_t NIL_HOOK_get_slot_count(void)
{
    if (NIL_HOOK_has_cfg == NIL_TRUE)
    {
        const NIL_CFG_block_t *const cfg = (const NIL_CFG_block_t *) NIL_CFG_FLASH_ADDR;
        return cfg->slot_count;
    }
    return 1U;
}

/**
 * @internal
 * @brief   Validate a NILD arbitrary dump block (header + CRC-32 over payload).
 */
static bool_t NIL_HOOK_validate_dump_bytes(const uint8_t *raw)
{
    const NIL_DUMP_header_t *const hdr = (const NIL_DUMP_header_t *) raw;

    if ((hdr->magic != NIL_DUMP_MAGIC) ||
        (hdr->version != NIL_DUMP_VERSION) ||
        (hdr->data_len > NIL_DUMP_MAX_LEN))
    {
        return NIL_FALSE;
    }

    const uint32_t computed_crc = NIL_HOOK_crc32(&raw[NIL_DUMP_HEADER_SIZE], hdr->data_len);
    if (computed_crc != hdr->crc32)
    {
        return NIL_FALSE;
    }

    return NIL_TRUE;
}

/**
 * @internal
 * @brief   Validate dump region directly in XIP flash (0x10009000).
 */
static void NIL_HOOK_load_flash_dump(void)
{
    const uint8_t *const flash_raw = (const uint8_t *) NIL_DUMP_FLASH_ADDR;
    NIL_HOOK_has_dump = NIL_HOOK_validate_dump_bytes(flash_raw);
}

/**
 * @internal
 * @brief   Validate configuration block directly in XIP flash (0x10008000).
 */
static void NIL_HOOK_load_flash_config(void)
{
    const uint8_t *const flash_raw = (const uint8_t *) NIL_CFG_FLASH_ADDR;

    if (NIL_HOOK_validate_cfg_bytes(flash_raw) == NIL_FALSE)
    {
        NIL_HOOK_has_cfg = NIL_FALSE;
        NIL_HOOK_armed_slot = 0U;
        NIL_HOOK_led_brightness = NIL_HOOK_DEFAULT_BRIGHTNESS;
        NIL_USB_HID_set_layout_us((NIL_USB_HID_LAYOUT_ABNT2 == 0U) ? NIL_TRUE : NIL_FALSE);
        return;
    }

    const NIL_CFG_block_t *const cfg = (const NIL_CFG_block_t *) NIL_CFG_FLASH_ADDR;
    NIL_HOOK_has_cfg = NIL_TRUE;
    NIL_HOOK_armed_slot = cfg->active_slot;
    NIL_HOOK_led_brightness = cfg->led_brightness;
    NIL_USB_HID_set_layout_us(((cfg->flags & NIL_CFG_FLAG_LAYOUT_US) != 0U)
                              ? NIL_TRUE
                              : NIL_FALSE);
}

/**
 * @internal
 * @brief   Look up an RP2040 BootROM function by 2-character tag.
 */
static void *NIL_HOOK_rom_func_lookup(uint8_t c0,
                                      uint8_t c1)
{
    const uint32_t table_addr = (uint32_t) (*(const volatile uint16_t *) 0x00000014U);
    const uint32_t lookup_addr = (uint32_t) (*(const volatile uint16_t *) 0x00000018U);
    const NIL_ROM_table_lookup_fn lookup_fn = (NIL_ROM_table_lookup_fn) lookup_addr;
    uint16_t *const func_table = (uint16_t *) table_addr;
    const uint32_t code = ((uint32_t) c1 << 8) | (uint32_t) c0;

    return lookup_fn(func_table, code);
}

/**
 * @internal
 * @brief   Execute RP2040 BootROM flash erase + optional program from SRAM.
 */
NIL_ATTR_NOINLINE
NIL_ATTR_RAMFUNC
static void NIL_HOOK_flash_exec_ram(NIL_ROM_void_fn connect_internal_flash,
                                    NIL_ROM_void_fn flash_exit_xip,
                                    NIL_ROM_flash_erase_fn flash_range_erase,
                                    NIL_ROM_flash_prog_fn flash_range_program,
                                    NIL_ROM_void_fn flash_flush_cache,
                                    NIL_ROM_void_fn flash_enter_cmd_xip,
                                    uint32_t flash_offset,
                                    uint32_t erase_len,
                                    const uint8_t *sram_block,
                                    uint32_t prog_len,
                                    bool_t erase_only)
{
    uint32_t primask;
    NIL_IRQ_SAVE(primask);
    __asm__ volatile ("dsb\n\tisb" ::: "memory");

    connect_internal_flash();
    flash_exit_xip();
    flash_range_erase(flash_offset, erase_len, 65536U, 0xD8U);
    if ((erase_only == NIL_FALSE) && (prog_len > 0U))
    {
        flash_range_program(flash_offset, sram_block, prog_len);
    }
    flash_flush_cache();
    flash_enter_cmd_xip();

    __asm__ volatile ("dsb\n\tisb" ::: "memory");
    NIL_IRQ_RESTORE(primask);
}

/**
 * @internal
 * @brief   Write or erase a sector-aligned flash range via RP2040 BootROM.
 */
static void NIL_HOOK_flash_update_range(uint32_t flash_offset,
                                        uint32_t erase_len,
                                        const uint8_t *sram_block,
                                        uint32_t prog_len,
                                        bool_t erase_only)
{
    const NIL_ROM_void_fn connect_internal_flash =
        (NIL_ROM_void_fn) NIL_HOOK_rom_func_lookup((uint8_t) 'I', (uint8_t) 'F');
    const NIL_ROM_void_fn flash_exit_xip =
        (NIL_ROM_void_fn) NIL_HOOK_rom_func_lookup((uint8_t) 'E', (uint8_t) 'X');
    const NIL_ROM_flash_erase_fn flash_range_erase =
        (NIL_ROM_flash_erase_fn) NIL_HOOK_rom_func_lookup((uint8_t) 'R', (uint8_t) 'E');
    const NIL_ROM_flash_prog_fn flash_range_program =
        (NIL_ROM_flash_prog_fn) NIL_HOOK_rom_func_lookup((uint8_t) 'R', (uint8_t) 'P');
    const NIL_ROM_void_fn flash_flush_cache =
        (NIL_ROM_void_fn) NIL_HOOK_rom_func_lookup((uint8_t) 'F', (uint8_t) 'C');
    const NIL_ROM_void_fn flash_enter_cmd_xip =
        (NIL_ROM_void_fn) NIL_HOOK_rom_func_lookup((uint8_t) 'C', (uint8_t) 'X');

    NIL_HOOK_flash_exec_ram(connect_internal_flash,
                            flash_exit_xip,
                            flash_range_erase,
                            flash_range_program,
                            flash_flush_cache,
                            flash_enter_cmd_xip,
                            flash_offset,
                            erase_len,
                            sram_block,
                            prog_len,
                            erase_only);
}

/**
 * @internal
 * @brief   Write or erase the 4096-byte NILC config sector at 0x10008000.
 */
static void NIL_HOOK_flash_update_config(const uint8_t *sram_block,
                                         bool_t erase_only)
{
    NIL_HOOK_flash_update_range(NIL_CFG_FLASH_OFFSET,
                                NIL_CFG_SECTOR_SIZE,
                                sram_block,
                                NIL_CFG_BLOCK_SIZE,
                                erase_only);
}

/**
 * @internal
 * @brief   Write or erase the NILD arbitrary dump region at 0x10009000.
 */
static void NIL_HOOK_flash_update_dump(const uint8_t *sram_block,
                                       bool_t erase_only)
{
    uint32_t erase_len = NIL_DUMP_BLOCK_SIZE;
    uint32_t prog_len = 0U;

    if (erase_only == NIL_FALSE)
    {
        const NIL_DUMP_header_t *const hdr = (const NIL_DUMP_header_t *) sram_block;
        const uint32_t total_bytes = NIL_DUMP_HEADER_SIZE + hdr->data_len;
        erase_len = (total_bytes + (NIL_CFG_SECTOR_SIZE - 1U)) & ~(NIL_CFG_SECTOR_SIZE - 1U);
        prog_len = (total_bytes + 255U) & ~255U;
        if (erase_len < NIL_CFG_SECTOR_SIZE)
        {
            erase_len = NIL_CFG_SECTOR_SIZE;
        }
        if (erase_len > NIL_DUMP_BLOCK_SIZE)
        {
            erase_len = NIL_DUMP_BLOCK_SIZE;
        }
        if (prog_len > NIL_DUMP_BLOCK_SIZE)
        {
            prog_len = NIL_DUMP_BLOCK_SIZE;
        }
    }

    NIL_HOOK_flash_update_range(NIL_DUMP_FLASH_OFFSET,
                                erase_len,
                                sram_block,
                                prog_len,
                                erase_only);
}

/**
 * @internal
 * @brief   Handle incoming 64-byte WebHID Feature/Output report from Interface 1.
 */
static void NIL_HOOK_web_rx_handler(const uint8_t *rx_pkt,
                                    uint16_t rx_len)
{
    if ((rx_pkt == NULL) || (rx_len < 4U))
    {
        NIL_HOOK_web_last_status = NIL_WEBHID_STATUS_ERR_BAD_ARG;
        return;
    }

    const uint8_t cmd = rx_pkt[0U];
    const uint8_t seq = rx_pkt[1U];
    const uint16_t arg0 = (uint16_t) ((uint16_t) rx_pkt[2U] | ((uint16_t) rx_pkt[3U] << 8));

    NIL_HOOK_web_last_cmd = cmd;
    NIL_HOOK_web_last_seq = seq;

    switch (cmd)
    {
        case NIL_WEBHID_CMD_GET_INFO:
            NIL_HOOK_web_last_status = NIL_WEBHID_STATUS_OK;
            break;

        case NIL_WEBHID_CMD_READ_CFG_CHUNK:
            if (arg0 >= NIL_CFG_BLOCK_SIZE)
            {
                NIL_HOOK_web_last_status = NIL_WEBHID_STATUS_ERR_BAD_ARG;
            }
            else
            {
                NIL_HOOK_web_read_offset = arg0;
                NIL_HOOK_web_last_status = NIL_WEBHID_STATUS_OK;
            }
            break;

        case NIL_WEBHID_CMD_STAGE_CFG_CHUNK:
        {
            if (rx_len < 5U)
            {
                NIL_HOOK_web_last_status = NIL_WEBHID_STATUS_ERR_BAD_ARG;
                break;
            }
            const uint8_t chunk_len = rx_pkt[4U];
            if ((chunk_len == 0U) ||
                (chunk_len > 48U) ||
                ((uint32_t) arg0 + (uint32_t) chunk_len > NIL_CFG_BLOCK_SIZE) ||
                (rx_len < (uint16_t) (5U + (uint16_t) chunk_len)))
            {
                NIL_HOOK_web_last_status = NIL_WEBHID_STATUS_ERR_BAD_ARG;
                break;
            }
            if (arg0 == 0U)
            {
                volatile uint8_t *const dst = NIL_HOOK_web_stage_buf;
                for (uint32_t idx = 0U; idx < NIL_CFG_BLOCK_SIZE; ++idx)
                {
                    dst[idx] = 0U;
                }
            }
            for (uint16_t idx = 0U; idx < (uint16_t) chunk_len; ++idx)
            {
                NIL_HOOK_web_stage_buf[(uint32_t) arg0 + (uint32_t) idx] = rx_pkt[5U + idx];
            }
            NIL_HOOK_web_last_status = NIL_WEBHID_STATUS_OK;
            break;
        }

        case NIL_WEBHID_CMD_COMMIT_CFG:
            if (NIL_HOOK_validate_cfg_bytes(NIL_HOOK_web_stage_buf) == NIL_FALSE)
            {
                NIL_HOOK_web_last_status = NIL_WEBHID_STATUS_ERR_BAD_CRC;
            }
            else
            {
                NIL_HOOK_web_last_status = NIL_WEBHID_STATUS_BUSY;
                NIL_HOOK_pending_action = NIL_HOOK_PENDING_COMMIT_CFG;
            }
            break;

        case NIL_WEBHID_CMD_ERASE_CFG:
            NIL_HOOK_web_last_status = NIL_WEBHID_STATUS_BUSY;
            NIL_HOOK_pending_action = NIL_HOOK_PENDING_ERASE_CFG;
            break;

        case NIL_WEBHID_CMD_TRIGGER_MACRO:
            NIL_HOOK_web_trigger_slot = ((arg0 < (uint16_t) NIL_HOOK_get_slot_count()) ||
                                         (arg0 == (uint16_t) NIL_DUMP_SLOT_INDEX))
                                        ? (uint8_t) arg0
                                        : NIL_HOOK_armed_slot;
            NIL_HOOK_web_last_status = NIL_WEBHID_STATUS_OK;
            NIL_HOOK_pending_action = NIL_HOOK_PENDING_TRIGGER_MACRO;
            break;

        case NIL_WEBHID_CMD_SET_ACTIVE_SLOT:
            if ((arg0 >= (uint16_t) NIL_HOOK_get_slot_count()) &&
                (arg0 != (uint16_t) NIL_DUMP_SLOT_INDEX))
            {
                NIL_HOOK_web_last_status = NIL_WEBHID_STATUS_ERR_BAD_ARG;
            }
            else
            {
                NIL_HOOK_armed_slot = (uint8_t) arg0;
                NIL_HOOK_web_last_status = NIL_WEBHID_STATUS_OK;
            }
            break;

        case NIL_WEBHID_CMD_GET_DUMP_INFO:
            NIL_HOOK_web_last_status = NIL_WEBHID_STATUS_OK;
            break;

        case NIL_WEBHID_CMD_READ_DUMP_CHUNK:
            if (arg0 >= NIL_DUMP_BLOCK_SIZE)
            {
                NIL_HOOK_web_last_status = NIL_WEBHID_STATUS_ERR_BAD_ARG;
            }
            else
            {
                NIL_HOOK_web_dump_read_offset = arg0;
                NIL_HOOK_web_last_status = NIL_WEBHID_STATUS_OK;
            }
            break;

        case NIL_WEBHID_CMD_STAGE_DUMP_CHUNK:
        {
            if (rx_len < 5U)
            {
                NIL_HOOK_web_last_status = NIL_WEBHID_STATUS_ERR_BAD_ARG;
                break;
            }
            const uint8_t chunk_len = rx_pkt[4U];
            if ((chunk_len == 0U) ||
                (chunk_len > 48U) ||
                ((uint32_t) arg0 + (uint32_t) chunk_len > NIL_DUMP_BLOCK_SIZE) ||
                (rx_len < (uint16_t) (5U + (uint16_t) chunk_len)))
            {
                NIL_HOOK_web_last_status = NIL_WEBHID_STATUS_ERR_BAD_ARG;
                break;
            }
            if (arg0 == 0U)
            {
                volatile uint8_t *const dst = NIL_HOOK_dump_stage_buf;
                for (uint32_t idx = 0U; idx < NIL_DUMP_BLOCK_SIZE; ++idx)
                {
                    dst[idx] = 0U;
                }
            }
            for (uint16_t idx = 0U; idx < (uint16_t) chunk_len; ++idx)
            {
                NIL_HOOK_dump_stage_buf[(uint32_t) arg0 + (uint32_t) idx] = rx_pkt[5U + idx];
            }
            NIL_HOOK_web_last_status = NIL_WEBHID_STATUS_OK;
            break;
        }

        case NIL_WEBHID_CMD_COMMIT_DUMP:
            if (NIL_HOOK_validate_dump_bytes(NIL_HOOK_dump_stage_buf) == NIL_FALSE)
            {
                NIL_HOOK_web_last_status = NIL_WEBHID_STATUS_ERR_BAD_CRC;
            }
            else
            {
                NIL_HOOK_web_last_status = NIL_WEBHID_STATUS_BUSY;
                NIL_HOOK_pending_action = NIL_HOOK_PENDING_COMMIT_DUMP;
            }
            break;

        case NIL_WEBHID_CMD_ERASE_DUMP:
            NIL_HOOK_web_last_status = NIL_WEBHID_STATUS_BUSY;
            NIL_HOOK_pending_action = NIL_HOOK_PENDING_ERASE_DUMP;
            break;

        case NIL_WEBHID_CMD_REBOOT_BOOTSEL:
            NIL_HOOK_web_last_status = NIL_WEBHID_STATUS_OK;
            NIL_HOOK_reboot_req_ms = NIL_HOOK_ticks_ms;
            NIL_HOOK_pending_action = NIL_HOOK_PENDING_REBOOT_BOOTSEL;
            break;

        default:
            NIL_HOOK_web_last_status = NIL_WEBHID_STATUS_ERR_BAD_CMD;
            break;
    }
}

/**
 * @internal
 * @brief   Populate 64-byte WebHID Feature report response for GET_REPORT.
 */
static void NIL_HOOK_web_tx_handler(uint8_t *tx_pkt)
{
    const NIL_CFG_block_t *const cfg = (const NIL_CFG_block_t *) NIL_CFG_FLASH_ADDR;

    tx_pkt[0U] = NIL_HOOK_web_last_cmd;
    tx_pkt[1U] = NIL_HOOK_web_last_seq;
    tx_pkt[2U] = NIL_HOOK_web_last_status;
    tx_pkt[3U] = NIL_CFG_FW_MAJOR;
    tx_pkt[4U] = NIL_CFG_FW_MINOR;
    tx_pkt[5U] = (uint8_t) NIL_USB_HID_get_detected_os();
    tx_pkt[6U] = (NIL_HOOK_has_cfg == NIL_TRUE) ? 1U : 0U;
    tx_pkt[7U] = (NIL_USB_HID_get_layout_us() == NIL_TRUE) ? 1U : 0U;
    tx_pkt[8U] = NIL_HOOK_led_brightness;
    tx_pkt[9U] = NIL_HOOK_get_slot_count();
    tx_pkt[10U] = NIL_HOOK_armed_slot;
    tx_pkt[11U] = (NIL_HOOK_has_dump == NIL_TRUE) ? 1U : 0U;

    const uint32_t crc32 = (NIL_HOOK_has_cfg == NIL_TRUE) ? cfg->crc32 : 0U;
    tx_pkt[12U] = (uint8_t) (crc32 & 0xFFU);
    tx_pkt[13U] = (uint8_t) ((crc32 >> 8) & 0xFFU);
    tx_pkt[14U] = (uint8_t) ((crc32 >> 16) & 0xFFU);
    tx_pkt[15U] = (uint8_t) ((crc32 >> 24) & 0xFFU);

    if ((NIL_HOOK_web_last_cmd == NIL_WEBHID_CMD_READ_CFG_CHUNK) &&
        (NIL_HOOK_web_read_offset < NIL_CFG_BLOCK_SIZE))
    {
        const uint8_t *const src = (const uint8_t *) NIL_CFG_FLASH_ADDR;
        const uint16_t off = NIL_HOOK_web_read_offset;
        uint16_t rem = (uint16_t) (NIL_CFG_BLOCK_SIZE - off);
        if (rem > 48U)
        {
            rem = 48U;
        }
        for (uint16_t idx = 0U; idx < rem; ++idx)
        {
            tx_pkt[16U + idx] = src[off + idx];
        }
    }
    else if (NIL_HOOK_web_last_cmd == NIL_WEBHID_CMD_GET_DUMP_INFO)
    {
        const NIL_DUMP_header_t *const dhdr = (const NIL_DUMP_header_t *) NIL_DUMP_FLASH_ADDR;
        const uint32_t dlen = (NIL_HOOK_has_dump == NIL_TRUE) ? dhdr->data_len : 0U;
        const uint32_t dcrc = (NIL_HOOK_has_dump == NIL_TRUE) ? dhdr->crc32 : 0U;
        const uint32_t dmax = NIL_DUMP_MAX_LEN;

        tx_pkt[16U] = (NIL_HOOK_has_dump == NIL_TRUE) ? 1U : 0U;
        tx_pkt[17U] = 0U;
        tx_pkt[18U] = 0U;
        tx_pkt[19U] = 0U;
        tx_pkt[20U] = (uint8_t) (dlen & 0xFFU);
        tx_pkt[21U] = (uint8_t) ((dlen >> 8) & 0xFFU);
        tx_pkt[22U] = (uint8_t) ((dlen >> 16) & 0xFFU);
        tx_pkt[23U] = (uint8_t) ((dlen >> 24) & 0xFFU);
        tx_pkt[24U] = (uint8_t) (dcrc & 0xFFU);
        tx_pkt[25U] = (uint8_t) ((dcrc >> 8) & 0xFFU);
        tx_pkt[26U] = (uint8_t) ((dcrc >> 16) & 0xFFU);
        tx_pkt[27U] = (uint8_t) ((dcrc >> 24) & 0xFFU);
        tx_pkt[28U] = (uint8_t) (dmax & 0xFFU);
        tx_pkt[29U] = (uint8_t) ((dmax >> 8) & 0xFFU);
        tx_pkt[30U] = (uint8_t) ((dmax >> 16) & 0xFFU);
        tx_pkt[31U] = (uint8_t) ((dmax >> 24) & 0xFFU);
    }
    else if ((NIL_HOOK_web_last_cmd == NIL_WEBHID_CMD_READ_DUMP_CHUNK) &&
             (NIL_HOOK_web_dump_read_offset < NIL_DUMP_BLOCK_SIZE))
    {
        const uint8_t *const src = (const uint8_t *) NIL_DUMP_FLASH_ADDR;
        const uint16_t off = NIL_HOOK_web_dump_read_offset;
        uint16_t rem = (uint16_t) (NIL_DUMP_BLOCK_SIZE - off);
        if (rem > 48U)
        {
            rem = 48U;
        }
        for (uint16_t idx = 0U; idx < rem; ++idx)
        {
            tx_pkt[16U + idx] = src[off + idx];
        }
    }
}

/**
 * @internal
 * @brief   Select the built-in OS macro when a slot has no custom steps.
 */
static const NIL_HOOK_macro_step_t *NIL_HOOK_select_auto_macro(void)
{
    switch (NIL_USB_HID_get_detected_os())
    {
        case NIL_USB_HID_OS_MACOS:
            return NIL_HOOK_macro_macos;

        case NIL_USB_HID_OS_LINUX:
            return NIL_HOOK_macro_linux;

        case NIL_USB_HID_OS_WINDOWS:
        case NIL_USB_HID_OS_UNKNOWN:
        default:
            return NIL_HOOK_macro_windows;
    }
}

/**
 * @internal
 * @brief   Return NIL_TRUE if `slot` has custom steps configured in XIP flash.
 */
static bool_t NIL_HOOK_slot_has_custom_macro(uint8_t slot)
{
    if (NIL_HOOK_has_cfg == NIL_FALSE)
    {
        return NIL_FALSE;
    }
    const NIL_CFG_block_t *const cfg = (const NIL_CFG_block_t *) NIL_CFG_FLASH_ADDR;
    if (slot >= cfg->slot_count)
    {
        return NIL_FALSE;
    }
    return (((cfg->slots[slot].flags & NIL_CFG_SLOT_FLAG_CUSTOM) != 0U) &&
            (cfg->slots[slot].step_count > 0U))
           ? NIL_TRUE
           : NIL_FALSE;
}

/**
 * @internal
 * @brief   Fetch a macro step from either XIP flash slot or built-in OS macro.
 */
static void NIL_HOOK_fetch_macro_step(const NIL_HOOK_macro_step_t *active_macro,
                                      bool_t active_is_custom,
                                      uint8_t active_slot,
                                      uint32_t step_idx,
                                      NIL_HOOK_macro_step_t *out_step)
{
    if (active_is_custom == NIL_FALSE)
    {
        *out_step = active_macro[step_idx];
        return;
    }

    const NIL_CFG_block_t *const cfg = (const NIL_CFG_block_t *) NIL_CFG_FLASH_ADDR;
    if ((NIL_HOOK_has_cfg == NIL_FALSE) ||
        (active_slot >= cfg->slot_count) ||
        (step_idx >= (uint32_t) cfg->slots[active_slot].step_count))
    {
        out_step->op = NIL_HOOK_MACRO_END;
        out_step->mod = 0U;
        out_step->key = 0U;
        out_step->arg = 0U;
        out_step->text = NULL;
        return;
    }

    const uint32_t abs_idx = (uint32_t) cfg->slots[active_slot].step_start + step_idx;
    const NIL_CFG_step_t *const src = &cfg->steps[abs_idx];
    out_step->mod = src->mod;
    out_step->key = src->key;
    out_step->arg = src->arg;
    out_step->text = NULL;

    switch (src->op)
    {
        case NIL_CFG_OP_KEY:      out_step->op = NIL_HOOK_MACRO_KEY;      break;
        case NIL_CFG_OP_CONSUMER: out_step->op = NIL_HOOK_MACRO_CONSUMER; break;
        case NIL_CFG_OP_DELAY_MS: out_step->op = NIL_HOOK_MACRO_DELAY_MS; break;
        case NIL_CFG_OP_TEXT:
            out_step->op = NIL_HOOK_MACRO_TEXT;
            out_step->text = (src->arg < NIL_CFG_MAX_TEXT_LEN)
                             ? (const char *) &cfg->text_pool[src->arg]
                             : "";
            break;
        default:
            out_step->op = NIL_HOOK_MACRO_END;
            break;
    }
}

/**
 * @brief   Application hook entry point called from reset_.
 */
void hook(void)
{
    uint32_t last_frame_ms = 0U;
    uint32_t delay_start_ms = 0U;
    uint32_t first_tap_ms = 0U;
    uint8_t debounce_cnt = 0U;
    bool_t btn_stable = NIL_FALSE;
    bool_t tap_pending = NIL_FALSE;
    const NIL_HOOK_macro_step_t *active_macro = NULL;
    bool_t active_is_custom = NIL_FALSE;
    bool_t active_is_dump = NIL_FALSE;
    uint32_t dump_data_len = 0U;
    uint8_t running_slot = 0U;
    bool_t macro_waiting = NIL_FALSE;
    bool_t release_next = NIL_FALSE;
    uint32_t macro_step_idx = 0U;
    uint32_t macro_text_idx = 0U;

    NIL_HOOK_load_flash_config();
    NIL_HOOK_load_flash_dump();
    NIL_HOOK_ws2812_init();
    NIL_HOOK_systick_init();
    NIL_USB_HID_set_web_callbacks(NIL_HOOK_web_rx_handler, NIL_HOOK_web_tx_handler);
    NIL_USB_HID_init();

    for (;;)
    {
        const uint32_t now = NIL_HOOK_ticks_ms;

        if (NIL_HOOK_pending_action != NIL_HOOK_PENDING_NONE)
        {
            const NIL_HOOK_pending_action_t action = NIL_HOOK_pending_action;
            if (action == NIL_HOOK_PENDING_COMMIT_CFG)
            {
                NIL_HOOK_pending_action = NIL_HOOK_PENDING_NONE;
                NIL_HOOK_flash_update_config(NIL_HOOK_web_stage_buf, NIL_FALSE);
                NIL_HOOK_load_flash_config();
                NIL_HOOK_web_last_status = NIL_WEBHID_STATUS_OK;
            }
            else if (action == NIL_HOOK_PENDING_ERASE_CFG)
            {
                NIL_HOOK_pending_action = NIL_HOOK_PENDING_NONE;
                NIL_HOOK_flash_update_config(NIL_HOOK_web_stage_buf, NIL_TRUE);
                NIL_HOOK_load_flash_config();
                NIL_HOOK_web_last_status = NIL_WEBHID_STATUS_OK;
            }
            else if (action == NIL_HOOK_PENDING_COMMIT_DUMP)
            {
                NIL_HOOK_pending_action = NIL_HOOK_PENDING_NONE;
                NIL_HOOK_flash_update_dump(NIL_HOOK_dump_stage_buf, NIL_FALSE);
                NIL_HOOK_load_flash_dump();
                NIL_HOOK_web_last_status = NIL_WEBHID_STATUS_OK;
            }
            else if (action == NIL_HOOK_PENDING_ERASE_DUMP)
            {
                NIL_HOOK_pending_action = NIL_HOOK_PENDING_NONE;
                NIL_HOOK_flash_update_dump(NIL_HOOK_dump_stage_buf, NIL_TRUE);
                NIL_HOOK_load_flash_dump();
                NIL_HOOK_web_last_status = NIL_WEBHID_STATUS_OK;
            }
            else if (action == NIL_HOOK_PENDING_TRIGGER_MACRO)
            {
                NIL_HOOK_pending_action = NIL_HOOK_PENDING_NONE;
                if ((active_macro == NULL) && (active_is_custom == NIL_FALSE) && (active_is_dump == NIL_FALSE))
                {
                    tap_pending = NIL_FALSE;
                    running_slot = NIL_HOOK_web_trigger_slot;
                    NIL_HOOK_armed_slot = running_slot;
                    macro_waiting = NIL_FALSE;
                    release_next = NIL_FALSE;
                    macro_step_idx = 0U;
                    macro_text_idx = 0U;
                    if (running_slot == NIL_DUMP_SLOT_INDEX)
                    {
                        if (NIL_HOOK_has_dump == NIL_TRUE)
                        {
                            const NIL_DUMP_header_t *const dhdr = (const NIL_DUMP_header_t *) NIL_DUMP_FLASH_ADDR;
                            if (dhdr->data_len > 0U)
                            {
                                active_is_dump = NIL_TRUE;
                                dump_data_len = dhdr->data_len;
                            }
                        }
                    }
                    else
                    {
                        active_is_custom = NIL_HOOK_slot_has_custom_macro(running_slot);
                        active_macro = (active_is_custom == NIL_TRUE) ? NULL : NIL_HOOK_select_auto_macro();
                    }
                }
            }
            else if (action == NIL_HOOK_PENDING_REBOOT_BOOTSEL)
            {
                if ((uint32_t) (now - NIL_HOOK_reboot_req_ms) >= NIL_HOOK_REBOOT_DELAY_MS)
                {
                    const NIL_ROM_reset_usb_boot_fn reset_usb_boot =
                        (NIL_ROM_reset_usb_boot_fn) NIL_HOOK_rom_func_lookup((uint8_t) 'U', (uint8_t) 'B');
                    NIL_USB_HID_disconnect();
                    __asm__ volatile ("cpsid i" ::: "memory");
                    reset_usb_boot(0U, 0U);
                    for (;;)
                    {
                    }
                }
            }
        }

        if ((uint32_t) (now - last_frame_ms) < NIL_HOOK_FRAME_PERIOD_MS)
        {
            __asm__ volatile ("wfi");
            continue;
        }
        last_frame_ms = now;

        /* Sample BOOTSEL from SRAM with 2-frame (~32 ms) debounce */
        const bool_t raw_pressed = NIL_HOOK_bootsel_read();
        if (raw_pressed != btn_stable)
        {
            debounce_cnt = (uint8_t) (debounce_cnt + 1U);
            if (debounce_cnt >= 2U)
            {
                debounce_cnt = 0U;
                btn_stable = raw_pressed;

                if ((btn_stable == NIL_TRUE) &&
                    (active_macro == NULL) &&
                    (active_is_custom == NIL_FALSE) &&
                    (active_is_dump == NIL_FALSE))
                {
                    if (tap_pending == NIL_TRUE)
                    {
                        /* Double press: execute the currently armed sequence */
                        tap_pending = NIL_FALSE;
                        running_slot = NIL_HOOK_armed_slot;
                        macro_waiting = NIL_FALSE;
                        release_next = NIL_FALSE;
                        macro_step_idx = 0U;
                        macro_text_idx = 0U;
                        if (running_slot == NIL_DUMP_SLOT_INDEX)
                        {
                            if (NIL_HOOK_has_dump == NIL_TRUE)
                            {
                                const NIL_DUMP_header_t *const dhdr =
                                    (const NIL_DUMP_header_t *) NIL_DUMP_FLASH_ADDR;
                                if (dhdr->data_len > 0U)
                                {
                                    active_is_dump = NIL_TRUE;
                                    dump_data_len = dhdr->data_len;
                                }
                            }
                        }
                        else
                        {
                            active_is_custom = NIL_HOOK_slot_has_custom_macro(running_slot);
                            active_macro = (active_is_custom == NIL_TRUE) ? NULL : NIL_HOOK_select_auto_macro();
                        }
                    }
                    else
                    {
                        tap_pending = NIL_TRUE;
                        first_tap_ms = now;
                    }
                }
            }
        }
        else
        {
            debounce_cnt = 0U;
        }

        /* Single click expires -> cycle armed sequence (user slots + 11th dump slot) */
        if ((tap_pending == NIL_TRUE) &&
            (active_macro == NULL) &&
            (active_is_custom == NIL_FALSE) &&
            (active_is_dump == NIL_FALSE) &&
            ((uint32_t) (now - first_tap_ms) >= NIL_HOOK_DOUBLE_TAP_WINDOW_MS))
        {
            tap_pending = NIL_FALSE;
            const uint8_t count = NIL_HOOK_get_slot_count();
            uint8_t next_slot;
            if (NIL_HOOK_armed_slot == NIL_DUMP_SLOT_INDEX)
            {
                next_slot = 0U;
            }
            else
            {
                next_slot = (uint8_t) (NIL_HOOK_armed_slot + 1U);
                if (next_slot >= count)
                {
                    next_slot = NIL_DUMP_SLOT_INDEX;
                }
            }
            NIL_HOOK_armed_slot = next_slot;
        }

        /* Abort any in-flight macro or dump cleanly if USB resets or disconnects */
        if (((active_macro != NULL) || (active_is_custom == NIL_TRUE) || (active_is_dump == NIL_TRUE)) &&
            (NIL_USB_HID_is_configured() == NIL_FALSE))
        {
            active_macro = NULL;
            active_is_custom = NIL_FALSE;
            active_is_dump = NIL_FALSE;
            dump_data_len = 0U;
            macro_waiting = NIL_FALSE;
            release_next = NIL_FALSE;
            macro_step_idx = 0U;
            macro_text_idx = 0U;
        }

        /* Non-blocking USB HID 11th sequence: stream stored arbitrary dump from XIP flash */
        if (active_is_dump == NIL_TRUE)
        {
            if (NIL_USB_HID_is_ready() == NIL_TRUE)
            {
                const uint8_t *const dump_data =
                    (const uint8_t *) (NIL_DUMP_FLASH_ADDR + NIL_DUMP_HEADER_SIZE);

                if (release_next == NIL_TRUE)
                {
                    if (NIL_USB_HID_send_key(NIL_USB_HID_MOD_NONE, NIL_USB_HID_KEY_NONE) == NIL_TRUE)
                    {
                        release_next = NIL_FALSE;
                        macro_text_idx = macro_text_idx + 1U;
                        if (macro_text_idx >= dump_data_len)
                        {
                            active_is_dump = NIL_FALSE;
                            macro_text_idx = 0U;
                        }
                    }
                }
                else if (macro_text_idx >= dump_data_len)
                {
                    active_is_dump = NIL_FALSE;
                    macro_text_idx = 0U;
                }
                else
                {
                    const char ch = (char) dump_data[macro_text_idx];
                    if ((ch == '\r') &&
                        ((macro_text_idx + 1U) < dump_data_len) &&
                        (dump_data[macro_text_idx + 1U] == (uint8_t) '\n'))
                    {
                        macro_text_idx = macro_text_idx + 1U;
                    }
                    else
                    {
                        uint8_t mod = NIL_USB_HID_MOD_NONE;
                        uint8_t key = NIL_USB_HID_KEY_NONE;
                        if (NIL_USB_HID_ascii_to_key(ch, &mod, &key) == NIL_TRUE)
                        {
                            if (NIL_USB_HID_send_key(mod, key) == NIL_TRUE)
                            {
                                release_next = NIL_TRUE;
                            }
                        }
                        else
                        {
                            macro_text_idx = macro_text_idx + 1U;
                        }
                    }
                }
            }
        }
        /* Non-blocking USB HID macro engine */
        else if ((active_macro != NULL) || (active_is_custom == NIL_TRUE))
        {
            NIL_HOOK_macro_step_t step_val;
            NIL_HOOK_fetch_macro_step(active_macro, active_is_custom, running_slot, macro_step_idx, &step_val);
            const NIL_HOOK_macro_step_t *const step = &step_val;

            if (step->op == NIL_HOOK_MACRO_END)
            {
                active_macro = NULL;
                active_is_custom = NIL_FALSE;
            }
            else if (step->op == NIL_HOOK_MACRO_DELAY_MS)
            {
                if (macro_waiting == NIL_FALSE)
                {
                    delay_start_ms = now;
                    macro_waiting = NIL_TRUE;
                }
                else if ((uint32_t) (now - delay_start_ms) >= (uint32_t) step->arg)
                {
                    macro_waiting = NIL_FALSE;
                    macro_step_idx = macro_step_idx + 1U;
                }
            }
            else if (NIL_USB_HID_is_ready() == NIL_TRUE)
            {
                if (release_next == NIL_TRUE)
                {
                    const bool_t sent = (step->op == NIL_HOOK_MACRO_CONSUMER)
                                        ? NIL_USB_HID_send_consumer(NIL_USB_HID_CONSUMER_NONE)
                                        : NIL_USB_HID_send_key(NIL_USB_HID_MOD_NONE, NIL_USB_HID_KEY_NONE);
                    if (sent == NIL_TRUE)
                    {
                        release_next = NIL_FALSE;
                        if ((step->op == NIL_HOOK_MACRO_KEY) || (step->op == NIL_HOOK_MACRO_CONSUMER))
                        {
                            macro_step_idx = macro_step_idx + 1U;
                        }
                        else if ((step->text == NULL) || (step->text[macro_text_idx + 1U] == '\0'))
                        {
                            macro_text_idx = 0U;
                            macro_step_idx = macro_step_idx + 1U;
                        }
                        else
                        {
                            macro_text_idx = macro_text_idx + 1U;
                        }
                    }
                }
                else if (step->op == NIL_HOOK_MACRO_KEY)
                {
                    if (NIL_USB_HID_send_key(step->mod, step->key) == NIL_TRUE)
                    {
                        release_next = NIL_TRUE;
                    }
                }
                else if (step->op == NIL_HOOK_MACRO_CONSUMER)
                {
                    if (NIL_USB_HID_send_consumer(step->arg) == NIL_TRUE)
                    {
                        release_next = NIL_TRUE;
                    }
                }
                else if (step->op == NIL_HOOK_MACRO_TEXT)
                {
                    if ((step->text == NULL) || (step->text[macro_text_idx] == '\0'))
                    {
                        macro_text_idx = 0U;
                        macro_step_idx = macro_step_idx + 1U;
                    }
                    else
                    {
                        uint8_t mod = NIL_USB_HID_MOD_NONE;
                        uint8_t key = NIL_USB_HID_KEY_NONE;
                        if (NIL_USB_HID_ascii_to_key(step->text[macro_text_idx], &mod, &key) == NIL_TRUE)
                        {
                            if (NIL_USB_HID_send_key(mod, key) == NIL_TRUE)
                            {
                                release_next = NIL_TRUE;
                            }
                        }
                        else
                        {
                            macro_text_idx = macro_text_idx + 1U;
                        }
                    }
                }
            }
        }

        const bool_t executing = ((active_macro != NULL) ||
                                  (active_is_custom == NIL_TRUE) ||
                                  (active_is_dump == NIL_TRUE))
                                 ? NIL_TRUE
                                 : NIL_FALSE;
        NIL_HOOK_render_slot_led(NIL_HOOK_armed_slot, executing, now);
    }
}
