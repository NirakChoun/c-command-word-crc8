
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

static void expect_unpack(uint32_t word, uint32_t opcode, uint32_t dst,
                          uint32_t src, uint32_t imm) {
  command_fields fields = command_unpack(word);

  assert(fields.opcode == opcode);
  assert(fields.dst == dst);
  assert(fields.src == src);
  assert(fields.imm == imm);

  uint32_t repacked = ~word;

  assert(command_pack(fields.opcode, fields.dst, fields.src, fields.imm,
                      &repacked));
  assert(repacked == word);
}

static void expect_round_trip(uint32_t opcode, uint32_t dst, uint32_t src,
                              uint32_t imm) {
  uint32_t word;

  assert(command_pack(opcode, dst, src, imm, &word));
  expect_unpack(word, opcode, dst, src, imm);
}

static void test_unpack(void) {
  expect_unpack(UINT32_C(0x00000000), 0, 0, 0, 0);
  expect_unpack(UINT32_C(0x0C41002A), 3, 2, 1, 42);
  expect_unpack(UINT32_MAX, 63, 31, 31, 65535);

  expect_unpack(UINT32_C(0xFC000000), 63, 0, 0, 0);
  expect_unpack(UINT32_C(0x03E00000), 0, 31, 0, 0);
  expect_unpack(UINT32_C(0x001F0000), 0, 0, 31, 0);
  expect_unpack(UINT32_C(0x0000FFFF), 0, 0, 0, 65535);
  expect_unpack(UINT32_C(0x80000000), 32, 0, 0, 0);
  expect_unpack(UINT32_C(0x12345678), 4, 17, 20, 22136);

  for (uint32_t i = 0; i <= COMMAND_OPCODE_MAX; ++i) {
    expect_round_trip(i, 2, 1, 42);
  }

  for (uint32_t i = 0; i <= COMMAND_DST_MAX; ++i) {
    expect_round_trip(3, i, 1, 42);
  }

  for (uint32_t i = 0; i <= COMMAND_SRC_MAX; ++i) {
    expect_round_trip(3, 2, i, 42);
  }

  for (uint32_t i = 0; i <= COMMAND_IMM_MAX; ++i) {
    expect_round_trip(3, 2, 1, i);
  }
}

static void expect_bytes(uint32_t word, uint8_t b0, uint8_t b1, uint8_t b2,
                         uint8_t b3) {
  command_bytes bytes = command_serialize(word);

  assert(bytes.data[0] == b0);
  assert(bytes.data[1] == b1);
  assert(bytes.data[2] == b2);
  assert(bytes.data[3] == b3);
}

static void test_serialization(void) {
  expect_bytes(UINT32_C(0x00000000), 0x00, 0x00, 0x00, 0x00);
  expect_bytes(UINT32_C(0x0C41002A), 0x0C, 0x41, 0x00, 0x2A);
  expect_bytes(UINT32_MAX, 0xFF, 0xFF, 0xFF, 0xFF);
  expect_bytes(UINT32_C(0x12345678), 0x12, 0x34, 0x56, 0x78);
  expect_bytes(UINT32_C(0x01020304), 0x01, 0x02, 0x03, 0x04);
  expect_bytes(UINT32_C(0x80000000), 0x80, 0x00, 0x00, 0x00);
  expect_bytes(UINT32_C(0x0000002A), 0x00, 0x00, 0x00, 0x2A);

  const uint32_t weights[COMMAND_BYTE_COUNT] = {
      UINT32_C(16777216), UINT32_C(65536), UINT32_C(256), UINT32_C(1)};

  for (size_t pos = 0; pos < COMMAND_BYTE_COUNT; ++pos) {
    for (uint32_t value = 0; value <= UINT8_MAX; ++value) {
      command_bytes bytes = command_serialize(value * weights[pos]);

      for (size_t i = 0; i < COMMAND_BYTE_COUNT; ++i) {
        uint8_t expected = i == pos ? (uint8_t)value : UINT8_C(0);
        assert(bytes.data[i] == expected);
      }
    }
  }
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

  test_unpack();
  puts("command unpacking and round-trip tests: PASS");

  test_serialization();
  puts("command serialization tests: PASS");

  return 0;
}
