#!/bin/sh
set -eu

runner="$1"
driver="$2"
stub="$3"
scenario="$4"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cd "$work"

touch private
chmod 000 private
# This test needs an account subject to the permission bits.
if [ -r private ]; then
  exit 77
fi

case "$scenario" in
  script)
    cat > expected.txt <<'EOF'
TAP version 14
1..1
not ok 1 - private
# private: cannot be read
# 0 passed, 1 failed
EOF
    "$runner" "$driver" 1 expected.txt private --check
    ;;
  operand)
    printf '%s\n' 'COMPARE $SECRET AGAINST missing' > operand.clitest
    cat > expected.txt <<EOF
TAP version 14
1..1
not ok 1 - operand.clitest
# operand.clitest:1: cannot be read: $work/private
# 0 passed, 1 failed
EOF
    "$runner" "$driver" 1 expected.txt operand.clitest --binary "$stub" --environment "SECRET=$work/private"
    ;;
  *) exit 1 ;;
esac
