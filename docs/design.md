
# B2 Design Specification

**Project:** Command-Word Packer + CRC-8
**Version:** 1.0
**Status:** Approved conceptual design; implementation pending

## 1. Purpose and Scope

Implement a portable C23 utility for validating, packing, unpacking, and serializing a 32-bit command word and computing its CRC-8.

Required functionality:

1. Validate command field ranges.
2. Pack four fields into a 32-bit unsigned word.
3. Unpack the word into its original fields.
4. Serialize the word into four canonical octets.
5. Compute CRC-8/SMBUS bit by bit.
6. Compute CRC-8/SMBUS with a lookup table.
7. Verify equivalence and reject malformed input.

The project does not execute instructions or communicate with hardware.

## 2. Command Format

| Field | Bit positions | Width | Range |
|---|---|---|---|
| Opcode | 31-26 | 6 | 0-63 |
| Destination | 25-21 | 5 | 0-31 |
| Source | 20-16 | 5 | 0-31 |
| Immediate | 15-0 | 16 | 0-65535 |

All fields are unsigned and nonoverlapping.

The encoded word is:

`W = (opcode << 26) | (dst << 21) | (src << 16) | imm`

This expression describes the mathematical encoding. C implementation must use correctly typed unsigned operands and validate all fields before shifting.

## 3. Encoding and Decoding Contracts

### Packing

Precondition: Every field satisfies its specified range.

Postcondition: The returned word contains the original fields in exactly their assigned bit positions.

Invalid fields must be rejected rather than truncated.

### Unpacking

Input: Any unsigned 32-bit word.

Output: Its four decoded fields.

Each field is extracted by shifting and applying the appropriate mask.

### Round-Trip Invariants

For every valid field tuple F:

`unpack(pack(F)) = F`

For every unsigned 32-bit word W:

`pack(unpack(W)) = W`

Every 32-bit pattern is structurally decodable. Executable opcode semantics are outside project scope.

## 4. Serialization Contract

Serialize each word as four octets in most-significant-byte-first order.

For word W:

- Byte 0: bits 31-24
- Byte 1: bits 23-16
- Byte 2: bits 15-8
- Byte 3: bits 7-0

Example:

`0x0C41002A -> 0C 41 00 2A`

Serialization must not depend on the host's native byte order.

Reconstructing the word from the four canonical bytes must preserve its value exactly.

## 5. CRC-8/SMBUS Specification

| Parameter | Value |
|---|---|
| Width | 8 |
| Polynomial | `0x07` |
| Generator | x^8 + x^2 + x + 1 |
| Initial remainder | `0x00` |
| Reflect input | false |
| Reflect output | false |
| Final XOR | `0x00` |
| Check input | ASCII `123456789` |
| Check result | `0xF4` |

The bitwise implementation processes eight bit positions per byte.

The lookup implementation uses 256 precomputed entries.

Both implementations process the same input bytes and must produce identical results.

Agreement alone is insufficient: both must pass independent known-answer tests.

For a command, CRC input consists of its four canonical serialized bytes.

CRC provides error detection, not encryption, authentication, or guaranteed detection of all possible corruption.

## 6. Module Responsibilities

- `command_word.h`: Public command interfaces and types.
- `command_word.c`: Validation, packing, unpacking, serialization.
- `crc8.h`: Public CRC interfaces.
- `crc8.c`: Bitwise and table-based CRC calculations.
- `main.c`: CLI parsing, coordination, output, errors.
- `test_command_word.c`: Representation and round-trip tests.
- `test_crc8.c`: CRC vectors and equivalence tests.
- `test_cli.sh`: CLI output, error, and exit-status tests.
- `Makefile`: Reproducible debug, release, and test targets.

Core calculations must be independent of terminal input and output.

Use explicit error handling and avoid unnecessary mutable global state or dynamic allocation.

## 7. CLI Input Contract

Executable: `build/c-command-word-crc8`

Supported operations:

- `pack <opcode> <dst> <src> <imm>`
- `unpack <word>`
- `--help`

Pack fields accept unsigned decimal digits only, including leading zeros.

Signs, whitespace within an argument, decimal points, and hexadecimal notation are invalid for fields.

The unpack word requires lowercase `0x`, followed by 1 to 8 hexadecimal digits. Hexadecimal letters may be upper- or lowercase.

Numeric parsing must detect excessive values without overflowing intermediate calculations.

Invalid inputs never produce a packed result.

## 8. CLI Success Output

For every successful pack or unpack operation, print exactly six lines:

    word: 0x{WORD8}
    fields: opcode={OP} dst={DST} src={SRC} imm={IMM}
    bytes: {B0} {B1} {B2} {B3}
    crc8-bitwise: 0x{CRC_A}
    crc8-table: 0x{CRC_B}
    crc8-match: yes

Formatting rules:

- `WORD8`: Exactly 8 uppercase hexadecimal digits.
- `OP`, `DST`, `SRC`, `IMM`: Unsigned decimal without unnecessary leading zeros.
- `B0` through `B3`: Exactly 2 uppercase hexadecimal digits each.
- `CRC_A` and `CRC_B`: Exactly 2 uppercase hexadecimal digits each.
- No additional output.
- Standard error is empty.

The exact help output is:

    Usage:
      c-command-word-crc8 pack <opcode> <dst> <src> <imm>
      c-command-word-crc8 unpack <word>
      c-command-word-crc8 --help
    Fields: unsigned decimal; opcode=0..63 dst=0..31 src=0..31 imm=0..65535
    Word: 0x followed by 1..8 hexadecimal digits

Help has empty standard error.

## 9. CLI Error Contract

Each failure prints exactly one line to standard error and nothing to standard output.

| Event | Exact message |
|---|---|
| Unknown or missing command | `error: expected pack, unpack, or --help` |
| Wrong pack argument count | `error: pack requires exactly 4 fields` |
| Wrong unpack argument count | `error: unpack requires exactly 1 word` |
| Wrong help argument count | `error: --help takes no arguments` |
| Malformed decimal field | `error: {FIELD} must contain decimal digits only` |
| Out-of-range decimal field | `error: {FIELD} out of range (0..{MAX})` |
| Malformed hexadecimal word | `error: word must be 0x followed by 1 to 8 hexadecimal digits` |
| CRC disagreement | `error: CRC implementation mismatch` |
| Unexpected encoding failure | `error: internal command encoding failure` |

`FIELD` is `opcode`, `dst`, `src`, or `imm`.

`MAX` is the corresponding field maximum: 63, 31, 31, or 65535.

Syntactically valid decimal input exceeding either the field limit or parser capacity is out of range.

Validation order:

1. Command selection.
2. Argument count.
3. Argument syntax and ranges, left to right.
4. Core calculations and consistency checks.

Report only the first error.

Exit codes:

- `0`: Success.
- `1`: Usage or input error.
- `2`: Internal consistency error.

A CRC mismatch must not produce the normal success report.

## 10. Testing Strategy

Required test groups:

- All-zero command.
- All-maximum command.
- Each field at its minimum and maximum.
- Each field immediately beyond its maximum.
- Representative valid field combinations.
- Pack/unpack and unpack/pack round trips.
- Individual field extraction.
- Canonical byte ordering.
- Independent CRC-8 reference vectors.
- All 256 CRC lookup-table entries.
- Bitwise/table CRC agreement.
- Empty and single-byte CRC input.
- Malformed numeric arguments.
- Missing and extra CLI arguments.
- Exact stdout, stderr, and exit status.
- Numeric overflow handling.
- Debug, release, and sanitizer-enabled builds.

Tests should exercise unit-level mechanisms and the complete CLI.

## 11. Reference Vectors

| Input | Packed word | Bytes | CRC-8 |
|---|---|---|---|
| (0, 0, 0, 0) | `0x00000000` | `00 00 00 00` | `0x00` |
| (3, 2, 1, 42) | `0x0C41002A` | `0C 41 00 2A` | `0xD3` |
| (63, 31, 31, 65535) | `0xFFFFFFFF` | `FF FF FF FF` | `0xDE` |

Independent published CRC check:

ASCII `"123456789"` -> `0xF4`.

The command examples are project regression vectors derived from the specified format.

## 12. Toolchain and Portability

Language target: C23 with Apple Clang.

Use `-std=c2x` when the installed Clang does not recognize `-std=c23`.

Required diagnostics:

`-Wall -Wextra -Wpedantic -Wconversion`

Debug configuration:

`-O0 -g -fsanitize=address,undefined`

Release configuration:

`-O2`

Require exact-width unsigned 8-bit and 32-bit integer types.

Use valid unsigned shifts, range checks before narrowing conversions, and bounds-safe accesses.

Do not rely on implementation-defined bit-field allocation or native integer byte order.

A clean sanitizer run is not proof of complete correctness.

## 13. Error-Handling Design

CLI parsing errors are reported with exit code 1.

Internal consistency failures are reported with exit code 2.

Core functions do not print to the terminal or terminate the process.

Reject invalid input before any information-losing operation.

Never print partial successful results before completing required consistency checks.

## 14. Acceptance Criteria

The implementation is complete only when:

1. All valid fields encode correctly.
2. Invalid fields are rejected explicitly.
3. Both encoding round-trip properties pass.
4. Canonical serialization is correct.
5. Both CRC algorithms pass reference vectors.
6. Both CRC algorithms agree on the required tests.
7. CLI output and errors match the exact contract.
8. Required builds complete without unexpected warnings.
9. Sanitizer-enabled tests report no detected violations.
10. Documentation matches verified behavior.
11. Git history records coherent development increments.
12. The intended GitHub repository and commits are verified.

## 15. Development Policy

Implementation proceeds through focused, testable increments.

For each meaningful change:

Understand -> Implement -> Build -> Test -> Review -> Commit -> Push -> Verify.

Do not introduce unrelated scope or unnecessary abstractions.

Preserve this specification unless an explicit, reviewed design change is agreed upon.
