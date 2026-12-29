CC ?= cc
CFLAGS ?= -std=c17 -Wall -Wextra -Wpedantic -Werror -Icompiler/include
SANITIZE_FLAGS ?= -fsanitize=address,undefined -fno-omit-frame-pointer
BUILD_DIR := build
COMPILER_SRCS := $(wildcard compiler/src/*.c)
LIB_SRCS := $(filter-out compiler/src/main.c,$(COMPILER_SRCS))
TEST_SRCS := $(wildcard compiler/tests/*.c)

.PHONY: all lsp test test-golden test-codegen test-driver test-project test-sanitize clean

all: $(BUILD_DIR)/joec $(BUILD_DIR)/joe

LSP_SRCS := $(filter-out compiler/src/main.c,$(COMPILER_SRCS))

lsp: $(BUILD_DIR)/joe-lsp

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(BUILD_DIR)/joec: $(COMPILER_SRCS) | $(BUILD_DIR)
	$(CC) $(CFLAGS) -o $@ $(COMPILER_SRCS)

$(BUILD_DIR)/joe: $(BUILD_DIR)/joec
	cp $< $@

$(BUILD_DIR)/joe-lsp: $(LSP_SRCS) tools/lsp/src/main.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -o $@ $(LSP_SRCS) tools/lsp/src/main.c

$(BUILD_DIR)/joe_tests: $(COMPILER_SRCS) $(TEST_SRCS) | $(BUILD_DIR)
	$(CC) $(CFLAGS) -DJOE_TEST_MAIN -o $@ $(LIB_SRCS) $(TEST_SRCS)

test: $(BUILD_DIR)/joe_tests
	$(BUILD_DIR)/joe_tests

test-golden: $(BUILD_DIR)/joec
	sh compiler/tests/run_golden.sh

test-codegen: $(BUILD_DIR)/joec
	sh compiler/tests/run_codegen.sh

test-driver: $(BUILD_DIR)/joec
	sh compiler/tests/run_driver.sh

test-project: $(BUILD_DIR)/joec
	sh compiler/tests/run_project.sh

$(BUILD_DIR)/joe_tests_sanitize: $(LIB_SRCS) $(TEST_SRCS) | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(SANITIZE_FLAGS) -DJOE_TEST_MAIN -o $@ $(LIB_SRCS) $(TEST_SRCS)

test-sanitize: $(BUILD_DIR)/joe_tests_sanitize
	$(BUILD_DIR)/joe_tests_sanitize

clean:
	rm -rf $(BUILD_DIR)
