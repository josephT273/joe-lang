#!/bin/sh
set -eu

c_file=$(mktemp)
binary=$(mktemp)
trap 'rm -f "$c_file" "$binary"' EXIT

build/joec --emit-c compiler/tests/fixtures/codegen_basic.joe >"$c_file"
${CC:-cc} -x c -std=c17 -Wall -Wextra -Werror "$c_file" -o "$binary"

set +e
"$binary"
result=$?
set -e
test "$result" -eq 3
