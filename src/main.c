
#include "cli_parse.h"
#include "command_word.h"
#include "crc8.h"

#include <inttypes.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

enum { CLI_SUCCESS = 0, CLI_INPUT_ERROR = 1, CLI_INTERNAL_ERROR = 2 };

static int input_error(const char *message) {
  fprintf(stderr, "error: %s\n", message);
  return CLI_INPUT_ERROR;
}

static void print_help(void) {
  puts("Usage:\n"
       "  c-command-word-crc8 pack <opcode> <dst> <src> <imm>\n"
       "  c-command-word-crc8 unpack <word>\n"
       "  c-command-word-crc8 --help\n"
       "Fields: unsigned decimal; opcode=0..63 dst=0..31 "
       "src=0..31 imm=0..65535\n"
       "Word: 0x followed by 1..8 hexadecimal digits");
}

static bool parse_field(const char *text, const char *name, uint32_t maximum,
                        uint32_t *value) {
  cli_parse_status status = cli_parse_decimal(text, maximum, value);

  if (status == CLI_PARSE_OK) {
    return true;
  }

  if (status == CLI_PARSE_SYNTAX_ERROR) {
    fprintf(stderr, "error: %s must contain decimal digits only\n", name);
  } else {
    fprintf(stderr, "error: %s out of range (0..%" PRIu32 ")\n", name, maximum);
  }

  return false;
}

static int print_command(uint32_t word) {
  command_fields fields = command_unpack(word);
  command_bytes bytes = command_serialize(word);

  uint8_t bitwise = crc8_bitwise(bytes.data, sizeof bytes.data);
  uint8_t table = crc8_table(bytes.data, sizeof bytes.data);

  if (bitwise != table) {
    fputs("error: CRC implementation mismatch\n", stderr);
    return CLI_INTERNAL_ERROR;
  }

  printf("word: 0x%08" PRIX32 "\n", word);

  printf("fields: opcode=%" PRIu32 " dst=%" PRIu32 " src=%" PRIu32
         " imm=%" PRIu32 "\n",
         fields.opcode, fields.dst, fields.src, fields.imm);

  printf("bytes: %02X %02X %02X %02X\n", (unsigned int)bytes.data[0],
         (unsigned int)bytes.data[1], (unsigned int)bytes.data[2],
         (unsigned int)bytes.data[3]);

  printf("crc8-bitwise: 0x%02X\n", (unsigned int)bitwise);
  printf("crc8-table: 0x%02X\n", (unsigned int)table);
  puts("crc8-match: yes");

  return CLI_SUCCESS;
}

static int handle_pack(int argc, char *argv[]) {
  if (argc != 6) {
    return input_error("pack requires exactly 4 fields");
  }

  uint32_t opcode;
  uint32_t dst;
  uint32_t src;
  uint32_t imm;

  if (!parse_field(argv[2], "opcode", COMMAND_OPCODE_MAX, &opcode) ||
      !parse_field(argv[3], "dst", COMMAND_DST_MAX, &dst) ||
      !parse_field(argv[4], "src", COMMAND_SRC_MAX, &src) ||
      !parse_field(argv[5], "imm", COMMAND_IMM_MAX, &imm)) {
    return CLI_INPUT_ERROR;
  }

  uint32_t word;

  if (!command_pack(opcode, dst, src, imm, &word)) {
    fputs("error: internal command encoding failure\n", stderr);
    return CLI_INTERNAL_ERROR;
  }

  return print_command(word);
}

static int handle_unpack(int argc, char *argv[]) {
  if (argc != 3) {
    return input_error("unpack requires exactly 1 word");
  }

  uint32_t word;

  if (cli_parse_hex_word(argv[2], &word) != CLI_PARSE_OK) {
    return input_error("word must be 0x followed by 1 to 8 hexadecimal digits");
  }

  return print_command(word);
}

int main(int argc, char *argv[]) {
  if (argc < 2) {
    return input_error("expected pack, unpack, or --help");
  }

  if (strcmp(argv[1], "pack") == 0) {
    return handle_pack(argc, argv);
  }

  if (strcmp(argv[1], "unpack") == 0) {
    return handle_unpack(argc, argv);
  }

  if (strcmp(argv[1], "--help") == 0) {
    if (argc != 2) {
      return input_error("--help takes no arguments");
    }

    print_help();
    return CLI_SUCCESS;
  }

  return input_error("expected pack, unpack, or --help");
}
