#!/bin/sh
set -eu

runner="$1"
driver="$2"
stub="$3"
scenario="$4"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cd "$work"

# The runner preserves the diagnostic of the underlying exception.
# libc++ and libstdc++ spell those diagnostics differently.
case "$scenario" in
  status)
    ln -s loop loop
    script=loop
    case "$(uname)" in
      Darwin) reason='filesystem error: in status: Too many levels of symbolic links [loop]' ;;
      *) reason='filesystem error: status: Too many levels of symbolic links [loop]' ;;
    esac
    ;;
  directory)
    touch file
    script=conflict.clitest
    printf '%s\n' 'MAKE DIRECTORY $CONFLICT/child' > "$script"
    case "$(uname)" in
      Darwin) reason="filesystem error: in create_directories: Not a directory [$work/file/child]" ;;
      *) reason="filesystem error: cannot create directories: Not a directory [$work/file/child]" ;;
    esac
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
