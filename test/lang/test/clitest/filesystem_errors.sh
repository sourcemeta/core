#!/bin/sh
set -eu

driver=$1
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cd "$work"

# Each failed script must still produce its own TAP diagnostic and allow
# the following script to run. System error text depends on the platform.
touch valid
ln -s loop loop
printf '%s\n' 'WRITE file UNTIL END' END 'MAKE DIRECTORY file/child' > conflict
printf '%s\n' 'RUN -c "kill -TERM $$$$" STDIN /dev/null IN . INTO log EXPECTING 0' \
  'COMPARE log AGAINST expected' > signal
printf 'REMOVE %0300d\n' 0 > oversized

status=0
"$driver" loop conflict oversized signal valid --binary /bin/sh > report || status=$?
test "$status" -eq 1
grep -F '# loop: ' report
grep -F '# conflict: ' report
grep -F '# oversized:1: cannot remove this path:' report
grep -F '# signal:1: the program terminated abnormally' report
grep -Fx 'ok 5 - valid' report
grep -Fx '# 1 passed, 4 failed' report

# A privileged account can read the file despite the mode bits.
touch private
chmod 000 private
if [ ! -r private ]; then
  printf '%s\n' 'COMPARE $SECRET AGAINST missing' > operand
  status=0
  "$driver" private operand --binary /bin/sh --environment "SECRET=$PWD/private" > report || status=$?
  test "$status" -eq 1
  grep -Fx '# private: cannot be read' report
  grep -Fx "# operand:1: cannot be read: $PWD/private" report
fi
