#!/bin/sh
set -eu

actual=$(mktemp)
trap 'rm -f "$actual"' EXIT

if build/joec compiler/tests/fixtures/invalid_missing_comma.joe >"$actual"; then
    echo "expected fixture compilation to fail" >&2
    exit 1
fi

diff -u compiler/tests/golden/invalid_missing_comma.stderr "$actual"
