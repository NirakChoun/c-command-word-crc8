#include "crc8.h"

uint8_t crc8_bitwise(const uint8_t *data, size_t length) {
  uint8_t remainder = 0;

  for (size_t i = 0; i < length; ++i) {
    remainder = (uint8_t)(remainder ^ data[i]);

    for (unsigned int bit = 0; bit < 8u; ++bit) {
      unsigned int next = (unsigned int)remainder << 1;

      if ((remainder & 0x80u) != 0u) {
        next ^= 0x07u;
      }

      remainder = (uint8_t)(next & 0xFFu);
    }
  }

  return remainder;
}
