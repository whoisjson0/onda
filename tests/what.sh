#!/bin/bash
# Tests onda what from end to end: a film in Onda with a library (tests/films/named), of which is known
# what stands where. The words are tested in tests/cli.sh, places and shadows in tests/engine.sh.
#
#   tests/what.sh
#
# Needs bin/onda (run make). Works in a temporary folder under build/.
# Exit status: 0 all tests passed; 1 some failed; 2 the tests could not run.
set -u
unset ONDA_TEST ONDA_HOME ONDA_CALLS CDPATH
HERE=$(cd "$(dirname "$0")" && pwd) || exit 2
REPO=$(dirname "$HERE")
[ -x "$REPO/bin/onda" ] || { echo "what: there is no bin/onda. Run make" >&2; exit 2; }
mkdir -p "$REPO/build"
TMP=$(mktemp -d "$REPO/build/what.XXXXXX") || exit 2
trap 'rm -rf "$TMP"' EXIT
STARTED=$SECONDS GOOD=0 BAD=0
pass() { GOOD=$((GOOD + 1)); }
flunk() { BAD=$((BAD + 1)); echo "FAILED: $1"; }

/bin/cp -Rf "$HERE/films/named" "$TMP/" && cd "$TMP/named" || exit 2
printf 'title = Named\nsize = 640x360\nfps = 24\nengine = c\n' > onda.conf
line() { # FILE WORDS: FILE:LINE of the words
  echo "$1:$(grep -n "// $2\$" "$1" | cut -d: -f1)"
}
fact() { sed -n "s/^  $(printf %-10s "$1")//p" "$TMP/out"; } # NAME: its value
asked() { # NAME X,Y FACT VALUE...
  local name=$1 place=$2 got; shift 2
  "$REPO/bin/onda" what 0:00.5 "$place" > "$TMP/out" 2> "$TMP/err" ||
    { flunk "$name: $(cat "$TMP/err")"; return; }
  while [ $# -gt 0 ]; do
    got=$(fact "$1")
    if [ "$got" = "$2" ]; then pass; else flunk "$name, $1: \"$got\", not \"$2\""; fi
    shift 2
  done
}
STAKE="stake at $(line library/posts/posts.onda 'MADE IN THE LIBRARY'), in the library posts, called at $(line film.onda 'CALLED THE LIBRARY')"
# 45 degrees over 360 points: 30 m away a metre is 14.5 of them, and y = 4 lies in the middle
asked "a library's thing" 204,195 material Stake id 4 thing stake library posts \
  line "$(line library/posts/posts.onda 'MADE IN THE LIBRARY')" "called at" "$(line film.onda 'CALLED THE LIBRARY')"
asked "a mesh" 320,205 material Wall id 7 thing sheet library - \
  line "$(line film.onda 'MADE BY A MESH')" "called at" "$(line film.onda 'CALLED THE SHEET')"
asked "scenery" 436,205 id 3 thing scenery line "$(line film.onda 'MADE IN SCENERY')" "called at" -
asked "in a loop" 320,122 id 8 thing world line "$(line film.onda 'MADE IN A LOOP')" "called at" -
asked "the ground" 100,300 material Ground thing - line - "called at" -
asked "in the library's shadow" 264,235 material Ground light shadow "shadow of" "Stake, id 4, made by $STAKE"

# The program that answers draws what the ordinary one draws.
"$REPO/bin/onda" still 0:00.5 > /dev/null 2> "$TMP/err" || flunk "the still: $(cat "$TMP/err")"
draws() { "$1" 320 180 4 0 3 2> /dev/null | cksum; } # a sum, then how many bytes
all=$(for program in .onda/build/*/film; do draws "$program"; done | sort -u)
if [[ $all =~ ^[0-9]+\ 518400$ ]]; then pass; else flunk "the programs do not draw the same: $all"; fi

# Points that are no numbers: told once for the shot, by line, row and column, also where the shot is drawn in pieces.
cat >> film.onda <<'E2'
fn half(row, column: int) -> vec3 = (row - 2, pow(sin(180° * column / 8.0), .7), cos(180° * column / 8.0))
shot "Two" 4s { sun = (-1, 1, -.2); camera = Camera(from: (0, 6, -30), to: (0, 4, 0), angle: 45°)
  world { skin(4, 8, half, Wall(id: 9)) }                                                   // NO NUMBERS
}
E2
want="film: shot 2 \"Two\": $(line film.onda 'NO NUMBERS'), skin: some of its points are no numbers, and it is not drawn there (5 of 45, the first in row 0, column 8)."
"$REPO/bin/onda" still 0:02 > /dev/null 2> "$TMP/err"
if [ "$(grep -cF -- "$want" "$TMP/err")" = 1 ] && [ "$(grep -c '^film: ' "$TMP/err")" = 1 ]; then pass; else flunk "no numbers, still: $(cat "$TMP/err")"; fi
"$REPO/bin/onda" render 2 --jobs 2 --quality draft > "$TMP/out" 2>&1
if [ "$(grep -c '^film: ' "$TMP/out")" = 1 ]; then pass; else flunk "no numbers, render: $(cat "$TMP/out")"; fi

echo "what: $GOOD passed, $BAD failed, $((SECONDS - STARTED)) s"
[ $BAD = 0 ] && echo PASSED || { echo FAILED; exit 1; }
