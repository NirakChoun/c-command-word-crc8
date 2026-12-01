#!/bin/sh
set -eu

binary=${1:-./build/c-command-word-crc8}
tmpdir=$(mktemp -d "${TMPDIR:-/tmp}/b2-cli.XXXXXX")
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

# Packing
check_case valid-pack 0 'word: 0x0C41002A
fields: opcode=3 dst=2 src=1 imm=42
bytes: 0C 41 00 2A
crc8-bitwise: 0xD3' '' pack 3 2 1 42

check_case leading-zeros 0 'word: 0x0C41002A
fields: opcode=3 dst=2 src=1 imm=42
bytes: 0C 41 00 2A
crc8-bitwise: 0xD3' '' pack 003 02 01 0042

check_case zero-pack 0 'word: 0x00000000
fields: opcode=0 dst=0 src=0 imm=0
bytes: 00 00 00 00
crc8-bitwise: 0x00' '' pack 0 0 0 0

check_case max-pack 0 'word: 0xFFFFFFFF
fields: opcode=63 dst=31 src=31 imm=65535
bytes: FF FF FF FF
crc8-bitwise: 0xDE' '' pack 63 31 31 65535

check_case opcode-bits 0 'word: 0xFC000000
fields: opcode=63 dst=0 src=0 imm=0
bytes: FC 00 00 00
crc8-bitwise: 0xEB' '' pack 63 0 0 0

check_case dst-bits 0 'word: 0x03E00000
fields: opcode=0 dst=31 src=0 imm=0
bytes: 03 E0 00 00
crc8-bitwise: 0xF4' '' pack 0 31 0 0

check_case src-bits 0 'word: 0x001F0000
fields: opcode=0 dst=0 src=31 imm=0
bytes: 00 1F 00 00
crc8-bitwise: 0xE5' '' pack 0 0 31 0

check_case imm-bits 0 'word: 0x0000FFFF
fields: opcode=0 dst=0 src=0 imm=65535
bytes: 00 00 FF FF
crc8-bitwise: 0x24' '' pack 0 0 0 65535

# Unpacking
check_case valid-unpack 0 'word: 0x0C41002A
fields: opcode=3 dst=2 src=1 imm=42
bytes: 0C 41 00 2A
crc8-bitwise: 0xD3' '' unpack 0x0C41002A

check_case zero-unpack 0 'word: 0x00000000
fields: opcode=0 dst=0 src=0 imm=0
bytes: 00 00 00 00
crc8-bitwise: 0x00' '' unpack 0x0

check_case max-unpack 0 'word: 0xFFFFFFFF
fields: opcode=63 dst=31 src=31 imm=65535
bytes: FF FF FF FF
crc8-bitwise: 0xDE' '' unpack 0xffffffff

check_case arbitrary-unpack 0 'word: 0x12345678
fields: opcode=4 dst=17 src=20 imm=22136
bytes: 12 34 56 78
crc8-bitwise: 0x1C' '' unpack 0x12345678

check_case short-unpack 0 'word: 0x0000002A
fields: opcode=0 dst=0 src=0 imm=42
bytes: 00 00 00 2A
crc8-bitwise: 0xD6' '' unpack 0x2a

check_case high-bit-unpack 0 'word: 0x80000000
fields: opcode=32 dst=0 src=0 imm=0
bytes: 80 00 00 00
crc8-bitwise: 0x31' '' unpack 0x80000000

check_case byte-pattern 0 'word: 0x01020304
fields: opcode=0 dst=8 src=2 imm=772
bytes: 01 02 03 04
crc8-bitwise: 0xE3' '' unpack 0x01020304

printf 'CLI integration tests: PASS (%s cases)\n' "$count"
