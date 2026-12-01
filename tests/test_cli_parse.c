#include "cli_parse.h"
#include "command_word.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>

static void test_decimal(void) {
  uint32_t value = UINT32_C(1234);

  assert(cli_parse_decimal("3", COMMAND_OPCODE_MAX, &value) == CLI_PARSE_OK);
  assert(value == 3);

  assert(cli_parse_decimal("00031", COMMAND_DST_MAX, &value) == CLI_PARSE_OK);
  assert(value == 31);

  assert(cli_parse_decimal("65535", COMMAND_IMM_MAX, &value) == CLI_PARSE_OK);
  assert(value == 65535);

  assert(cli_parse_decimal("0", 0, &value) == CLI_PARSE_OK);
  assert(value == 0);

  assert(cli_parse_decimal("4294967295", UINT32_MAX, &value) == CLI_PARSE_OK);
  assert(value == UINT32_MAX);

  assert(cli_parse_decimal("64", COMMAND_OPCODE_MAX, &value) ==
         CLI_PARSE_RANGE_ERROR);
  assert(cli_parse_decimal("32", COMMAND_DST_MAX, &value) ==
         CLI_PARSE_RANGE_ERROR);
  assert(cli_parse_decimal("65536", COMMAND_IMM_MAX, &value) ==
         CLI_PARSE_RANGE_ERROR);
  assert(cli_parse_decimal("4294967296", UINT32_MAX, &value) ==
         CLI_PARSE_RANGE_ERROR);

  assert(cli_parse_decimal("999999999999999999999999", UINT32_MAX, &value) ==
         CLI_PARSE_RANGE_ERROR);

  assert(cli_parse_decimal("999999999x", COMMAND_DST_MAX, &value) ==
         CLI_PARSE_SYNTAX_ERROR);
  assert(cli_parse_decimal("", COMMAND_OPCODE_MAX, &value) ==
         CLI_PARSE_SYNTAX_ERROR);
  assert(cli_parse_decimal("+3", COMMAND_OPCODE_MAX, &value) ==
         CLI_PARSE_SYNTAX_ERROR);
  assert(cli_parse_decimal("-1", COMMAND_OPCODE_MAX, &value) ==
         CLI_PARSE_SYNTAX_ERROR);
  assert(cli_parse_decimal("3.0", COMMAND_OPCODE_MAX, &value) ==
         CLI_PARSE_SYNTAX_ERROR);
  assert(cli_parse_decimal(" 3", COMMAND_OPCODE_MAX, &value) ==
         CLI_PARSE_SYNTAX_ERROR);
  assert(cli_parse_decimal("0x3", COMMAND_OPCODE_MAX, &value) ==
         CLI_PARSE_SYNTAX_ERROR);

  assert(value == UINT32_MAX);
}

static void test_hex_word(void) {
  uint32_t value = UINT32_C(1234);

  assert(cli_parse_hex_word("0x0", &value) == CLI_PARSE_OK);
  assert(value == 0);

  assert(cli_parse_hex_word("0xabc", &value) == CLI_PARSE_OK);
  assert(value == UINT32_C(0xABC));

  assert(cli_parse_hex_word("0x0C41002A", &value) == CLI_PARSE_OK);
  assert(value == UINT32_C(0x0C41002A));

  /* Every hexadecimal digit, in both letter cases. */
  assert(cli_parse_hex_word("0x01234567", &value) == CLI_PARSE_OK);
  assert(value == UINT32_C(0x01234567));

  assert(cli_parse_hex_word("0x89abcdef", &value) == CLI_PARSE_OK);
  assert(value == UINT32_C(0x89ABCDEF));

  assert(cli_parse_hex_word("0x89ABCDEF", &value) == CLI_PARSE_OK);
  assert(value == UINT32_C(0x89ABCDEF));

  assert(cli_parse_hex_word("0xFFFFFFFF", &value) == CLI_PARSE_OK);
  assert(value == UINT32_MAX);

  assert(cli_parse_hex_word("0", &value) == CLI_PARSE_SYNTAX_ERROR);
  assert(cli_parse_hex_word("0x", &value) == CLI_PARSE_SYNTAX_ERROR);
  assert(cli_parse_hex_word("0XFF", &value) == CLI_PARSE_SYNTAX_ERROR);
  assert(cli_parse_hex_word("FF", &value) == CLI_PARSE_SYNTAX_ERROR);
  assert(cli_parse_hex_word("0x1G", &value) == CLI_PARSE_SYNTAX_ERROR);
  assert(cli_parse_hex_word("0x000000001", &value) == CLI_PARSE_SYNTAX_ERROR);
  assert(cli_parse_hex_word("0x-1", &value) == CLI_PARSE_SYNTAX_ERROR);

  assert(value == UINT32_MAX);
}

static void test_null_arguments(void) {
  uint32_t value = UINT32_C(1234);

  assert(cli_parse_decimal(NULL, COMMAND_OPCODE_MAX, &value) ==
         CLI_PARSE_SYNTAX_ERROR);
  assert(cli_parse_decimal("3", COMMAND_OPCODE_MAX, NULL) ==
         CLI_PARSE_SYNTAX_ERROR);
  assert(cli_parse_hex_word(NULL, &value) == CLI_PARSE_SYNTAX_ERROR);
  assert(cli_parse_hex_word("0x1", NULL) == CLI_PARSE_SYNTAX_ERROR);

  assert(value == UINT32_C(1234));
}

int main(void) {
  test_decimal();
  test_hex_word();
  test_null_arguments();

  puts("CLI parsing tests: PASS");
  return 0;
}
