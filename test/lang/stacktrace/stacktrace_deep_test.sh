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
STACKTRACE_LIBRARY="$3"
SELF="$(basename "$STACKTRACE_DEEP_MAIN")"

case "$STACKTRACE_LIBRARY" in
  *.a|*.lib)
    LIBRARY_PATH="$STACKTRACE_DEEP_MAIN"
    ;;
  *)
    LIBRARY_PATH="$(echo "$STACKTRACE_LIBRARY" | sed -E \
      -e 's|\.so\.[0-9.]+|.so|g' \
      -e 's|\.[0-9.]+\.dylib|.dylib|g')"
    ;;
esac

"$STACKTRACE_DEEP_MAIN" > "$WORKDIR/$SELF.actual.txt" 2>&1 \
  && EXIT_CODE="$?" || EXIT_CODE="$?"
# Crashed by a fatal signal
test "$EXIT_CODE" -ne 0

cat "$WORKDIR/$SELF.actual.txt"

# How many levels of the recursion fit depends on how many frames the system
# takes to raise the signal, so the levels are collapsed into one here and
# counted further down
sed -E \
  -e 's/0x[0-9a-fA-F]+/0xADDR/g' \
  -e 's/\+0xADDR/+0xOFFSET/g' \
  -e 's/^pid:[[:space:]]+[0-9]+/pid:     <PID>/' \
  -e 's/^#[0-9]+ /# /' \
  -e '/^# /{
        N
        /_sigtramp|__restore_rt|__kernel_rt_sigreturn/d
        /__libc_start_main| _?start \+/d
        /libsystem_|libdyld|\/dyld|linux-vdso|libc\.so/d
        / pthread_kill | gsignal | raise /d
      }' \
  -e 's|\.so\.[0-9.]+|.so|g' \
  -e 's|\.[0-9.]+\.dylib|.dylib|g' \
  -e '/^Aborted/d' \
  -e '/^Segmentation fault/d' \
  "$WORKDIR/$SELF.actual.txt" \
  | awk '
/^# / { frame = $0; getline file; pair = frame "\n" file
        if (pair != previous) { print pair }
        previous = pair; next }
{ previous = ""; print }
' > "$WORKDIR/$SELF.normalized.txt"

# The stack is deeper than the trace keeps, so the walk stops at its bound
# before it reaches the entry point
cat << EOF > "$WORKDIR/$SELF.expected.txt"

================================================================================
signal:  6 (SIGABRT)
pid:     <PID>

# 0xADDR sourcemeta_core_stacktrace_crash_handler +0xOFFSET
  in $LIBRARY_PATH
# 0xADDR _ZN31sourcemeta_core_stacktrace_test11crash_belowEi +0xOFFSET
  in $STACKTRACE_DEEP_MAIN
================================================================================
EOF

diff "$WORKDIR/$SELF.normalized.txt" "$WORKDIR/$SELF.expected.txt"

FRAMES="$(grep -c '^#[0-9]' "$WORKDIR/$SELF.actual.txt")"
RECURSION="$(grep -c 'crash_below' "$WORKDIR/$SELF.actual.txt")"
test "$FRAMES" -ge 120
test "$FRAMES" -le 128
test "$RECURSION" -ge 120
