#!/bin/bash
# Tests onda layers, and what onda sheet says of veils, from end to end: a film in Onda (tests/films/veils)
# with a veil that goes through a ball and stands still, and the same repaired. The words are tested in
# tests/cli.sh, what counts as a fault in tests/engine.sh.
#
#   tests/layers.sh
#
# Needs bin/onda (run make). Works in a temporary folder under build/.
# Exit status: 0 all tests passed; 1 some failed; 2 the tests could not run.
set -u
unset ONDA_TEST ONDA_HOME ONDA_CALLS CDPATH
HERE=$(cd "$(dirname "$0")" && pwd) || exit 2
REPO=$(dirname "$HERE")
[ -x "$REPO/bin/onda" ] || { echo "layers: there is no bin/onda. Run make" >&2; exit 2; }
mkdir -p "$REPO/build"
TMP=$(mktemp -d "$REPO/build/layers.XXXXXX") || exit 2
trap 'rm -rf "$TMP"' EXIT
STARTED=$SECONDS GOOD=0 BAD=0
pass() { GOOD=$((GOOD + 1)); }
flunk() { BAD=$((BAD + 1)); echo "FAILED: $1"; }

/bin/cp -Rf "$HERE/films/veils" "$TMP/" && cd "$TMP/veils" || exit 2
printf 'title = Veils\nsize = 640x360\nfps = 24\nengine = c\n' > onda.conf
line() { echo "film.onda:$(grep -n "// $1\$" film.onda | cut -d: -f1)"; }
run() { "$REPO/bin/onda" "$@" > "$TMP/out" 2> "$TMP/err" || flunk "onda $*: $(cat "$TMP/err")"; }
out() { if grep -qF -- "$1" "$TMP/out"; then pass; else flunk "no \"$1\" in: $(cat "$TMP/out")"; fi; }
no() { if grep -qF -- "$1" "$TMP/out"; then flunk "\"$1\" in: $(cat "$TMP/out")"; else pass; fi; }

run layers 0:01
out "curtain, $(line 'THE CURTAIN') (material Mist), goes through ball, $(line 'THE BALL')"
out "curtain ($(line 'MADE HERE')) goes through ball ($(line 'THE BALL')): "
out "traits = [.through] in material Mist"; out "\`layer 1 { ... }\` round ball: onda guide layers"
out "the strokes of Mist, curtain ($(line 'MADE HERE')), stay where they are"
out "2.0 m/s   "; out "the ground"; out "the sky"
[ -s out/veils-layers-0001.00.png ] && pass || flunk "no picture"
rows=$(grep -cE '^.{50}[1-9] ' "$TMP/out")
[ "$rows" = 4 ] && pass || flunk "$rows layers, not 4: $(cat "$TMP/out")"

run sheet
out "nothing jumps"; out "1 see-through thing looked at in 13 pictures. Something lies wrong, the worst first:"
out "goes through ball ($(line 'THE BALL')): "; out "the strokes of Mist, curtain ($(line 'MADE HERE'))"

change() { sed "$1" film.onda > new && ! cmp -s new film.onda && mv new film.onda || flunk "nothing to change: $1"; }
change 's/flow = still_course()/flow = falling()/'
run sheet; out "goes through ball"; no "stay where they are"
change 's/^  ball((0, 5, 0)) /  layer 1 { ball((0, 5, 0)) }/'
run sheet; out "none goes through a thing or stands still"
change 's/^  layer 1 { ball((0, 5, 0)) }/  ball((0, 5, 0)) /'
change 's/traits = \[\]/traits = [.through]/'
run sheet; out "1 see-through thing looked at in 13 pictures: none goes through a thing or stands still"
change 's/traits = \[.through\]/traits = []/'; change 's/curtain(-1.5)/curtain(-5)/'
run sheet; out "none goes through a thing or stands still"
run layers 0:01; out "nothing goes through anything, nothing stands still that should move"
change '/THE CURTAIN$/d'
run sheet; out "nothing in it is see-through"

# If all is in one thing, its parts are counted in a second round. That finds what one round finds.
/bin/cp -Rf "$HERE/films/hidden" "$TMP/" && /bin/cp -f onda.conf "$TMP/hidden/" && cd "$TMP/hidden" || exit 2
table() { grep -E '^.{50}[1-9t]' "$TMP/out"; }
run layers 0:01; two=$(table); out "strings, film.onda:"
change 's/^thing all() {/world {/'; change 's/^world { all() }$//'
run layers 0:01
[ "$two" = "$(table)" ] && pass || flunk "in two rounds
$two
and in one
$(table)"

echo "layers: $GOOD passed, $BAD failed, $((SECONDS - STARTED)) s"
[ $BAD = 0 ] && echo PASSED || { echo FAILED; exit 1; }
