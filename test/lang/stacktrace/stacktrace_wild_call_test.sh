#!/bin/sh

set -o errexit
set -o nounset

# A program that dies on a fatal signal never reaches the point where counters
# are written out, so ask for the ones that stay up to date as they change.
# Only a build that set this up puts a profile path in the environment, and the
# programs that path applies to are built to honour the request
if [ -n "${LLVM_PROFILE_FILE:-}" ]
then
  LLVM_PROFILE_FILE="$(dirname "$LLVM_PROFILE_FILE")/%c$(basename "$LLVM_PROFILE_FILE")"
  export LLVM_PROFILE_FILE
fi

STACKTRACE_WILD_CALL_MAIN="$1"
WORKDIR="$2"
SELF="$(basename "$STACKTRACE_WILD_CALL_MAIN")"

"$STACKTRACE_WILD_CALL_MAIN" > "$WORKDIR/$SELF.actual.txt" 2>&1 \
  && EXIT_CODE="$?" || EXIT_CODE="$?"
# Crashed by a fatal signal
test "$EXIT_CODE" -ne 0

cat "$WORKDIR/$SELF.actual.txt"

# Which of the two signals a system delivers here is up to it
grep -q -E '^signal:  [0-9]* \((SIGSEGV|SIGBUS)\)$' "$WORKDIR/$SELF.actual.txt"

# The address belongs to no library and no function, so the frame that crashed
# ends at its address, without an offset or a file
grep -q '^#0 0x1000 <unknown>$' "$WORKDIR/$SELF.actual.txt"
FOLLOWING="$(sed -n '/^#0 /{n;p;}' "$WORKDIR/$SELF.actual.txt")"
case "$FOLLOWING" in
  '#1 '*|'===='*) ;;
  *)
    echo "The frame that crashed was not expected to name a file" >&2
    exit 1
    ;;
esac

# The trace is complete rather than cut short by a second crash
test "$(grep -c '^====' "$WORKDIR/$SELF.actual.txt")" -eq 2
