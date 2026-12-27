#!/bin/sh
set -eu

ln -s loop.clitest loop.clitest
reason=$("$1" --filesystem-status loop.clitest)

cat > expected.txt <<EOF_EXPECTED
TAP version 14
1..1
not ok 1 - loop.clitest
# loop.clitest: $reason
# 0 passed, 1 failed
EOF_EXPECTED
