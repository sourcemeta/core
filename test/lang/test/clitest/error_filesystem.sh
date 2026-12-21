#!/bin/sh
set -eu

runner="$1"
driver="$2"
stub="$3"
scenario="$4"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cd "$work"

# Obtain the underlying exception's diagnostic from the same standard library
# as the runner, independently of the runner's error reporting.
case "$scenario" in
  status)
    ln -s loop loop
    script=loop
    reason=$("$stub" --filesystem-status "$script")
    ;;
  directory)
    touch file
    script=conflict.clitest
    printf '%s\n' 'MAKE DIRECTORY $CONFLICT/child' > "$script"
    reason=$("$stub" --filesystem-create-directories "$work/file/child")
    ;;
  *) exit 1 ;;
esac

cat > expected.txt <<EOF
TAP version 14
1..1
not ok 1 - $script
# $script: $reason
# 0 passed, 1 failed
EOF

"$runner" "$driver" 1 expected.txt "$script" --binary "$stub" --environment "CONFLICT=$work/file"
