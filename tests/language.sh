#!/bin/bash
# Tests the language Onda: its compiler, its manual, and films written in it from end to end.
#
#   tests/language.sh            all groups of checks, three at a time
#   tests/language.sh GROUP...   only these, one after the other:
#     seed       language/seed/ is what the compiler makes of its own sources, byte for byte
#     programs   tests/language/programs/: what they print, and where they stop
#     mistakes   tests/language/mistakes.txt: films with one mistake, and the words each must get
#     said       tests/language/said/: small programs, and word for word what is said of them
#     manual     every example in docs/LANGUAGE.md, guide/ and templates/onda/CLAUDE.md, compiled and
#                drawn
#     hut        the hut film in Onda and in C: the same pictures, byte for byte; and whether a
#                film in Onda can use all that engine/onda.h has
#     films      tests/language/films/: every word of the language, all that a stroke may do, keys()
#                and sky_at() against the engine, the shapes written in Onda, what a paint answers,
#                films that stand there in C, too; then "onda check" of every film in Onda under
#                workspaces/
#     libraries  films that use libraries: tests/language/films/reeds/ draws the same strokes whatever
#                film is round it, and one that nobody calls changes nothing; and inks that are
#                formulas of the look (films/inks/)
#     once       what a film works out only once has the same digits in every build, whatever else is in it
#     numbers    film --numbers, for onda play: which numbers stand in the table and where the film has
#                them, and that films that differ only in them are one text of C
#     train      seven shots of the train film in Onda and in C: the same pictures, byte for byte;
#                that they need "early = true"; and how high its cameras are, to the last digit
#     flow       a film from `onda new workspace` to the video, and on the graphics chip
#     ask        onda ask: values of every type, moments in several shots, what cannot be asked
#     changes    what is built again after which change
#     faults     a compiler that is missing, crashes or writes wrong C
#     play       a save while `onda play` runs, without a window (only on a Mac)
#   tests/language.sh --full     only the hut, with all of its 192 frames in each pass, not 24
#   tests/language.sh --words    only said; what the compiler says now is written into its files,
#                                for words changed on purpose: read the difference afterwards
#
# ONDA_COMPILER=PROGRAM tests another one than bin/onda-language; the C it was made of is PROGRAM.c.
# Needs bin/onda and bin/onda-language (run make), and ffmpeg. Works in a temporary folder under
# build/.
# Exit status: 0 all tests passed, 1 some failed, 2 the tests could not run.
set -u
GROUPS_OF_CHECKS="seed programs mistakes said manual hut films libraries once numbers train flow ask changes"
GROUPS_OF_CHECKS="$GROUPS_OF_CHECKS faults play"
unset ONDA_TEST ONDA_HOME ONDA_PLAY_SCRIPT ONDA_PLAY_LOG ONDA_PLAY_PATIENCE ONDA_PLAY_BEHIND CDPATH
FULL=0 WORDS=0
case "$*" in --full) FULL=1; set -- hut;; --words) WORDS=1; set -- said;; esac
for name; do
  case " $GROUPS_OF_CHECKS " in
    *" $name "*) ;;
    *) echo "language: no group \"$name\". There are: $GROUPS_OF_CHECKS" >&2; exit 2;;
  esac
done
HERE=$(cd "$(dirname "$0")" && pwd) || exit 2
REPO=$(dirname "$HERE")
CASES=$HERE/language OWN=$REPO/language/own SEED=$REPO/language/seed/onda-language.c
COMPILER=$REPO/bin/onda-language
if [ -n "${ONDA_COMPILER:-}" ]; then
  case $ONDA_COMPILER in /*) COMPILER=$ONDA_COMPILER;; *) COMPILER=$PWD/$ONDA_COMPILER;; esac
  SEED=$COMPILER.c
fi
for name in "$REPO/bin/onda" "$COMPILER"; do
  [ -x "$name" ] || { echo "language: there is no $name. Run make" >&2; exit 2; }
done
command -v ffmpeg > /dev/null || { echo "language: needs ffmpeg" >&2; exit 2; }
. "$HERE/chip.sh"
mkdir -p "$REPO/build"
ALL=$(mktemp -d "$REPO/build/language's test.XXXXXX") && ALL=$(cd "$ALL" && pwd -P) || exit 2
TMP=$ALL # each group has its own, in there
LANES=()
tidy_up() { # each lane is a process group: what it has started gets the signal, too
  local lane
  for lane in ${LANES[@]+"${LANES[@]}"} $WATCH; do kill -TERM -- "-$lane"; done
  wait
  rm -rf "$ALL"
}
trap 'tidy_up 2> /dev/null' EXIT
trap "exit 1" TERM INT HUP
STARTED=$SECONDS
# A test that hangs, or a compiler that does not come to its end, is stopped from outside.
LIMIT=1800 # a full machine takes long, too
set -m
(sleep $LIMIT; echo "FAILED: the tests hang, stopped after $LIMIT s"; kill $$) & WATCH=$!
set +m

GOOD=0 BAD=0
pass() { GOOD=$((GOOD + 1)); }
flunk() {
  BAD=$((BAD + 1))
  echo "FAILED: $1"
  sed 's/^/    out: /' "$TMP/out" | cut -c1-300 | head -20
  sed 's/^/    err: /' "$TMP/err" | cut -c1-300 | head -20
}
check() { # NAME COMMAND...
  local name=$1; shift
  if "$@"; then pass; else flunk "$name"; fi
}
no() { ! "$@"; }
is() { [ "$1" = "$2" ] || { echo "    got \"$1\", not \"$2\""; false; }; }
run() { # NAME STATUS COMMAND...: what it says goes to out and err
  local name=$1 want=$2; shift 2
  "$@" > "$TMP/out" 2> "$TMP/err" < /dev/null
  check "$name: status" is $? "$want"
}
out() { check "$1: standard output has: $2" grep -qF -- "$2" "$TMP/out"; }
err() { check "$1: standard error has: $2" grep -qF -- "$2" "$TMP/err"; }

# ---- films drawn by the engine as tests/compare.sh builds it ------------------------------------
STRICT=$(cat "$HERE/strict.flags")
strict_engine() {
  local file jobs=
  engine_from_onda "$REPO/engine" "$ALL/strict" "$COMPILER" || return
  mkdir -p "$ALL/strict"
  for file in "$REPO"/engine/*.c; do
    cc -std=gnu11 $STRICT ${ENGINE_FLAGS[@]+"${ENGINE_FLAGS[@]}"} -c "$file" \
      -o "$ALL/strict/$(basename "$file" .c).o" & jobs="$jobs $!"
    [ $(($(wc -w <<< "$jobs") % 4)) != 0 ] || { wait $jobs || return; jobs=; }
  done
  [ -z "$jobs" ] || wait $jobs
}
c_film() { # PROGRAM FILE.c [FLAG...]
  local program=$1 file=$2; shift 2
  cc -std=gnu11 $STRICT -w -I "$REPO/engine" -I "$OWN" "$@" "$file" "$ALL"/strict/*.o \
    -o "$program" -lm
}
onda_film() { # FOLDER: its .onda files become film.c and film there
  (cd "$1" && "$COMPILER" film --rate 24 "$OWN" . *.onda && c_film film film.c)
}

# ---- the compiler and its own sources -----------------------------------------------------------
seed() {
  local compiler=$REPO/language/compiler
  run "its own sources" 0 "$COMPILER" system "$OWN" "$TMP/new.c" "$compiler"/*.onda
  check "$SEED is what the sources give. If not: make language" cmp -s "$TMP/new.c" "$SEED"
  if [ "$SEED" = "$REPO/language/seed/onda-language.c" ]; then
    check "the seed's glue.c" cmp "$compiler/glue.c" "$REPO/language/seed/glue.c"
    check "the seed's onda-run.h" cmp "$OWN/onda-run.h" "$REPO/language/seed/onda-run.h"
  fi
  cp -R "$compiler" "$TMP/compiler"
  echo 'export fn one_more() -> int = 1' >> "$TMP/compiler/main.onda"
  run "one line more" 0 "$COMPILER" system "$OWN" "$TMP/new.c" "$TMP"/compiler/*.onda
  check "this test sees one line" no cmp -s "$TMP/new.c" "$SEED"
  run "no words" 2 "$COMPILER"
  run "a file that is not there" 1 "$COMPILER" system "$OWN" "$TMP/new.c" "$TMP/nothing.onda"
  err "a file that is not there" nothing.onda
}

# ---- programs without pictures ------------------------------------------------------------------
# Each exported function in a file is a test. The comment before it says what it prints or where it
# stops, in the form that expected.awk reads. With --sure the C asks for all that the compiler took
# for granted, and stops where it was wrong.
SAFE="-O1 -fsanitize=address,undefined -fno-sanitize-recover=undefined"
programs() {
  local file name dir sure flags more
  awk -v few=1 -v of=1 -v part=1 -f "$CASES/programs/once.awk" "$CASES/programs/once.txt" \
    > "$TMP/once.onda" # a call in each place where a value may stand
  for file in "$CASES"/programs/*.onda "$TMP/once.onda"; do
    name=$(basename "$file") dir=$TMP/$(basename "$file" .onda)
    mkdir "$dir"
    awk -v name="$name" -f "$CASES/programs/expected.awk" "$file" > "$dir/expected"
    sed -n 's/^== \(.*\)/X(\1)/p' "$dir/expected" > "$dir/tests.inc"
    more=() # C beside it, and what that declares
    [ ! -f "${file%.onda}.h" ] || more=(-include "${file%.onda}.h" "${file%.onda}.c")
    for sure in --sure ""; do
      flags=$SAFE; [ -z "$sure" ] || flags=-O1 # it stops by itself, and starts far quicker
      run "$name${sure:+ $sure}" 0 "$COMPILER" system $sure "$OWN" "$dir/out.c" "$file"
      run "$name${sure:+ $sure} in C" 0 cc -std=gnu11 $flags -w -I "$OWN" -I "$dir" \
        ${more[@]+"${more[@]}"} "$dir/out.c" "$CASES/programs/driver.c" -o "$dir/run" -lm
      "$dir/run" > "$dir/got" 2>&1
      check "$name${sure:+ $sure}: $(grep -c '^== ' "$dir/expected") tests" \
        diff "$dir/expected" "$dir/got"
    done
  done
  check "a place that may be missing is asked for" grep -q '[^a-z_]at_(' "$TMP/stops/out.c"
  check "one that is surely there is not" is "$(grep '[^a-z_]at_(' "$TMP/free/out.c")" ""
  check "who only looks gets no copy" is "$(sed -nE '/^(BORDER_|static) .*\{$/,/^}/p' \
    "$TMP/looks/out.c" | grep -E '(copy|owned)_')" ""
  check "a loop of arithmetic asks for its places before it" grep -q 'if (fits_(' "$TMP/plain/out.c"
  check "an if round a max is a choice there" grep -q ' = max_([a-z]*, if_.* ? ' "$TMP/plain/out.c"
  check "two places behind a condition are both read" grep -q 'pick_int_(' "$TMP/plain/out.c"
  run "names for C, kept in a file" 0 cc -std=gnu11 -w -DBORDER_=static -I "$OWN" -c \
    "$TMP/free/out.c" -o "$TMP/free/kept.o"
  check "nobody else sees them" is "$(nm -g "$TMP/free/kept.o" | awk '$2 == "T"')" ""
  [ "$(uname)" = Linux ] || return # a Mac sets no limit to addresses
  dir=$TMP/little_room
  run "little room" 0 cc -std=gnu11 -O1 -w -I "$OWN" -I "$dir" "$dir/out.c" \
    "$CASES/programs/driver.c" -o "$dir/run" -lm
  (ulimit -v 3000000; "$dir/run") > "$dir/got" 2>&1
  check "a list where addresses are few" diff "$dir/expected" "$dir/got"
}

# ---- films with a mistake -----------------------------------------------------------------------
mistakes() {
  local n i kind place words
  n=$(grep -cE '^(MISTAKE|STOPS) ' "$CASES/mistakes.txt")
  for ((i = 1; i <= n; i++)); do mkdir "$TMP/$i"; done
  sed '1,/^END$/d' "$CASES/mistakes.txt" > "$TMP/shot"
  awk -v to="$TMP" '
    function finish() {
      if (n) { print shot > film; close(film); print kind, place, words > kept; close(kept) }
    }
    BEGIN { getline shot < (to "/shot") }
    /^END$/ { finish(); exit }
    /^(MISTAKE|STOPS) / {
      finish(); n++; film = to "/" n "/film.onda"; kept = to "/" n "/case"
      kind = $1; words = substr($0, length($1) + 2); at = begins; place = 0 # LINE or LINE:COLUMN
      printf "%s", beginning > film; next
    }
    !n { beginning = beginning $0 "\n"; begins++; next }
    { at++ }
    column = index($0, "@") { place = kind == "STOPS" ? at : at ":" column; sub(/@/, "") }
    { print > film }' "$CASES/mistakes.txt"
  for ((i = 1; i <= n; i++)); do
    cd "$TMP/$i" && read -r kind place words < case || exit 2
    if [ "$kind" = MISTAKE ]; then
      run "$words" 1 "$COMPILER" check --rate 24 "$OWN" film.onda
      check "one mistake is told once" is "$(grep -c '^film.onda:' "$TMP/err")" 1
    else
      run "$words (the compiler)" 0 "$COMPILER" check --rate 24 "$OWN" film.onda
      run "$words (the C)" 0 onda_film .
      run "$words" 1 sh -c './film 64 36 1 0 48 > /dev/null'
    fi
    err "a wrong film" "$words"
    [ "$place" = 0 ] || check "said of film.onda:$place: $words" \
      grep -qF -- "$words" <(grep "film.onda:$place:" "$TMP/err")
  done
  : > film.onda
  run "an empty film" 1 "$COMPILER" check --rate 24 "$OWN" film.onda
  err "an empty film" 'the film needs its name: film "My film" { }'
  err "an empty film" 'the film has no colours yet: look NAME { ... }'
  err "an empty film" 'the film needs a shot: shot "One" 4s { camera = Camera('
  echo 'film "Bare" { }
    look day { sky 1 1 1 | 1 1 1 | 1 1 1 | 1 1 1 | 1 1 1 | 1 1 1 | 1 1 1
      sun 1 1 1; haze 1 1 1; under 1 1 1 }
    shot "One" 1s { camera = Camera(from: (0, 5, -9), to: (0, 9, 0)) }' > film.onda
  run "a film without an ink" 0 "$COMPILER" check --rate 24 "$OWN" film.onda
  { # each of several is told
    sed '/^MISTAKE/,$d' "$CASES/mistakes.txt"
    cat "$TMP/shot"
    printf 'fn a() -> float = one\nfn b() -> float = two\n'
  } > film.onda
  run "two mistakes" 1 "$COMPILER" check --rate 24 "$OWN" film.onda
  err "the first of two" "called one"; err "the second" "called two"
  { # here and not in the list, as an editor takes a space at the end of a line away
    sed '/^MISTAKE/,$d' "$CASES/mistakes.txt"
    cat "$TMP/shot"
    printf 'world { print("a \\ \n  b") }\n'
  } > film.onda
  run "a space behind the \\" 1 "$COMPILER" check --rate 24 "$OWN" film.onda
  err "a space behind the \\" "a space stands behind the \\, and nobody sees it: take it away"
}

# ---- what is said of small programs --------------------------------------------------------------
# said/said.awk tells how they are written down.
said() {
  local file dir n i kind command awk=$CASES/said/said.awk small=$CASES/said/small.onda
  for file in "$CASES"/said/*.txt; do
    dir=$TMP/$(basename "$file" .txt) n=$(grep -c '^=== ' "$file")
    mkdir "$dir" && (cd "$dir" && mkdir $(seq 1 "$n")) || exit 2
    awk -v to="$dir" -v small="$small" -f "$awk" "$file"
    for ((i = 1; i <= n; i++)); do
      cd "$dir/$i" && read -r kind command < kind && set -- $(cat files) || exit 2
      [ -z "$command" ] || perl -pi -e 's/\\x([0-9a-f]{2})/chr hex $1/ge' "$@"
      case "$kind $command" in
        "S "*) "$COMPILER" system "$OWN" out.c "$@";;
        *" explain "*) "$COMPILER" explain --rate 24 "$OWN" "${command#explain }" "$@";;
        *" rated "*) "$COMPILER" check --rate "${command#rated }" "$OWN" "$@";;
        *) "$COMPILER" check --rate 24 "$OWN" "$@";;
      esac > out 2> err
      echo $? > status
    done
    awk -v from="$dir" -v small="$small" -f "$awk" "$file" > "$dir.txt"
    [ $WORDS = 0 ] || cat "$dir.txt" > "$file"
    check "$(basename "$file"): $n programs, and what is said of each" diff "$file" "$dir.txt"
  done
}

# ---- the examples of the texts ------------------------------------------------------------------
# The words behind ```onda say what an example is: "film" a whole film, "top" declarations, "body"
# statements of a world, "system" a system file, "hut" the end of the hut film, "hut NAME.onda" a
# file beside it, "shot" what stands in the place of its shot,
# "land" in the place of all but its colours and materials, "libraries NAME..." the same as "shot" with
# these libraries and the look for the night, "more" the end of the film before this one.
manual() {
  local text n i kind file dir written words part has_not
  for text in docs/LANGUAGE.md templates/onda/CLAUDE.md $(cd "$REPO" && echo guide/*.md); do
    n=$(grep -c '^```onda' "$REPO/$text")
    # guide/live.md is about the command `onda live` and shows that: such a page needs no code of a film
    grep -qE "^    onda $(basename "$text" .md)( |$)" "$REPO/$text" ||
      check "$text has examples" test "$n" -gt 0
    for ((i = 1; i <= n; i++)); do
      read -r kind file < <(grep '^```onda' "$REPO/$text" | sed -n "${i}s/^\`\`\`onda *//p")
      [ "$kind" = more ] || dir=$TMP/$(basename "$text")-$i
      mkdir -p "$dir"
      awk -v n="$i" '/^```onda/ {k++; on = k == n; next} /^```/ {on = 0} on' "$REPO/$text" \
        > "$dir/text"
      # C right before an example: the header for it
      awk -v n="$i" '/^```c$/ {in_c = 1; head = ""; next}
        /^```onda/ {if (++k == n) {printf "%s", head; exit}; head = ""} /^```/ {in_c = 0; next}
        in_c {head = head $0 "\n"; next} NF {head = ""}' "$REPO/$text" > "$dir/head"
      run "$text, example $i ($kind)" 0 example "$kind" "$dir" "${file:-film.onda}"
    done
  done
  (cd "$REPO/language/compiler" && printf '%s\n' *.onda) | LC_ALL=C sort > "$TMP/files"
  sed -n '/^| `/p' "$REPO/docs/COMPILER.md" | grep -o '[a-z_]*\.onda' | LC_ALL=C sort > "$TMP/named"
  check "docs/COMPILER.md names every file of the compiler" diff "$TMP/files" "$TMP/named"
  # section 9: what the chip has for a stroke, and what not yet
  has_not='^note: film.onda:14:[0-9]*: the graphics chip has no .*so the C engine draws this film$'
  mkdir "$TMP/stroke" && cd "$TMP/stroke" || exit 2
  while IFS='|' read -r kind part; do
    { cat "$CASES/small.onda"; echo "material Odd 30 { ink = stone; paint = stone.lit * ($part) }"
      echo 'shot "One" 2s { camera = Camera(from: (0, 9, -20), to: (0, 0, 0)) }'; } > film.onda
    run "a stroke with $part" 0 "$COMPILER" film --rate 24 "$OWN" . film.onda
    n=$(grep -c '^// no chip: film.onda:14: ' film.c)
    check "$part: the chip has it: $kind" is "$n" $([ "$kind" = yes ]; echo $?)
    run "$part, onda check --chip" 0 "$COMPILER" check --chip --rate 24 "$OWN" film.onda
    check "$part: check says the same" is "$(grep -c "$has_not" "$TMP/out")" "$n"
  done <<'X'
yes|noise(spot.p.x, 0, 1) + rnd(1, 2, 3) + hash(1, 2, 3) % 2 + wander(t, 1)
yes|to_camera(spot.p).z * (seen(spot.p, 1) ? 1 : 0) * height(1, 2)
no|stroke_size(spot.p)
no|camera_near(spot.p.x, 0)
no|seen_ever(spot.p, 1) ? 1 : 0
X
  sed 's/^material Odd .*/material Odd 30 { ink = stone; paint = \
    stone.lit * keys(t, [(0, 0), (1, 1)]) }/' film.onda > f && mv f film.onda
  run "a stroke with keys()" 0 "$COMPILER" film --rate 24 "$OWN" . film.onda
  check "keys() is not for a stroke yet" grep -q '^// no chip: .*keys takes a list' film.c
  run "keys(), onda check --chip" 0 "$COMPILER" check --chip --rate 24 "$OWN" film.onda
  out "keys(), onda check --chip" "so the C engine draws this film"
  # each row of the table of mistakes is a case in mistakes.txt, so its words are the compiler's
  n=0
  while IFS='|' read -r _ written words _; do
    n=$((n + 1)) words=$(sed 's/^ *//; s/ *$//' <<< "$words")
    awk -v head="MISTAKE $words" '/^(MISTAKE |STOPS |END$)/ {on = $0 == head; next} on' \
      "$CASES/mistakes.txt" | tr -d @ > "$TMP/case"
    check "the manual's mistake has a case: $words" test -s "$TMP/case"
    while read -r part; do
      check "$part stands in the case of: $words" grep -qF -- "$part" "$TMP/case"
    done < <(grep -o '`[^`]*`' <<< "$written" | tr -d '`' | awk '{gsub(/ *[.][.][.] */, "\n")} 1')
  done < <(sed '1,/^## .*Common mistakes/d; /^## /,$d' "$REPO/docs/LANGUAGE.md" | grep '^| .*`')
  check "the manual has a table of mistakes" test $n -gt 5
  check "the reeds in the manual are those of tests/language/films" \
    diff -r "$TMP"/LANGUAGE.md-*/library/reeds/reeds.onda "$CASES/films/reeds/library/reeds/reeds.onda"
  sed 's/^film "[^"]*"/film "@TITLE@"/' "$TMP/LANGUAGE.md-1/film.onda" > "$TMP/hut"
  check "the hut in the manual is that of the template" \
    diff "$TMP/hut" "$REPO/templates/onda/film.onda"
}
example() { # KIND FOLDER FILE
  local n i shot='shot "One" 2s { camera = Camera(from: (0, 9, -20), to: (0, 0, 0)) }'
  cd "$2" || return
  case $1 in
    film) cp text film.onda;;
    top) # its own ground, or material Ground, takes the place of that in small.onda
      { grep -oE '^(material Ground|ground) ' text | sed 's/^/^/' > own
        grep -vf own "$CASES/small.onda"; cat text; grep -q '^shot ' text || echo "$shot"; } > film.onda;;
    body) { cat "$CASES/small.onda"; printf 'world {\n%s\n}\n%s\n' "$(cat text)" "$shot"; } \
      > film.onda;;
    hut) cp "$REPO/templates/onda/film.onda" . && cat text >> "$3";;
    library) # its files; the film that uses it is the hut, and what follows in the text
      mkdir -p "$(dirname "$3")" && cat text > "$3" && cp "$REPO/templates/onda/film.onda" .
      return;;
    shot) { sed "/^shot /,\$d" "$REPO/templates/onda/film.onda"; cat text; } > film.onda;;
    land) { sed -e "/^.. ---- the land/,/^material Ground/{/^material Ground/!d;}" -e "/^shot /,\$d" \
      "$REPO/templates/onda/film.onda"; cat text; } > film.onda;;
    libraries) # NAME...: the hut with these libraries and the look for the night, text in the place of its shot
      { sed "/^shot /,\$d" "$REPO/templates/onda/film.onda"; sed -n "/^look night/,/^}/p" "$REPO/guide/night.md"
        cat text; } > film.onda; echo "title = $3" > onda.conf; "$REPO/bin/onda" add $3 || return;;
    more) cat text >> film.onda;;
    system)
      { grep -q '^use system' text || echo 'use system'; cat text; } > system.onda
      { printf '#define ONDA_PASSES\n#include "onda-run.h"\n'; cat head; } > head.h
      "$COMPILER" system "$OWN" out.c system.onda &&
        cc -std=gnu11 -w -I "$OWN" -include head.h -c out.c -o out.o
      return;;
    *) echo "what is \"$1\"?" >&2; return 1;;
  esac
  onda_film . && n=$(./film 160 90 4 -n | wc -l) || return
  for ((i = 1; i <= n; i++)); do ./film 160 90 4 -s $i:0 $i:.5 $i:.99 || return; done > raw
  test "$(wc -c < raw)" -eq $((160 * 90 * 3 * 3 * n))
}

# ---- the hut in both languages ------------------------------------------------------------------
W=426 H=240
draw() { # FILE PROGRAM PASS ARGUMENT...
  local file=$1 program=$2 p=$3; shift 3
  "$program" $W $H "$p" "$@" > "$file" 2>> "$TMP/err"
}
both_set() { # NAME, what the hut in C sets beside its clouds, what that in Onda sets, MOMENT...
  local name=$1 in_c=$2 in_onda=$3; shift 3
  mkdir "$TMP/$name"
  sed "s/^  f->sky\.clouds = 1;/& $in_c/" "$REPO/templates/film.c" > "$TMP/$name.c"
  sed "s/^  clouds = true;/& $in_onda/" "$TMP/onda/film.onda" > "$TMP/$name/film.onda"
  run "$name, in C" 0 c_film "$TMP/$name in C" "$TMP/$name.c"
  run "$name, in Onda" 0 onda_film "$TMP/$name"
  draw "$TMP/want.rgb" "$TMP/$name in C" 2 -s "$@"; draw "$TMP/got.rgb" "$TMP/$name/film" 2 -s "$@"
  check "$name: the same pictures" cmp "$TMP/want.rgb" "$TMP/got.rgb"
  draw "$TMP/got.rgb" "$TMP/onda/film" 2 -s "$@"
  check "this test sees $name" no cmp -s "$TMP/want.rgb" "$TMP/got.rgb"
}
offered() { # can a film in Onda use all that onda.h has? offered.txt says what is called otherwise
  names() { awk -f "$CASES/offered.awk" "$@" | LC_ALL=C sort -u; }
  names "$REPO/engine/onda.h" > "$TMP/in-c"
  names "$OWN/film.onda" "$OWN/shapes.onda" | LC_ALL=C comm -23 "$TMP/in-c" - > "$TMP/missing"
  grep -v '^#' "$CASES/offered.txt" | sed 's/  .*//' | tr ' ' '\n' | LC_ALL=C sort > "$TMP/listed"
  check "the names of onda.h are found" test "$(wc -l < "$TMP/in-c")" -gt 200
  check "all of onda.h is in film.onda or in tests/language/offered.txt" \
    diff "$TMP/missing" "$TMP/listed"
  sed '/^dial fog:/d' "$OWN/film.onda" > "$TMP/film.onda"
  names "$TMP/film.onda" "$OWN/shapes.onda" | LC_ALL=C comm -23 "$TMP/in-c" - > "$TMP/missing"
  check "this test sees a dial that is missing" is \
    "$(LC_ALL=C comm -23 "$TMP/missing" "$TMP/listed")" "Frame.fog"
}
hut() {
  local p i n all moments=
  offered
  mkdir "$TMP/onda" "$TMP/higher" "$TMP/sky"
  cp "$REPO/templates/onda/film.onda" "$TMP/onda/"
  sed 's/(4, 2\.6, 3)/(4, 2.65, 3)/' "$TMP/onda/film.onda" > "$TMP/higher/film.onda"
  run "the hut in C" 0 c_film "$TMP/c" "$REPO/templates/film.c"
  run "the hut in Onda" 0 onda_film "$TMP/onda"
  run "a hut 5 cm higher" 0 onda_film "$TMP/higher"
  for i in {0..23}; do moments="$moments 1:$(awk "BEGIN {print ($i + .5) / 24}")"; done
  n=24 all="-s $moments"
  [ $FULL = 0 ] || n=192 all="0 192"
  for p in 1 2 3 4; do
    draw "$TMP/want.rgb" "$TMP/c" $p $all & draw "$TMP/got.rgb" "$TMP/onda/film" $p $all; wait $!
    check "pass $p: $n pictures" test "$(wc -c < "$TMP/want.rgb")" -eq $((n * W * H * 3))
    check "pass $p: the same pictures" cmp "$TMP/want.rgb" "$TMP/got.rgb"
    draw "$TMP/want.rgb" "$TMP/c" $p -s 1:.4; draw "$TMP/got.rgb" "$TMP/higher/film" $p -s 1:.4
    check "pass $p: this test sees 5 cm" no cmp -s "$TMP/want.rgb" "$TMP/got.rgb"
  done
  both_set "a sky that turns" \
    'f->sky.stars = 1; f->sky.drift = .5f * f->t; f->sky.turn = .3f * f->t;' \
    'stars = 1; cloud_drift = .5 * t; star_turn = .3 * t;' 1:0 1:.3 1:.9
  both_set "less light" 'f->lit_from = .6f; f->half_from = .3f;' \
    'lit_from = .6; half_from = .3;' 1:.3
  both_set "a fog that comes" 'f->fog = (Haze){200 - 20 * f->t, 400, .9f};' \
    'fog = Haze(near: 200 - 20 * t, far: 400, most: .9);' 1:.1 1:.8
  both_set "no haze" 'f->fog = (Haze){900, 9000, -1};' 'fog = Haze(most: 0);' 1:.3
  # one after the other: nothing is left over from the picture before
  draw "$TMP/want.rgb" "$TMP/c" 4 84 108; draw "$TMP/got.rgb" "$TMP/onda/film" 4 84 108
  check "a second of the film" cmp "$TMP/want.rgb" "$TMP/got.rgb"
}

# ---- films that use all of the language ---------------------------------------------------------
in_workspaces() { # the films of this repository, each in a copy: nothing is written there
  local folder name looked_at=0
  while read -r folder <&3; do
    set -- "$folder"*.onda; [ -e "$1" ] || continue # a film in C
    name=workspaces/$(basename "$folder")
    [ ! -d "${folder}library" ] || set -- "$@" "${folder}library"
    mkdir -p "$TMP/$name" && cp -R "$@" "${folder}onda.conf" "$TMP/$name/" && cd "$TMP/$name" || exit 2
    run "$name: onda check" 0 "$ONDA" check
    out "$name: onda check" "all is right"
    looked_at=$((looked_at + 1))
  done 3< <(films_of "$REPO")
  echo "films in Onda under workspaces/: $looked_at looked at"
}
sees_faults() { # NAME|SHOT|CHANGE: with that change in shapes.onda the film in this folder stops
  local own=$OWN name shot change
  [ -e "$TMP/faulty" ] || cp -R "$OWN" "$TMP/faulty"
  OWN=$TMP/faulty
  while IFS='|' read -r name shot change; do
    sed "$change" "$own/shapes.onda" > "$OWN/shapes.onda"
    run "a fault: $name" 0 onda_film .
    run "the film sees it: $name" 1 sh -c "./film 426 240 4 -s $shot:0 > /dev/null"
    err "the film sees it: $name" "wrong: "
  done
  OWN=$own
}
open_shapes() { # from here on films see all of shapes.onda, also what it does not export
  mkdir "$TMP/open" && cp "$OWN"/* "$TMP/open/" && OWN=$TMP/open || exit 2
  sed 's/^export //' "$REPO/language/own/shapes.onda" > "$OWN/shapes.onda"
}
shapes() { # skin(), ribbon(), plate() and so on: the film stops if one is not what it should be
  mkdir "$TMP/shapes" && cp "$CASES/films/shapes.onda" "$TMP/shapes/film.onda" &&
    cd "$TMP/shapes" || exit 2
  run "shapes" 0 onda_film .
  run "shapes: the checks in the film" 0 sh -c './film 426 240 4 -s 1:0 2:0 3:0 4:0 5:0 6:0 6:.4 \
    6:.8 7:0 8:0 9:0 10:0 > /dev/null'
  sees_faults <<'X'
a skin with a seam|2|s/round_a_row ? b % columns : b/b/
a ribbon that runs backwards|4|s/, far - run)/, far + run)/
a hole that is not cut|1|s/if p.y <= eye.y && q.y > eye.y {/if (p.y > eye.y) != (q.y > eye.y) {/
a cut that goes the wrong way|1|s/if p.x < eye.x { continue }//
a bevel wider than its plate|1|s,while by > bevel / 99 {,while by > bevel {,
a body unrolled with a seam|9|s,a + 360° / sides\, far,b\, far,
a band that is turned where it falls|10|s/stands ? norm(up) : first_side(way, up)/norm(up)/
a band that gets wider where it falls|10|s/(level ? clamp(/(!stands ? clamp(/
a plate upside down|6|s/min(low, high); let upper = max(low, high)/low; let upper = high/
X
}
a_film() { # NAME: films/NAME.onda in a folder of its own, entered
  mkdir "$TMP/$1" && cp "$CASES/films/$1.onda" "$TMP/$1/film.onda" && cd "$TMP/$1" || exit 2
}
same_film() { # NAME FILE.c MOMENT...: films/NAME.onda draws what FILE.c draws
  local name=$1 in_c=$2 p; shift 2
  a_film "$name"
  run "$name in C" 0 c_film in-c "$in_c"
  run "$name in Onda" 0 onda_film .
  for p in 1 2 3 4; do
    draw want.rgb ./in-c $p -s "$@"; draw got.rgb ./film $p -s "$@"
    check "$name, pass $p: $# pictures" test "$(wc -c < want.rgb)" -eq $(($# * W * H * 3))
    check "$name, pass $p: the same in both languages" cmp want.rgb got.rgb
  done
}
answers() { # NAME: a paint answers questions; each stripe of its board is one, red if it is wrong
  local red green
  a_film "$1"
  run "$1" 0 onda_film .
  draw got.rgb ./film 2 -s 1:.5
  red=$("$TMP/pixels" $W $H count red 0 0 100 100 < got.rgb)
  green=$("$TMP/pixels" $W $H count green 0 0 100 100 < got.rgb)
  check "$1: all answers are right" is "$red" 0
  check "$1: they are there to be seen" test "$green" -gt $((W * H * 9 / 10))
}
late_settings() { # of the materials, known only to the film that runs: the pictures stay
  local all; all=$(awk '/^shot / {print ++n ":.4"}' film.onda)
  mkdir "$TMP/late" && { sed -E '/^(material|  )/ {
      s/(nib|length|gap|haze) = ([0-9.]+)/\1 = late * \2/g
      s/traits = (\[[^]]*\])/traits = late > 0 ? \1 : []/
    }' film.onda; echo 'let late = placed((1, 0, 0)).x'; } > "$TMP/late/film.onda"
  run "settings known late" 0 onda_film "$TMP/late"
  check "they are" test "$(grep -c 'materials_\[.*v_late' "$TMP/late/film.c")" -ge 25
  draw want.rgb ./in-c 4 -s $all; draw got.rgb "$TMP/late/film" 4 -s $all
  check "settings known late: pictures" test "$(wc -c < want.rgb)" -gt $((9 * W * H * 3))
  check "settings known late: the same pictures" cmp want.rgb got.rgb
}
known_late() { # lets of the top and values of materials, each with lines of its own in the C
  a_film known_late
  run "known late" 0 onda_film .
  mkdir plain && sed -E 's,= \{.*\} // = ,= ,' "$CASES/films/known_late.onda" > plain/film.onda
  run "known late, as numbers" 0 onda_film plain
  check "they are" is "$(grep -c 'materials_\[' film.c) $(grep -c 'materials_\[' plain/film.c)" "5 1"
  draw want.rgb plain/film 2 0 3; draw got.rgb ./film 2 0 3
  check "known late: pictures" test "$(wc -c < want.rgb)" -eq $((3 * W * H * 3))
  check "known late: the same pictures" cmp want.rgb got.rgb
  # As the live window has it, after a number was turned: what leans on one is worked out again
  mkdir live && echo 'void onda_film_numbers_set(void);
__attribute__((constructor(400))) static void turn(void) { onda_film_numbers_set(); }' > live/turn.c
  run "known late, live" 0 "$COMPILER" film --rate 24 --numbers "$OWN" live film.onda
  check "known late, live: the C" c_film live/film live/film.c live/turn.c
  draw got.rgb live/film 2 0 3
  check "known late, live: the same pictures" cmp want.rgb got.rgb
}
near_haze() { # a haze that begins at the camera: to the engine a 0 says that nothing is set
  local near far='sum([k * 50 for k in 0..5])'
  for near in 0 .001 50; do
    mkdir "$TMP/haze$near" && cd "$TMP/haze$near" || exit 2
    { sed "s/powder_ink = snow/&; haze_range = Haze(near: $near, far: $far, most: 1)/" \
        "$CASES/small.onda"
      echo 'world { box((0, 2, 20), (9, 9, 1), Rock()) }'
      echo 'shot "One" 2s { camera = Camera(from: (0, 5, -9), to: (0, 2, 20)) }'; } > film.onda
    run "haze from $near m on" 0 onda_film .
    draw picture.rgb ./film 2 0 1
  done
  check "a loop in the film block" grep -qF '.haze = {50.f, 500.f, 1.f}' film.c
  check "haze from the camera on" cmp "$TMP/haze0/picture.rgb" "$TMP/haze.001/picture.rgb"
  check "which is not a tenth of the way" no cmp -s picture.rgb "$TMP/haze0/picture.rgb"
}
films() {
  local p
  open_shapes; shapes; OWN=$REPO/language/own
  near_haze
  run "pixels" 0 cc -O2 "$HERE/pixels.c" -o "$TMP/pixels"
  answers steps_in_paint
  answers places_in_paint
  answers wholes_in_paint
  same_film page "$CASES/films/page.c" 1:0 1:.2 1:.5 1:.79 1:.99 2:0 2:.5 2:.8 2:.99
  same_film lifts "$HERE/films/lifts.c" \
    $(for p in {1..27}; do echo "$p:0 $p:.4 $p:.99"; done)
  draw want.rgb ./in-c 4 190 194; draw got.rgb ./film 4 190 194 # over the join of the take
  check "the join of a take: the same in both languages" cmp want.rgb got.rgb
  late_settings
  known_late
  mkdir "$TMP/words" "$TMP/strokes" "$TMP/keys"
  cp "$CASES/films/words.onda" "$TMP/words/film.onda"
  cp "$CASES/films/strokes.onda" "$TMP/strokes/film.onda"
  cd "$TMP/words" || exit 2
  run "every word" 0 "$COMPILER" film --rate 25 "$OWN" . film.onda
  run "every word, in C" 0 c_film film film.c $SAFE
  run "every word: the checks in the film" 0 sh -c './film 160 90 4 0 100 25 > /dev/null'
  cd "$TMP/strokes" || exit 2
  run "strokes" 0 "$COMPILER" film --rate 12 "$OWN" . film.onda
  run "strokes, in C" 0 c_film plain film.c
  run "strokes, in C, for the chip" 0 c_film for-chip film.c -DONDA_CHIP=1
  for p in 1 2 3 4; do
    draw want.rgb ./plain $p 0 48 12; draw got.rgb ./for-chip $p 0 48 12
    check "strokes, pass $p: 48 pictures" test "$(wc -c < want.rgb)" -eq $((48 * W * H * 3))
    check "strokes, pass $p: both forms draw the same" cmp want.rgb got.rgb
  done
  mkdir "$TMP/in-layers" && cp "$CASES/films/layers.onda" "$TMP/in-layers/film.onda" && cd "$TMP/in-layers" || exit 2
  run "what over reads of layers" 0 onda_film .
  for k in 1 2 3 4 5; do # each shot is asked by itself: a film that stops says nothing of the next one
    run "distance_at, place_at and colour_at in layer $((k - 3))" 0 sh -c "./film 320 180 4 -s $k:.2 $k:.7 > /dev/null"
  done
  cp "$CASES/films/keys.onda" "$TMP/keys/film.onda" && cd "$TMP/keys" || exit 2
  run "the numbers of tween()" 0 c_film numbers "$CASES/films/keys.c"
  ./numbers > from_c.onda
  run "keys and sky" 0 onda_film .
  check "over that reads the picture is not for the chip" \
    grep -q '^// no chip: film.onda:.*colour_at' film.c
  run "keys() is tween(), sky_at() is the sky" 0 sh -c './film 426 240 4 -s 1:0 2:0 2:.125 2:.25 \
    2:.375 2:.5 2:.625 2:.75 2:.875 3:0 > /dev/null'
  sees_faults <<'X'
a round that ends between two pictures|1|/the sum was rounded up/d
X
  mkdir "$TMP/parts" && cp "$CASES/films/parts.onda" "$TMP/parts/film.onda" && cd "$TMP/parts" || exit 2
  run "parts" 0 onda_film .
  in_jumps ./film
  mkdir "$TMP/parts/by_id"
  sed '/^material Tile/{h;s/.*Tile\([2-9]\).*/\1/;x;}
    /^  paint/{G;s/own,\(.*\)\n\(.\)$/tint(\2, spot.id),\1/;}' film.onda > by_id/film.onda
  cd by_id && run "parts, by their ids" 0 onda_film .
  ./film 640 360 4 -s 1:.5 1:.9 2:.2 > got.rgb; ../film 640 360 4 -s 1:.5 1:.9 2:.2 > want.rgb
  check "parts: the paint finds what they bring along" cmp want.rgb got.rgb
  home
  in_workspaces
  cd "$TMP" && "$ONDA" new workspace -n on-chip --language onda > /dev/null && cd on-chip || exit 2
  echo '#error a file of the film, not of Onda' > onda-film.h
  cp "$CASES/films/strokes.onda" film.onda; edit 's/^fps *=.*/fps = 12/' onda.conf
  looks_like_c 1:0 1:.3 1:.7 2:.2 2:.8 3:.2 3:.7
  cp "$CASES/films/lifts.onda" film.onda; edit 's/^fps *=.*/fps = 24/' onda.conf
  looks_like_c 1:.5 2:.5 3:.1 4:.9 5:.1 6:.5 8:.5 11:.5 13:.5 15:.5 18:.5 24:.5 26:.5
  cp "$CASES/films/page.onda" film.onda
  looks_like_c 1:0 1:.5 2:.5 2:.9
  cp "$CASES/films/steps_in_paint.onda" film.onda
  looks_like_c 1:.5
  cp "$CASES/films/places_in_paint.onda" film.onda
  looks_like_c 1:.5
  cp "$CASES/films/parts.onda" film.onda
  looks_like_c 1:.1 1:.5 2:.5
  [ -n "$(chip_missing)" ] || in_jumps .onda/build/metal-*/film -chip
  cp "$CASES/films/wholes_in_paint.onda" film.onda
  looks_like_c 1:.5
  sed '/^over {/,/^}/d' "$CASES/films/shapes.onda" > film.onda
  cp "$TMP/open/shapes.onda" "$TMP/home/language/own/"
  looks_like_c 2:0 3:0 4:0 5:0 6:.4 7:0 8:.5 9:0 10:0
  { sed '/^over {/,/^}/d' "$CASES/films/keys.onda"
    echo 'let from_c = [Same([], .smooth, 0, 0)]'; } > film.onda
  looks_like_c 3:0
}

# Values of parts stay as long as the scenery that brought them, and no picture sees those of another:
# moments of both shots in turn, and each by itself in a program of its own.
in_jumps() { # PROGRAM [-chip]
  local at="1:.5 2:.5 1:.1 1:.9 2:.2 2:.3 1:.5 2:.9" m
  "$@" 640 360 4 -s $at > want.rgb
  for m in $at; do "$@" 640 360 4 -s $m; done > got.rgb
  check "parts, in jumps ${2:-}: 8 pictures" test "$(wc -c < want.rgb)" -eq $((8 * 640 * 360 * 3))
  check "parts, in jumps ${2:-}: each as by itself" cmp want.rgb got.rgb
}

# ---- films that use libraries -------------------------------------------------------------------
with_reeds() { # FOLDER [SED_COMMAND [ITS_OWN]]: the film with the reeds, changed, and what is changed in them
  mkdir "$TMP/$1" && cp -R "$CASES/films/reeds/library" "$TMP/$1/" && cd "$TMP/$1" || exit 2
  sed "${2:-}" "$CASES/films/reeds/film.onda" > film.onda
  sed "${3:-}" "$CASES/films/reeds/library/reeds/reeds.onda" > library/reeds/reeds.onda
}
inks() { # a formula that reaches look through lets and functions: in each look these are others
  local at='1:0 2:0' day='(0.25, 0.25, 0.25) (0.5, 0.5625, 0.5) (0.875, 0.75, 0.625)'
  local dusk='(0.375, 0.375, 0.375) (0.5, 0.5625, 0.5) (0.625, 0.5, 0.375)'
  day="$day | (0.125, 0.125, 0.125) (1, 0.75, 0.5) (0.5625, 0.375, 0.1875) | (0.5, 0.5, 0.5) 1"
  dusk="$dusk | (0.1875, 0.1875, 0.1875) (1, 0.75, 0.5) (0.28125, 0.1875, 0.09375) | (0.25, 0.25, 0.25) 2"
  cp -R "$CASES/films/inks" "$TMP/" && cd "$TMP/inks" || exit 2
  run "inks through lets" 0 onda_film .
  ./film $W $H 2 -s $at > 2.rgb 2> said
  check "inks through lets: the colours of each look" is "$(cat said)" "$day
$dusk"
  # The number of a place, worked out for an ink in one look, is not that of every shot
  mkdir "$TMP/no_place" && cp -R library "$TMP/no_place/" && sed 's/ ? 1 : 2/ ? 1 : 5/' film.onda \
    > "$TMP/no_place/film.onda" && cd "$TMP/no_place" || exit 2
  run "a place that hangs on the look" 0 onda_film .
  run "a place that hangs on the look: the film" 1 sh -c "./film $W $H 2 -s $at > /dev/null"
  err "a place that hangs on the look: the film" "film.onda:$(grep -n 'tall\[far\], 0' film.onda |
    cut -d: -f1): there is no [5]: the list has 3, counted from 0"
  # With a table of numbers the C works the inks out, and these lets with them, whenever a number was turned
  cd "$TMP/inks" || exit 2
  run "inks through lets, with a table" 0 "$COMPILER" film --rate 24 --numbers "$OWN" . film.onda
  { echo 'void onda_film_set_number(int i, float x);
void onda_film_numbers_set(void);
__attribute__((constructor(400))) static void turn(void) {'
    awk -F'\t' '$8 " " $12 ~ /^(warm [.]5|tint [.]75|less 1[.]5)$/ {
      print "  onda_film_set_number(" $1 ", " $9 " * .75f);" }' numbers.txt
    echo '  onda_film_numbers_set();
}'; } > turn.c
  check "inks through lets: three numbers" is "$(grep -c '.75f' turn.c)" 3
  check "inks through lets, with a table: the C" c_film table film.c
  check "inks through lets, turned: the C" c_film turned film.c turn.c
  ./table $W $H 2 -s $at > table.rgb 2> table.said; ./turned $W $H 2 -s $at > turned.rgb 2> turned.said
  check "inks through lets, with a table: the same colours" cmp said table.said
  check "inks through lets, with a table: the same pictures" cmp 2.rgb table.rgb
  run "inks through lets, compiled twice" 0 twice two $STRICT
  check "inks through lets, compiled twice: the same" cmp said <(./two $W $H 2 -s $at 2>&1 > /dev/null)
  run "inks through lets, a number to turn" 0 cc -c turn.c
  run "inks through lets, turned, compiled twice" 0 twice two $STRICT
  check "inks through lets, turned, compiled twice: the same" cmp turned.said \
    <(./two $W $H 2 -s $at 2>&1 > /dev/null)
  sed -i.was 's/^\(let warm = .*\)\.5$/\1.375/; s/^\(let tint = .*\)\.75/\1.5625/' film.onda
  sed -i.was 's/^\(let less = .*\)1\.5$/\11.125/' library/painted/painted.onda
  run "inks through lets, other numbers" 0 onda_film .
  ./film $W $H 2 -s $at > 2.rgb 2> said
  check "inks through lets, turned: the same colours" cmp said turned.said
  check "inks through lets, turned: the same pictures" cmp 2.rgb turned.rgb
  check "inks through lets, turned: it shows" no cmp -s turned.rgb table.rgb
}
libraries() {
  local p row file name its numbered='s/^material Head/material Head 1/' moments='1:0 1:.5 1:.9' more='
ink wall = look.haze | look.sun | look.under
material Wall 2 { ink = wall; paint = wall.half }
material Head { ink = wall }
thing reed_bed(z: float) { stones((0, 1, z)); lump((0, 1, z), 1, Wall()); lump((9, 1, z), 1, Head()) }'
  inks
  with_reeds reeds
  run "a film with a library" 0 onda_film .
  for p in 1 2 3 4; do draw "$TMP/reeds$p.rgb" ./film $p -s $moments; done
  check "a film with a library: 3 pictures" test "$(wc -c < "$TMP/reeds4.rgb")" -eq $((3 * W * H * 3))
  # All of it in the film itself: only the strokes are others, for the name of a library is part of their seed
  with_reeds in_the_film '/^use /d'
  sed 's/^export //' library/reeds/reeds.onda > reeds.onda
  run "the reeds in the film itself" 0 onda_film .
  for p in 1 4; do draw $p.rgb ./film $p -s $moments; done
  check "the reeds in the film itself: the same shapes" cmp 1.rgb "$TMP/reeds1.rgb"
  check "the reeds in the film itself: other strokes" no cmp -s 4.rgb "$TMP/reeds4.rgb"
  for name in reeds in_the_film; do
    sed 's/\.seed = [0-9]*, //' "$TMP/$name/film.c" > $name.c
    run "$name without the seed" 0 c_film ./$name $name.c
    draw $name.rgb ./$name 4 -s $moments
  done
  check "without the seeds: the same pictures" cmp reeds.rgb in_the_film.rgb
  # A mood of a library sets dials and brings a world of its own; what the shot sets itself still counts
  with_reeds mood '/^world /d; s/^  wind = .*/  use windy(2)/' \
    '$s/$/\nexport mood windy(x: float) { wind = (x, 0, 0); shadow_size = 9\n  world { reeds((-1, 0, 2)) } }/'
  run "a mood of a library" 0 onda_film .
  draw 4.rgb ./film 4 -s $moments
  with_reeds no_mood '/^world /d; s/^  wind = .*/  wind = (2, 0, 0); world { reeds((-1, 0, 2)) }/'
  run "the same without the mood" 0 onda_film .
  draw 4.rgb ./film 4 -s $moments
  check "a mood of a library: as if the shot had written it" cmp 4.rgb ../mood/4.rgb
  # A material of a library may have a number: with it others strokes, but again the same in every film
  with_reeds numbered '' "$numbered"
  run "a material of a library with a number" 0 onda_film .
  draw "$TMP/numbered4.rgb" ./film 4 -s $moments
  check "a number, other strokes" no cmp -s "$TMP/numbered4.rgb" "$TMP/reeds4.rgb"
  # A film with more inks and materials, behind the camera, and a second library with the same names
  for name in reeds numbered; do
    its=; [ $name = reeds ] || its=$numbered
    with_reeds larger_$name 's/^use reeds/use stones; &/; s/^world { /&reed_bed(-900); /' "$its"
    mkdir library/stones && cat > library/stones/stones.onda <<'EOF'
export thing stones(p: vec3) { for i in 0..9 { lump(p + given_way(i), 1, Head(id: i)) } }
material Head { ink = reed }
ink reed = look.under | look.haze | look.sun
fn given_way(i: int) -> vec3 = (3.0 * i, 0, 0)
EOF
    echo "$more" >> film.onda
    run "a larger film" 0 onda_film .
    draw 4.rgb ./film 4 -s $moments
    check "a larger film: its materials" is "$(grep -c '_mat_\] = {' film.c)" 5
    check "a larger film: a number for each" is "$(grep -o '_mat_ = [0-9]*' film.c | sort -u | grep -c .)" 5
    check "a larger film: the same strokes" cmp 4.rgb "$TMP/${name}4.rgb"
  done
  # A row in the look in place of the formula: with the same colours the same C, also behind an ink that
  # nobody uses
  row=$(sed -n 's/^ *\.ink\[reeds_reed_ink_\] = {{\(.*\)}},$/\1/p' "$TMP/reeds/film.c" |
    sed 's/}, {/ | /g; s/[f,]//g')
  with_reeds a_row "s/^  grass /  reed $row; &/" \
    's/^export ink reed/export ink gravel = look.sun | look.sun | look.sun\n&/'
  run "a row for the ink of a library" 0 onda_film .
  check "a row for the ink of a library: the same C" cmp <(grep -v '^#line\|^ *AT_(' film.c) \
    <(grep -v '^#line\|^ *AT_(' "$TMP/reeds/film.c")
  with_reeds another_row 's/^  grass /  reed .9 .9 .2 | .7 .6 .2 | .3 .3 .1; &/'
  run "another row" 0 onda_film .
  draw 2.rgb ./film 2 -s $moments
  check "another row: other colours" no cmp -s 2.rgb "$TMP/reeds2.rgb"
  # With a table of numbers the C works the inks out itself, whenever one was turned
  with_reeds table
  run "a library, with a table" 0 "$COMPILER" film --rate 24 --numbers "$OWN" . film.onda
  check "a library, with a table: the C" c_film film film.c
  check "a library, with a table: its inks" grep -q '^  make_inks_();' film.c
  check "a library, with a table: its places" places_right .
  draw 4.rgb ./film 4 -s $moments
  check "a library, with a table: the same pictures" cmp 4.rgb "$TMP/reeds4.rgb"
  # Turned, the colours of the light also change the inks that are made of them
  { echo 'void onda_film_set_number(int i, float x);
void onda_film_numbers_set(void);
__attribute__((constructor(400))) static void turn(void) {'
    awk -F'\t' '$8 == "haze red" { print "  onda_film_set_number(" $1 ", .3f);" }' numbers.txt
    echo '  onda_film_numbers_set();
}'; } > turn.c
  check "a haze that is turned: one number" is "$(grep -c '.3f' turn.c)" 1
  check "a haze that is turned: the C" c_film turned film.c turn.c
  draw turned.rgb ./turned 4 -s $moments
  with_reeds another_haze 's/haze .86/haze .3/'
  run "another haze" 0 onda_film .
  draw 4.rgb ./film 4 -s $moments
  check "a haze that is turned: as a film with that haze" cmp 4.rgb ../table/turned.rgb
  check "a haze that is turned: it shows" no cmp -s 4.rgb "$TMP/reeds4.rgb"
  # Formulas are worked out for each look, also for one that takes the rest from another
  with_reeds two_looks 's/^ink grass/look noon { rest from dusk; sun .9 .95 1; haze .5 .7 .9 }; &/
    s/camera = /look = noon; &/'
  run "two looks" 0 onda_film .
  draw 4.rgb ./film 4 -s $moments
  run "two looks, with a table" 0 "$COMPILER" film --rate 24 --numbers "$OWN" . film.onda
  check "two looks, with a table: the C" c_film film film.c
  draw table.rgb ./film 4 -s $moments
  check "two looks, with a table: the same pictures" cmp 4.rgb table.rgb
  with_reeds one_look 's/sun 1 .84 .55; haze .86 .62 .56/sun .9 .95 1; haze .5 .7 .9/'
  run "the second look alone" 0 onda_film .
  draw 4.rgb ./film 4 -s $moments
  check "two looks: the second as if it were alone" cmp 4.rgb ../two_looks/4.rgb
  # Names of the film that look like those in the C
  with_reeds names 's/(-1, 0, 2)/reeds_reeds(reeds_wind)/'
  echo 'fn reeds_reeds(x: float) -> vec3 = (x, 0, 2)
let reeds_wind = -1.0
material reeds_Head { ink = reeds_reed }' | sed 's/reeds_Head/Reeds_Head/' >> film.onda
  echo 'ink reeds_reed = look.sun | look.haze | look.under' >> film.onda
  run "names as in the C" 0 onda_film .
  draw 4.rgb ./film 4 -s $moments
  check "names as in the C: the same pictures" cmp 4.rgb "$TMP/reeds4.rgb"
  # What stops in a library says where
  with_reeds stops '' 's/^    let foot = /    if out > 3.5 { stop("too far out: {i}") }; &/'
  run "a stop in a library" 0 onda_film .
  run "a stop in a library: the film" 1 sh -c "./film $W $H 1 0 1 > /dev/null"
  err "a stop in a library: the film" 'library/reeds/reeds.onda:13: in the library reeds: too far out: '
  with_reeds closed && chmod 000 library/reeds
  if [ -r library/reeds ]; then echo "skipped: a library that cannot be read, for root may read everything"; else
    run "a library that cannot be read" 1 "$COMPILER" check "$OWN" film.onda
    err "a library that cannot be read" "library/reeds/: Permission denied"
  fi
  chmod 755 library/reeds
  # A library that asks for kind, and the film has none: all land has the ink of material 1
  its='s/reed\.shade/asked(kind, foot).shade/; s/reed\.half)$/kind(foot, up_there(foot)).half)/
    $s/$/\nfn asked(of: fn(vec3, vec3) -> Ink, p: vec3) -> Ink = of(p, p)\nfn up_there(p: vec3) -> vec3 = p/'
  with_reeds all_land 's/{ ink = grass }/{ let base = grass; ink = base }/' "$its"
  run "the ink of all land" 0 onda_film .
  draw 4.rgb ./film 4 -s $moments
  run "the ink of all land, with a table" 0 "$COMPILER" film --rate 24 --numbers "$OWN" . film.onda
  check "the ink of all land, with a table: the C" c_film film film.c
  draw table.rgb ./film 4 -s $moments
  with_reeds each_place 's/^ground {/&\n  fn kind(p, n: vec3) -> Ink = grass\n /' "$its"
  run "the ink at each place" 0 onda_film .
  draw 4.rgb ./film 4 -s $moments
  check "the ink of all land: as if kind gave it" cmp 4.rgb ../all_land/4.rgb
  check "the ink of all land, with a table: the same" cmp 4.rgb ../all_land/table.rgb
  with_reeds stops_there '' "$its; s/vec3 = p\$/vec3 { stop(\"who asks?\") }/"
  run "kind works out where it is asked" 0 onda_film .
  run "kind works out where it is asked: the film" 1 sh -c "./film $W $H 1 0 1 > /dev/null"
  err "kind works out where it is asked: the film" "who asks?"
  # The example inside a library, and a library that is there and not called
  with_reeds example
  mkdir library/reeds/example && mv film.onda library/reeds/example/ && cd library/reeds/example || exit 2
  run "the example of a library" 0 onda_film .
  draw 4.rgb ./film 4 -s $moments
  check "the example of a library: the same pictures" cmp 4.rgb "$TMP/reeds4.rgb"
  home
  with_reeds on-chip '' 's/{ ink = reed;/{ ink = reed; paint = mix(reed.half, kind(spot.p, spot.n).lit, .5);/'
  sed 's/@TITLE@/Reeds/; s/@DRAW@/c/' "$REPO/templates/onda.conf" > onda.conf
  run "onda check in a film with a library" 0 "$ONDA" check
  check "all is right" is "$(cat "$TMP/out" "$TMP/err")" "all is right"
  run "onda explain reeds" 0 "$ONDA" explain reeds
  out "onda explain reeds" "thing reeds(middle: vec3, r: float = 2"
  run "onda explain kind, which the film leaves out" 0 "$ONDA" explain kind
  out "onda explain kind" "so for its libraries all land has the ink of material 1, film.onda:"
  looks_like_c $moments
  open_shapes
  for file in "$REPO/templates/onda/film.onda" "$CASES"/films/*.onda; do
    name=$(basename "$file" .onda); with_reeds "not_called_$name"
    [ "$name" != keys ] || echo 'let from_c = [Same([], .smooth, 0, 0)]' > from_c.onda
    for p in before after; do
      cp "$file" film.onda; [ $p = before ] || echo 'use reeds' >> film.onda
      run "$name, $p use reeds" 0 "$COMPILER" film --numbers "$OWN" . *.onda
      mv film.c $p.c; mv numbers.txt $p.txt; mv numbers.h $p.h
      run "$name, $p use reeds" 0 "$COMPILER" film "$OWN" . *.onda
      cat film.c >> $p.c
    done
    check "$name: the same C with a library that nobody calls" cmp before.c after.c
    check "$name: the same numbers" cmp <(cat before.txt before.h) <(cat after.txt after.h)
  done
}

# ---- the largest film, in both languages --------------------------------------------------------
places_right() { # FOLDER: each line of numbers.txt has the bytes of the film at its place
  (cd "$1" && perl -F'\t' -lane '
    unless ($text{$F[2]}) { local $/; open my $f, "<", $F[2] or die; $text{$F[2]} = <$f> }
    my $there = substr $text{$F[2]}, $F[3], $F[4] - $F[3];
    my $line = 1 + (substr($text{$F[2]}, 0, $F[3]) =~ tr/\n//);
    $bad = $_ if $there ne $F[11] || $line != $F[5] || $F[0] != $n++;
    END { print "    $bad" if $bad; exit($bad || !$n) }' numbers.txt)
}
# ---- worked out only once -----------------------------------------------------------------------
# The digits have to be those of the strict build, where film.c does it all by itself and the engine answers
# for noise, path and ground. In every other build film.c is compiled twice, as here (cli/build.c).
twice() { # PROGRAM FLAG...: fast for the pictures; these flags are for what is worked out only once
  local program=$1 all=(-std=gnu11 -w -I "$REPO/engine" -I "$OWN" -c film.c); shift
  cc "${all[@]}" -O3 -ffast-math -DONDA_ONCE=1 -o first.o &&
    cc "${all[@]}" "$@" -DONDA_ONCE=2 -o second.o &&
    cc -ffast-math ./*.o "$ALL"/strict/*.o -o "$program" -lm
}
prints() { "$1" $W $H 1 -s 1:0 1:.5 2:0 2>&1 > /dev/null; } # PROGRAM
ends() { grep ' ends at ' "$@"; }
once() {
  local engine why
  a_film once
  run "once" 0 onda_film .
  prints ./film > ../once.txt; ends ../once.txt > ../ends.txt
  check "once: what is printed" is "$(grep -c . ../once.txt) $(grep -c . ../ends.txt)" "31 24"
  run "once, compiled twice" 0 twice two $STRICT
  check "once, compiled twice: says the same, and as often" diff <(prints ./two) ../once.txt
  run "once, fast" 0 twice fast -O3 -ffast-math
  check "once: this test sees fast arithmetic" test \
    "$(prints ./fast | ends | diff - ../ends.txt | grep -c '^<')" -ge 16         # of 24. clang 24, gcc 18
  # something else in the film, before it and behind it, that calls the same functions
  edit 's/^let ends/let more = [chain(w, .7, 20) for w in ways]\n&/'
  edit 's/^world {/&\n  for x, i in more { lump((step(.sums, x), chain(.powers, t, 9), i), 1, Ground()) }/'
  run "once, in a larger film" 0 onda_film .
  run "once, in a larger film, compiled twice" 0 twice two $STRICT
  check "once, in a larger film: the same" diff <(prints ./two | ends) ../ends.txt
  # what goes wrong in there is said as before
  for i in 'begun|int(ends[0])' 'entered|shot.number'; do
    cp "$CASES/films/once.onda" film.onda; edit "s/^let ${i%|*} = {/& let wrong = ways[40 + ${i#*|}];/"
    run "once, a mistake in ${i%|*}" 0 onda_film .
    run "once, a mistake in ${i%|*}, compiled twice" 0 twice two $STRICT
    check "once, a mistake in ${i%|*}: is one" grep -q 'film.onda:[0-9]*: there is no \[4' <(prints ./film)
    check "once, a mistake in ${i%|*}: the same words" diff <(prints ./two; echo $?) <(prints ./film; echo $?)
  done
  # a take of two shots, where a setting needs what stands still, and says something itself
  a_film once_take
  run "once, in a take" 0 onda_film .
  prints ./film > said
  check "once, in a take: each picture asks for its wind once" is "$(grep -c '^told' said)" "$(grep -c '^wind' said)"
  run "once, in a take, compiled twice" 0 twice two $STRICT
  check "once, in a take, compiled twice: says the same, and as often" diff <(prints ./two) said
  # with a table of numbers, and after two of them were turned, one of a colour
  mkdir ../once-table && cp "$CASES/films/once.onda" ../once-table/film.onda && cd ../once-table || exit 2
  run "once, with a table" 0 "$COMPILER" film --rate 24 --numbers "$OWN" . film.onda
  run "once, with a table, compiled twice" 0 twice two $STRICT
  check "once, with a table: the same" diff <(prints ./two | ends) ../ends.txt
  { echo 'void onda_film_set_number(int i, float x);
void onda_film_numbers_set(void);
__attribute__((constructor(400))) static void turn(void) {'
    awk -F'\t' '$12 == "3.7" {print "  onda_film_set_number(" $1 ", 3.6f);"}
      $8 == "haze red" {print "  onda_film_set_number(" $1 ", .8f);"}' numbers.txt
    echo '  onda_film_numbers_set();
}'; } > turn.c
  run "once, with a number to turn" 0 cc -c turn.c
  run "once, with a number to turn, compiled twice" 0 twice two $STRICT
  edit 's/3\.7/3.6/; s/haze \.86/haze .8/'
  run "once, with another number" 0 onda_film .
  check "once, with a number turned: as if it stood there" diff <(prints ./two | ends) <(prints ./film | ends)
  check "once, with another number: other ends" is "$(prints ./film | ends | grep -c -vxFf ../ends.txt)" 24
  # and as onda builds it
  home
  cd "$TMP" && "$ONDA" new workspace -n once-built --language onda > /dev/null && cd once-built || exit 2
  run "once: the film of a new folder" 0 "$COMPILER" film "$OWN" .. film.onda
  check "once: a film that has nothing of the kind is compiled once" no grep -q '^void once_' ../film.c
  cp "$CASES/films/once.onda" film.onda
  for engine in c metal; do
    why=; [ $engine = c ] || why=$(chip_missing)
    [ -z "$why" ] || { echo "skipped: what is worked out once, on the graphics chip: $why"; continue; }
    run "once, built for $engine" 0 "$ONDA" still 0 --pass 1 --size 480p --engine $engine
    check "once, built for $engine: the same" diff <(ends .onda/log/still.txt) <(head -12 ../ends.txt)
  done
  [ -n "$why" ] || check "once: one object for both engines" is "$(ls .onda/build/.objects |
    sed -nE 's/.*-(once|film)\.c\.o$/\1/p' | sort | tr '
' ' ')" "film film once "
}
numbers() {
  local folder name
  mkdir "$TMP/small" && cp "$CASES/films/numbers.onda" "$TMP/small/film.onda" && cd "$TMP/small" || exit 2
  run "the numbers of a film" 0 "$COMPILER" film --numbers "$OWN" . film.onda
  check "the table is as films/numbers.txt has it" diff "$CASES/films/numbers.txt" numbers.txt
  check "as many values" is "$(grep -c , numbers.h)" "$(wc -l < numbers.txt | tr -d ' ')"
  cp film.c first.c; cp numbers.h first.h
  # all that is in the table changes, and nothing else in the text of the film
  perl -pi -e 's/6\.5, 12, 18/7.25, -1, 90/; s/#ff8040/#0a0b0c/; s/50° ~> 45°/61.5° ~> 5°/;
    s/\(-14, .5/(14, -.5/; s/sky .9/sky .15/; s/-9\.5/9.75/; s/far = 1.5/far = -2.5/;
    s/in 0\.\.4/in 0..7/; s/gap = .3 /gap = .9 /' film.onda
  run "other numbers" 0 "$COMPILER" film --numbers "$OWN" . film.onda
  check "other numbers: the same C" cmp first.c film.c
  check "other numbers: 15 other values" is "$(diff first.h numbers.h | grep -c '^>')" 15
  edit 's/count = 3/count = 4/'
  run "a whole number" 0 "$COMPILER" film --numbers "$OWN" . film.onda
  check "a whole number: other C" no cmp -s first.c film.c
  # How often a loop with by goes round is known beforehand, and one that counts through a list, by either of
  # its names, has as many rounds as that: these numbers stay in the C. The 5 does not
  mkdir "$TMP/rounds" && cd "$TMP/rounds" || exit 2
  sed 's/^world {/& for x in 0..=1 by .25 { line((x, 3, 9), (x, 4, 9), .1, #000000) }\
    for i, k in 0..3 { line((hours[k], 3, 9), (i, 4, 9), .1, #000000) }\
    for i, k in 0..5 { let j = min(k, 2); line((hours[j], 3, 9), (i, 4, 9), .1, #000000) }/' \
    "$CASES/films/numbers.onda" > film.onda
  run "numbers of rounds" 0 "$COMPILER" film --numbers "$OWN" . film.onda
  check "numbers of rounds: the ends in the table" is \
    "$(awk -F'\t' '/ up to/ {print $8 " " $12}' numbers.txt | tr '\n' ' ')" "i up to 5 i up to 4 "
  # a long list at the top, which leans on the table or does not: turning a number makes it anew, in its place
  mkdir "$TMP/long" && cd "$TMP/long" || exit 2
  { sed 's/^world {/& line((long[7], 0, 9), (long[8], float(whole[9]), 9), .1, #ffffff)/' \
      "$CASES/films/numbers.onda"
    echo 'let long = [i * .5 for i in 0..200000]'
    echo 'let whole = [i * 2 for i in 0..200000]'; } > film.onda
  run "a long list" 0 "$COMPILER" film --numbers "$OWN" . film.onda
  cat > turn.c <<'EOF'
#include <stdio.h>
#include <stdlib.h>
#include <sys/resource.h>
void onda_film_set_number(int i, float x);
void onda_film_numbers_set(void);
static long most(void) { // memory it has had, in KB
  struct rusage r;
  getrusage(RUSAGE_SELF, &r);
#ifdef __APPLE__
  return r.ru_maxrss / 1024;
#else
  return r.ru_maxrss;
#endif
}
__attribute__((constructor(400))) static void turn(void) { // before the engine's main()
  onda_film_numbers_set();
  long first = most();
  for (int i = 0; i < 200; i++) {
    onda_film_set_number(0, i * .001f);
    onda_film_numbers_set();
  }
  puts(most() - first < 20000 ? "it stays" : "it grows");
  fflush(stdout);
  _Exit(0);
}
EOF
  check "a long list compiles" c_film turned film.c turn.c
  check "turning a number does not fill the memory" is "$(./turned)" "it stays"
  # What a let at the top leans on in a hidden way: through the engine, which asks the ground of the film, and
  # through functions that call each other. Turned, it draws what the film draws that has the other number.
  mkdir "$TMP/hidden" && cd "$TMP/hidden" || exit 2
  { sed 's/^world {/& line(slope[0] * 9 + way * .1, (pair[0], rest[0] + 3, 20), .2, #abc123)/
      s/= 2 \* noise(x/= hills[1] * noise(x/; s/^ground {/& fn path_x(z: float) -> float = z * hills[0];/' \
      "$CASES/films/numbers.onda"
    echo 'let k = 5
let way = path_at(float(k), 1, 1)
let slope = [ground_normal(float(k), float(k), float(k))]
let hills = [wander(float(k), 1) + .1, 2.5]
let pair = [ping(3)]
let rest = [pong(3)]
fn ping(n: int) -> float { if n <= 0 { return 1.5 } return pong(n - 1) }
fn pong(n: int) -> float { return ping(n) }'; } > film.onda
  run "hidden ways" 0 "$COMPILER" film --numbers "$OWN" . film.onda
  { echo 'void onda_film_set_number(int i, float x);
void onda_film_numbers_set(void);
__attribute__((constructor(400))) static void turn(void) {'
    awk -F'\t' '$12 == ".1" || $12 == "2.5" || $12 == "1.5" {
      print "  onda_film_set_number(" $1 ", " $9 " * 1.25f);" }' numbers.txt
    echo '  onda_film_numbers_set();
}'; } > turn.c
  check "hidden ways: the numbers are in the table" test "$(grep -c '1.25f' turn.c)" -ge 4
  check "hidden ways compile" c_film turned film.c turn.c
  perl -pi -e 's/(?<![\d.])\.1(?!\d)/.125/g; s/(?<!\d)2\.5(?!\d)/3.125/g;
    s/(?<!\d)1\.5(?!\d)/1.875/g' film.onda
  check "hidden ways: the other film" onda_film .
  ./turned 160 90 4 0 1 > turned.rgb; ./film 160 90 4 0 1 > want.rgb
  check "hidden ways: the same picture" cmp turned.rgb want.rgb
  cd "$TMP/small" && rm -r "$TMP/long" "$TMP/hidden" || exit 2
  run "without the table" 0 "$COMPILER" film "$OWN" . film.onda
  check "without the table: no table" no grep -q num_ film.c
  run "check has no table" 2 "$COMPILER" check --numbers "$OWN" film.onda
  mkdir "$TMP/hut" && cp "$REPO/templates/onda/film.onda" "$TMP/hut/"
  for name in words strokes keys lifts shapes; do
    mkdir "$TMP/$name" && cp "$CASES/films/$name.onda" "$TMP/$name/film.onda"
  done
  (cd "$TMP/keys" && cc -std=gnu11 $STRICT -w -I "$REPO/engine" "$CASES/films/keys.c" "$ALL"/strict/*.o \
    -o numbers -lm && ./numbers > from_c.onda)
  while read -r folder <&3; do
    set -- "$folder"*.onda; [ -e "$1" ] || continue
    [ ! -d "${folder}library" ] || set -- "$@" "${folder}library"
    mkdir -p "$TMP/$(basename "$folder")" && cp -R "$@" "$TMP/$(basename "$folder")/"
  done 3< <(films_of "$REPO")
  open_shapes
  for folder in "$TMP"/*/; do
    name=$(basename "$folder"); [ "$name" != open ] && cd "$folder" || continue
    run "$name with a table" 0 "$COMPILER" film --numbers "$OWN" . *.onda
    run "$name with a table, in C" 0 cc -std=gnu11 -fsyntax-only -w -I "$REPO/engine" -I "$OWN" film.c
    run "$name with a table, for the chip" 0 cc -std=gnu11 -fsyntax-only -w -DONDA_CHIP=1 \
      -I "$REPO/engine" -I "$OWN" film.c
    check "$name: the places in its files" places_right .
  done
}

train() {
  local c=$REPO/workspaces/sierra-night-train place id
  mkdir "$TMP/onda" "$TMP/late" && cp "$c-onda"/*.onda "$TMP/onda/" &&
    cp "$c-onda"/*.onda "$TMP/late/"
  sed 's/early = true; //' "$c-onda/film.onda" > "$TMP/late/film.onda"
  run "the train film in C" 0 c_film "$TMP/c" "$c/film.c" "$c"/[!f]*.c # all others
  run "the train film in Onda" 0 onda_film "$TMP/onda"
  run "the train film without early" 0 onda_film "$TMP/late"
  run "heights in both languages" 0 \
    c_film "$TMP/heights" "$CASES/films/heights.c" -I "$TMP/onda" "$c"/*.c
  run "how high a camera is above the land" 0 "$TMP/heights"
  while read -r place id; do # in Onda a shot goes by its place, in C by its id
    draw "$TMP/want.rgb" "$TMP/c" 4 -s $id:.3 $id:.7
    draw "$TMP/got.rgb" "$TMP/onda/film" 4 -s $place:.3 $place:.7
    check "shot $place: 2 pictures" test "$(wc -c < "$TMP/want.rgb")" -eq $((2 * W * H * 3))
    check "shot $place: the same in both languages" cmp "$TMP/want.rgb" "$TMP/got.rgb"
  done < <(printf '%s\n' "1 0" "5 4" "9 21" "12 7" "19 14" "21 16" "25 25")
  draw "$TMP/got.rgb" "$TMP/late/film" 4 -s 25:.3 25:.7
  check "this test sees early" no cmp -s "$TMP/want.rgb" "$TMP/got.rgb"
}

# ---- the command --------------------------------------------------------------------------------
home() { # an onda of this group's own, whose files it may change
  mkdir -p "$TMP/home/bin" "$TMP/home/language" && cp "$REPO"/bin/onda* "$TMP/home/bin/" &&
    cp -f "$COMPILER" "$TMP/home/bin/onda-language" && cp -R "$OWN" "$TMP/home/language/" &&
    cp -R "$REPO/engine" "$REPO/templates" "$TMP/home/" || exit 2
  ONDA=$TMP/home/bin/onda
}
quick_cc() { # from here on: what is only built and hardly looked at needs no fast code
  mkdir "$TMP/path"
  cat > "$TMP/path/cc" <<X
#!/bin/bash
for word; do shift; case \$word in -O3 | -flto*) ;; *) set -- "\$@" "\$word";; esac; done
exec "$(command -v cc)" -O0 "\$@"
X
  chmod +x "$TMP/path/cc"
  PATH=$TMP/path:$PATH
}
film() { # FOLDER: a new one, entered
  cd "$TMP" && "$ONDA" new workspace -n "$1" --language onda > /dev/null && cd "$1" || exit 2
}
edit() { # SED_COMMANDS [FILE]
  sed "$1" "${2:-film.onda}" > edited && cat edited > "${2:-film.onda}" && rm edited
}

looks_like_c() { # SHOT:SHARE...: moments of the film in this folder, by the chip and by C
  local why program p
  why=$(chip_missing)
  if [ -z "$why" ]; then
    run "$PWD on the graphics chip" 0 "$ONDA" still 0 --size 320x180 --engine metal
    program=$(ls .onda/build/*/chip.metal) # not the C engine's, built after it if there is no chip
    program=${program%chip.metal}film
    why=$(chip_missing "$program")
  fi
  [ -z "$why" ] || { echo "skipped: films in Onda on the graphics chip, $why"; return; }
  check "the chip can draw it" no grep -q "cannot draw" "$TMP/err"
  cc -O2 "$HERE/lookcmp.c" -o "$TMP/lookcmp" -lm
  for p in 2 4; do # the limits of tests/look.sh for one picture
    run "pass $p of the chip looks like that of the C engine" 0 "$TMP/lookcmp" \
      -limits psnr=32,ssim=.95,off=.6,area=45,thing=20 1280 720 \
      <("$program" 1280 720 $p -s "$@") <("$program" -chip 1280 720 $p -s "$@")
  done
}

pictures() { # of a video or GIF: how many
  ffprobe -v error -count_frames -show_entries stream=nb_read_frames -of csv=p=0 "$1"
}
flow() {
  home
  cd "$TMP" || exit 2
  run "a new film" 0 "$ONDA" new workspace -n 'The "old" {hut}'
  cd the-old-hut || exit 2
  check "its files" is "$(ls -A | xargs)" ".gitignore AGENTS.md CLAUDE.md film.onda onda.conf"
  check "AGENTS.md" is "$(readlink AGENTS.md)" CLAUDE.md
  check "its title in the film" grep -qF 'film "The \"old\" \{hut}" {' film.onda
  check "its title in onda.conf" grep -qx 'title = The "old" {hut}' onda.conf
  check "nothing is left to fill in" no grep -r @ .
  run "onda check" 0 "$ONDA" check
  check "onda check: all is right" is "$(cat "$TMP/out" "$TMP/err")" "all is right"
  echo 'material Wide 40 { ink = stone; paint = stone.lit * stroke_size(spot.p) }' > wide.onda
  edit 's/^engine *= *[a-z]*/engine = metal/' onda.conf
  run "onda check for the chip" 0 "$ONDA" check
  check "it says what the chip has not" is "$(cat "$TMP/out" "$TMP/err")" "note: wide.onda:1:53: \
the graphics chip has no stroke_size for a stroke yet, so the C engine draws this film
all is right"
  edit 's/^engine *= *[a-z]*/engine = c/' onda.conf
  run "onda check for the C engine" 0 "$ONDA" check
  check "nothing of the chip" is "$(cat "$TMP/out" "$TMP/err")" "all is right"
  rm wide.onda
  check "onda check builds nothing" test ! -e .onda/build
  run "onda explain" 0 "$ONDA" explain hides_hut
  out "onda explain" film.onda; out "onda explain" plan
  run "onda shots" 0 "$ONDA" shots; out "onda shots" "8.00  The hut on the hill"
  check "of a good film a build says no more" is "$(cat "$TMP/err")" "building the film"
  # with -flto gcc says so if what a film knows of the engine is not what the engine has
  mkdir "$TMP/finished" && cp film.onda onda.conf "$TMP/finished/"
  echo 'pass finished[x, y]() -> colour { return distance_at(x, y) > 40 ? colour_at(x, y) : colour_at(x + 1, y) }' \
    >> "$TMP/finished/film.onda"
  cd "$TMP/finished" || exit 2
  run "a film with a pass" 0 "$ONDA" shots
  cd "$TMP/the-old-hut" || exit 2
  check "of a film with a pass, too, a build says no more" is "$(cat "$TMP/err")" "building the film"
  mkdir "$TMP/c" && "$COMPILER" film --rate 24 "$OWN" "$TMP/c" film.onda
  check "its C is kept, for whoever looks for a fault" cmp "$TMP/c/film.c" .onda/build/*/film.c
  run "a still" 0 "$ONDA" still 0:03 --size 320x180
  check "its size" is \
    "$(ffprobe -v error -show_entries stream=width,height -of csv=p=0 out/*.png)" 320,180
  edit 's/^\(shot .*\) 8s/\1 24frames/' # of onda.conf: a second, whatever it is drawn with
  run "a video" 0 "$ONDA" render --size 160x90 --quality draft
  check "a video of a second" is "$(pictures out/*.mp4)" 24
  run "a GIF" 0 "$ONDA" gif --size 160x90 --fps 10
  check "a GIF of a second" is "$(pictures out/*.gif)" 10
  run "sound" 2 "$ONDA" sound; err "sound" "a film in Onda is silent"
  looks_like_c 1:0 1:.5 1:.99
}

# ---- no change is missed ------------------------------------------------------------------------
ask() { # tests/language/ask/film.onda says what is there
  local before
  says() { # QUESTION TIME ANSWER
    run "ask $1 $2" 0 "$ONDA" ask "$1" "$2"
    check "$1 at $2" is "$(cat "$TMP/out")" "$3"
  }
  refuses() { # QUESTION TIME WORDS
    run "ask $1 $2" 1 "$ONDA" ask "$1" "$2"
    err "$1 at $2" "$3"; err "$1 at $2" "so there is no answer"
    check "$1 at $2: no answer" test ! -s "$TMP/out"
  }
  home; quick_cc
  mkdir "$TMP/film" && cd "$TMP/film" && cp "$CASES/ask/film.onda" . || return
  printf 'title = Asked\nsize = 320x180\nquality = draft\nengine = c\n' > onda.conf
  run "a build" 0 "$ONDA" shots
  before=$(find . -type f ! -path './.onda/ask/*' -exec cksum {} + | sort)
  run "the first question" 0 "$ONDA" ask "height(60, -40)" 0:01
  check "its answer, and nothing else" is "$(cat "$TMP/out")" "-0.958831"
  err "the first question" "making the engine ready for questions, only this once"
  run "the second" 0 "$ONDA" ask "2 + 3" 0:01
  check "it is ready" is "$(cat "$TMP/out" "$TMP/err")" 5

  # each type as it is written in a film
  says "t * 2.5" 1.5 3.75
  says "-t" 1.5 -1.5
  says "1.0 / 3" 0 0.333333
  says "123456.7 * 10" 0 1234567
  says "t > 1" 1.5 true
  says "(t, 2.5, -1)" 1.5 "(1.5, 2.5, -1)"
  says "(1, 2)" 0 "(1, 2)"
  says "rgb(.5, .25, 1)" 0 "rgb(0.5, 0.25, 1)"
  says "Leaf" 0 Leaf
  says "grass" 0 grass
  says "[.soft, .casts]" 0 "[.casts, .soft]"
  says "boat" 1.5 'Boat(p: (1.5, 0.298876, 0), wind: .storm, crew: ["Ann", "Bo \"the\" \{2}"], speed: 2)'
  says "ages" 0 '["Ann": 31, "Bo": 4]'
  says "many" 0 "[0, 1, 4, 9, 16, 25, 36, 49, ... 100 in all]"
  says "rows" 0 "[[0, 1, ... 9 in all], [1, 2, ... 9 in all], [2, 3, ... 9 in all]]"
  says "first_over(many, 50)" 0 64
  says "first_over(many, 50000)" 0 'no value: "all are small"'
  says "1.0 / (t - t)" 1 "without end (inf)"
  says "-1.0 / (t - t)" 1 "below all numbers (-inf)"
  says "camera" 1 "Camera(from: (0, 4, -8), to: (0, 1, 0), angle: 40°, roll: 0, shake: 0)"

  # what the shot that is on knows, its moods, the engine's own
  says "sail, gust, look" 1 "sail = 4
gust = 1
look = mix(day, dusk, 0.25)"
  says "mast, gust, look, shot.number" 0:03 "mast = 10
gust = 7
look = day
shot.number = 2"
  says "cam.o" 1 "(0, 4, -8)"
  says "sail at .5s" 1 3.5
  says "held" 1 40
  says "[k * t for k in 0..3], { let a = t; return a * 2 }" 1.5 "[k * t for k in 0..3] = [0, 1.5, 3]
{ let a = t; return a * 2 } = 3"
  run "a stretch over a cut" 0 "$ONDA" ask "t, gust" 0:01.5-0:02.5 --every 6
  check "a table" is "$(cat "$TMP/out")" "time     t     gust
0:01.50  1.5   1
0:01.75  1.75  1
0:02.00  0     7
0:02.25  0.25  7"
  run "every picture of a shot on twos" 0 "$ONDA" ask t 0:02-0:02.25 --every 1
  check "each drawing once" is "$(wc -l < "$TMP/out" | tr -d ' ')" 4
  run "a long stretch" 0 "$ONDA" ask t 0:00-0:04
  check "about twenty lines" is "$(wc -l < "$TMP/out" | tr -d ' ')" 21
  run "an end behind the film's" 0 "$ONDA" ask t 0:03-1:00 --every 12
  check "it ends with the film" is "$(tail -1 "$TMP/out")" "0:03.50  1.5"

  # the same as the film itself says while it is drawn
  cp -R . ../drawn
  echo 'let probe = { print("{cam.o:.4} {plan.mid:.4} {held} {gust} {boat.p:.4}"); return 0 }' \
    > ../drawn/probe.onda
  (cd ../drawn && "$ONDA" still 0:01.5 2>&1) | grep -m 1 '^(' > "$TMP/drawn.txt"
  says '"{cam.o:.4} {plan.mid:.4} {held} {gust} {boat.p:.4}"' 0:01.5 "\"$(cat "$TMP/drawn.txt")\""
  check "the film has said something" test -s "$TMP/drawn.txt"

  # and to the last digit what is worked out only once: here one other digit changes all that follow. So
  # many rounds that the compiler leaves them to the film
  echo 'let far = { var x = .3
  for i in 0..2000000 { let y = 11 * noise(90 * x, 40 - 70 * x, 5) + 3.7 * x; x = y - floor(y) }
  return x }' > more.onda
  cp more.onda ../drawn/more.onda; echo 'let probe = { print("{far}"); return 0 }' > ../drawn/probe.onda
  (cd ../drawn && "$ONDA" still 0:01.5 2>&1) | grep -m 1 '^[0-9.]*$' > "$TMP/drawn.txt"
  says '"{far}"' 0:01.5 "\"$(cat "$TMP/drawn.txt")\""
  check "a long chain has said something" test -s "$TMP/drawn.txt"
  mkdir "$TMP/noted" # what is worked out only once gets the flags of every build, not those of the rest
  printf '#!/bin/bash\necho "$*" >> "%s"\nexec "%s" "$@"\n' \
    "$TMP/noted/calls" "$TMP/path/cc" > "$TMP/noted/cc"
  chmod +x "$TMP/noted/cc"
  PATH=$TMP/noted:$PATH run "with a cc that notes how it is called" 0 "$ONDA" ask far 0:01
  check "the flags of what is worked out only once" is \
    "$(grep -- ' -c .*/once\.o' "$TMP/noted/calls" | tr ' ' '\n' | grep '^-O' | xargs)" -O3
  rm more.onda

  # what cannot be asked
  refuses sail 0:03 'the question: sail belongs to the shot "One" (film.onda:34), and at this moment '
  err "another shot" 'the shot "Two" is on'
  refuses deep 0:01 "deep belongs to the mood evening (film.onda:31)"
  refuses wing 0:01 "wing is known only inside the thing bird (film.onda:32)"
  refuses guts 0:01 "nothing here is called guts. Do you mean gust?"
  refuses "spot.p" 0:01 "onda what TIME X,Y"
  refuses "colour_at(1, 2)" 0:01 "onda what TIME X,Y"
  refuses "bird((0, 0, 0))" 0:01 "has no value. Ask for what it is called with: film.onda:37"
  refuses "bird" 0:01 "bird is a thing: it draws, and has no value"
  refuses "Leaf.traits" 0:01 "a setting of a material is no value: Leaf has its traits in film.onda:14"
  refuses "Leaf.gap" 0:01 "Leaf sets no gap"
  refuses "Leaf.soft" 0:01 "soft is a trait, and a setting of a material is no value: Leaf has its traits in"
  refuses "powder_ink" 0:01 "powder_ink holds for the whole film and is no value. This film does not set it"
  refuses "distance(cam.o, boat.p)" 0:01 "len(a - b)"
  refuses "wind_at" 0:01 "wind_at is a function: call it with ( )"
  refuses "0..3" 0:01 "a range is no value"
  refuses "gust = 3" 0:01 "only values can be asked for"
  refuses "gust +" 0:01 "the question: "
  run "behind the end" 2 "$ONDA" ask t 0:09
  err "behind the end" "the film ends at 0:04.00; its last picture is at 0:03.96"
  run "it stops the film" 1 "$ONDA" ask "many[int(t * 200)]" 0:01
  err "it stops the film" "question:1"; err "it stops the film" "the film stopped there"
  check "nothing but the answers is left" is "$(ls .onda/ask | sed 's/-.*//' | sort -u | xargs)" "engine lock"
  check "the film and its builds are as they were" is \
    "$(find . -type f ! -path './.onda/ask/*' -exec cksum {} + | sort)" "$before"

  # a question also sees what a library keeps for itself, unless two libraries have it
  mkdir -p library/near library/far
  echo 'let depth = 3; fn deep_at(x: float) -> float = x * depth; let both = 1; fn one(x: float) -> float = x
let two = 5' > library/near/near.onda
  echo 'let both = 2; let one = 7; fn two(x: float) -> float = x' > library/far/far.onda
  printf 'use near\nuse far\n' > more.onda
  says "depth, deep_at(t), one, one(4), two, two(9)" 1 "depth = 3
deep_at(t) = 3
one = 7
one(4) = 4
two = 5
two(9) = 9"
  refuses both 0:01 "The libraries near, far each have their own, and a question cannot say which"

  echo 'let wrong = nothing_there' > more.onda
  run "a mistake in the film" 1 "$ONDA" ask t 0:01
  err "a mistake in the film" "more.onda:1:13: nothing here is called nothing_there"
  echo 'let slow = { var n = 0; for i in 0..1200000000 { n = (n * 7 + i) % 1000003 } return n }' > more.onda
  run "a let that takes long" 0 "$ONDA" ask slow 0:01
  err "a let that takes long" "onda: working out slow ..."
  run "one that is not asked for" 0 "$ONDA" ask t 0:01
  check "it is not worked out" is "$(cat "$TMP/out" "$TMP/err")" 1
  echo '// one line more' >> "$TMP/home/engine/camera.c"
  run "another engine" 0 "$ONDA" ask t 0:01
  err "another engine" "only this once"
  check "the old one is gone" is "$(ls -d .onda/ask/engine-* | wc -l | tr -d ' ')" 1

  # every 70th picture: none falls into the shot "2", one into "4". Which shots are asked depends on the
  # whole film, also on the shots behind them. And the film has only one look
  rm more.onda; sed '/^look dusk/d; /^mood/d; /^shot/,$d' film.onda > edited && mv edited film.onda
  local shot
  for shot in 1:1 2:1 3:27 4:1 5:28; do
    echo "shot \"${shot%:*}\" ${shot#*:}s {"
    [ $shot = 2:1 ] || echo "  let own = ${shot%:*} + t"
    echo '  camera = Camera(from: (0, 4, -9), to: (0, 1, 0)) }'
  done >> film.onda
  run "a stretch over five shots" 0 "$ONDA" ask own 0:00-0:58
  check "it has 20 pictures" is "$(tail -n +2 "$TMP/out" | wc -l | tr -d ' ')" 20
  out "a picture of the short shot" "0:29.17  4.16667"
  says look 0:01 day
  mkdir "$TMP/answer"
  run "the C of a question" 0 "$COMPILER" ask "$REPO/language/own" "$TMP/answer" "look, Leaf, grass, boat" \
    1000000 0 0 film.onda
  check "names are looked up in it" grep -q '_(.*names, ' "$TMP/answer/film.c"
  check "never beyond the end of their list" is \
    "$(grep '_(.*names, ' "$TMP/answer/film.c" | grep -v 'names, COUNT(names), ')" ""

  rm ./*.onda && echo '#include "onda.h"' > film.c
  run "a film in C" 2 "$ONDA" ask t 0:01; err "a film in C" "onda ask is for films written in Onda"
}

changes() {
  local name killed drawn hut="The hut on the hill"
  home; quick_cc
  shots() { # NAME TEXT: onda builds after this change, once, and the list of shots has that
    run "$1" 0 "$ONDA" shots; out "$1" "$2"
    err "$1" "building the film"
    run "$1, then nothing" 0 "$ONDA" shots; out "$1, then nothing" "$2"
    check "$1: it is not built twice" is "$(cat "$TMP/err")" ""
  }
  picture() { .onda/build/*/film 160 90 2 0 1 | cksum; }
  film a
  shots "new" "8.00  $hut"
  edit 's/^\(shot .*\) 8s/\1 2s/'
  shots "the film" "2.00  $hut"
  echo 'let long = 3s' > times.onda; edit 's/^\(shot .*\) 2s/\1 long/'
  shots "a second file" "3.00  $hut"
  echo 'let long = 48frames' > times.onda
  shots "the second file" "2.00  $hut"
  edit 's/^fps *=.*/fps = 12/' onda.conf
  shots "frames of onda.conf" "4.00  $hut"
  cat times.onda >> film.onda; rm times.onda
  shots "a file less" "4.00  $hut"
  echo 'let other = 1' > more.onda
  shots "nothing but a file more" "4.00  $hut"
  mv more.onda another.onda
  shots "nothing but another name for it" "4.00  $hut"
  rm another.onda
  shots "nothing but a file less" "4.00  $hut"
  cp -R "$CASES/films/reeds/library" . && echo 'use reeds' >> film.onda
  shots "a library" "4.00  $hut"
  edit 's/sin(3/sin(4/' library/reeds/reeds.onda
  shots "a file of a library" "4.00  $hut"
  echo 'let other = 1' > library/reeds/more.onda
  shots "another file in a library" "4.00  $hut"
  echo '# a word' >> library/reeds/library.conf
  shots "library.conf" "4.00  $hut"
  # The example in a library names files of ../..; what comes and goes round Onda itself is no change
  mkdir library/reeds/example && cp onda.conf film.onda library/reeds/example/ &&
    cd library/reeds/example && mv "$TMP/path/cc" "$TMP/path/real-cc" || exit 2
  cat > "$TMP/path/cc" <<X
#!/bin/bash
case " \$* " in *" -c "*) file=\$(mktemp "$TMP/passing.XXXXXX"); rm "\$file";; esac
exec "$TMP/path/real-cc" "\$@"
X
  chmod +x "$TMP/path/cc"
  run "the example of a library" 0 "$ONDA" shots; out "the example of a library" "4.00  $hut"
  check "the example of a library: built once" is "$(grep -c "building the film" "$TMP/err")" 1
  run "the example, then nothing" 0 "$ONDA" shots
  check "the example of a library: it is not built twice" is "$(cat "$TMP/err")" ""
  mv "$TMP/path/real-cc" "$TMP/path/cc"; cd ../../..
  rm -r library; edit '/^use reeds/d'
  shots "no library any more" "4.00  $hut"
  drawn=$(picture)
  touch film.onda "$TMP/home/language/own"/*
  run "only new times" 0 "$ONDA" shots
  check "only new times: that is no change" is "$(cat "$TMP/err")" ""
  mkdir "$TMP/home/language/own/old"; ln -s nowhere "$TMP/home/language/own/notes"
  run "beside the own files of Onda" 0 "$ONDA" shots
  check "what cc and the compiler do not read is no change" is "$(cat "$TMP/err")" ""
  echo '// a word' >> "$TMP/home/language/own/shapes.onda"
  shots "an own file of Onda" "4.00  $hut"
  check "the picture is the same" is "$(picture)" "$drawn"
  edit 's/(4, 2\.6, 3)/(4, 3.6, 3)/'
  shots "a higher hut" "4.00  $hut"
  check "the picture is another one" test "$(picture)" != "$drawn"
  mv "$TMP/home/bin/onda-language" "$TMP/home/bin/before"
  cat > "$TMP/home/bin/onda-language" <<'X'
#!/bin/bash
"$(dirname "$0")/before" "$@" || exit
[ "$1" != film ] || { sed 's/The hut on the hill/A newer compiler/' "$5/film.c" > "$5/c" &&
  mv "$5/c" "$5/film.c"; } # a file that comes and goes in the film's folder would be a change
X
  chmod +x "$TMP/home/bin/onda-language"
  shots "another compiler" "4.00  A newer compiler"
  # saved while the build is at work: after the compiler has read the film, then while cc links it
  cat > "$TMP/home/bin/onda-language" <<X
#!/bin/bash
"$TMP/home/bin/before" "\$@" || exit
[ "\$1" != film ] || for name in film more; do
  [ ! -f "$TMP/next-\$name.onda" ] || mv "$TMP/next-\$name.onda" \$name.onda
done
X
  mv "$TMP/path/cc" "$TMP/path/real-cc"
  cat > "$TMP/path/cc" <<X
#!/bin/bash
case " \$* " in *" -c "* | *" --version "* | *" -M "*) ;; *)
  [ ! -f "$TMP/last.onda" ] || mv "$TMP/last.onda" film.onda;; esac
exec "$TMP/path/real-cc" "\$@"
X
  chmod +x "$TMP/path/cc"
  sed 's/^\(shot .*\) long/\1 5s/' film.onda > "$TMP/next-film.onda"
  sed 's/^\(shot .*\) long/\1 6s/' film.onda > "$TMP/last.onda"
  run "two saves during the build" 0 "$ONDA" shots; out "two saves during the build" "6.00  $hut"
  check "both were saved" test ! -e "$TMP/next-film.onda" -a ! -e "$TMP/last.onda"
  run "then nothing" 0 "$ONDA" shots; out "then nothing" "6.00  $hut"
  check "nothing is built twice" is "$(cat "$TMP/err")" ""
  echo 'let wrong = nobody' > "$TMP/next-more.onda"
  edit 's/^\(shot .*\) 6s/\1 5s/'
  run "a new file during the build" 1 "$ONDA" shots
  err "a new file during the build" "more.onda:1:13: nothing here is called nobody"
  rm more.onda
  # onda is killed; its compiler lives on and writes when the next one has just written
  cat > "$TMP/wait" <<'X'
for _ in {1..500}; do [ ! -e "$1" ] || exit 0; sleep .02; done; exit 1
X
  cat > "$TMP/home/bin/onda-language" <<X
#!/bin/bash
if [ "\$1" = film ] && mkdir "$TMP/old" 2> /dev/null; then
  "$TMP/home/bin/before" film "\$2" "\$3" "\$4" "$TMP/old" "\${@:6}"
  : > "$TMP/at-work"; bash "$TMP/wait" "$TMP/go-on"
  cp "$TMP/old/film.c" "\$5/" 2> /dev/null; : > "$TMP/written"
  exit
fi
exec "$TMP/home/bin/before" "\$@"
X
  cat > "$TMP/path/cc" <<X
#!/bin/bash
case " \$* " in *film.c" "*) : > "$TMP/go-on"; bash "$TMP/wait" "$TMP/written";; esac
exec "$TMP/path/real-cc" "\$@"
X
  "$ONDA" shots > /dev/null 2>&1 & killed=$!
  check "a compiler at work" bash "$TMP/wait" "$TMP/at-work"
  { kill -KILL $killed; wait $killed; } 2> /dev/null
  edit 's/^\(shot .*\) 5s/\1 7s/'
  run "after onda was killed" 0 "$ONDA" shots; out "after onda was killed" "7.00  $hut"
  check "its compiler has written since" test -e "$TMP/written"
  run "then nothing" 0 "$ONDA" shots; out "then nothing" "7.00  $hut"
  check "nothing is built again" is "$(cat "$TMP/err")" ""
  mv "$TMP/path/real-cc" "$TMP/path/cc"
  # a film in C asks for the compiler only because of the engine's files in Onda
  cd "$TMP" && "$ONDA" new workspace -n b --language c > /dev/null && cd b || exit 2
  shots "a film in C" "8.00  $hut"
  mv "$TMP/home/bin/before" "$TMP/home/bin/onda-language"
  shots "a film in C, another compiler" "8.00  $hut"
  echo '// a word more' >> "$TMP/home/language/own/shapes.onda"
  run "a film in C, what is only for films in Onda" 0 "$ONDA" shots
  check "nothing is built" is "$(cat "$TMP/err")" ""
}

# ---- what can go wrong with the compiler --------------------------------------------------------
faults() {
  local of_onda="This is a fault of Onda, not of the film" c=.onda/build/.made/film.c place
  home; quick_cc
  mv "$TMP/home/bin/onda-language" "$TMP/home/bin/real"
  # SHELL: stands for the compiler where it translates a film, else, with "system", the engine's
  # files; "$@" are its words, $5 is the folder for film.c, or the engine's C
  compiler() {
    { printf '#!/bin/bash\nreal() { "%s/home/bin/real" "$@"; }\n' "$TMP"
      printf '[ "$1" %s system ] || { real "$@"; exit; }\n%s\n' \
        "$([ "${2:-}" = system ] && echo = || echo !=)" "$1"
    } > "$TMP/home/bin/onda-language"
    chmod +x "$TMP/home/bin/onda-language"
  }
  film a
  cp film.onda good.txt
  compiler 'real "$@"'
  edit 's|i / 14\.0|i / 14|'
  place=film.onda:$(grep -n 'i / 14)' film.onda | cut -d: -f1):
  run "a mistake" 1 "$ONDA" shots
  check "its place comes first" grep -q "^$place" <(sed -n 2p "$TMP/err")
  err "a mistake" "For a share write / 14.0, for whole steps div(a, b)"
  check "the last word" is "$(tail -1 "$TMP/err")" "onda: the film did not compile"
  run "a mistake, onda check" 1 "$ONDA" check
  err "a mistake, onda check" "$place"
  check "onda check: not all is right" is "$(cat "$TMP/out")" ""
  run "a mistake elsewhere, onda explain" 0 "$ONDA" explain hides_hut
  out "a mistake elsewhere, onda explain" plan
  check "it says that there is one" is "$(cat "$TMP/err")" \
    "the film has one mistake: onda check shows it"
  cp good.txt film.onda
  edit 's/^fps *=.*/fps = 25/' onda.conf; edit 's/^film "[^"]*" {/& rate = 24;/'
  run "two rates" 1 "$ONDA" check; err "two rates" "fps = 25"
  cp good.txt film.onda
  run "a name that is not there" 2 "$ONDA" explain hides_hat
  check "it says only that" is "$(cat "$TMP/err")" \
    "there is no hides_hat in this film. Do you mean hides_hut?"
  echo '#include "onda.h"' > more.c
  for name in shots check; do
    run "both languages, $name" 1 "$ONDA" $name
    check "it names both" is "$(cat "$TMP/err")" "onda: film.onda and more.c lie side by side in \
$PWD. A film is written in one language: take one or the other away"
  done
  rm more.c

  compiler 'real "$@" || exit
    [ "$1" != film ] || { printf "\n// no chip: film.onda:7: a test\n" >> "$5/film.c"; }'
  run "a film that the chip cannot draw" 0 "$ONDA" still 0 --size 160x90 --engine metal
  err "C draws it" "the C engine draws it instead"
  [ "$(uname)" != Darwin ] || err "why" "chip cannot draw this film: film.onda:7: a test"
  compiler 'real "$@"; echo "int wrong = ;" >> "$5/film.c"'
  run "wrong C" 1 "$ONDA" shots
  err "wrong C" "cc refuses the C that it wrote, $c. $of_onda"
  check "that C is there" grep -q wrong $c
  compiler 'real "$@"; echo "static int nobody_reads_this;" >> "$5/film.c"'
  run "C that cc finds odd" 0 "$ONDA" shots
  check "that is not for whoever makes the film" is "$(cat "$TMP/err")" "building the film"
  compiler 'real "$@"; echo "int nowhere(void); int (*use)(void) = nowhere;" >> "$5/film.c"'
  run "C that cannot be linked" 1 "$ONDA" shots
  err "C that cannot be linked" "$of_onda"
  compiler 'kill -SEGV $$'
  for name in shots check; do
    run "a crash, $name" 1 "$ONDA" $name
    err "a crash, $name" "onda: the compiler for Onda was stopped by signal 11"
    err "a crash, $name" "$of_onda"
  done
  compiler 'exit 7'
  run "an odd status" 1 "$ONDA" shots; err "an odd status" "$of_onda"
  compiler ''
  run "a compiler that writes nothing" 1 "$ONDA" shots
  err "a compiler that writes nothing" "has written no film.c"
  err "a compiler that writes nothing" "$of_onda"
  compiler 'real "$@"'
  mv "$TMP/path/cc" "$TMP/path/real-cc"
  cat > "$TMP/path/cc" <<X
#!/bin/bash
case " \$* " in *" -c "*film.c*)
  echo "film.c: fatal error: No space left on device" >&2; exit 1;; esac
exec "$TMP/path/real-cc" "\$@"
X
  chmod +x "$TMP/path/cc"
  run "a full disk" 1 "$ONDA" shots
  check "the last word" is "$(tail -1 "$TMP/err")" "onda: the disk is full"
  mv "$TMP/path/real-cc" "$TMP/path/cc"
  rm "$TMP/home/bin/onda-language"
  run "no compiler" 2 "$ONDA" shots
  check "what to do" is "$(tail -1 "$TMP/err")" "onda: there is no compiler for Onda at \
$TMP/home/bin/onda-language. Run make in $TMP/home"

  # of the engine's own files a film in C has to hear, too
  cd "$TMP" && "$ONDA" new workspace -n b --language c > /dev/null && cd b || exit 2
  run "a film in C, no compiler" 2 "$ONDA" shots
  err "a film in C, no compiler" "there is no compiler for Onda at"
  compiler 'kill -SEGV $$' system
  run "the engine, a crash" 1 "$ONDA" shots; err "the engine, a crash" "$of_onda"
  compiler '' system
  run "the engine, nothing written" 1 "$ONDA" shots
  err "the engine, nothing written" "has written no engine-onda.c"
  err "the engine, nothing written" "$of_onda"
  for made in engine-onda.c both-onda.c; do
    compiler 'real "$@"; case $5 in *'$made'*) echo "int wrong = ;" >> "$5";; esac' system
    run "wrong C, $made" 1 "$ONDA" shots
    err "wrong C, $made" "the engine's files in Onda, .onda/build/.made/$made. $of_onda"
    check "wrong C, $made: it is there" grep -q wrong .onda/build/.made/$made
  done
  compiler 'real "$@"; echo "static int nobody_reads_this;" >> "$5"' system
  run "the engine, C that cc finds odd" 0 "$ONDA" shots
  check "that is not for whoever makes the film" is "$(cat "$TMP/err")" "building the film"
  compiler 'real "$@"'
  run "a film in C" 0 "$ONDA" check; out "a film in C" "all is right"
  echo 'int wrong = ;' >> film.c
  run "a mistake in C" 1 "$ONDA" check; err "a mistake in C" "error: expected expression"
  run "explain a film in C" 2 "$ONDA" explain height
}

# ---- the live window ----------------------------------------------------------------------------
play() { # tests/play.sh has all else, and says what the words of the script mean
  local window watch place status
  [ "$(uname)" = Darwin ] || { echo "skipped: onda play needs a Mac"; return; }
  home; quick_cc
  film a
  edit 's/^\(shot .*\) 8s/\1 2s/'
  sed 's|i / 14\.0|i / 14|' film.onda > wrong.txt
  sed 's/^shot "[^"]*"/shot "Another name"/' film.onda > other.txt
  place=film.onda:$(grep -n 'i / 14)' wrong.txt | cut -d: -f1):
  cat > "$TMP/script" <<'X'
until picture
key space
key right 5
until picture
state
do cp wrong.txt film.onda
until built
state
do cp other.txt film.onda
until built
until picture
state
do echo 'let long = shorter' > more.onda
until built
state
do rm more.onda
until built
state
X
  : > "$TMP/log"
  ONDA_PLAY_SCRIPT=$TMP/script ONDA_PLAY_LOG=$TMP/log "$ONDA" play --size 160x90 \
    > "$TMP/out" 2> "$TMP/err" & window=$!
  perl -e 'sleep 200; kill KILL => @ARGV' $window & watch=$!
  wait $window; status=$?
  { kill $watch; wait $watch; } 2> /dev/null
  if grep -qE "graphics chip (cannot draw|for a window)" "$TMP/err"; then
    echo "skipped: onda play, the graphics chip cannot draw here"
    return
  fi
  check "onda play: status" is $status 0
  state() { sed -n "$1s/^.* | at \([0-9]*\) shown \([0-9]*\) pass 4 stops | /\1 \2 /p" "$TMP/out"; }
  check "a picture" is "$(state 1)" "5 5 "
  check "a mistake: the picture stays, and its place and words are there" \
    grep -q "^5 5 $place.* both sides are whole numbers" <(state 2)
  check "the next save" is "$(state 3)" "5 5 "
  check "the next save is shown" grep -q "Another name" <(sed -n 3p "$TMP/out")
  check "a new file counts" grep -q "^5 5 more.onda:1:12: .*called shorter" <(state 4)
  check "a file less" is "$(state 5)" "5 5 "
}

# ---- all of it ----------------------------------------------------------------------------------
group() { # NAME
  TMP=$ALL/$1
  mkdir "$TMP" && : > "$TMP/out" && : > "$TMP/err" || exit 2
  "$1"
  echo "$GOOD $BAD" > "$TMP/count"
}
lane() { # GROUP...: one after the other
  set +m
  for name; do (group "$name") > "$ALL/$name.txt" 2>&1; done
}
[ $# = 0 ] || GROUPS_OF_CHECKS=$*
case " $GROUPS_OF_CHECKS " in *" mistakes "* | *" manual "* | *" hut "* | *" films "* | *" libraries "* | \
  *" once "* | *" numbers "* | *" train "*)
  strict_engine || { echo "language: the engine does not compile" >&2; exit 2; };;
esac
set -m
if [ $# -gt 0 ]; then
  lane "$@" & LANES+=($!)
else
  lane hut seed programs films numbers & LANES+=($!)
  lane manual mistakes said faults train & LANES+=($!)
  lane flow ask libraries once changes play & LANES+=($!)
fi
set +m
wait "${LANES[@]}"
LANES=()
for name in $GROUPS_OF_CHECKS; do
  cat "$ALL/$name.txt"
  read -r good bad < "$ALL/$name/count" ||
    { echo "FAILED: $name did not come to its end"; good=0 bad=1; }
  GOOD=$((GOOD + good)) BAD=$((BAD + bad))
done
echo "$GOOD checks passed, $BAD failed, $((SECONDS - STARTED)) s"
[ $BAD = 0 ] && echo "PASSED" || { echo "FAILED"; exit 1; }
