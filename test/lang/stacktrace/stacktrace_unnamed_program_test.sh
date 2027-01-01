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

STACKTRACE_UNNAMED_PROGRAM_MAIN="$1"
WORKDIR="$2"
SELF="$(basename "$STACKTRACE_UNNAMED_PROGRAM_MAIN")"

"$STACKTRACE_UNNAMED_PROGRAM_MAIN" > "$WORKDIR/$SELF.actual.txt" 2>&1 \
  && EXIT_CODE="$?" || EXIT_CODE="$?"
# Crashed by a fatal signal
test "$EXIT_CODE" -ne 0

cat "$WORKDIR/$SELF.actual.txt"

grep -q '^signal:  [0-9]* (SIGABRT)$' "$WORKDIR/$SELF.actual.txt"
grep -q ' main +0x' "$WORKDIR/$SELF.actual.txt"

# The trace is complete rather than cut short by a second crash
test "$(grep -c '^====' "$WORKDIR/$SELF.actual.txt")" -eq 2
