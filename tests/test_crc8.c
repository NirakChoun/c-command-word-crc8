#include "crc8.h"

#include <assert.h>
#include <stdio.h>

static void test_known_answers(void) {
  const uint8_t check[] = {0x31, 0x32, 0x33, 0x34, 0x35,
                           0x36, 0x37, 0x38, 0x39};
  const uint8_t zero[] = {0x00};
  const uint8_t low_bit[] = {0x01};
  const uint8_t high_bit[] = {0x80};
  const uint8_t all_bits[] = {0xFF};

  assert(crc8_bitwise(NULL, 0) == 0x00);
  assert(crc8_bitwise(zero, 0) == 0x00);
  assert(crc8_bitwise(zero, sizeof zero) == 0x00);
  assert(crc8_bitwise(low_bit, sizeof low_bit) == 0x07);
  assert(crc8_bitwise(high_bit, sizeof high_bit) == 0x89);
  assert(crc8_bitwise(all_bits, sizeof all_bits) == 0xF3);
  assert(crc8_bitwise(check, sizeof check) == 0xF4);
}

static void test_command_bytes(void) {
  const uint8_t reference[] = {0x0C, 0x41, 0x00, 0x2A};
  const uint8_t zero[] = {0x00, 0x00, 0x00, 0x00};
  const uint8_t maximum[] = {0xFF, 0xFF, 0xFF, 0xFF};
  const uint8_t arbitrary[] = {0x12, 0x34, 0x56, 0x78};
  const uint8_t pattern[] = {0x01, 0x02, 0x03, 0x04};

  assert(crc8_bitwise(reference, 1) == 0x24);
  assert(crc8_bitwise(reference, 2) == 0x3C);
  assert(crc8_bitwise(reference, 3) == 0xB4);
  assert(crc8_bitwise(reference, sizeof reference) == 0xD3);
  assert(crc8_bitwise(zero, sizeof zero) == 0x00);
  assert(crc8_bitwise(maximum, sizeof maximum) == 0xDE);
  assert(crc8_bitwise(arbitrary, sizeof arbitrary) == 0x1C);
  assert(crc8_bitwise(pattern, sizeof pattern) == 0xE3);
}

int main(void) {
  test_known_answers();
  test_command_bytes();
  puts("CRC-8 bitwise tests: PASS");
  return 0;
}
