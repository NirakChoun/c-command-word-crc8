
#include "command_word.h"

#include <stddef.h>

enum { OPCODE_SHIFT = 26, DST_SHIFT = 21, SRC_SHIFT = 16 };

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
