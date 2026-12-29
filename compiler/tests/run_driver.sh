#!/bin/sh
set -eu

binary=$(mktemp)
trap 'rm -f "$binary"' EXIT

build/joec --build -o "$binary" compiler/tests/fixtures/codegen_basic.joe
set +e
"$binary"
build_result=$?
set -e
test "$build_result" -eq 3

set +e
build/joec --run -o "$binary" compiler/tests/fixtures/codegen_basic.joe
run_result=$?
set -e
test "$run_result" -eq 3
