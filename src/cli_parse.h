
#ifndef CLI_PARSE_H
#define CLI_PARSE_H

#include <stdint.h>

typedef enum {
  CLI_PARSE_OK,
  CLI_PARSE_SYNTAX_ERROR,
  CLI_PARSE_RANGE_ERROR
} cli_parse_status;

cli_parse_status cli_parse_decimal(const char *text, uint32_t maximum,
                                   uint32_t *result);

cli_parse_status cli_parse_hex_word(const char *text, uint32_t *result);

#endif
