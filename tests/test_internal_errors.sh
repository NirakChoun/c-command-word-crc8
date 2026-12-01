#!/bin/sh
set -eu

binary=${1:?Usage: test_internal_errors.sh FAULT_BINARY}
tmpdir=$(mktemp -d "${TMPDIR:-/tmp}/cmdword-faults.XXXXXX")
trap 'rm -f "$tmpdir/out" "$tmpdir/err" "$tmpdir/want_err"; rmdir "$tmpdir"' 0

count=0

check_error()
{
    label=$1
    expected_status=$2
    expected_stderr=$3
    shift 3

    actual_status=0

    "$binary" "$@" > "$tmpdir/out" 2> "$tmpdir/err" || actual_status=$?

    printf '%s\n' "$expected_stderr" > "$tmpdir/want_err"

    if [ "$actual_status" -ne "$expected_status" ] ||
        [ -s "$tmpdir/out" ] ||
        ! cmp -s "$tmpdir/err" "$tmpdir/want_err"; then
        printf 'FAIL: %s (expected exit %s, got %s)\n' \
            "$label" "$expected_status" "$actual_status" >&2

        if [ -s "$tmpdir/out" ]; then
            printf 'Unexpected stdout:\n' >&2
            cat "$tmpdir/out" >&2
        fi

        diff -u "$tmpdir/want_err" "$tmpdir/err" >&2 || :
        exit 1
    fi

    count=$((count + 1))
}

check_error pack-crc-mismatch 2 \
    'error: CRC implementation mismatch' \
    pack 3 2 1 42

check_error unpack-crc-mismatch 2 \
    'error: CRC implementation mismatch' \
    unpack 0x0C41002A

check_error internal-pack-failure 2 \
    'error: internal command encoding failure' \
    pack 63 31 31 65535

check_error pack-validation-precedence 1 \
    'error: opcode out of range (0..63)' \
    pack 64 2 1 42

check_error unpack-validation-precedence 1 \
    'error: word must be 0x followed by 1 to 8 hexadecimal digits' \
    unpack 0xG1

printf 'Internal-error integration tests: PASS (%s cases)\n' "$count"
