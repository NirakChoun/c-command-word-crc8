
# Command-Word Packer + CRC-8

A portable C23 command-line utility for fixed-width binary command encoding, decoding, canonical byte serialization, and CRC-8 error detection.

## Overview

Low-level software often represents commands as compact binary words. This project explores mechanisms used in instruction encoding, binary protocols, and software-hardware interfaces.

The project demonstrates:

- Fixed-width unsigned integer operations
- Defensive input validation and overflow-safe parsing
- Explicit bit-field encoding and decoding
- Host-independent byte serialization
- Bitwise and lookup-table CRC-8 algorithms
- Modular C implementation
- Automated builds and correctness testing
- Isolated fault injection and internal-error verification

This is an educational command-format utility, not a hardware driver, assembler, or instruction-set simulator.

## Quick Start

### Requirements

- Clang with C23 or C2x support
- GNU Make
- A POSIX-compatible shell
- Support for AddressSanitizer and UndefinedBehaviorSanitizer for debug builds

The implementation requires the exact-width unsigned integer types `uint8_t` and `uint32_t`.

### Clone

```sh
git clone https://github.com/NirakChoun/c-command-word-crc8.git
cd c-command-word-crc8
```

### Build and Test

With a compatible Clang installation:

```sh
make
make test
```

On macOS using Homebrew LLVM 22:

```sh
brew install llvm@22
make CC="$(brew --prefix llvm@22)/bin/clang" test
```

Homebrew LLVM is used in the primary development environment because AddressSanitizer encountered a runtime issue with the installed Apple Clang toolchain.

For older compatible Clang versions that require the C2x language-standard spelling:

```sh
make CSTD=c2x test
```

### Run

```sh
./build/c-command-word-crc8 pack 3 2 1 42
```

Expected output:

```text
word: 0x0C41002A
fields: opcode=3 dst=2 src=1 imm=42
bytes: 0C 41 00 2A
crc8-bitwise: 0xD3
crc8-table: 0xD3
crc8-match: yes
```

## Command Format

The project uses a 32-bit unsigned command word.

| Field | Bits | Width | Valid Range |
|---|---|---|---|
| Opcode | 31-26 | 6 | 0-63 |
| Destination | 25-21 | 5 | 0-31 |
| Source | 20-16 | 5 | 0-31 |
| Immediate | 15-0 | 16 | 0-65535 |

Fields are validated before packing.

Packing uses explicit left shifts and bitwise OR to combine non-overlapping fields. Unpacking uses right shifts and masks to recover the original fields.

Invalid field values are rejected rather than silently truncated.

Every 32-bit unsigned word is structurally valid in this command format.

## Byte Serialization

Commands are serialized into four octets, most-significant byte first.

For the command word `0x0C41002A`:

| Array Index | Word Bits | Byte |
|---|---|---|
| 0 | 31-24 | `0C` |
| 1 | 23-16 | `41` |
| 2 | 15-8 | `00` |
| 3 | 7-0 | `2A` |

Serialization uses explicit right shifts, masks, and narrowing conversions.

The serialized byte sequence is independent of host byte order.

The serializer returns a structure containing a four-element `uint8_t` array. Only the array contents represent the canonical serialized bytes. The native memory representation of the integer or structure is not used for serialization or CRC computation.

## CRC Specification

The project implements CRC-8/SMBUS:

| Parameter | Value |
|---|---|
| Width | 8 bits |
| Polynomial | `0x07` |
| Initial remainder | `0x00` |
| Input reflection | False |
| Output reflection | False |
| Final XOR | `0x00` |
| Standard check vector | `"123456789"` -> `0xF4` |

### Bit-by-Bit Algorithm

The algorithm initializes an eight-bit remainder to zero.

Each input byte is XORed into the current remainder. Eight bit-processing iterations shift the remainder left and conditionally apply polynomial feedback using XOR with `0x07`.

Explicit masking and unsigned arithmetic maintain the eight-bit remainder.

### Lookup-Table Algorithm

The lookup-table implementation replaces the eight bit-processing iterations per input byte with a precomputed table lookup.

Each of the 256 table entries represents the polynomial remainder of its index multiplied by x^8, divided by the generator polynomial x^8 + x^2 + x + 1 over GF(2).

The remainder update is:

```c
uint8_t index = (uint8_t)(remainder ^ data[i]);
remainder = crc8_lut[index];
```

The fixed table is private to the CRC translation unit and requires no runtime initialization or mutable global state.

### Algorithm Trade-Offs

| Property | Bit-by-Bit | Lookup-Table |
|---|---|---|
| Time complexity | O(n) | O(n) |
| Auxiliary space complexity | O(1) | O(1) |
| Additional table storage | None | 256 bytes |
| Processing per input byte | 8 bit iterations | 1 table lookup |
| Runtime table initialization | None | None |

The lookup-table implementation trades additional constant data storage for fewer repeated computational operations.

Actual performance depends on the compiler and target architecture and has not been benchmarked.

Both CRC interfaces accept a read-only byte buffer and its length. They are independent of command-word encoding, host byte order, and CLI formatting.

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

Both implementations are tested against known-answer vectors and each other.

CRC provides error detection. It does not provide cryptographic authentication, encryption, or guaranteed detection of every possible corruption.

## Architecture

```text
c-command-word-crc8/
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
| `crc8` | Independent bitwise and lookup-table CRC computation |
| `cli_parse` | Overflow-safe decimal and hexadecimal parsing |
| `main` | Command dispatch, error handling, output formatting |
| `tests` | Unit, integration, boundary, and fault-injection testing |
| `Makefile` | Reproducible build and test automation |

Core computation is separated from command-line input and output.

The command-word and CRC modules expose independent, reusable interfaces.

Generated executables, object files, and debugging artifacts are stored in `build/`, which is excluded from version control.

See [Design Specification](docs/design.md) for the complete technical contract.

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

Hexadecimal words require a lowercase `0x` prefix followed by one to eight hexadecimal digits. Both uppercase and lowercase hexadecimal digits are accepted.

### Pack a Command

```sh
./build/c-command-word-crc8 pack 3 2 1 42
```

```text
word: 0x0C41002A
fields: opcode=3 dst=2 src=1 imm=42
bytes: 0C 41 00 2A
crc8-bitwise: 0xD3
crc8-table: 0xD3
crc8-match: yes
```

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

Expected standard error:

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

Error messages are written to standard error.

Checksum agreement is verified before any successful report is printed.

A CRC disagreement produces:

```text
error: CRC implementation mismatch
```

An unexpected internal packing failure produces:

```text
error: internal command encoding failure
```

Both internal errors return exit status 2 with no standard output.

## Build System

### Make Targets

| Target | Purpose |
|---|---|
| `make` | Build debug and release configurations |
| `make debug` | Build debug application and unit tests |
| `make release` | Build optimized application and unit tests |
| `make test-debug` | Build and execute debug tests |
| `make test-release` | Build and execute release tests |
| `make test` | Build and execute both test configurations |
| `make clean` | Remove generated build artifacts |

The Makefile tracks source-file, header-file, and Makefile dependencies.

Debug and release binaries are stored separately to prevent configuration mixing.

Fault-injection executables are built by the test targets and are separate from the normal application.

### Compiler Diagnostics

All builds use:

```text
-Wall -Wextra -Wpedantic -Wconversion
```

### Debug Configuration

```text
-O0 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined
```

Application:

```text
build/c-command-word-crc8
```

### Release Configuration

```text
-O2
```

Application:

```text
build/c-command-word-crc8_release
```

Assertions remain enabled in both unit-test configurations.

### Custom Toolchains and Flags

The Makefile supports compiler and language-standard overrides.

```sh
make CC=clang CSTD=c23 test
```

Additional compiler flags may be supplied through `CFLAGS`.

For example:

```sh
make clean
make CC=clang CFLAGS=-Werror test
```

When changing the compiler, language standard, or compiler flags, perform a clean build first. Make does not automatically track changes to command-line variable values.

## Testing and Verification

The test suites cover:

- Command-field range validation
- Overflow-safe numeric parsing
- Malformed input and argument-count validation
- Known-answer command-word encoding and decoding
- Output preservation on packing failure
- Null output-pointer rejection
- Pack/unpack and unpack/pack round-trip verification
- Canonical byte serialization
- CRC-8 known-answer vectors
- Exhaustive single-byte and two-byte CRC equivalence
- CRC equivalence across multiple input lengths
- Exact CLI output, error messages, and exit statuses
- Internal packing failure
- CRC implementation disagreement
- Validation precedence under injected faults
- Absence of partial successful output on internal errors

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

The command-field and serialization sweeps cover each individual field or byte position, rather than every possible 32-bit command word.

The CRC equivalence suite covers every possible one-byte and two-byte input, as well as prefixes of a 256-byte sequence.

### Fault Injection

The project uses isolated fault-injection executables to test defensive error handling without modifying the production implementation.

A separate compilation of `main.c` substitutes selected function identifiers using preprocessor definitions.

The test doubles are implemented in `tests/faults.c`.

The packing test double deliberately rejects valid commands with opcode 63. Other commands are forwarded to the real packing implementation.

The CRC test double calls the real lookup-table implementation and flips the lowest bit of its result, deliberately creating a checksum disagreement.

The fault-injection executable links the substituted main translation unit, the normal computation modules, and the test doubles.

The production executable does not link the test doubles.

The internal-error integration suite checks exact exit statuses, exact standard-error messages, empty standard output, and input-validation precedence.

### Fault-Injection Executables

```text
build/test_faults_debug
build/test_faults_release
```

Run their integration tests directly after building:

```sh
sh tests/test_internal_errors.sh ./build/test_faults_debug
sh tests/test_internal_errors.sh ./build/test_faults_release
```

Each invocation should produce:

```text
Internal-error integration tests: PASS (5 cases)
```

These tests also run automatically through `make test`.

### Sanitizer Verification

Debug tests use AddressSanitizer and UndefinedBehaviorSanitizer.

Optimized tests verify functionality under compiler optimization.

Successful tests and sanitizer runs provide evidence of correctness but do not prove the absence of all defects or undefined behavior.

## Development Status

All core functionality, build automation, boundary tests, and internal-error tests are implemented.

The remaining work consists of continuous integration, final documentation, and repository verification.

## License

Licensed under the MIT License. See [LICENSE](LICENSE).
