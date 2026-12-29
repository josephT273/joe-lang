CC ?= cc
CFLAGS ?= -std=c17 -Wall -Wextra -Wpedantic -Werror -Icompiler/include
BUILD_DIR := build
COMPILER_SRCS := $(wildcard compiler/src/*.c)
LIB_SRCS := $(filter-out compiler/src/main.c,$(COMPILER_SRCS))
TEST_SRCS := $(wildcard compiler/tests/*.c)

.PHONY: all test clean

all: $(BUILD_DIR)/joec

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(BUILD_DIR)/joec: $(COMPILER_SRCS) | $(BUILD_DIR)
	$(CC) $(CFLAGS) -o $@ $(COMPILER_SRCS)

$(BUILD_DIR)/joe_tests: $(COMPILER_SRCS) $(TEST_SRCS) | $(BUILD_DIR)
	$(CC) $(CFLAGS) -DJOE_TEST_MAIN -o $@ $(LIB_SRCS) $(TEST_SRCS)

test: $(BUILD_DIR)/joe_tests
	$(BUILD_DIR)/joe_tests

clean:
	rm -rf $(BUILD_DIR)
