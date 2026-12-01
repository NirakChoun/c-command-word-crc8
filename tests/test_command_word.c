
#include "command_word.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>

int main(void) {
  assert(command_fields_valid(0, 0, 0, 0));
  assert(command_fields_valid(3, 2, 1, 42));
  assert(command_fields_valid(COMMAND_OPCODE_MAX, COMMAND_DST_MAX,
                              COMMAND_SRC_MAX, COMMAND_IMM_MAX));

  assert(command_opcode_valid(63));
  assert(!command_opcode_valid(64));

  assert(command_dst_valid(31));
  assert(!command_dst_valid(32));

  assert(command_src_valid(31));
  assert(!command_src_valid(32));

  assert(command_imm_valid(65535));
  assert(!command_imm_valid(65536));

  assert(!command_fields_valid(64, 0, 0, 0));
  assert(!command_fields_valid(0, 32, 0, 0));
  assert(!command_fields_valid(0, 0, 32, 0));
  assert(!command_fields_valid(0, 0, 0, 65536));

  assert(!command_fields_valid(UINT32_MAX, 0, 0, 0));

  puts("command validation tests: PASS");
  return 0;
}
