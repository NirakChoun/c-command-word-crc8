
#include "crc8.h"

#include <assert.h>
#include <stdio.h>

static void expect_crc(const uint8_t *data, size_t length, uint8_t expected) {
  assert(crc8_bitwise(data, length) == expected);
  assert(crc8_table(data, length) == expected);
}

static void test_known_answers(void) {
  const uint8_t check[] = {0x31, 0x32, 0x33, 0x34, 0x35,
                           0x36, 0x37, 0x38, 0x39};
  const uint8_t zero[] = {0x00};
  const uint8_t low_bit[] = {0x01};
  const uint8_t high_bit[] = {0x80};
  const uint8_t all_bits[] = {0xFF};

  expect_crc(NULL, 0, 0x00);
  expect_crc(zero, 0, 0x00);
  expect_crc(zero, sizeof zero, 0x00);
  expect_crc(low_bit, sizeof low_bit, 0x07);
  expect_crc(high_bit, sizeof high_bit, 0x89);
  expect_crc(all_bits, sizeof all_bits, 0xF3);
  expect_crc(check, sizeof check, 0xF4);
}

static void test_command_bytes(void) {
  const uint8_t reference[] = {0x0C, 0x41, 0x00, 0x2A};
  const uint8_t zero[] = {0x00, 0x00, 0x00, 0x00};
  const uint8_t maximum[] = {0xFF, 0xFF, 0xFF, 0xFF};
  const uint8_t arbitrary[] = {0x12, 0x34, 0x56, 0x78};
  const uint8_t pattern[] = {0x01, 0x02, 0x03, 0x04};

  expect_crc(reference, 1, 0x24);
  expect_crc(reference, 2, 0x3C);
  expect_crc(reference, 3, 0xB4);
  expect_crc(reference, sizeof reference, 0xD3);
  expect_crc(zero, sizeof zero, 0x00);
  expect_crc(maximum, sizeof maximum, 0xDE);
  expect_crc(arbitrary, sizeof arbitrary, 0x1C);
  expect_crc(pattern, sizeof pattern, 0xE3);
}

static void test_equivalence(void) {
  uint8_t sequence[256];

  for (unsigned int a = 0; a <= UINT8_MAX; ++a) {
    uint8_t single = (uint8_t)a;
    sequence[a] = single;

    assert(crc8_bitwise(&single, 1) == crc8_table(&single, 1));

    for (unsigned int b = 0; b <= UINT8_MAX; ++b) {
      const uint8_t pair[] = {(uint8_t)a, (uint8_t)b};

      assert(crc8_bitwise(pair, sizeof pair) == crc8_table(pair, sizeof pair));
    }
  }

  for (size_t length = 0; length <= sizeof sequence; ++length) {
    assert(crc8_bitwise(sequence, length) == crc8_table(sequence, length));
  }
}

int main(void) {
  test_known_answers();
  test_command_bytes();
  puts("CRC-8 known-answer tests: PASS");

  test_equivalence();
  puts("CRC-8 equivalence tests: PASS");

  return 0;
}
