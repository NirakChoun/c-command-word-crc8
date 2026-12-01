
#include "command_word.h"

#include <stddef.h>

enum { OPCODE_SHIFT = 26, DST_SHIFT = 21, SRC_SHIFT = 16 };

/* Compile-time checks for the command layout.
 * command_unpack() uses each *_MAX value as a bit mask, so every maximum
 * must have the form 2^n - 1, and the positioned fields must not overlap
 * and must cover all 32 bits. */
#define IS_LOW_BIT_MASK(max) ((((max) + 1u) & (max)) == 0u)
#define FIELD_MASK(max, shift) ((uint32_t)(max) << (shift))

#define OPCODE_MASK FIELD_MASK(COMMAND_OPCODE_MAX, OPCODE_SHIFT)
#define DST_MASK FIELD_MASK(COMMAND_DST_MAX, DST_SHIFT)
#define SRC_MASK FIELD_MASK(COMMAND_SRC_MAX, SRC_SHIFT)
#define IMM_MASK FIELD_MASK(COMMAND_IMM_MAX, 0)

static_assert(IS_LOW_BIT_MASK(COMMAND_OPCODE_MAX), "opcode max must be 2^n - 1");
static_assert(IS_LOW_BIT_MASK(COMMAND_DST_MAX), "dst max must be 2^n - 1");
static_assert(IS_LOW_BIT_MASK(COMMAND_SRC_MAX), "src max must be 2^n - 1");
static_assert(IS_LOW_BIT_MASK(COMMAND_IMM_MAX), "imm max must be 2^n - 1");

static_assert((OPCODE_MASK >> OPCODE_SHIFT) == COMMAND_OPCODE_MAX,
              "opcode field must fit in 32 bits");

static_assert(((OPCODE_MASK & DST_MASK) | (OPCODE_MASK & SRC_MASK) |
               (OPCODE_MASK & IMM_MASK) | (DST_MASK & SRC_MASK) |
               (DST_MASK & IMM_MASK) | (SRC_MASK & IMM_MASK)) == 0u,
              "field masks must not overlap");

static_assert((OPCODE_MASK | DST_MASK | SRC_MASK | IMM_MASK) ==
                  UINT32_C(0xFFFFFFFF),
              "field masks must cover all 32 bits");

static_assert(COMMAND_BYTE_COUNT * 8 == 32,
              "serialized command must be exactly 32 bits");

bool command_opcode_valid(uint32_t opcode) {
  return opcode <= COMMAND_OPCODE_MAX;
}

bool command_dst_valid(uint32_t dst) { return dst <= COMMAND_DST_MAX; }

bool command_src_valid(uint32_t src) { return src <= COMMAND_SRC_MAX; }

bool command_imm_valid(uint32_t imm) { return imm <= COMMAND_IMM_MAX; }

bool command_fields_valid(uint32_t opcode, uint32_t dst, uint32_t src,
                          uint32_t imm) {
  return command_opcode_valid(opcode) && command_dst_valid(dst) &&
         command_src_valid(src) && command_imm_valid(imm);
}

bool command_pack(uint32_t opcode, uint32_t dst, uint32_t src, uint32_t imm,
                  uint32_t *result) {
  if (result == NULL || !command_fields_valid(opcode, dst, src, imm)) {
    return false;
  }

  *result =
      (opcode << OPCODE_SHIFT) | (dst << DST_SHIFT) | (src << SRC_SHIFT) | imm;

  return true;
}

command_fields command_unpack(uint32_t word) {
  command_fields fields = {.opcode =
                               (word >> OPCODE_SHIFT) & COMMAND_OPCODE_MAX,
                           .dst = (word >> DST_SHIFT) & COMMAND_DST_MAX,
                           .src = (word >> SRC_SHIFT) & COMMAND_SRC_MAX,
                           .imm = word & COMMAND_IMM_MAX};

  return fields;
}

command_bytes command_serialize(uint32_t word) {
  command_bytes bytes = {.data = {(uint8_t)((word >> 24) & UINT32_C(0xFF)),
                                  (uint8_t)((word >> 16) & UINT32_C(0xFF)),
                                  (uint8_t)((word >> 8) & UINT32_C(0xFF)),
                                  (uint8_t)(word & UINT32_C(0xFF))}};

  return bytes;
}
