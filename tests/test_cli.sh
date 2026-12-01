#!/bin/sh
set -eu

binary=${1:-./build/c-command-word-crc8}
tmpdir=$(mktemp -d "${TMPDIR:-/tmp}/cmdword-cli.XXXXXX")
trap 'rm -f "$tmpdir/out" "$tmpdir/err" "$tmpdir/want_out" "$tmpdir/want_err"; rmdir "$tmpdir"' 0
count=0

write_expected()
{
    if [ -n "$1" ]; then
        printf '%s\n' "$1"
    fi
}

check_case()
{
    label=$1
    expected_status=$2
    expected_stdout=$3
    expected_stderr=$4
    shift 4

    actual_status=0
    "$binary" "$@" > "$tmpdir/out" 2> "$tmpdir/err" || actual_status=$?

    write_expected "$expected_stdout" > "$tmpdir/want_out"
    write_expected "$expected_stderr" > "$tmpdir/want_err"

    if [ "$actual_status" -ne "$expected_status" ] ||
        ! cmp -s "$tmpdir/out" "$tmpdir/want_out" ||
        ! cmp -s "$tmpdir/err" "$tmpdir/want_err"; then
        printf 'FAIL: %s (expected exit %s, got %s)\n' \
            "$label" "$expected_status" "$actual_status" >&2
        diff -u "$tmpdir/want_out" "$tmpdir/out" >&2 || :
        diff -u "$tmpdir/want_err" "$tmpdir/err" >&2 || :
        exit 1
    fi

    count=$((count + 1))
}

check_command()
{
    command_label=$1
    word=$2
    fields=$3
    bytes=$4
    crc=$5
    shift 5

    check_case "$command_label" 0 "word: $word
fields: $fields
bytes: $bytes
crc8-bitwise: $crc
crc8-table: $crc
crc8-match: yes" '' "$@"
}

help_text='Usage:
  c-command-word-crc8 pack <opcode> <dst> <src> <imm>
  c-command-word-crc8 unpack <word>
  c-command-word-crc8 --help
Fields: unsigned decimal; opcode=0..63 dst=0..31 src=0..31 imm=0..65535
Word: 0x followed by 1..8 hexadecimal digits'

check_case help 0 "$help_text" '' --help
check_case missing 1 '' 'error: expected pack, unpack, or --help'
check_case unknown 1 '' 'error: expected pack, unpack, or --help' foo
check_case help-extra 1 '' 'error: --help takes no arguments' --help x

check_case pack-missing 1 '' 'error: pack requires exactly 4 fields' pack 3 2 1
check_case pack-extra 1 '' 'error: pack requires exactly 4 fields' pack 3 2 1 42 0
check_case unpack-missing 1 '' 'error: unpack requires exactly 1 word' unpack
check_case unpack-extra 1 '' 'error: unpack requires exactly 1 word' unpack 0x1 0x2

check_case opcode-range 1 '' 'error: opcode out of range (0..63)' pack 64 2 1 42
check_case dst-range 1 '' 'error: dst out of range (0..31)' pack 3 32 1 42
check_case src-range 1 '' 'error: src out of range (0..31)' pack 3 2 32 42
check_case imm-range 1 '' 'error: imm out of range (0..65535)' pack 3 2 1 65536

check_case malformed 1 '' 'error: src must contain decimal digits only' pack 3 2 abc 42
check_case first-error 1 '' 'error: opcode out of range (0..63)' pack 64 abc 1 42
check_case syntax-first 1 '' 'error: opcode must contain decimal digits only' pack 999x 2 1 42

check_case bad-word 1 '' 'error: word must be 0x followed by 1 to 8 hexadecimal digits' unpack 0xG1
check_case long-word 1 '' 'error: word must be 0x followed by 1 to 8 hexadecimal digits' unpack 0x000000001

# Additional decimal boundaries and malformed inputs
check_case empty-field 1 '' 'error: opcode must contain decimal digits only' pack '' 2 1 42
check_case positive-sign 1 '' 'error: opcode must contain decimal digits only' pack +3 2 1 42
check_case negative-field 1 '' 'error: dst must contain decimal digits only' pack 3 -2 1 42
check_case decimal-space 1 '' 'error: src must contain decimal digits only' pack 3 2 ' 1' 42
check_case decimal-fraction 1 '' 'error: imm must contain decimal digits only' pack 3 2 1 42.0
check_case huge-decimal 1 '' 'error: imm out of range (0..65535)' pack 3 2 1 999999999999999999999999999999
check_case huge-malformed 1 '' 'error: opcode must contain decimal digits only' pack 999999999999999999999999999999x 2 1 42

# Additional hexadecimal boundaries and malformed inputs
check_case missing-prefix 1 '' 'error: word must be 0x followed by 1 to 8 hexadecimal digits' unpack FF
check_case empty-hex 1 '' 'error: word must be 0x followed by 1 to 8 hexadecimal digits' unpack 0x
check_case uppercase-prefix 1 '' 'error: word must be 0x followed by 1 to 8 hexadecimal digits' unpack 0XFF
check_case negative-hex 1 '' 'error: word must be 0x followed by 1 to 8 hexadecimal digits' unpack 0x-1
check_case hex-space 1 '' 'error: word must be 0x followed by 1 to 8 hexadecimal digits' unpack '0xFF '

# Packing
check_command valid-pack 0x0C41002A \
    'opcode=3 dst=2 src=1 imm=42' '0C 41 00 2A' 0xD3 \
    pack 3 2 1 42

check_command leading-zeros 0x0C41002A \
    'opcode=3 dst=2 src=1 imm=42' '0C 41 00 2A' 0xD3 \
    pack 003 02 01 0042

check_command zero-pack 0x00000000 \
    'opcode=0 dst=0 src=0 imm=0' '00 00 00 00' 0x00 \
    pack 0 0 0 0

check_command max-pack 0xFFFFFFFF \
    'opcode=63 dst=31 src=31 imm=65535' 'FF FF FF FF' 0xDE \
    pack 63 31 31 65535

check_command opcode-bits 0xFC000000 \
    'opcode=63 dst=0 src=0 imm=0' 'FC 00 00 00' 0xEB \
    pack 63 0 0 0

check_command dst-bits 0x03E00000 \
    'opcode=0 dst=31 src=0 imm=0' '03 E0 00 00' 0xF4 \
    pack 0 31 0 0

check_command src-bits 0x001F0000 \
    'opcode=0 dst=0 src=31 imm=0' '00 1F 00 00' 0xE5 \
    pack 0 0 31 0

check_command imm-bits 0x0000FFFF \
    'opcode=0 dst=0 src=0 imm=65535' '00 00 FF FF' 0x24 \
    pack 0 0 0 65535

# Unpacking
check_command valid-unpack 0x0C41002A \
    'opcode=3 dst=2 src=1 imm=42' '0C 41 00 2A' 0xD3 \
    unpack 0x0C41002A

check_command zero-unpack 0x00000000 \
    'opcode=0 dst=0 src=0 imm=0' '00 00 00 00' 0x00 \
    unpack 0x0

check_command max-unpack 0xFFFFFFFF \
    'opcode=63 dst=31 src=31 imm=65535' 'FF FF FF FF' 0xDE \
    unpack 0xffffffff

check_command arbitrary-unpack 0x12345678 \
    'opcode=4 dst=17 src=20 imm=22136' '12 34 56 78' 0x1C \
    unpack 0x12345678

check_command short-unpack 0x0000002A \
    'opcode=0 dst=0 src=0 imm=42' '00 00 00 2A' 0xD6 \
    unpack 0x2a

check_command high-bit-unpack 0x80000000 \
    'opcode=32 dst=0 src=0 imm=0' '80 00 00 00' 0x31 \
    unpack 0x80000000

check_command byte-pattern 0x01020304 \
    'opcode=0 dst=8 src=2 imm=772' '01 02 03 04' 0xE3 \
    unpack 0x01020304

printf 'CLI integration tests: PASS (%s cases)\n' "$count"
