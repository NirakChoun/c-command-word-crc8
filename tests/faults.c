
#include "command_word.h"
#include "crc8.h"

bool b2_fault_command_pack(uint32_t opcode, uint32_t dst, uint32_t src,
                           uint32_t imm, uint32_t *result) {
  if (opcode == COMMAND_OPCODE_MAX) {
    return false;
  }

  return command_pack(opcode, dst, src, imm, result);
}

uint8_t b2_fault_crc8_table(const uint8_t *data, size_t length) {
  uint8_t correct = crc8_table(data, length);
  return (uint8_t)(correct ^ 1u);
}
