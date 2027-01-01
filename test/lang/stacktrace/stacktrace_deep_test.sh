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

STACKTRACE_DEEP_MAIN="$1"
WORKDIR="$2"
SELF="$(basename "$STACKTRACE_DEEP_MAIN")"

"$STACKTRACE_DEEP_MAIN" > "$WORKDIR/$SELF.actual.txt" 2>&1 \
  && EXIT_CODE="$?" || EXIT_CODE="$?"
# Crashed by a fatal signal
test "$EXIT_CODE" -ne 0

cat "$WORKDIR/$SELF.actual.txt"

grep -q '^signal:  [0-9]* (SIGABRT)$' "$WORKDIR/$SELF.actual.txt"

# The stack is deeper than the trace keeps, so the walk stops at its bound
# before it reaches the entry point, and every frame it does keep is one level
# of the recursion or the machinery that raised the signal
if grep -q ' main +0x' "$WORKDIR/$SELF.actual.txt"
then
  echo "The trace was expected to stop before reaching the entry point" >&2
  exit 1
fi

FRAMES="$(grep -c '^#[0-9]' "$WORKDIR/$SELF.actual.txt")"
RECURSION="$(grep -c 'crash_below' "$WORKDIR/$SELF.actual.txt")"
test "$FRAMES" -ge 120
test "$FRAMES" -le 128
test "$RECURSION" -ge 120
