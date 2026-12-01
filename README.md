
# Command-Word Packer + CRC-8

[![CI](https://github.com/NirakChoun/c-command-word-crc8/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/NirakChoun/c-command-word-crc8/actions/workflows/ci.yml)
[![License: MIT](https://img.shields.io/badge/License-MIT-blue.svg)](LICENSE)

A C23 command-line utility for 32-bit binary command encoding, decoding, canonical byte serialization, and CRC-8 error detection.

## Overview

Low-level software often represents commands as compact binary words. This project explores the fundamental mechanisms used in instruction encoding, binary protocols, and software-hardware interfaces.

It demonstrates:

- Fixed-width unsigned integer operations
- Explicit binary encoding and decoding
- Defensive input validation and overflow-safe parsing
- Host-independent byte serialization
- Bitwise and lookup-table CRC-8 algorithms
- Modular C interfaces and separate compilation
- Automated builds, boundary tests, and fault injection
- Continuous integration using GitHub Actions

This is an educational command-format utility, not a hardware driver, assembler, or instruction-set simulator.

## Quick Start

### Requirements

- Clang with C23 or C2x support
- GNU Make
- A POSIX-compatible shell and standard utilities
- AddressSanitizer and UndefinedBehaviorSanitizer support for debug builds

The implementation requires the exact-width unsigned integer types `uint8_t` and `uint32_t`.

### Clone

```sh
git clone https://github.com/NirakChoun/c-command-word-crc8.git
cd c-command-word-crc8
```

### Build and Test

With a compatible Clang installation:

```sh
make test
```

On macOS using Homebrew LLVM 22:

```sh
brew install llvm@22
make CC="$(brew --prefix llvm@22)/bin/clang" CFLAGS=-Werror test
```

On Ubuntu 24.04:

```sh
sudo apt-get update
sudo apt-get install -y clang-18 libclang-rt-18-dev make
make CC=clang-18 CSTD=c2x CFLAGS=-Werror test
```

For other compatible Clang versions that require the C2x language-standard spelling:

```sh
make CSTD=c2x test
```

Run `make clean` before changing the compiler, language standard, or compiler flags.

### Run

```sh
./build/c-command-word-crc8 pack 3 2 1 42
```

Output:

```text
word: 0x0C41002A
fields: opcode=3 dst=2 src=1 imm=42
bytes: 0C 41 00 2A
crc8-bitwise: 0xD3
crc8-table: 0xD3
crc8-match: yes
```

## Command Format

The command word contains four unsigned fields.

```text
 31          26 25       21 20       16 15                  0
+--------------+-----------+-----------+--------------------+
|    Opcode    |    Dst    |    Src    |     Immediate      |
+--------------+-----------+-----------+--------------------+
      6 bits       5 bits      5 bits         16 bits
```

| Field | Bits | Width | Valid Range |
|---|---|---|---|
| Opcode | 31-26 | 6 | 0-63 |
| Destination | 25-21 | 5 | 0-31 |
| Source | 20-16 | 5 | 0-31 |
| Immediate | 15-0 | 16 | 0-65535 |

Packing uses explicit left shifts and bitwise OR. Unpacking uses right shifts and masks.

Fields are validated before packing. Invalid values are rejected rather than silently truncated.

Every 32-bit unsigned word is structurally valid in this format.

## Architecture

```mermaid
flowchart TD
    A[Command-line arguments] --> B[CLI dispatch and numeric parsing]
    B --> C{Command}
    C -->|Pack| D[Validate and pack fields]
    C -->|Unpack| E[Parse hexadecimal word]
    D --> F[32-bit command word]
    E --> F
    F --> G[Decode fields]
    F --> H[Serialize four canonical bytes]
    H --> I[Bitwise CRC-8]
    H --> J[Lookup-table CRC-8]
    I --> K{Checksums agree?}
    J --> K
    K -->|Yes| L[Complete successful report]
    K -->|No| M[Internal error, exit 2]
    G --> L
```

Invalid input is rejected before computation. An unexpected packing failure also returns exit status 2 before producing a successful report.

### Repository Structure

```text
c-command-word-crc8/
├── .github/
│   └── workflows/
│       └── ci.yml
├── docs/
│   └── design.md
├── include/
│   ├── command_word.h
│   └── crc8.h
├── src/
│   ├── cli_parse.c
│   ├── cli_parse.h
│   ├── command_word.c
│   ├── crc8.c
│   └── main.c
├── tests/
│   ├── faults.c
│   ├── test_cli.sh
│   ├── test_cli_parse.c
│   ├── test_command_word.c
│   ├── test_crc8.c
│   └── test_internal_errors.sh
├── .gitignore
├── compile_flags.txt
├── LICENSE
├── Makefile
└── README.md
```

| Component | Responsibility |
|---|---|
| `command_word` | Validation, packing, unpacking, serialization |
| `crc8` | Bitwise and lookup-table CRC computation |
| `cli_parse` | Safe numeric parsing |
| `main` | CLI dispatch, error handling, and output |
| `tests` | Unit, integration, and fault-injection tests |
| `Makefile` | Build and test automation |
| `ci.yml` | Automated Linux verification |

Core computation is independent of command-line input and output.

Generated artifacts are stored in `build/` and excluded from version control.

## Byte Serialization

Commands are serialized into four octets, most-significant byte first.

For `0x0C41002A`:

| Array Index | Word Bits | Byte |
|---|---|---|
| 0 | 31-24 | `0C` |
| 1 | 23-16 | `41` |
| 2 | 15-8 | `00` |
| 3 | 7-0 | `2A` |

Explicit shifts, masks, and narrowing conversions define the serialized representation independently of host byte order.

The CRC algorithms operate on the canonical byte array, not the native memory representation of the integer or a structure.

## CRC-8

The project implements CRC-8/SMBUS.

| Parameter | Value |
|---|---|
| Width | 8 bits |
| Polynomial | `0x07` |
| Initial remainder | `0x00` |
| Input reflection | False |
| Output reflection | False |
| Final XOR | `0x00` |
| Check value for ASCII `"123456789"` | `0xF4` |

### Bitwise Implementation

Each input byte is XORed into the current remainder. Eight bit-processing iterations then shift the remainder left and conditionally apply polynomial feedback.

### Lookup-Table Implementation

A fixed 256-entry table replaces the eight bit-processing iterations with an indexed access.

```c
uint8_t index = (uint8_t)(remainder ^ data[i]);
remainder = crc8_lut[index];
```

The table requires no runtime initialization or mutable global state.

### Trade-Offs

| Property | Bitwise | Lookup Table |
|---|---|---|
| Time complexity | O(n) | O(n) |
| Auxiliary space complexity | O(1) | O(1) |
| Additional table storage | None | 256 bytes |
| Processing per byte | 8 bit iterations | 1 table lookup |

The lookup-table approach trades constant data storage for reduced repeated computation.

Actual performance has not been benchmarked.

### Known-Answer Vectors

| Input | Expected CRC-8 |
|---|---|
| Empty input | `0x00` |
| ASCII `"123456789"` | `0xF4` |
| `00 00 00 00` | `0x00` |
| `0C 41 00 2A` | `0xD3` |
| `FF FF FF FF` | `0xDE` |
| `12 34 56 78` | `0x1C` |
| `01 02 03 04` | `0xE3` |

Both implementations are verified against known-answer vectors and each other.

CRC is an error-detection mechanism, not cryptographic authentication.

## CLI Usage

```text
Usage:
  c-command-word-crc8 pack <opcode> <dst> <src> <imm>
  c-command-word-crc8 unpack <word>
  c-command-word-crc8 --help
Fields: unsigned decimal; opcode=0..63 dst=0..31 src=0..31 imm=0..65535
Word: 0x followed by 1..8 hexadecimal digits
```

Decimal fields accept digits only. Leading zeros are allowed.

Hexadecimal words require a lowercase `0x` prefix followed by one to eight hexadecimal digits. Uppercase and lowercase hexadecimal digits are accepted.

### Unpack a Command

```sh
./build/c-command-word-crc8 unpack 0x12345678
```

```text
word: 0x12345678
fields: opcode=4 dst=17 src=20 imm=22136
bytes: 12 34 56 78
crc8-bitwise: 0x1C
crc8-table: 0x1C
crc8-match: yes
```

### Maximum Field Values

```sh
./build/c-command-word-crc8 pack 63 31 31 65535
```

```text
word: 0xFFFFFFFF
fields: opcode=63 dst=31 src=31 imm=65535
bytes: FF FF FF FF
crc8-bitwise: 0xDE
crc8-table: 0xDE
crc8-match: yes
```

### Invalid Input

```sh
./build/c-command-word-crc8 pack 64 2 1 42
```

Standard error:

```text
error: opcode out of range (0..63)
```

### Exit Status

| Status | Meaning |
|---|---|
| 0 | Successful operation |
| 1 | Invalid command-line input |
| 2 | Internal failure |

Successful reports and help information are written to standard output.

Input and internal errors are written to standard error, with no successful report.

The two internal-error messages are:

```text
error: CRC implementation mismatch
error: internal command encoding failure
```

## Build System

| Target | Purpose |
|---|---|
| `make` | Build normal debug and release configurations |
| `make debug` | Build debug application and unit tests |
| `make release` | Build optimized application and unit tests |
| `make test-debug` | Build and run debug tests |
| `make test-release` | Build and run release tests |
| `make test` | Build and run both test configurations |
| `make clean` | Remove generated build artifacts |

All builds enable:

```text
-Wall -Wextra -Wpedantic -Wconversion
```

Debug builds use:

```text
-O0 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined
```

Release builds use:

```text
-O2
```

Assertions remain enabled in both unit-test configurations.

The Makefile tracks source, header, and Makefile dependencies. Debug and release artifacts are stored separately.

Compiler selection and additional flags are configurable through Make variables.

Changes to command-line compiler flags require a clean build because Make does not automatically track their values.

## Testing and Verification

### Coverage Per Build Configuration

| Category | Coverage |
|---|---:|
| Command-field round-trip loop iterations | 65,664 |
| Serialization known-answer vectors | 7 |
| Serialization byte-position sweep iterations | 1,024 |
| CRC known-answer assertions | 30 |
| Single-byte CRC equivalence assertions | 256 |
| Two-byte CRC equivalence assertions | 65,536 |
| Variable-length CRC equivalence assertions | 257 |
| Total CRC assertions | 66,079 |
| Normal CLI integration cases | 44 |
| Internal-error integration cases | 5 |
| Total CLI integration cases | 49 |

The command-word tests sweep each individual field and byte position rather than all possible 32-bit words.

The CRC tests cover every possible single-byte and two-byte input, together with prefixes of a 256-byte sequence.

The CLI integration tests compare exact standard output, standard error, and exit statuses.

### Fault Injection

Dedicated fault-injection executables verify internal packing failure and CRC disagreement.

A separate compilation of `main.c` substitutes selected function calls using preprocessor definitions.

Test doubles are linked only into the fault-injection executables. The production implementation remains unchanged.

The tests verify exact error messages, exit statuses, empty standard output, and input-validation precedence.

### Continuous Integration

GitHub Actions builds and tests the project on Ubuntu 24.04 using Clang 18 and C2x mode.

The workflow runs for pushes and pull requests targeting `main`, and supports manual execution.

Both debug and optimized configurations are tested with `-Werror`.

See the [CI workflow results](https://github.com/NirakChoun/c-command-word-crc8/actions/workflows/ci.yml).

## Portability and Limitations

The primary development environment is macOS on Apple Silicon, using Homebrew Clang 22.

The CI environment provides additional verification on x86-64 Linux.

The implementation uses explicit fixed-width integer operations and does not rely on native structure layout, C bit-field layout, or host byte order.

No explicit dynamic allocation is required by the application.

Known limitations:

- No hardware execution or instruction-set semantics
- No received-checksum validation protocol
- No cryptographic authentication
- No performance benchmark
- No direct testing on a big-endian host
- No comprehensive recovery from operating-system I/O failures

Successful tests and sanitizer runs provide evidence of correctness, not proof that all possible defects are absent.

## Engineering Lessons

This project demonstrates the importance of validating values before conversion, separating numerical values from their memory representation, designing explicit interfaces, and verifying both successful and failure paths.

It also illustrates how precomputation can replace repeated work and how independent build configurations improve confidence in implementation correctness.

For the complete technical specification, see [Design Specification](docs/design.md).

## License

Licensed under the MIT License. See [LICENSE](LICENSE).
