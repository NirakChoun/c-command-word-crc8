
CC = clang
CSTD ?= c23

INCLUDES := -Iinclude -Isrc
COMMON_FLAGS := -std=$(CSTD) -Wall -Wextra -Wpedantic -Wconversion
DEBUG_FLAGS := -O0 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined
RELEASE_FLAGS := -O2

APP_SOURCES := src/main.c src/cli_parse.c src/command_word.c src/crc8.c
APP_HEADERS := src/cli_parse.h include/command_word.h include/crc8.h

COMMAND_TEST_SOURCES := src/command_word.c tests/test_command_word.c
PARSER_TEST_SOURCES := src/cli_parse.c tests/test_cli_parse.c
CRC_TEST_SOURCES := src/crc8.c tests/test_crc8.c

FAULT_SOURCES := $(filter-out src/main.c,$(APP_SOURCES)) tests/faults.c
FAULT_FLAGS := -Dcrc8_table=b2_fault_crc8_table -Dcommand_pack=b2_fault_command_pack

DEBUG_BINS := build/c-command-word-crc8 \
              build/test_command_word_debug \
              build/test_cli_parse_debug \
              build/test_crc8_debug

RELEASE_BINS := build/c-command-word-crc8_release \
                build/test_command_word_release \
                build/test_cli_parse_release \
                build/test_crc8_release

.PHONY: all debug release test test-debug test-release clean

all: debug release

debug: $(DEBUG_BINS)

release: $(RELEASE_BINS)

build:
	mkdir -p $@

build/c-command-word-crc8: $(APP_SOURCES) $(APP_HEADERS) Makefile | build
	$(CC) $(CPPFLAGS) $(INCLUDES) $(COMMON_FLAGS) $(CFLAGS) $(DEBUG_FLAGS) $(filter %.c,$^) $(LDFLAGS) $(LDLIBS) -o $@

build/c-command-word-crc8_release: $(APP_SOURCES) $(APP_HEADERS) Makefile | build
	$(CC) $(CPPFLAGS) $(INCLUDES) $(COMMON_FLAGS) $(CFLAGS) $(RELEASE_FLAGS) $(filter %.c,$^) $(LDFLAGS) $(LDLIBS) -o $@

build/test_command_word_debug: $(COMMAND_TEST_SOURCES) include/command_word.h Makefile | build
	$(CC) $(CPPFLAGS) $(INCLUDES) $(COMMON_FLAGS) $(CFLAGS) $(DEBUG_FLAGS) -UNDEBUG $(filter %.c,$^) $(LDFLAGS) $(LDLIBS) -o $@

build/test_command_word_release: $(COMMAND_TEST_SOURCES) include/command_word.h Makefile | build
	$(CC) $(CPPFLAGS) $(INCLUDES) $(COMMON_FLAGS) $(CFLAGS) $(RELEASE_FLAGS) -UNDEBUG $(filter %.c,$^) $(LDFLAGS) $(LDLIBS) -o $@

build/test_cli_parse_debug: $(PARSER_TEST_SOURCES) src/cli_parse.h Makefile | build
	$(CC) $(CPPFLAGS) $(INCLUDES) $(COMMON_FLAGS) $(CFLAGS) $(DEBUG_FLAGS) -UNDEBUG $(filter %.c,$^) $(LDFLAGS) $(LDLIBS) -o $@

build/test_cli_parse_release: $(PARSER_TEST_SOURCES) src/cli_parse.h Makefile | build
	$(CC) $(CPPFLAGS) $(INCLUDES) $(COMMON_FLAGS) $(CFLAGS) $(RELEASE_FLAGS) -UNDEBUG $(filter %.c,$^) $(LDFLAGS) $(LDLIBS) -o $@

build/test_crc8_debug: $(CRC_TEST_SOURCES) include/crc8.h Makefile | build
	$(CC) $(CPPFLAGS) $(INCLUDES) $(COMMON_FLAGS) $(CFLAGS) $(DEBUG_FLAGS) -UNDEBUG $(filter %.c,$^) $(LDFLAGS) $(LDLIBS) -o $@

build/test_crc8_release: $(CRC_TEST_SOURCES) include/crc8.h Makefile | build
	$(CC) $(CPPFLAGS) $(INCLUDES) $(COMMON_FLAGS) $(CFLAGS) $(RELEASE_FLAGS) -UNDEBUG $(filter %.c,$^) $(LDFLAGS) $(LDLIBS) -o $@

build/fault_main_debug.o: src/main.c $(APP_HEADERS) Makefile | build
	$(CC) $(CPPFLAGS) $(INCLUDES) $(COMMON_FLAGS) $(CFLAGS) $(DEBUG_FLAGS) $(FAULT_FLAGS) -c $< -o $@

build/fault_main_release.o: src/main.c $(APP_HEADERS) Makefile | build
	$(CC) $(CPPFLAGS) $(INCLUDES) $(COMMON_FLAGS) $(CFLAGS) $(RELEASE_FLAGS) $(FAULT_FLAGS) -c $< -o $@

build/test_faults_debug: build/fault_main_debug.o $(FAULT_SOURCES) $(APP_HEADERS) Makefile | build
	$(CC) $(CPPFLAGS) $(INCLUDES) $(COMMON_FLAGS) $(CFLAGS) $(DEBUG_FLAGS) $(filter %.c %.o,$^) $(LDFLAGS) $(LDLIBS) -o $@

build/test_faults_release: build/fault_main_release.o $(FAULT_SOURCES) $(APP_HEADERS) Makefile | build
	$(CC) $(CPPFLAGS) $(INCLUDES) $(COMMON_FLAGS) $(CFLAGS) $(RELEASE_FLAGS) $(filter %.c %.o,$^) $(LDFLAGS) $(LDLIBS) -o $@

test: test-debug test-release

test-debug: debug build/test_faults_debug
	./build/test_command_word_debug
	./build/test_cli_parse_debug
	./build/test_crc8_debug
	sh tests/test_cli.sh ./build/c-command-word-crc8
	sh tests/test_internal_errors.sh ./build/test_faults_debug

test-release: release build/test_faults_release
	./build/test_command_word_release
	./build/test_cli_parse_release
	./build/test_crc8_release
	sh tests/test_cli.sh ./build/c-command-word-crc8_release
	sh tests/test_internal_errors.sh ./build/test_faults_release

clean:
	rm -rf build
