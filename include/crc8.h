
#ifndef CRC8_H
#define CRC8_H

#include <stddef.h>
#include <stdint.h>

/* data must contain length readable bytes; NULL is allowed when length is zero.
 */
uint8_t crc8_bitwise(const uint8_t *data, size_t length);
uint8_t crc8_table(const uint8_t *data, size_t length);

#endif
