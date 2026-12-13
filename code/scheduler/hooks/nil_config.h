/*
 * Copyright (C) 2026 Manoel Augusto de Souza Serafim - Core Labs
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
/* (C) 2026 Manoel Serafim — persistent flash layout and WebHID protocol */
#ifndef NIL_CONFIG_H_
#define NIL_CONFIG_H_

#include "types.h"
#include "macro.h"

#define NIL_CFG_FLASH_ADDR              (0x10008000U)
#define NIL_CFG_FLASH_OFFSET            (0x00008000U)
#define NIL_CFG_SECTOR_SIZE             (4096U)
#define NIL_CFG_BLOCK_SIZE              (4096U)

#define NIL_CFG_MAGIC                   (0x434C494EU) /* "NILC" */
#define NIL_CFG_VERSION                 (3U)
#define NIL_CFG_MAX_SLOTS               (10U)
#define NIL_CFG_MAX_STEPS               (250U)
#define NIL_CFG_MAX_TEXT_LEN            (2500U)

#define NIL_CFG_FLAG_LAYOUT_US          NIL_BIT(0)
#define NIL_CFG_SLOT_FLAG_CUSTOM        NIL_BIT(0)

#define NIL_CFG_FW_MAJOR                (1U)
#define NIL_CFG_FW_MINOR                (6U)

/* Linker-allocated static dump offload region (0x10009000, all remaining 4 KB-aligned SRAM) */
#define NIL_DUMP_FLASH_ADDR             (0x10009000U)
#define NIL_DUMP_FLASH_OFFSET           (0x00009000U)
#define NIL_DUMP_HEADER_SIZE            (16U)
#define NIL_DUMP_MAGIC                  (0x444C494EU) /* "NILD" */
#define NIL_DUMP_VERSION                (1U)
#define NIL_DUMP_SLOT_INDEX             (NIL_CFG_MAX_SLOTS)

extern uint8_t __dump_stage_start[];
extern uint8_t __dump_stage_end[];

NIL_ATTR_INLINE uint32_t NIL_DUMP_block_size(void)
{
    return (uint32_t) (__dump_stage_end - __dump_stage_start);
}

NIL_ATTR_INLINE uint32_t NIL_DUMP_max_len(void)
{
    return NIL_DUMP_block_size() - NIL_DUMP_HEADER_SIZE;
}

#define NIL_CFG_OP_END                  (0U)
#define NIL_CFG_OP_KEY                  (1U)
#define NIL_CFG_OP_CONSUMER             (2U)
#define NIL_CFG_OP_TEXT                 (3U)
#define NIL_CFG_OP_DELAY_MS             (4U)

#define NIL_WEBHID_PACKET_SIZE          (64U)
#define NIL_WEBHID_CMD_GET_INFO         (0x01U)
#define NIL_WEBHID_CMD_READ_CFG_CHUNK   (0x02U)
#define NIL_WEBHID_CMD_STAGE_CFG_CHUNK  (0x03U)
#define NIL_WEBHID_CMD_COMMIT_CFG       (0x04U)
#define NIL_WEBHID_CMD_ERASE_CFG        (0x05U)
#define NIL_WEBHID_CMD_TRIGGER_MACRO    (0x06U)
#define NIL_WEBHID_CMD_REBOOT_BOOTSEL   (0x07U)
#define NIL_WEBHID_CMD_SET_ACTIVE_SLOT  (0x08U)
#define NIL_WEBHID_CMD_GET_DUMP_INFO    (0x09U)
#define NIL_WEBHID_CMD_READ_DUMP_CHUNK  (0x0AU)
#define NIL_WEBHID_CMD_STAGE_DUMP_CHUNK (0x0BU)
#define NIL_WEBHID_CMD_COMMIT_DUMP      (0x0CU)
#define NIL_WEBHID_CMD_ERASE_DUMP       (0x0DU)

#define NIL_WEBHID_STATUS_OK            (0x00U)
#define NIL_WEBHID_STATUS_BUSY          (0x01U)
#define NIL_WEBHID_STATUS_ERR_BAD_CMD   (0x02U)
#define NIL_WEBHID_STATUS_ERR_BAD_ARG   (0x03U)
#define NIL_WEBHID_STATUS_ERR_BAD_CRC   (0x04U)

typedef struct __attribute__((packed))
{
    uint8_t  r;
    uint8_t  g;
    uint8_t  b;
    uint8_t  step_count;
    uint16_t step_start;
    uint16_t flags;
} NIL_CFG_slot_t;

typedef struct __attribute__((packed))
{
    uint8_t  op;
    uint8_t  mod;
    uint8_t  key;
    uint8_t  reserved;
    uint16_t arg;
} NIL_CFG_step_t;

typedef struct __attribute__((packed))
{
    uint32_t       magic;
    uint16_t       version;
    uint16_t       flags;
    uint8_t        led_brightness;
    uint8_t        slot_count;
    uint8_t        active_slot;
    uint8_t        reserved0;
    uint32_t       crc32;
    NIL_CFG_slot_t slots[NIL_CFG_MAX_SLOTS];
    NIL_CFG_step_t steps[NIL_CFG_MAX_STEPS];
    uint8_t        text_pool[NIL_CFG_MAX_TEXT_LEN];
} NIL_CFG_block_t;

typedef struct __attribute__((packed))
{
    uint32_t magic;
    uint16_t version;
    uint16_t flags;
    uint32_t data_len;
    uint32_t crc32;
} NIL_DUMP_header_t;

#define NIL_CFG_FLASH   ((const NIL_CFG_block_t *) NIL_CFG_FLASH_ADDR)
#define NIL_DUMP_FLASH  ((const NIL_DUMP_header_t *) NIL_DUMP_FLASH_ADDR)
#define NIL_DUMP_DATA   ((const uint8_t *) (NIL_DUMP_FLASH_ADDR + NIL_DUMP_HEADER_SIZE))

_Static_assert(sizeof(NIL_CFG_slot_t) == 8U, "NIL_CFG_slot_t != 8B");
_Static_assert(sizeof(NIL_CFG_step_t) == 6U, "NIL_CFG_step_t != 6B");
_Static_assert(sizeof(NIL_CFG_block_t) == NIL_CFG_BLOCK_SIZE, "NIL_CFG_block_t != 4096B");
_Static_assert(sizeof(NIL_DUMP_header_t) == NIL_DUMP_HEADER_SIZE, "NIL_DUMP_header_t != 16B");
_Static_assert(NIL_IS_ALIGNED(NIL_CFG_BLOCK_SIZE, NIL_CFG_SECTOR_SIZE), "CFG not sector-aligned");

#endif /* NIL_CONFIG_H_ */
