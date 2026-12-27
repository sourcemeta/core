#!/bin/sh
set -eu

touch file
cp "$(dirname "$0")/error_filesystem_directory.clitest" .
reason=$("$1" --filesystem-create-directories "$(pwd -P)/file/child")

cat > expected.txt <<EOF_EXPECTED
TAP version 14
1..1
not ok 1 - error_filesystem_directory.clitest
# error_filesystem_directory.clitest: $reason
# 0 passed, 1 failed
EOF_EXPECTED
