#!/bin/bash
# Makes up functions in the language Onda, to find what nobody has written yet. Two kinds:
#   looks     (tests/random_looks.py) somebody looks at a list, a text or a struct, somebody changes it, and
#             the look is still needed. For after a change to who looks at what while it changes
#             (write_looks.onda, write_values.onda and write_effects.onda in language/compiler/): a mistake
#             there reads memory that is gone, or shows the new value for the old one
#   loops     (tests/random_loops.py) loops of nothing but arithmetic. For after a change to how C does
#             several rounds at once (write_plain.onda)
#
#   tests/random.sh [SEED [COUNT]]     100 functions and 12 loops from each of COUNT seeds, from SEED on.
#                                      From 1 on, 24
#
# Nobody knows what must come out. So of the looks several compilers are asked, and all must print the same:
#   looks     this one. Its program runs with the checkers for memory and undefined C
#   again     this one, its C built with gcc if there is clang, too: gcc works things out in another order
#   copies    one of the same sources that copies wherever a look would do
#   old       that of the branch main, or of ONDA_OLD, a folder with another Onda, built; for the functions
#             that it takes. Only it can find what the others have wrong in the same way
# And each loop is there twice, as a for and as a while, which is never written otherwise in C.
# The first function that fails is cut down as long as the fault stays, and kept in build/random/.
# For the one of another seed: tests/random.sh SEED 1.
# With another version of Python the same seed may give other functions.
# ONDA_TEST_JOBS: seeds at a time [4]. Needs uv.
# Exit status: 0 no difference; 1 some differ; 2 could not run.
set -u
REPO=$(cd "$(dirname "$0")/.." && pwd) || exit 2
SEED=${1:-1} COUNT=${2:-24} JOBS=${ONDA_TEST_JOBS:-4}
case $#$SEED$COUNT$JOBS in *[!0-9]* | [3-9]*) sed -n '10,11s/^# *//p' "$0" >&2; exit 2;; esac
[ -x "$REPO/bin/onda-language" ] || { echo "random: there is no bin/onda-language. Run make" >&2; exit 2; }
command -v uv > /dev/null || { echo "random: needs uv" >&2; exit 2; }
mkdir -p "$REPO/build"
status=0
for kind in looks loops; do
  uv run --quiet --no-project python -I "$REPO/tests/random_$kind.py" "$SEED" "$COUNT" "$JOBS"
  one=$?
  [ $one -le $status ] || status=$one
done
[ $status = 0 ] && echo PASSED || echo FAILED
exit $status
