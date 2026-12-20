#!/bin/sh
set -eu

driver="$1"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cd "$work"

printf '%s\n' \
  'RUN -c "kill -TERM $$$$" STDIN /dev/null IN . INTO log EXPECTING 0' \
  'COMPARE log AGAINST expected' > signal.clitest

cat > expected.txt <<'EOF'
TAP version 14
1..1
not ok 1 - signal.clitest
# signal.clitest:1: the program terminated abnormally
# 0 passed, 1 failed
EOF

status=0
output=$("$driver" signal.clitest --binary /bin/sh 2>&1) || status=$?
test "$status" -eq 1
printf '%s\n' "$output" | diff -u expected.txt -
