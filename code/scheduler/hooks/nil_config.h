/**
 * @file      nil_config.h
 * @brief     Persistent flash macro configuration and WebHID protocol definitions.
 * @details   Defines the 512-byte flash configuration block stored at
 *            `NIL_CFG_FLASH_ADDR` (`0x10008000`) and the 64-byte WebHID
 *            command/status packet format exchanged on USB Interface 1.
 *
 * @copyright (C) 2026, Manoel Augusto de Souza Serafim
 *            All rights reserved.
 *
 * @author    Manoel Serafim
 * @email     manoel.serafim@proton.me
 * @github    https://github.com/manoel-serafim
 */
#ifndef NIL_CONFIG_H_
#define NIL_CONFIG_H_

#include "types.h"

#define NIL_CFG_FLASH_ADDR              (0x10008000U)
#define NIL_CFG_FLASH_OFFSET            (0x00008000U)
#define NIL_CFG_SECTOR_SIZE             (4096U)
#define NIL_CFG_BLOCK_SIZE              (4096U)

#define NIL_CFG_MAGIC                   (0x434C494EU) /* "NILC" */
#define NIL_CFG_VERSION                 (2U)
#define NIL_CFG_MAX_STEPS               (255U)
#define NIL_CFG_MAX_TEXT_LEN            (2534U)

#define NIL_CFG_FLAG_LAYOUT_US          (1U << 0)
#define NIL_CFG_FLAG_CUSTOM_MACRO       (1U << 1)

#define NIL_CFG_FW_MAJOR                (1U)
#define NIL_CFG_FW_MINOR                (3U)

/* === Encoded Macro Opcodes === */
#define NIL_CFG_OP_END                  (0U)
#define NIL_CFG_OP_KEY                  (1U)
#define NIL_CFG_OP_CONSUMER             (2U)
#define NIL_CFG_OP_TEXT                 (3U)
#define NIL_CFG_OP_DELAY_MS             (4U)

/* === WebHID Feature Report Commands (64 bytes) === */
#define NIL_WEBHID_PACKET_SIZE          (64U)
#define NIL_WEBHID_CMD_GET_INFO         (0x01U)
#define NIL_WEBHID_CMD_READ_CFG_CHUNK   (0x02U)
#define NIL_WEBHID_CMD_STAGE_CFG_CHUNK  (0x03U)
#define NIL_WEBHID_CMD_COMMIT_CFG       (0x04U)
#define NIL_WEBHID_CMD_ERASE_CFG        (0x05U)
#define NIL_WEBHID_CMD_TRIGGER_MACRO    (0x06U)
#define NIL_WEBHID_CMD_REBOOT_BOOTSEL   (0x07U)

#define NIL_WEBHID_STATUS_OK            (0x00U)
#define NIL_WEBHID_STATUS_BUSY          (0x01U)
#define NIL_WEBHID_STATUS_ERR_BAD_CMD   (0x02U)
#define NIL_WEBHID_STATUS_ERR_BAD_ARG   (0x03U)
#define NIL_WEBHID_STATUS_ERR_BAD_CRC   (0x04U)

typedef struct __attribute__((packed))
{
    uint8_t op;
    uint8_t mod;
    uint8_t key;
    uint8_t reserved;
    uint16_t arg;
} NIL_CFG_step_t;

typedef struct __attribute__((packed))
{
    uint32_t magic;
    uint16_t version;
    uint16_t flags;
    uint8_t led_brightness;
    uint8_t step_count;
    uint16_t text_len;
    uint32_t crc32;
    uint8_t reserved[16U];
    NIL_CFG_step_t steps[NIL_CFG_MAX_STEPS];
    uint8_t text_pool[NIL_CFG_MAX_TEXT_LEN];
} NIL_CFG_block_t;

_Static_assert(sizeof(NIL_CFG_step_t) == 6U, "NIL_CFG_step_t must be 6 bytes");
_Static_assert(sizeof(NIL_CFG_block_t) == NIL_CFG_BLOCK_SIZE, "NIL_CFG_block_t must be 4096 bytes");

#endif /* NIL_CONFIG_H_ */
