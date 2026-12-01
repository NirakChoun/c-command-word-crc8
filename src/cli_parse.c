
#include "cli_parse.h"

#include <stddef.h>

cli_parse_status cli_parse_decimal(const char *text, uint32_t maximum,
                                   uint32_t *result) {
  if (text == NULL || result == NULL || text[0] == '\0') {
    return CLI_PARSE_SYNTAX_ERROR;
  }

  for (size_t i = 0; text[i] != '\0'; ++i) {
    if (text[i] < '0' || text[i] > '9') {
      return CLI_PARSE_SYNTAX_ERROR;
    }
  }

  uint32_t value = 0;

  for (size_t i = 0; text[i] != '\0'; ++i) {
    uint32_t digit = (uint32_t)(text[i] - '0');

    if (value > maximum / 10u ||
        (value == maximum / 10u && digit > maximum % 10u)) {
      return CLI_PARSE_RANGE_ERROR;
    }

    value = value * 10u + digit;
  }

  *result = value;
  return CLI_PARSE_OK;
}

cli_parse_status cli_parse_hex_word(const char *text, uint32_t *result) {
  if (text == NULL || result == NULL || text[0] != '0' || text[1] != 'x' ||
      text[2] == '\0') {
    return CLI_PARSE_SYNTAX_ERROR;
  }

  uint32_t value = 0;
  size_t digits = 0;

  for (size_t i = 2; text[i] != '\0'; ++i) {
    if (digits == 8) {
      return CLI_PARSE_SYNTAX_ERROR;
    }

    char ch = text[i];
    uint32_t digit;

    if (ch >= '0' && ch <= '9') {
      digit = (uint32_t)(ch - '0');
    } else {
      switch (ch) {
      case 'a':
      case 'A':
        digit = 10;
        break;
      case 'b':
      case 'B':
        digit = 11;
        break;
      case 'c':
      case 'C':
        digit = 12;
        break;
      case 'd':
      case 'D':
        digit = 13;
        break;
      case 'e':
      case 'E':
        digit = 14;
        break;
      case 'f':
      case 'F':
        digit = 15;
        break;
      default:
        return CLI_PARSE_SYNTAX_ERROR;
      }
    }

    value = (value << 4) | digit;
    ++digits;
  }

  *result = value;
  return CLI_PARSE_OK;
}
