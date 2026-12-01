# Command-Word Packer + CRC-8

[![CI](https://github.com/NirakChoun/c-command-word-crc8/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/NirakChoun/c-command-word-crc8/actions/workflows/ci.yml)
[![License: MIT](https://img.shields.io/badge/License-MIT-blue.svg)](LICENSE)

A small C23 command-line tool that packs four fields into a 32-bit binary command word, unpacks it again, serializes it to bytes, and computes a CRC-8 checksum two different ways.

I built it to practice C the way low-level code is actually written: fixed-width integers, bit manipulation, safe input parsing, and a real build, test and CI setup around a small codebase.

```console
$ ./build/c-command-word-crc8 pack 3 2 1 42
word: 0x0C41002A
fields: opcode=3 dst=2 src=1 imm=42
bytes: 0C 41 00 2A
crc8-bitwise: 0xD3
crc8-table: 0xD3
crc8-match: yes
```

## Features

- Packs and unpacks a 32-bit command word with shifts and masks
- Rejects out-of-range fields instead of silently truncating them
- Parses numbers without overflow, and gives clear error messages and exit codes
- Serializes to bytes in a fixed order that doesn't depend on the host's endianness
- Computes CRC-8/SMBUS with a bitwise and a lookup-table implementation, and checks that they agree
- Builds in debug (AddressSanitizer + UBSan) and release modes, tested on every push

## Getting started

### Requirements

- Clang with C23 support (or GCC 13+, using `CSTD=c2x`)
- GNU Make and a POSIX shell
- Sanitizer runtime libraries for debug builds

### Build and test

```sh
git clone https://github.com/NirakChoun/c-command-word-crc8.git
cd c-command-word-crc8
make test
```

`make test` builds the debug and release versions and runs every test against both.

Platform-specific commands:

```sh
# macOS (Homebrew LLVM)
brew install llvm
make CC="$(brew --prefix llvm)/bin/clang" CFLAGS=-Werror test

# Ubuntu 24.04
sudo apt-get install -y clang-18 libclang-rt-18-dev make
make CC=clang-18 CSTD=c2x CFLAGS=-Werror test
```

Run `make clean` after changing the compiler or flags.

## Usage

```text
c-command-word-crc8 pack <opcode> <dst> <src> <imm>
c-command-word-crc8 unpack <word>
c-command-word-crc8 --help
```

- **Fields** are unsigned decimal numbers: `opcode` 0–63, `dst` 0–31, `src` 0–31, `imm` 0–65535.
- **Words** are `0x` followed by 1 to 8 hex digits (either case), e.g. `0x0C41002A`.

```console
$ ./build/c-command-word-crc8 unpack 0x12345678
word: 0x12345678
fields: opcode=4 dst=17 src=20 imm=22136
bytes: 12 34 56 78
crc8-bitwise: 0x1C
crc8-table: 0x1C
crc8-match: yes

$ ./build/c-command-word-crc8 pack 64 2 1 42
error: opcode out of range (0..63)
```

| Exit code | Meaning |
|---|---|
| 0 | Success |
| 1 | Invalid input or usage |
| 2 | Internal error (should never happen; covered by fault-injection tests) |

Results go to stdout; errors go to stderr.

## Command format

```text
 31        26 25     21 20     16 15                0
+------------+---------+---------+-------------------+
|   opcode   |   dst   |   src   |     immediate     |
+------------+---------+---------+-------------------+
    6 bits     5 bits    5 bits        16 bits
```

The four fields fill all 32 bits with no overlap, so every 32-bit value is a valid word. The layout is checked at compile time with `static_assert`.

## How it works

**Serialization.** The word is split into four bytes, most significant first, using shifts and masks rather than reading the integer's memory. The output is the same on little- and big-endian machines.

**CRC-8.** The checksum is CRC-8/SMBUS: polynomial `0x07`, initial value `0x00`, no reflection, no final XOR (check value for `"123456789"` is `0xF4`).

- The **bitwise** version processes one bit at a time: 8 shift/XOR steps per byte.
- The **table** version replaces those 8 steps with one lookup in a constant 256-entry table.

Both compute the same result. The tool runs both on every command and refuses to print a result if they disagree. No performance comparison is claimed.

CRC detects accidental corruption. It is not a security mechanism.

## Project structure

```text
include/   Public headers: command_word.h, crc8.h
src/       Implementation: packing, CRC, parsing, CLI
tests/     Unit tests, CLI tests, fault injection
docs/      Full design specification
```

`command_word` and `crc8` don't depend on each other or on the CLI, so each is tested on its own.

## Testing

- **Unit tests** sweep every valid value of each field, every byte value at each byte position, and every 1- and 2-byte CRC input
- **CRC known-answer tests** use standard check values, plus agreement checks between the two implementations
- **CLI tests** (44 cases) compare exact stdout, stderr and exit codes
- **Fault-injection tests** (5 cases) force internal failures in a separate test build to check the error paths
- **CI** builds and tests debug and release on Ubuntu with `-Werror`

All unit tests run in both debug (with sanitizers) and release builds. Measured with gcov (GCC 13), the tests cover 100% of lines and branches in `src/`:

```sh
make clean && make CC=gcc CSTD=c2x CFLAGS=--coverage LDFLAGS=--coverage test-release
gcovr -r . --filter src/ build/
```

## Limitations

- Educational format: not a real instruction set, driver or protocol
- No checksum verification on received data, and no authentication
- Not benchmarked, and not run on a big-endian machine
- I/O failures (e.g. a closed stdout) are not specially handled

## Design details

See [docs/design.md](docs/design.md) for the full specification: CLI contract, error precedence, CRC math and correctness invariants.

## License

[MIT](LICENSE)
