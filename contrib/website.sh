#!/bin/sh

# Assembles the published website out of a single build tree: the API
# reference, plus the LLVM source based coverage report that sits alongside it
# See https://clang.llvm.org/docs/SourceBasedCodeCoverage.html
#
# Takes the directory to build in. The site is left in a subdirectory of it,
# which is where the reference generator writes on its own. Naming the same
# build directory twice reuses the previous build, while naming a scratch one
# makes the whole run disposable
#
# Instrumentation is observable from inside the suite, as the profile runtime
# adds a variable to the environment of every child process and writes a
# profile into the working directory of a program that was started without one.
# The suite accounts for both, so a failure here is a real one

set -o errexit
set -o nounset

if [ "$#" -ne 1 ]
then
  echo "Usage: $0 <build-directory>" >&2
  exit 1
fi

SOURCE_DIRECTORY="$(cd "$(dirname "$0")/.." && pwd)"
mkdir -p "$1"
BUILD_DIRECTORY="$(cd "$1" && pwd)"
SITE_DIRECTORY="$BUILD_DIRECTORY/website"
REPORT_DIRECTORY="$SITE_DIRECTORY/coverage"

# Everything the report is derived from stays next to the build it came from,
# so that the published pages sit on their own
WORK_DIRECTORY="$BUILD_DIRECTORY/coverage"
mkdir -p "$REPORT_DIRECTORY" "$WORK_DIRECTORY"

# The kind of coverage this produces is an LLVM feature, so the toolchain is
# not a choice the caller gets to make
CC=clang
CXX=clang++
export CC
export CXX

# On Apple platforms, the LLVM tools that understand the profile format
# emitted by the system compiler are only reachable through Xcode
if [ "$(uname)" = "Darwin" ]
then
  LLVM_PROFDATA="$(xcrun --find llvm-profdata)"
  LLVM_COV="$(xcrun --find llvm-cov)"
else
  LLVM_PROFDATA="$(command -v llvm-profdata)"
  LLVM_COV="$(command -v llvm-cov)"
fi

# A count is spelled out rather than left to the build tool, as the Makefile
# generator reads a bare parallel option as a licence for unbounded
# parallelism. These are the documented way of asking for it, so a caller that
# already exports either one keeps the last word
if command -v nproc > /dev/null 2>&1
then
  JOBS="$(nproc)"
else
  JOBS="$(sysctl -n hw.ncpu)"
fi

CMAKE_BUILD_PARALLEL_LEVEL="${CMAKE_BUILD_PARALLEL_LEVEL:-$JOBS}"
CTEST_PARALLEL_LEVEL="${CTEST_PARALLEL_LEVEL:-$JOBS}"
export CMAKE_BUILD_PARALLEL_LEVEL
export CTEST_PARALLEL_LEVEL

# Counters are written out when each program exits. Keeping them up to date as
# they change instead, so that a program dying on a fatal signal still reports
# what it ran, costs the compiler cache for every compilation carrying the
# option that arranges it, as the cache does not recognise it. Asking for it
# through the profile file name alone is not an alternative either, as a program
# built without the option then fails to honour the request and says so on its
# error stream, which the tests that compare output then read.
#
# So it is asked for by the one module whose programs die that way, over the
# handful of translation units that module builds, rather than here across the
# project. Those programs ask for it by name themselves, having been built to
# honour it, which is why nothing of the sort is set below
PROFILE_FLAGS="-fprofile-instr-generate -fcoverage-mapping"

# Every decision written out of more than one condition records which
# combinations of those conditions the suite tried, which is what the fourth
# measure below is read out of. It costs a bitmap per decision in each program
# and an update to it wherever one is decided.
#
# Only the C++ compilation asks for it. Every source this report measures is
# C++, while the C this build also compiles is vendored and left out of the
# report, where the measurement would be paid for and never read.
#
# A decision the measure cannot read is left uninstrumented, so it would
# quietly leave the measure rather than lower it. That happens to one wider
# than the bound on a decision, and to one that holds another boolean
# expression behind an operation of some other kind, so both are kept out of
# this project and the build is left to fail on either, under the warnings
# this configuration already turns into errors
DECISION_FLAGS="-fcoverage-mcdc"

# Assertions are compiled out, which is a measurement decision rather than an
# instrumentation one. The branch an assertion takes when it fails is
# unreachable for as long as the suite passes, so each of the many in this
# project would otherwise sit in the report as a region nothing reaches, and
# adding a precondition check to a function would lower what it scores. Nothing
# here depends on one firing, and the release build already compiles this same
# code with them out, so neither their conditions nor anything they name can be
# load bearing
ASSERTION_FLAGS="-DNDEBUG"

# Instrumentation is injected through the standard CMake flag variables so that
# the project build system does not need to know about coverage at all. Static
# linking keeps every library under measurement inside the test binaries. The
# reference is read out of the sources rather than out of anything the build
# produces, so one tree can carry both
cmake -S "$SOURCE_DIRECTORY" -B "$BUILD_DIRECTORY" \
  -DCMAKE_BUILD_TYPE:STRING=Debug \
  -DCMAKE_COMPILE_WARNING_AS_ERROR:BOOL=ON \
  -DSOURCEMETA_CORE_TESTS:BOOL=ON \
  -DSOURCEMETA_CORE_DOCS:BOOL=ON \
  -DSOURCEMETA_CORE_CRYPTO_USE_REFERENCE:BOOL=ON \
  -DBUILD_SHARED_LIBS:BOOL=OFF \
  -DCMAKE_C_FLAGS:STRING="$PROFILE_FLAGS $ASSERTION_FLAGS" \
  -DCMAKE_CXX_FLAGS:STRING="$PROFILE_FLAGS $DECISION_FLAGS $ASSERTION_FLAGS" \
  -DCMAKE_EXE_LINKER_FLAGS:STRING="-fprofile-instr-generate" \
  -DCMAKE_SHARED_LINKER_FLAGS:STRING="-fprofile-instr-generate"

cmake --build "$BUILD_DIRECTORY" --config Debug

PROFILE_DIRECTORY="$WORK_DIRECTORY/profile"
rm -rf "$PROFILE_DIRECTORY"
mkdir -p "$PROFILE_DIRECTORY"

# The packaging tests drive a separate build of a consuming project, which
# carries no instrumentation and contributes no coverage, and which expects an
# installation that this script has no reason to produce
LLVM_PROFILE_FILE="$PROFILE_DIRECTORY/%p.profraw" \
  ctest --test-dir "$BUILD_DIRECTORY" --build-config Debug \
    --output-on-failure --exclude-regex find_package

PROFILE_DATA="$WORK_DIRECTORY/coverage.profdata"
"$LLVM_PROFDATA" merge -sparse -o "$PROFILE_DATA" "$PROFILE_DIRECTORY"/*.profraw

# CTest already knows every binary the suite runs, including the ones that the
# shell script based tests take as arguments, which removes the need for the
# build system to keep a registry of test targets
OBJECT_LIST="$WORK_DIRECTORY/objects.txt"
: > "$OBJECT_LIST"
ctest --test-dir "$BUILD_DIRECTORY" --show-only=json-v1 | awk '
/"command" : *$/ { collecting = 1; next }
collecting && /^[[:space:]]*\[[[:space:]]*$/ { next }
collecting && /^[[:space:]]*\],?[[:space:]]*$/ { collecting = 0; next }
collecting && match($0, /"[^"]*"/) {
  print substr($0, RSTART + 1, RLENGTH - 2)
}
' | sort -u | while IFS= read -r CANDIDATE
do
  case "$CANDIDATE" in
    "$BUILD_DIRECTORY"/*) ;;
    *) continue ;;
  esac

  if [ -f "$CANDIDATE" ] && [ -x "$CANDIDATE" ]
  then
    echo "$CANDIDATE" >> "$OBJECT_LIST"
  fi
done

if [ ! -s "$OBJECT_LIST" ]
then
  echo "No instrumented test binaries found in $BUILD_DIRECTORY" >&2
  exit 1
fi

EXCLUDE="$BUILD_DIRECTORY|$SOURCE_DIRECTORY/vendor|$SOURCE_DIRECTORY/test"

# Passing every binary to a single report invocation misattributes header
# inline and constexpr functions: when the compiler constant folds or re-hashes
# a definition in one translation unit, the shared record can shadow the
# executed one and report covered code as untouched. Exporting one LCOV trace
# per binary and keeping the highest execution count per line sidesteps the
# collision entirely, so a line counts as covered when any binary truly ran it
LCOV_DIRECTORY="$WORK_DIRECTORY/lcov"
rm -rf "$LCOV_DIRECTORY"
mkdir -p "$LCOV_DIRECTORY"
TRACE_INDEX=0
while IFS= read -r OBJECT
do
  "$LLVM_COV" export "$OBJECT" \
    "-instr-profile=$PROFILE_DATA" \
    -format=lcov \
    "-ignore-filename-regex=$EXCLUDE" > "$LCOV_DIRECTORY/$TRACE_INDEX.lcov"
  TRACE_INDEX=$((TRACE_INDEX + 1))
done < "$OBJECT_LIST"

# The annotated sources are what the landing page rendered further down links
# to. They carry the detail behind the figures, line by line and branch by
# branch and decision by decision. They are written before the counting below
# rather than after it because they are the only place the report says which
# conditions of a decision the compiler settled on its own, which the counting
# needs in order not to hold the suite to a condition it has no way to reach
MAIN_OBJECT="$(head -n 1 "$OBJECT_LIST")"
set --
while IFS= read -r OBJECT
do
  if [ "$OBJECT" != "$MAIN_OBJECT" ]
  then
    set -- "$@" -object "$OBJECT"
  fi
done < "$OBJECT_LIST"

# The generator adds to the directory it is given rather than replacing it, so
# on a build directory being reused a source that has since stopped being
# measured would leave its page behind, and the landing page rendered below
# would be held to a file nothing measures any more
rm -rf "$WORK_DIRECTORY/html"

"$LLVM_COV" show "$MAIN_OBJECT" "$@" \
  "-instr-profile=$PROFILE_DATA" \
  -format=html "-output-dir=$WORK_DIRECTORY/html" \
  "-ignore-filename-regex=$EXCLUDE" \
  -show-branches=count -show-mcdc -show-mcdc-summary

# All five metrics are counted in one place, from one set of exceptions. The
# traces carry the report's own verdict on each line and branch, and the JSON
# export carries the functions and regions with their columns, along with the
# verdict on each condition of a decision. A function is keyed by where it
# begins rather than by the name it was given, which is what folds every
# instantiation of a template into one. The highest count across the binaries is
# kept for the same reason as above
EXPORT_PROGRAM="$WORK_DIRECTORY/export.py"
cat > "$EXPORT_PROGRAM" <<'PYTHON'
import html
import json
import os
import re
import subprocess
import sys
from collections import defaultdict

llvm_cov, profile_data, exclude, object_list, uncovered, exceptions, \
    traces, merged, unused, files, pages = sys.argv[1:]
excluded = re.compile(exclude)

# Functions the suite does exercise but cannot measure, each paired with the
# file it lives in, so that an entry cannot silently start excusing a function
# of the same name elsewhere. Kept in the order the file gives them, so that an
# entry excusing nothing can be named back the way it was written
permitted = []
with open(exceptions, encoding="utf-8") as listing:
    for entry in listing:
        text = entry.split("#", 1)[0].strip()
        if text:
            suffix, _, name = text.partition(" ")
            permitted.append((suffix, name.strip()))

# These figures are read from the traces, which merge the instantiations of a
# template, so a line counts as run once any instantiation of the function it
# belongs to has run it. The browsable report published further down merges them
# the same way and agrees with these counts page for page. The table of
# percentages on that report's index puts a different question to the same
# profile. It takes, for each function, the most lines any one of its
# instantiations ran and measures that against the most lines any one of them
# holds, so a function whose arms are divided between two instantiations is
# counted short there even though between them every arm is run. Neither reading
# is in error, and the one below is the one the pages a reader opens are
# coloured from.

# Lines and branches are read from the traces rather than derived from the
# regions below. A line counts as covered when the report says it does, and the
# report settles that from segments that carry which part of a line is code,
# which the regions do not: taking a region to cover every line it spans counts
# blank and declaration lines as code and reports a line as run whenever any
# region spanning it ran. Keeping the highest count seen for each line is what
# makes one count as covered when any binary truly ran it
lines = defaultdict(dict)
branches = defaultdict(dict)
for entry in sorted(os.listdir(traces)):
    source = None
    with open(os.path.join(traces, entry), encoding="utf-8") as trace:
        for row in trace:
            if row.startswith("SF:"):
                source = row[3:].strip()
                lines.setdefault(source, {})
            elif row.startswith("DA:"):
                number, _, count = row[3:].strip().partition(",")
                held = lines[source]
                number = int(number)
                held[number] = max(held.get(number, 0), int(count))
            elif row.startswith("BRDA:"):
                number, block, edge, count = row[5:].strip().split(",")
                held = branches[source]
                key = (int(number), block, edge)
                taken = 0 if count == "-" else int(count)
                held[key] = max(held.get(key, 0), taken)

# A condition the compiler settled on its own carries no verdict any test can
# reach, and the report leaves it out of the share it puts on the annotated
# source. The export the counting below reads does not say which conditions
# those are, so they are read off the annotated sources, which name each one,
# each decision in a block of its own that bounds the verdicts belonging to it
# and opens with links spelling where it begins. A decision is written out once
# for the whole file and once more inside each instantiation of a templated
# function holding it, and a condition left standing in any one of those is one
# some instantiation does decide, so only a condition settled in every one of
# them is dropped
DECISION = re.compile(r"MC/DC Decision Region \((?:<[^>]*>)*(\d+):(\d+)")
VERDICT = re.compile(r"C(\d+)-Pair: (constant folded|not covered|covered)")
SOURCE = re.compile(r"<div class='source-name-title'><pre>(.*?)</pre></div>")

settled = {}
for walked, _, listing in os.walk(pages):
    for entry in listing:
        if not entry.endswith(".html"):
            continue

        with open(os.path.join(walked, entry), encoding="utf-8") as page:
            rendered = page.read()

        named = SOURCE.search(rendered)
        if named is None:
            continue

        # The page spells the name the way a browser needs it, so a path
        # holding a character that has to be written as an entity would not
        # match the one the export carries
        source = html.unescape(named.group(1))
        if excluded.search(source):
            continue

        for found in DECISION.finditer(rendered):
            block = rendered[found.end():]
            for verdict in VERDICT.finditer(block[:block.find("</pre>")]):
                condition = (source, int(found.group(1)),
                             int(found.group(2)), int(verdict.group(1)) - 1)
                folded = verdict.group(2) == "constant folded"
                settled[condition] = settled.get(condition, True) and folded

# The eighth element of a region says what it is, and only a code region counts
# towards region coverage, which the report agrees with file by file. The sixth
# names which of the function's files it belongs to, since a region can sit in a
# header the function was expanded from
CODE_REGION = 0
REGION_FILE = 5
REGION_KIND = 7

counts = {}
names = {}
owned = {}
spans = {}
decisions = {}
with open(object_list, encoding="utf-8") as objects:
    for binary in objects.read().splitlines():
        export = subprocess.run(
            [llvm_cov, "export", binary, f"-instr-profile={profile_data}",
             "-format=text", "-skip-expansions",
             f"-ignore-filename-regex={exclude}"],
            check=True, stdout=subprocess.PIPE)
        for data in json.loads(export.stdout)["data"]:
            for function in data["functions"]:
                filename = function["filenames"][0]
                if excluded.search(filename):
                    continue
                start = function["regions"][0]
                key = (filename, start[0], start[1])
                counts[key] = max(counts.get(key, 0), function["count"])
                names.setdefault(key, set()).add(function["name"])
                for region in function["regions"]:
                    if region[REGION_KIND] != CODE_REGION:
                        continue
                    source = function["filenames"][region[REGION_FILE]]
                    if excluded.search(source):
                        continue
                    where = (source, region[0], region[1], region[2],
                             region[3])
                    mine = owned.setdefault(key, {})
                    mine[where] = max(mine.get(where, 0), region[4])
                    reach = spans.setdefault(key, set())
                    for number in range(region[0], region[2] + 1):
                        reach.add((source, number))

                # A record stands for one decision written out of more than one
                # condition, and carries a verdict for each of those
                # conditions: whether the suite showed it deciding the outcome
                # on its own, with every other one held fixed or masked out by
                # short circuiting. The fields ahead of those verdicts differ
                # between report versions, which is why they are reached by
                # shape rather than by position. A verdict reached in any
                # binary stands for the same reason the counts above are kept
                # at their highest
                for record in function["mcdc_records"]:
                    verdicts = next(field for field in record
                                    if isinstance(field, list))
                    shown = decisions.setdefault(key, {})
                    for index, independent in enumerate(verdicts):
                        where = (record[0], record[1], index)
                        if settled.get((filename, record[0], record[1],
                                        index), False):
                            continue

                        shown[where] = shown.get(where, False) or independent

# An entry names the beginning of the function name rather than the whole of
# it, taken as far as the end of the function's own identifier, which the name
# carries the length of. So a name cut off there cannot begin another
# function's, and one entry stands for both standard libraries, which spell the
# same parameters differently
def begins(entry, key):
    suffix, name = entry
    return key[0].endswith(suffix) and any(
        reported.startswith(name) for reported in names[key])


def excused(key):
    return any(begins(entry, key) for entry in permitted)


unreached = [key for key, count in counts.items() if count == 0]
missed = sorted(key for key in unreached if not excused(key))
with open(uncovered, "w", encoding="utf-8") as output:
    for key in missed:
        filename, line, column = key
        for name in sorted(names[key]):
            output.write(f"{filename}:{line}:{column} {name}\n")

# An entry that begins no function name the report carries at all is one the
# code has moved past, whether the function it names was renamed or deleted.
# Reached or not is no test of that, as most of these entries are there to set
# aside the arms of a function every call does reach
with open(unused, "w", encoding="utf-8") as output:
    for entry in permitted:
        if not any(begins(entry, key) for key in counts):
            output.write(f"{entry[0]} {entry[1]}\n")

# An excused function is left out of the region, line, branch and condition
# counts as well, so that the five metrics answer to the same exceptions rather than some
# of them holding a function to a standard the others have already set aside.
# Applied once the whole export has been read, since which names a function
# goes by is only settled then, and a place an excused function shares with one
# that is measurable stays in through the latter
regions = {}
forgiven = set()
measurable = set()
for key, mine in owned.items():
    if excused(key):
        forgiven.update(spans.get(key, ()))
        continue

    measurable.update(spans.get(key, ()))
    for where, count in mine.items():
        regions[where] = max(regions.get(where, 0), count)

forgiven -= measurable

# The merged trace the browsable report is built from carries every line the
# binaries reported, excused or not, since the report is there to be read rather
# than to be met
with open(merged, "w", encoding="utf-8") as output:
    for source in sorted(lines):
        output.write(f"SF:{source}\n")
        for number, count in sorted(lines[source].items()):
            output.write(f"DA:{number},{count}\n")
        for (number, block, edge), count in sorted(branches[source].items()):
            output.write(f"BRDA:{number},{block},{edge},{count}\n")
        output.write("end_of_record\n")

# The published index is rendered from the same tally as the totals below
# rather than from the report generator's own, which has no way to know which
# functions were excused and counts a template's instantiations apart besides.
# One set of counts answering both the thresholds and the page a reader lands on
# is what keeps the two from drifting
tally = {}


def tallied(source):
    return tally.setdefault(source, {metric: [0, 0] for metric in
                                     ("functions", "lines", "regions",
                                      "branches", "conditions")})


def record(source, metric, covered):
    held = tallied(source)[metric]
    held[1] += 1
    if covered:
        held[0] += 1


total_lines = 0
total_covered = 0
# A file every one of whose lines is excused stays on the list, reading as no
# lines out of no lines, because the list is the authoritative record and a file
# that quietly stopped appearing on it would be the hardest kind of change to
# notice
for source in sorted(lines):
    held = {number: count for number, count in lines[source].items()
            if (source, number) not in forgiven}
    covered = sum(1 for count in held.values() if count > 0)
    total_lines += len(held)
    total_covered += covered
    tallied(source)["lines"] = [covered, len(held)]
    share = covered * 100 / len(held) if held else 100
    print(f"{share:8.2f}% {covered:6d}/{len(held):<6d} {source}")

share = total_covered * 100 / total_lines if total_lines else 100
print(f"{share:8.2f}% {total_covered:6d}/{total_lines:<6d} TOTAL lines")

taken = 0
total_branches = 0
for source in branches:
    for (number, block, edge), count in branches[source].items():
        if (source, number) in forgiven:
            continue

        total_branches += 1
        record(source, "branches", count > 0)
        if count > 0:
            taken += 1

share = taken * 100 / total_branches if total_branches else 100
print(f"{share:8.2f}% {taken:6d}/{total_branches:<6d} TOTAL branches")

independent = 0
total_conditions = 0
for key, shown in decisions.items():
    if excused(key):
        continue

    total_conditions += len(shown)
    independent += sum(1 for verdict in shown.values() if verdict)
    for verdict in shown.values():
        record(key[0], "conditions", verdict)

share = independent * 100 / total_conditions if total_conditions else 100
print(f"{share:8.2f}% {independent:6d}/{total_conditions:<6d} TOTAL conditions")

reached = sum(1 for count in regions.values() if count > 0)
for where, count in regions.items():
    record(where[0], "regions", count > 0)

share = reached * 100 / len(regions) if regions else 100
print(f"{share:8.2f}% {reached:6d}/{len(regions):<6d} TOTAL regions")

covered = len(counts) - len(missed)
pardoned = {}
for key, count in counts.items():
    record(key[0], "functions", count > 0 or excused(key))
    if excused(key):
        pardoned[key[0]] = pardoned.get(key[0], 0) + 1

percentage = covered * 100 / len(counts) if counts else 100
print(f"{percentage:8.2f}% {covered:6d}/{len(counts):<6d} TOTAL functions")

# The order the pairs are written in is the order the published columns read in,
# so that rendering the page is a matter of spelling the counts out rather than
# of deciding anything about them
with open(files, "w", encoding="utf-8") as output:
    for source in sorted(tally):
        held = tally[source]
        counted = " ".join(f"{held[metric][0]}/{held[metric][1]}" for metric in
                           ("functions", "lines", "regions", "branches",
                            "conditions"))
        output.write(f"{counted} {pardoned.get(source, 0)} {source}\n")
PYTHON

UNCOVERED_FUNCTIONS="$WORK_DIRECTORY/uncovered.txt"
STALE_EXCEPTIONS="$WORK_DIRECTORY/stale-exceptions.txt"
FILE_TALLY="$WORK_DIRECTORY/files.txt"
python3 "$EXPORT_PROGRAM" "$LLVM_COV" "$PROFILE_DATA" "$EXCLUDE" \
  "$OBJECT_LIST" "$UNCOVERED_FUNCTIONS" \
  "$SOURCE_DIRECTORY/contrib/coverage-exceptions.txt" \
  "$LCOV_DIRECTORY" "$WORK_DIRECTORY/coverage.lcov" \
  "$STALE_EXCEPTIONS" "$FILE_TALLY" "$WORK_DIRECTORY/html" \
  > "$WORK_DIRECTORY/summary.txt"

# Optionally require every function under measurement to be reached by the
# suite. Only the platform that the report is published from is held to it, as
# a report produced elsewhere measures a different set of code
if [ -n "${REQUIRE_FULL_FUNCTION_COVERAGE:-}" ] && [ -s "$UNCOVERED_FUNCTIONS" ]
then
  echo "The test suite never calls the functions starting at:" >&2
  cat "$UNCOVERED_FUNCTIONS" >&2
  exit 1
fi

# An exception that excuses nothing is held to the same platform as the
# requirement above, since an entry for a file this platform does not compile
# excuses nothing here without the code having moved past it
if [ -n "${REQUIRE_FULL_FUNCTION_COVERAGE:-}" ] && [ -s "$STALE_EXCEPTIONS" ]
then
  echo "These coverage exceptions no longer excuse an unreached function:" >&2
  cat "$STALE_EXCEPTIONS" >&2
  exit 1
fi

# Optionally hold each share to a floor, given as a percentage. Branches answer
# to a floor of their own rather than the one the other two share, because an
# exhaustive switch over an enumeration carries an edge out of it that nothing
# can take, so that share alone has a ceiling below a hundred. Conditions
# answer to one of their own for the same kind of reason, as a decision one of
# whose conditions the compiler settles on its own leaves that condition with
# no combination the suite can reach it through. A metric with no floor named
# is still read, so that the check below notices a summary that stopped
# carrying one. Gated on the same platform argument as the function requirement
# above
if [ -n "${REQUIRE_MINIMUM_COVERAGE:-}" ] ||
  [ -n "${REQUIRE_MINIMUM_BRANCH_COVERAGE:-}" ] ||
  [ -n "${REQUIRE_MINIMUM_CONDITION_COVERAGE:-}" ]
then
  awk -v "lines_minimum=${REQUIRE_MINIMUM_COVERAGE:-0}" \
    -v "regions_minimum=${REQUIRE_MINIMUM_COVERAGE:-0}" \
    -v "branches_minimum=${REQUIRE_MINIMUM_BRANCH_COVERAGE:-0}" \
    -v "conditions_minimum=${REQUIRE_MINIMUM_CONDITION_COVERAGE:-0}" '
BEGIN {
  failed = 0
  required["lines"] = lines_minimum
  required["regions"] = regions_minimum
  required["branches"] = branches_minimum
  required["conditions"] = conditions_minimum
}
$3 == "TOTAL" && $4 in required {
  # Compared as the counts behind the share rather than as the share itself,
  # which is already rounded to two places by the time it is printed and would
  # let a total just under the floor round up into passing
  split($2, tally, "/")
  if (100 * tally[1] < required[$4] * tally[2]) {
    printf "The %s coverage is %s, below the required %s%%\n", $4, $1,
      required[$4] > "/dev/stderr"
    failed = 1
  }
  seen += 1
}
END {
  if (seen != 4) {
    printf "Expected a line, a region, a branch and a condition total, " \
      "found %d\n", seen > "/dev/stderr"
    exit 1
  }

  exit failed
}
' "$WORK_DIRECTORY/summary.txt"
fi

# Whatever the report generator emitted is taken as is rather than named entry
# by entry, and only the entries about to be written are cleared, so that the
# destination is never removed wholesale
for ENTRY in "$WORK_DIRECTORY"/html/*
do
  TARGET="$REPORT_DIRECTORY/$(basename "$ENTRY")"
  rm -rf "$TARGET"
  cp -R "$ENTRY" "$TARGET"
done

# The generator writes its own landing page, and that page cannot be the one the
# site publishes. It has no way to know which functions were excused, and where
# a template's arms are divided between its instantiations it reports the most
# any one instantiation ran against the most any one of them holds, which counts
# such a function short even though between them every arm is run. So the
# landing page is rendered here from the same tally the thresholds above were
# read from, and it links to the generator's annotated sources, which merge the
# instantiations the way that tally does and agree with it line for line. The
# renderer refuses to write a page whose totals differ from those thresholds,
# whose rows do not cover every annotated source, or which names a source that
# was never annotated, so a reader and the build cannot be shown different
# numbers without the build stopping
INDEX_PROGRAM="$WORK_DIRECTORY/index.py"
cat > "$INDEX_PROGRAM" <<'PYTHON'
import html
import os
import sys
import time

tally, summary, source_directory, report_directory = sys.argv[1:]

METRICS = ("functions", "lines", "regions", "branches", "conditions")
TITLES = ("Function Coverage", "Line Coverage", "Region Coverage",
          "Branch Coverage", "MC/DC", "Excused")

rows = []
with open(tally, encoding="utf-8") as counted:
    for row in counted:
        fields = row.rstrip("\n").split(" ", len(METRICS) + 1)
        pairs = {}
        for metric, field in zip(METRICS, fields):
            covered, _, held = field.partition("/")
            pairs[metric] = (int(covered), int(held))
        rows.append((fields[len(METRICS) + 1], pairs,
                     int(fields[len(METRICS)])))

# The thresholds were read from the shares the summary carries, so agreeing with
# it is what says this page answers to the same measurement rather than to one
# of its own
required = {}
with open(summary, encoding="utf-8") as totals:
    for row in totals:
        fields = row.split()
        if len(fields) == 4 and fields[2] == "TOTAL":
            covered, _, held = fields[1].partition("/")
            required[fields[3]] = (int(covered), int(held))

whole = {}
for metric in METRICS:
    whole[metric] = (sum(pairs[metric][0] for _, pairs, _ in rows),
                     sum(pairs[metric][1] for _, pairs, _ in rows))
    if whole[metric] != required.get(metric):
        print(f"The {metric} total of the published page would read "
              f"{whole[metric]} against the {required.get(metric)} the build "
              "was held to", file=sys.stderr)
        sys.exit(1)


def annotated(source):
    return os.path.join("coverage", source.lstrip("/") + ".html")


listed = set()
for source, _, _ in rows:
    where = annotated(source)
    listed.add(where)
    if not os.path.isfile(os.path.join(report_directory, where)):
        print(f"No annotated source was written for {source}", file=sys.stderr)
        sys.exit(1)

for walked, _, names in os.walk(os.path.join(report_directory, "coverage")):
    for name in names:
        if not name.endswith(".html"):
            continue

        where = os.path.relpath(os.path.join(walked, name), report_directory)
        if where not in listed:
            print(f"The published page would leave out {where}",
                  file=sys.stderr)
            sys.exit(1)


# The thresholds the build is held to are nowhere near these, so the only
# distinction a reader needs is between a measurement that is whole and one that
# is not, with the shade reserved for a metric a file holds nothing of
def colour(covered, held):
    if held == 0:
        return "column-entry-gray"
    elif covered == held:
        return "column-entry-green"
    else:
        return "column-entry-red"


def share(covered, held):
    if held == 0:
        return "- (0/0)"
    return f"{covered * 100 / held:.2f}% ({covered}/{held})"


# A file whose figures are net of an exception says so in a column of its own,
# because the annotated source still shows the function it set aside as unrun
# and a reader comparing the two is owed the reason rather than left to find it
def cells(pairs, excused):
    written = []
    for metric in METRICS:
        covered, held = pairs[metric]
        written.append(f"<td class='{colour(covered, held)}'>"
                       f"<pre>{share(covered, held)}</pre></td>")
    shade = "column-entry-gray" if excused == 0 else "column-entry-yellow"
    shown = "-" if excused == 0 else str(excused)
    written.append(f"<td class='{shade}'><pre>{shown}</pre></td>")
    return "".join(written)


prefix = source_directory.rstrip("/") + "/"
page = [
    "<!doctype html><html><head>",
    "<meta name='viewport' content='width=device-width,initial-scale=1'>",
    "<meta charset='UTF-8'>",
    "<link rel='stylesheet' type='text/css' href='style.css'>",
    "<title>Coverage Report</title></head><body>",
    "<h2>Coverage Report</h2>",
    f"<h4>Created: {time.strftime('%Y-%m-%d %H:%M')}</h4>",
    "<p>A line, region, branch or condition counts as covered here when any "
    "instantiation of the function holding it ran it, and a condition the "
    "compiler settled on its own is not counted at all, both of which match "
    "what the annotated sources linked below show. Functions listed in "
    "<code>contrib/coverage-exceptions.txt</code>, each with its reason, count "
    "as covered in the function figure, and their lines, regions, branches and "
    "conditions are left out of the other four, so an annotated source can "
    "still show one of them unrun on a row that reads whole. The last column "
    "counts how many a file had excused. See <a href='https://clang.llvm.org/"
    "docs/SourceBasedCodeCoverage.html#interpreting-reports'>the compiler "
    "documentation</a> for how to read an annotated source.</p>",
    "<div class='centered'><table>",
    "<tr><td class='column-entry-bold'>Filename</td>",
]
for title in TITLES:
    page.append(f"<td class='column-entry-bold'>{title}</td>")

page.append("</tr>")
for source, pairs, excused in rows:
    shown = source[len(prefix):] if source.startswith(prefix) else source
    page.append("<tr class='light-row'><td><pre><a href='"
                f"{html.escape(annotated(source), quote=True)}'>"
                f"{html.escape(shown)}</a></pre></td>"
                f"{cells(pairs, excused)}</tr>")

page.append("<tr><td class='column-entry-bold'>Totals</td>"
            f"{cells(whole, sum(excused for _, _, excused in rows))}</tr>")
page.append("</table></div></body></html>")

with open(os.path.join(report_directory, "index.html"), "w",
          encoding="utf-8") as output:
    output.write("".join(page))
PYTHON

python3 "$INDEX_PROGRAM" "$FILE_TALLY" "$WORK_DIRECTORY/summary.txt" \
  "$SOURCE_DIRECTORY" "$REPORT_DIRECTORY"

# Runs last because the reference only adds to its output directory, whereas
# the coverage report replaces the tree it is given
cmake --build "$BUILD_DIRECTORY" --config Debug --target doxygen

# The pages a visitor lands on, confirmed rather than assumed, as each of the
# steps above reports success on its own terms without knowing what the ones
# after it expect to find
for PAGE in "$SITE_DIRECTORY/index.html" "$REPORT_DIRECTORY/index.html"
do
  if [ ! -f "$PAGE" ]
  then
    echo "Missing from the assembled website: $PAGE" >&2
    exit 1
  fi
done

grep TOTAL "$WORK_DIRECTORY/summary.txt"
echo "Coverage summary: $WORK_DIRECTORY/summary.txt"
echo "Coverage trace: $WORK_DIRECTORY/coverage.lcov"
echo "Website: $SITE_DIRECTORY/index.html"
