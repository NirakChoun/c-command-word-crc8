
#ifndef COMMAND_WORD_H
#define COMMAND_WORD_H

#include <stdbool.h>
#include <stdint.h>

#define COMMAND_OPCODE_MAX UINT32_C(63)
#define COMMAND_DST_MAX UINT32_C(31)
#define COMMAND_SRC_MAX UINT32_C(31)
#define COMMAND_IMM_MAX UINT32_C(65535)
#define COMMAND_BYTE_COUNT 4

typedef struct {
  uint32_t opcode;
  uint32_t dst;
  uint32_t src;
  uint32_t imm;
} command_fields;

typedef struct {
  uint8_t data[COMMAND_BYTE_COUNT];
} command_bytes;

bool command_opcode_valid(uint32_t opcode);
bool command_dst_valid(uint32_t dst);
bool command_src_valid(uint32_t src);
bool command_imm_valid(uint32_t imm);

bool command_fields_valid(uint32_t opcode, uint32_t dst, uint32_t src,
                          uint32_t imm);

/* Returns false on invalid fields or NULL; leaves output unchanged on failure.
 */
bool command_pack(uint32_t opcode, uint32_t dst, uint32_t src, uint32_t imm,
                  uint32_t *result);

command_fields command_unpack(uint32_t word);

/* Returns bytes in most-significant-first order. */
command_bytes command_serialize(uint32_t word);

#endif
