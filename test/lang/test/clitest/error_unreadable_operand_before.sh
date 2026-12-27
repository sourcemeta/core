#!/bin/sh
set -eu

touch private
chmod 000 private
# This test needs an account subject to the permission bits.
if [ -r private ]; then
  exit 77
fi
cp "$(dirname "$0")/error_unreadable_operand.clitest" .

cat > expected.txt <<EOF_EXPECTED
TAP version 14
1..1
not ok 1 - error_unreadable_operand.clitest
# error_unreadable_operand.clitest:1: cannot be read: $(pwd -P)/private
# 0 passed, 1 failed
EOF_EXPECTED
