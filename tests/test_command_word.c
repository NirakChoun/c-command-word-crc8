
#include "command_word.h"

#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

static void expect_pack(uint32_t opcode, uint32_t dst, uint32_t src,
                        uint32_t imm, uint32_t expected) {
  uint32_t word = ~expected;

  assert(command_pack(opcode, dst, src, imm, &word));
  assert(word == expected);
}

static void expect_pack_failure(uint32_t opcode, uint32_t dst, uint32_t src,
                                uint32_t imm) {
  uint32_t word = UINT32_C(0xDEADBEEF);

  assert(!command_pack(opcode, dst, src, imm, &word));
  assert(word == UINT32_C(0xDEADBEEF));
}

static void test_pack(void) {
  expect_pack(0, 0, 0, 0, UINT32_C(0x00000000));
  expect_pack(3, 2, 1, 42, UINT32_C(0x0C41002A));
  expect_pack(63, 31, 31, 65535, UINT32_MAX);

  expect_pack(63, 0, 0, 0, UINT32_C(0xFC000000));
  expect_pack(0, 31, 0, 0, UINT32_C(0x03E00000));
  expect_pack(0, 0, 31, 0, UINT32_C(0x001F0000));
  expect_pack(0, 0, 0, 65535, UINT32_C(0x0000FFFF));

  expect_pack(32, 0, 0, 0, UINT32_C(0x80000000));

  expect_pack_failure(64, 0, 0, 0);
  expect_pack_failure(0, 32, 0, 0);
  expect_pack_failure(0, 0, 32, 0);
  expect_pack_failure(0, 0, 0, 65536);
  expect_pack_failure(UINT32_MAX, 0, 0, 0);

  assert(!command_pack(3, 2, 1, 42, NULL));
}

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

  test_pack();
  puts("command packing tests: PASS");

  return 0;
}
