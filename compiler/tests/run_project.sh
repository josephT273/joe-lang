#!/bin/sh
set -eu

root=$(mktemp -d "${TMPDIR:-/tmp}/joe-project.XXXXXX")
trap 'rm -rf "$root"' EXIT

build/joec new "$root/sample"
test -f "$root/sample/joe.toml"
test -f "$root/sample/src/main.joe"
test -f "$root/sample/README.md"
test -f "$root/sample/.gitignore"

build/joec --build "$root/sample/src/main.joe" -o "$root/sample/sample"
"$root/sample/sample"

cat > "$root/sample/src/print.joe" <<'EOF'
module print

fn main() {
    println("hello from Joe")
}
EOF
test "$(build/joec --run "$root/sample/src/print.joe")" = "hello from Joe"

if build/joec new "$root/sample" >/dev/null 2>&1; then
    echo "expected duplicate project creation to fail" >&2
    exit 1
fi

printf '%s\n' 'joe project test: ok'
