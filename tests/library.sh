#!/bin/bash
# Tests the libraries: does each folder in library/ still work, and is what its page says still so?
#
#   tests/library.sh                          all of them, what onda new library makes, and all in one film
#   tests/library.sh NAME...                  only these, each by itself
#   tests/library.sh together                 only all of them in one film
#   tests/library.sh --in FOLDER [NAME...]    the same for libraries that lie in another folder
#
# Of each library:
#   form      library.conf says its version and which others it needs, and these are there. GUIDE.md begins
#             with "# NAME: one sentence" and has at most 60 lines. example/ is a film. Nothing else is there
#   first     what onda add prints, the first piece of code in GUIDE.md, goes to the end of a new film as it
#             stands. It is right for onda check. In the middle of its shot at least 2 % of the picture are
#             what stands in its world, not only in a corner, and the camera is not inside something
#   night     the same shot with the look of guide/night.md: what the library draws gets darker, as the land
#             does. If it gives light, GUIDE.md says that it "shines by itself"
#   page      every other piece of Onda in GUIDE.md is right in the film of example/, where it takes the place
#             of what has the same name (behind ```onda body: it stands in the world). All that the library
#             exports is named; the settings in the tables are there, and a number under "without it" is the
#             one in the library. onda explain has a comment to each thing that is exported
#   example   onda check has nothing to say. Without what the library draws, 1 % of its picture at second 1 is
#             another. A picture is byte for byte the same alone, after those before it and after a later one
#   price     what the library draws in that picture has as many triangles as its page says, give or take
#             10 %: under "## What it costs" stands "The example: 31,000 triangles", or a line begins
#             "No triangles"
#   chip      on a Mac: the graphics chip draws the example, and it looks like that of the C engine
# All in one film: a new film with what onda add prints for all of them, and one more shot in which all of
# that stands together; on a Mac the chip draws it. That finds names that clash, and what is too much for
# one film.
# Each two of them in one film, too: only onda check.
#
# ONDA_TEST_JOBS: libraries at a time [4]. Needs bin/onda and bin/onda-language (run make).
# Exit status: 0 all tests passed, 1 some failed, 2 the tests could not run.
set -u
unset ONDA_TEST ONDA_HOME ONDA_COST BLOG CDPATH
HERE=$(cd "$(dirname "$0")" && pwd) || exit 2
REPO=$(dirname "$HERE")
ONDA=$REPO/bin/onda OWN=$REPO/language/own COMPILER=$REPO/bin/onda-language JOBS=${ONDA_TEST_JOBS:-4}
usage() { sed -n '4,7s/^# *//p' "$0" >&2; exit 2; }
FROM=$REPO/library
if [ "${1:-}" = --in ]; then
  [ $# -ge 2 ] && FROM=$(cd "$2" 2> /dev/null && pwd) || usage
  shift 2
fi
case $JOBS in '' | *[!0-9]* | 0*) usage;; esac
for name in "$ONDA" "$COMPILER"; do
  [ -x "$name" ] || { echo "library: there is no $name. Run make" >&2; exit 2; }
done
. "$HERE/chip.sh"
mkdir -p "$REPO/build"
TMP=$(mktemp -d "$REPO/build/library.XXXXXX") && TMP=$(cd "$TMP" && pwd -P) || exit 2
trap 'rm -rf "$TMP"' EXIT
SECONDS=0

mkdir "$TMP/library" # a copy: nothing is written where they lie
for name in "$FROM"/*/; do cp -R "${name%/}" "$TMP/library/"; done 2> /dev/null
ALL=$(ls "$TMP/library")
if [ -z "$ALL" ]; then
  [ "$FROM" != "$REPO/library" ] || { echo "library: skipped, there is no library in $FROM"; exit 0; }
  echo "library: there is no library in $FROM" >&2; exit 2
fi
ONLY=; [ "$*" != together ] || { ONLY=1; shift; }
for name; do
  [ -d "$TMP/library/$name" ] || { echo "library: there is no $name. There are:" $ALL >&2; exit 2; }
done
if [ $# = 0 ] && [ "$FROM" = "$REPO/library" ]; then # the one that onda new library makes
  (cd "$TMP/library" && "$ONDA" new library -n new_library > ../said 2>&1) || { cat "$TMP/said" >&2; exit 2; }
  ALL="$ALL new_library"
fi
NAMES=${*:-$ALL}
[ -z "$ONLY" ] || NAMES=

GOOD=0 BAD=0
pass() { GOOD=$((GOOD + 1)); }
flunk() { # WHAT [FILE]: what the file has is shown
  BAD=$((BAD + 1))
  echo "FAILED: $1"
  [ -z "${2:-}" ] || sed 's/^/    /' "$2" | cut -c1-300 | head -20
}
check() { # WHAT COMMAND...: if it does not end well, what it said is shown
  local what=$1; shift
  if "$@" > said 2>&1 < /dev/null; then pass; else flunk "$what" said; return 1; fi
}
text() { perl "$HERE/library.pl" "$@"; }

# ---- films --------------------------------------------------------------------------------------
STRICT=$(cat "$HERE/strict.flags") W=320 H=180
build_engine() { # once for all films
  local file pid pids=
  engine_from_onda "$REPO/engine" "$TMP/engine" "$COMPILER" || return
  for file in "$REPO"/engine/*.c; do
    cc -std=gnu11 $STRICT ${ENGINE_FLAGS[@]+"${ENGINE_FLAGS[@]}"} -c "$file" \
      -o "$TMP/engine/$(basename "$file" .c).o" & pids="$pids $!"
  done
  for pid in $pids; do wait $pid || return; done
}
right() { (cd "$1" && "$ONDA" check); }
build() { # FOLDER PROGRAM: PROGRAM.d is what the compiler makes of the .onda files there
  # -O0: the engine does nearly all the work, so a film that is compiled quickly draws as fast
  mkdir -p "$2.d" && (cd "$1" && "$COMPILER" film --rate 24 "$OWN" "$2.d" *.onda) &&
    cc -std=gnu11 $STRICT -O0 -w -I "$REPO/engine" -I "$OWN" "$2.d/film.c" "$TMP"/engine/*.o -o "$2" -lm
}
picture() { # FILE PROGRAM ARGUMENT...: the last one of those that it draws
  local file=$1 program=$2; shift 2
  "$program" $W $H 4 "$@" > "$file.all" && tail -c $((W * H * 3)) "$file.all" > "$file" &&
    test "$(wc -c < "$file")" -eq $((W * H * 3))
}
drawn_at() { # FOLDER: how large onda draws this film: sets WIDE and HIGH
  local size
  size=$(sed -n 's/^size *= *\([^ #]*\).*/\1/p' "$1/onda.conf" 2> /dev/null)
  case $size in
    480p) WIDE=854 HIGH=480;; 1080p) WIDE=1920 HIGH=1080;; 4k) WIDE=3840 HIGH=2160;;
    *x*) WIDE=${size%x*} HIGH=${size#*x};; *) WIDE=1280 HIGH=720;;
  esac
  ! grep -q '^quality *= *draft' "$1/onda.conf" 2> /dev/null || return 0
  WIDE=$(((WIDE * 4 / 3 + 1) / 2 * 2)) HIGH=$(((HIGH * 4 / 3 + 1) / 2 * 2))
}
triangles() { # PROGRAM FRAME
  ONDA_COST=cost "$1" $WIDE $HIGH 1 $2 $(($2 + 1)) > /dev/null && cut -d' ' -f1 cost
}
new_film() { # NAME LIBRARY...: a new film with what onda add prints for them at its end
  local film=$1 name; shift
  cp -R "$TMP/new" "$film" && : > "$film.first" || return
  for name; do
    (cd "$film" && "$ONDA" add "$TMP/library/$name") > added 2>&1 || { cat added; return 1; }
    grep -q '^use it:$' added ||
      { echo "$name: the first code in GUIDE.md has to be there, with the line: use $name"; return 1; }
    sed -nE '/^use it:$/,/^(example|how): /p' added | sed '1d;$d' >> "$film.first"
  done
  cat "$film.first" >> "$film/film.onda"
}

# ---- one library: each part runs in the folder $TMP/work/NAME ------------------------------------
form() { # fails if there is nothing to go on with
  local other file name
  check "library.conf has a line: version = 1" grep -qE '^version *= *[1-9][0-9]* *(#|$)' "$LIB/library.conf"
  for other in $(sed -n 's/#.*//; s/^needs *= *//p' "$LIB/library.conf" 2> /dev/null); do
    check "library.conf: it needs $other, and there is none" test -d "$TMP/library/$other"
  done
  for file in "$LIB"/*; do
    name=$(basename "$file")
    case $name in
      *.onda | library.conf | GUIDE.md | example) ;; *) flunk "$name does not belong into a library";;
    esac
  done
  for name in GUIDE.md example/onda.conf; do
    [ -f "$LIB/$name" ] || { flunk "there is no $name"; return 1; }
  done
  head -1 "$LIB/GUIDE.md" > head
  check "GUIDE.md begins with: # $NAME: one sentence" grep -qE "^# $NAME: .{10}" head
  check "GUIDE.md has at most 60 lines" test "$(wc -l < "$LIB/GUIDE.md")" -le 60
  check "example/ is a film" grep -qE '^film ' "$LIB"/example/*.onda
}
first() { # the last shot of both films is the one before it once more, by night
  local shot differ centre one dark land light why
  check "onda add" new_film hut $NAME || return
  check "what onda add prints is not right at the end of a new film" right hut || return
  cp -R hut bare && cp hut.first bare.first || return
  text empty bare.first bare/library/*/*.onda
  cat "$TMP/new/film.onda" bare.first > bare/film.onda
  text by_night "$TMP/night" hut/film.onda bare/film.onda
  check "a new film with it becomes a program" build hut "$PWD/hut.film" &&
    check "the same without what is in its world becomes a program" build bare "$PWD/bare.film" || return
  shot=$(($(./hut.film $W $H 4 -n | wc -l) - 1))
  check "a picture" picture a ./hut.film -s $shot:.5 &&
    check "a picture without what is in its world" picture b ./bare.film -s $shot:.5 &&
    check "a picture by night" picture c ./hut.film -s $((shot + 1)):.5 &&
    check "a picture by night without what is in its world" picture d ./bare.film -s $((shot + 1)):.5 ||
    return
  read -r differ centre one < <(text seen $W $H a b)
  why="what onda add prints, in the middle of its shot:"
  check "$why only $(share $differ) % of the picture are what stands in its world" test "$differ" -ge 20
  [ "$differ" -lt 20 ] || check "$why what stands in its world is in a corner" test "$centre" -ge 10
  # 8 to 12 % where the camera stands well, 38 to 83 % inside the hut
  check "$why the camera is inside something, $(share $one) % of the picture have one colour" \
    test "$one" -le 250
  # what takes its colours from the look has 29 to 54 % of its light then, what does not 91 %
  read -r dark land light < <(text dark $W $H a b c d)
  [ "$dark" -le 700 ] || [ "$light" -le 1000 ] ||
    tr -s ' \n' ' ' < "$LIB/GUIDE.md" | grep -qE 'shines? by itself' ||
    { flunk "$why by night it has $(share $dark) % of its light by day, the land $(share $land) %"
      echo "    If it gives light, write into GUIDE.md that it shines by itself. If not, make its colours of"
      echo "    look.sky or look.haze: look.sun alone, or a fixed rgb(), is as light by night as by day"; }
}
share() { echo "$(($1 / 10)).$(($1 % 10))"; }
page() {
  local guide=$LIB/GUIDE.md number kind name
  awk '/^```/ { is_open = !is_open; k += is_open }
       is_open && sub(/^```onda */, "") { print k, $0 }' "$guide" > pieces
  while read -r number kind; do
    [ "$number" != 1 ] || continue                     # onda add prints that one
    awk -v n="$number" '/^```/ { is_open = !is_open; k += is_open; next } is_open && k == n' "$guide" > piece
    head -1 piece > head
    [ "$kind" != body ] || { { echo "world {"; cat piece; echo "}"; } > body && mv body piece; }
    rm -rf page && mkdir page && ln -s "$TMP/library" page/library && cp "$LIB/example/onda.conf" page &&
      text within piece "$LIB"/example/*.onda > page/film.onda
    check "GUIDE.md, piece $number of code, which begins with: $(cat head)" right page
  done < pieces
  while read -r kind name _; do
    case $kind in struct | enum) continue;; esac       # seldom written in a film
    check "GUIDE.md does not name what the library exports: $kind $name" grep -qw -- "$name" "$guide"
  done < heads
  text settings "$guide" heads > wrong 2>&1
  if [ -s wrong ]; then flunk "the tables of GUIDE.md" wrong; else pass; fi
  (cd "$LIB/example" && "$ONDA" explain $NAME) > told 2>&1
  awk 'BEGIN { RS = "" } NR > 1 && !/\/\// { sub(/\n.*/, ""); print }' told > wrong
  if ! grep -q '^// ' told; then flunk "onda explain $NAME does not say what it exports" told
  elif [ -s wrong ]; then flunk "there is no comment line above what it exports" wrong
  else pass; fi
}
example() {
  local folder=$LIB/example part end rate differ least with none said
  check "example/: onda check" right "$folder"
  check "example/ becomes a program" build "$folder" "$PWD/film" || return
  read -r _ end rate _ < <(./film $W $H 4 -n)
  check "example/: its first shot is longer than two seconds" test "${end:-0}" -gt $((2 * rate)) || return
  check "a picture" picture a ./film $rate $((rate + 1)) || return
  check "a picture after others" picture b ./film $((rate - 3)) $((rate + 1))
  check "a picture is not the same alone and after the ones before it" cmp a b
  check "a picture" picture b ./film -s 1:.4
  check "a picture after a later one" picture c ./film -s 1:.9 1:.4
  check "a picture is not the same alone and after a later one" cmp b c

  mkdir mute && ln -s "$TMP"/library/* mute/ && rm "mute/$NAME" && cp -R "$LIB" mute/ || return
  part=$(text mute mute/$NAME/*.onda) least=10
  case $part in neither) return;; gives) least=2;; esac
  check "example/ without the library's part becomes a program" \
    build mute/$NAME/example "$PWD/mute.film" || return
  # if a film cannot go on without what the library gives, that is a difference, too
  if picture b ./mute.film $rate $((rate + 1)) 2> /dev/null; then
    read -r differ _ < <(text seen $W $H a b)
    check "one hardly sees it in its example: at second 1 only $(share $differ) % of the picture" \
      test "$differ" -ge $least
  fi
  [ "$part" = draws ] || return
  drawn_at "$folder"
  with=$(triangles ./film $rate) none=$(triangles ./mute.film $rate)
  with=$((with - none))
  said=$(awk '/^## What it costs/ {on = 1; next} /^## / {on = 0} on' "$LIB/GUIDE.md" |
    sed -nE 's/.*The example: *([0-9,]+) triangles.*/\1/p; s/^No triangles.*/0/p' | head -1 | tr -d ,)
  if [ -n "$said" ]; then
    check "its example costs $with triangles, and GUIDE.md says $said. Write $(rounded $with)" \
      test $((10 * (with > said ? with - said : said - with))) -le $said
  elif [ $with = 0 ]; then flunk "GUIDE.md has under \"## What it costs\" no line that begins: No triangles"
  else flunk "GUIDE.md has under \"## What it costs\" no: The example: $(rounded $with) triangles"; fi
}
chip() { # NAME FOLDER ARGUMENT...: the picture of the film there that these ask for
  local name=$1 folder=$2 why; shift 2
  [ -z "$NO_CHIP" ] || return
  check "the graphics chip cannot draw $name" \
    chip_film "$PWD/both" "$REPO/engine" "$TMP/chip" "$folder" || return
  why=$(chip_missing ./both)
  [ -z "$why" ] || { echo "$why" > "$TMP/no-chip"; return; }
  check "the graphics chip cannot draw $name" ./both -chip -check || return
  ./both -chip 640 360 4 "$@" > a 2> said && ./both 640 360 4 "$@" > b 2>> said ||
    { flunk "the graphics chip: a picture of $name" said; return; }
  check "$name looks otherwise on the graphics chip" "$TMP/lookcmp" -limits "$FRAME" 640 360 b a
}
rounded() { # up, to two figures: 31,000
  awk -v n="$1" 'BEGIN { for (k = 1; n / k > 99; k *= 10); s = sprintf("%d", int((n + k - 1) / k) * k)
    while (match(s, /[0-9][0-9][0-9][0-9]($|,)/)) s = substr(s, 1, RSTART) "," substr(s, RSTART + 1)
    print s }'
}
library() { # NAME
  NAME=$1 LIB=$TMP/library/$1
  mkdir -p "$TMP/work/$1" && cd "$TMP/work/$1" || return
  text heads "$LIB"/*.onda > heads
  ! form || { first; page; example; [ ! -x film ] || chip example/ "$LIB/example" -s 1:.4; }
  echo "$GOOD $BAD" > count
}

# ---- all in one film ----------------------------------------------------------------------------
pairs() { # the film has all of them beside it
  local one two bad=0
  mkdir two && cp "$TMP/new/onda.conf" two && cp -R film/library two/ || return
  for one in $ALL; do
    for two in $ALL; do
      [[ $one < $two ]] || continue
      { printf 'use %s\nuse %s\n' $one $two; cat "$TMP/new/film.onda"; } > two/film.onda
      (cd two && "$COMPILER" check --rate 24 "$OWN" film.onda) > said 2>&1 ||
        { flunk "$one and $two in one film" said; bad=1; }
    done
  done
  [ $bad != 0 ] || pass
}
one_film() {
  local shots i at=
  mkdir -p "$TMP/work/-one" && cd "$TMP/work/-one" || return
  if check "all in one film: onda add" new_film film $ALL && check "all in one film: onda check" right film &&
    check "all in one film: it becomes a program" build film "$PWD/one"; then
    shots=$(./one $W $H 4 -n | wc -l)
    for ((i = 1; i <= shots; i++)); do at="$at $i:.5"; done
    check "all in one film: a picture of each shot" picture a ./one -s $at
    pairs
    text together film.first >> film/film.onda
    check "all together in one shot: onda check" right film &&
      check "all together in one shot: it becomes a program" build film "$PWD/one" &&
      check "all together in one shot: a picture" picture a ./one -s $((shots + 1)):.5 &&
      chip "all together in one shot" "$PWD/film" -s $((shots + 1)):.5
  fi
  echo "$GOOD $BAD" > count
}

# ---- go -----------------------------------------------------------------------------------------
build_engine || { echo "library: the engine does not become a program" >&2; exit 2; }
(cd "$TMP" && "$ONDA" new workspace -n new --language onda) > "$TMP/said" 2>&1 ||
  { cat "$TMP/said" >&2; exit 2; }
sed -n '/^look night {/,/^}/p' "$REPO/guide/night.md" > "$TMP/night"
[ -s "$TMP/night" ] || { echo "library: there is no look night in guide/night.md" >&2; exit 2; }
NO_CHIP=$(chip_missing)
if [ -z "$NO_CHIP" ]; then
  FRAME=$(sed -n 's/^FRAME=//p' "$HERE/look.sh") # what two good drawings may differ by
  cc -O2 "$HERE/lookcmp.c" -o "$TMP/lookcmp" -lm && chip_tool && chip_engine "$REPO/engine" "$TMP/chip" ||
    { echo "library: the engine for the graphics chip does not become a program" >&2; exit 2; }
fi
turn() { while [ "$(jobs -rp | wc -l)" -ge "$JOBS" ]; do sleep .2; done; }
RUN=$NAMES
[ $# != 0 ] || RUN="-one $NAMES"
for name in $RUN; do
  turn
  mkdir -p "$TMP/work/$name"
  (if [ $name = -one ]; then one_film; else library $name; fi) > "$TMP/work/$name.found" 2>&1 &
done
wait
for name in $RUN; do
  of="$name: "; [ $name != -one ] || of=
  sed "s/^FAILED: /&$of/" "$TMP/work/$name.found"
  read -r good bad 2> /dev/null < "$TMP/work/$name/count" ||
    { good=0 bad=1; echo "FAILED: ${name#-}: its tests broke off"; }
  GOOD=$((GOOD + good)) BAD=$((BAD + bad))
done
[ ! -f "$TMP/no-chip" ] || NO_CHIP=$(cat "$TMP/no-chip")
[ -z "$NO_CHIP" ] || echo "skipped: the graphics chip, $NO_CHIP"
echo "library: $(wc -w <<< "$NAMES" | tr -d ' ') libraries, $GOOD checks passed, $BAD failed, $SECONDS s"
[ $BAD = 0 ] && echo PASSED || { echo FAILED; exit 1; }
