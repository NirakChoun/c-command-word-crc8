
#include "command_word.h"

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
