#!/bin/bash
# Tests the bridge (cli/bridge.c, metal.c, ctext.c): takes the functions that draw out of the engine
# and out of whole films, and asks C and the graphics chip the same questions in the middle of a
# frame. The hand-written text around them is tests/bridge/probe.metal, not engine/chip.metal.
#
#   tests/bridge.sh [-v] [FILM_FOLDER SHOT:SHARE...]     -v prints how many answers differ;
#                                                        with a folder: only that film
# Exit status: 0 passed, or this machine has no graphics chip; 1 failed; 2 could not run.
set -u
HERE=$(cd "$(dirname "$0")" && pwd) || exit 2
REPO=$(dirname "$HERE")
SHOW=0
[ "${1:-}" = -v ] && { SHOW=1; shift; }
[ "$(uname)" = Darwin ] || { echo "bridge: skipped, there is no Metal here"; exit 0; }
mkdir -p "$REPO/build"
TMP=$(mktemp -d "$REPO/build/bridge.XXXXXX") || exit 2
trap 'rm -rf "$TMP"' EXIT
STARTED=$SECONDS
# The two sides round differently, so near the edge of a colour a few answers are another colour.
# The most that may differ: 1 in LIMIT. A wrong translation changes far more.
LIMIT=200

GOOD=0 BAD=0
pass() { GOOD=$((GOOD + 1)); }
flunk() { BAD=$((BAD + 1)); echo "FAILED: $1"; }

# ---- building ----
FLAGS="-std=gnu11 -O2 -Wall"
ENGINE=$TMP/engine
mkdir -p "$ENGINE/parts"
. "$HERE/chip.sh" # a film's files are compiled as onda does it
cp -R "$REPO"/engine/*.{c,h,onda} "$REPO/engine/both" "$HERE"/bridge/sides.[ch] "$ENGINE/" &&
  sed '/^#pragma onda types/,$d; 1,/^using namespace/d' "$REPO/engine/chip.metal" > "$TMP/maths" &&
  sed -e "/^#pragma onda maths/r $TMP/maths" -e '/^#pragma onda maths/d' "$HERE/bridge/probe.metal" \
    > "$ENGINE/chip.metal" &&
  mv "$ENGINE"/{marker,shadowed,camera}.c "$ENGINE/parts/" || exit 2
{
  engine_from_onda "$ENGINE" "$TMP/from_onda" "$REPO/bin/onda-language" &&
    cc $FLAGS -Wextra "$HERE/bridge/pull.c" $(ls "$REPO"/cli/*.c | grep -v /onda.c) -o "$TMP/pull" &&
    for file in "$ENGINE"/*.c; do
      cc $FLAGS -I "$ENGINE" "${ENGINE_FLAGS[@]}" -c "$file" -o "$file.o" || exit 2
    done &&
    cc -std=gnu11 -O1 -Wall -fobjc-arc "$HERE/bridge/maths.m" -o "$TMP/ask_maths" \
      -framework Foundation -framework Metal &&
    cc $FLAGS -fobjc-arc -I "$ENGINE" -c "$HERE/bridge/host.m" -o "$TMP/host.o"
} || { echo "bridge: the build failed" >&2; exit 2; }

film() { # NAME FOLDER: makes $TMP/NAME
  local why file
  why=$(cd "$2" && "$TMP/pull" "$ENGINE" "$TMP/$1.metal" "$TMP/$1.glue.c" *.c) ||
    { flunk "$1: refused: $why"; return 1; }
  mkdir "$TMP/$1.objects" && for file in "$2"/*.c; do
    chip_film_file "$TMP/$1" "$file" "$TMP/$1.objects/$(basename "$file").o" $FLAGS -I "$ENGINE" || break
  done && join "$1" "$TMP/$1.glue.c" "$TMP/$1.objects" || { flunk "$1: does not compile"; return 1; }
}
join() { # NAME GLUE FOLDER_OF_THE_FILM: makes $TMP/NAME
  cc $FLAGS -I "$ENGINE" "$2" "$3"/*.o "$ENGINE"/*.o "$TMP/host.o" -o "$TMP/$1" -lm \
    -framework Foundation -framework Metal
}
ask() { # NAME SHOT:SHARE...: compares every question of these moments
  local name=$1 status; shift
  "$TMP/$name" 320 180 4 -s "$@" 2> "$TMP/said" > /dev/null; status=$?
  [ $status = 77 ] && { echo "bridge: skipped, there is no graphics chip"; exit 0; }
  [ $status = 0 ] || { flunk "$name: $(head -c 3000 "$TMP/said")"; return 1; }
  [ $SHOW = 0 ] || { echo "== $name"; column -t -s $'\t' "$TMP/said"; }
}
compare() { # NAME SHOT:SHARE...
  local shot question differing asked
  ask "$@" || return
  grep -q $'\t' "$TMP/said" || flunk "$1: nothing was asked"
  while IFS=$'\t' read -r shot question differing asked; do
    case $shot in '#'*) continue;; esac
    if [ $((differing * LIMIT)) -le "$asked" ]; then pass
    else flunk "$1, $shot, $question: $differing of $asked answers differ"; fi
  done < "$TMP/said"
}

if [ $# -gt 0 ]; then
  folder=$1; shift
  export BRIDGE_STANDING=1
  film given "$folder" && compare given "$@"
else
  # ---- the maths functions with the numbers that are hard ----
  "$TMP/ask_maths" "$REPO/engine/chip.metal" "$HERE/bridge/maths.h" > "$TMP/said" 2>&1; status=$?
  [ $status = 77 ] && { echo "bridge: skipped, there is no graphics chip"; exit 0; }
  if [ $status = 0 ]; then
    while IFS=$'\t' read -r name wrong asked; do
      case $name in '#'*) continue;; esac
      if [ "$wrong" = 0 ]; then pass
      else flunk "$name: $wrong of $asked answers are wrong, as $(grep -m 3 "^#   $name(" "$TMP/said" | cut -c5- | paste -sd ";" -)"; fi
    done < "$TMP/said"
  else flunk "the maths functions: $(head -c 3000 "$TMP/said")"; fi

  # ---- whole films ----
  mkdir "$TMP/starter" "$TMP/checks.d" "$TMP/stacked.d"
  cp "$REPO/templates/film.c" "$TMP/starter/"
  cp "$HERE/films/checks.c" "$HERE/films/plain.h" "$TMP/checks.d/"
  cp "$HERE/films/stacked.c" "$HERE/films/plain.h" "$TMP/stacked.d/"
  # night with its headlight, the avalanche, from the train, inside the tunnel, by day
  film train "$REPO/workspaces/sierra-night-train" && compare train 1:.5 7:.5 11:.5 16:.5 19:.5
  film hut "$TMP/starter" && compare hut 1:.4
  film checks "$TMP/checks.d" && compare checks 100:.5 18:.5 20:.5 23:.5
  # things in several layers: two walls 4 km away, veil, land with haze
  film stacked "$TMP/stacked.d" && compare stacked 2:.5 7:.5 19:.5
  # Its paint_sums asks 270 questions one after the other: a single wrong one is 74 of 20000 answers.
  film odd "$HERE/bridge/film" && LIMIT=2000 compare odd 1:.4
  # 1,920 questions about whole numbers, about 10 answers each. All must be right.
  film edges "$HERE/bridge/edges" && LIMIT=20001 compare edges 1:.4
  # structs that point at their own kind, and types that are a list or a pointer by their name
  film kin "$HERE/bridge/kin" && LIMIT=20001 compare kin 1:.4
  # Only a film with much to paint gets real calls. A test can ask for them everywhere: Metal's
  # compiler has to get those right as well.
  has_calls() { grep -q '^// real calls: .*level_' "$TMP/$1.metal" && grep -q noinline "$TMP/$1.metal"; }
  paint_is_call() { grep -q '^// real calls: .*film_paint$' "$TMP/$1.metal" && grep -q 'noinline.* film_paint(' "$TMP/$1.metal"; }
  engine_calls() { # NAME: the engine's functions that are real calls; the line above says whose one is
    local files
    files=$(cd "$ENGINE" && echo *.[ch] $(cd parts && echo *.c)) # and what is made of both/*.onda:
    awk -v files=" $files both-onda.c onda-run.h " '
      /^#line/ {split($0, part, /[":]/); whose = part[2]; name = part[3]}
      /noinline/ && !/ film_paint\(/ && index(files, " " whose " ") {printf "%s", name}' "$TMP/$1.metal"
  }
  film calls "$HERE/bridge/calls" && LIMIT=20001 compare calls 1:.4
  has_calls calls && pass || flunk "the large film has no real calls"
  paint_is_call calls && pass || flunk "film_paint is no real call in the large film"
  CALLS=99999999 film uncalled "$HERE/bridge/calls"; has_calls uncalled && flunk "a film without real calls seems to have some" || pass
  for name in train hut checks odd edges; do
    grep -q -e noinline -e '^// real calls' "$TMP/$name.metal" && flunk "$name is small and has real calls" || pass
  done
  CALLS=0 film odd_calls "$HERE/bridge/film" && LIMIT=2000 compare odd_calls 1:.4
  CALLS=0 film edge_calls "$HERE/bridge/edges" && LIMIT=20001 compare edge_calls 1:.4
  paint_is_call odd_calls && pass || flunk "film_paint is no real call where all are to be"
  for name in calls odd_calls edge_calls; do
    [ -z "$(engine_calls $name)" ] && pass || flunk "$name: functions of the engine are real calls:$(engine_calls $name)"
  done
  # Metal reads such a table wrongly only at times, so the answers alone do not show it.
  for table in outer bytes; do
    if grep -qE "the[0-9]+_$table\[onda[0-9]+_count_" "$TMP/odd.metal"; then pass
    else flunk "$table, a table of small numbers, stands in the chip's own text"; fi
  done

  # As onda builds it, the linker optimises the film once more. It must not lose the variables that
  # only the chip's part reads by their names.
  if chip_engine "$REPO/engine" "$TMP/release" 2> "$TMP/said" &&
    chip_film "$TMP/linked" "$REPO/engine" "$TMP/release" "$HERE/bridge/film" 2>> "$TMP/said" >&2 &&
    "$TMP/linked" -chip -check 2>> "$TMP/said"; then pass
  else flunk "the odd film as onda builds it: $(head -c 1000 "$TMP/said")"; fi

  # ---- does this notice anything? ----
  sed 's/^    "struct FilmState {\\n"$/&\n    "char gap;\\n"/' "$TMP/odd.glue.c" > "$TMP/gap.c"
  if cmp -s "$TMP/odd.glue.c" "$TMP/gap.c"; then flunk "the glue has no struct FilmState"
  elif join gap "$TMP/gap.c" "$TMP/odd.objects" &&
    ! "$TMP/gap" 320 180 4 -s 1:.4 2> "$TMP/said" > /dev/null &&
    grep -q "does not lie in the same place in C and on the graphics chip" "$TMP/said"; then pass
  else flunk "variables in another place than in C are not noticed"; fi
  BRIDGE_SPOIL=1 ask train 2:.5 &&
    if awk -F'\t' -v limit=$LIMIT '$3 * limit > $4 { n++ } END { exit n < 2 }' "$TMP/said"; then pass
    else flunk "a wrong state of the film is not noticed"; fi

  # ---- a film may use any word ----
  # Every word in what the bridge writes, taken from its texts of now, becomes the name of a table,
  # a variable, a type ... of a film. Which words C does not allow there, cc says, and nm names the
  # functions that the program is made of. For all others the chip has to agree with C, or the
  # bridge has to refuse the word, which it does for a handful.
  cat "$TMP/odd.metal" "$TMP/odd.glue.c" "$TMP/odd.metal.d"/*.c | grep -oE '[A-Za-z_][A-Za-z0-9_]*' |
    sed 'p; s/^_*//' | grep . | sort -u > "$TMP/words"
  nm -j "$ENGINE"/*.o "$TMP/host.o" | sed 's/^_//' | sort -u > "$TMP/linked_words"
  every_word() { # KIND: says "refused N" or what is wrong
    local here=$TMP/words.$1 n=0 left why
    mkdir "$here" "$here/film" "$here/objects" || return
    write() { awk -v kind="$1" -v top="$here/film/top.h" ${2:-} -f "$HERE/bridge/names.awk" "$here/words"; }
    { echo; if [ "$1" = global ]; then comm -23 "$TMP/words" "$TMP/linked_words"
      else cat "$TMP/words"; fi; } > "$here/words"
    while write "$1" "-v check=1" > "$here/film/film.c"
          ! cc -std=gnu11 -w -ferror-limit=0 -fsyntax-only -I "$ENGINE" "$here/film/film.c" 2> "$here/said"; do
      left=$(wc -l < "$here/words")
      without "$here" $(sed -nE 's/^.*film\.c:([0-9]+):[0-9]+: (fatal )?error.*/\1/p' "$here/said" |
        awk -v n="$left" '$1 <= n')
      [ "$(wc -l < "$here/words")" -lt "$left" ] || { echo "cc: $(head -c 300 "$here/said")"; return; }
    done
    while write "$1" > "$here/film/film.c"
          ! why=$(cd "$here/film" && "$TMP/pull" "$ENGINE" "$here/text.metal" "$here/text.glue.c" film.c); do
      left=${why#film.c:} left=${left%%:*} n=$((n + 1))
      case $left in ''|*[!0-9]*) echo "refused: $why"; return;; esac
      [ $n -lt 20 ] && [ "$left" -le "$(wc -l < "$here/words")" ] || { echo "refused: $why"; return; }
      without "$here" "$left"
    done
    chip_film_file "$here/text" "$here/film/film.c" "$here/objects/film.o" -w $FLAGS -w -I "$ENGINE" &&
      join "words.$1/film.made" "$here/text.glue.c" "$here/objects" || { echo "does not compile"; return; }
    "$here/film.made" 320 180 4 -s 1:.5 2> "$here/said" > /dev/null ||
      { echo "$(head -c 500 "$here/said")"; return; }
    grep -qE $'^one\tpaint ground\t0\t[1-9]' "$here/said" || { grep -m1 paint "$here/said"; return; }
    echo "refused $n of $(wc -l < "$here/words")"
  }
  without() { # FOLDER LINE...: takes these words out
    local here=$1; shift
    printf '%s\n' "$@" | awk 'NR == FNR { bad[$1] = 1; next } !(FNR in bad)' - "$here/words" > "$here/left" &&
      mv "$here/left" "$here/words"
  }
  [ "$(wc -l < "$TMP/words")" -gt 500 ] || flunk "hardly a word is found in what the bridge writes"
  running=0
  for kind in table inner value global type struct function enum field parameter local; do
    every_word $kind > "$TMP/$kind.answer" 2>&1 &
    running=$((running + 1)); [ $((running % 4)) = 0 ] && wait
  done
  wait
  for kind in table inner value global type struct function enum field parameter local; do
    [ $SHOW = 0 ] || echo "== every word as a $kind: $(cat "$TMP/$kind.answer")"
    case $(cat "$TMP/$kind.answer") in
      "refused "[0-9]*) pass;;
      *) flunk "a $kind with a name from the bridge's texts: $(head -c 600 "$TMP/$kind.answer")";;
    esac
  done

  # ---- what only Metal's compiler can refuse ----
  chip_refuses() { # NAME WORDS TOP BODY, as refuses() below; the plain words come first
    local said
    rm -rf "$TMP/late.film" "$TMP/late.d"; mkdir "$TMP/late.film"
    awk -v top="$3" -v body="$4" '/TOP$/ { print top; next } /BODY$/ { print body; next } { print }' \
      "$HERE/bridge/refused.c" > "$TMP/late.film/film.c"
    CHIP_FLAGS="$CHIP_FLAGS -Wno-pointer-sign" \
      chip_film "$TMP/late" "$REPO/engine" "$TMP/release" "$TMP/late.film" 2> "$TMP/said" >&2 ||
      { flunk "$1: does not compile: $(head -c 500 "$TMP/said")"; return; }
    said=$("$TMP/late" -chip -check 2>&1)
    [ $? = 1 ] && case $said in "film: $2"*) pass; return;; esac
    flunk "$1: \"$(echo "$said" | head -c 300)\", expected \"$2\""
  }
  chip_refuses "a pointer to numbers of another sign" "film.c:10: in paint the pointer p points at another type than it says" \
    "" "int a[2] = {-5, 7}; const unsigned *p = a; c.x = p[0] / 2;"
  chip_refuses "one in a loop" "film.c:10: in paint the pointer p points at another type than it says" \
    "" "int a[2] = {-5, 7}; for (const unsigned *p = a; p < (0 ? p : p + 1); p++) c.x = *p / 2;"
  chip_refuses "one as a parameter" "film.c:7: in part the parameter p points at another type than it says" \
    "static int part(const unsigned char *p) { return p[0] / 2; }" "signed char a[2] = {-5}; c.x = part(a);"
  chip_refuses "one as a result" "film.c:7: in part what it gives back points at another type than it says" \
    "static const int a[2] = {-5, 7}; static const unsigned *part(int k) { return a + k; }" "c.x = *part(0) / 2;"
  chip_refuses "an enum beyond an int" "film.c:10: the enum with LOW has a number that no int can be" \
    "" "enum { LOW = 1, TOP = 1ll << 40 }; c.x = LOW - 2 < 0;"

  # ---- films the chip cannot draw ----
  # The bridge asks cc whether a film is C at all. For this cc everything is, so that a text gets
  # past that question to what is tried here.
  mkdir "$TMP/open"
  printf '#!/bin/sh\ncase " $* " in *" -fsyntax-only "*) exit 0;; esac\nexec "%s" "$@"\n' "$(command -v cc)" > "$TMP/open/cc"
  chmod +x "$TMP/open/cc"
  refuses() { # NAME WORDS TOP BODY: BODY stands in the paint function, TOP before it
    local said
    mkdir -p "$TMP/no"
    awk -v top="$3" -v body="$4" '/TOP$/ { print top; next } /BODY$/ { print body; next } { print }' \
      "$HERE/bridge/refused.c" > "$TMP/no/film.c"
    cc -std=gnu11 -w -fsyntax-only -I "$REPO/engine" "$TMP/no/film.c" || { flunk "$1: is not C"; return; }
    said=$(cd "$TMP/no" && PATH=$TMP/open:$PATH "$TMP/pull" "$ENGINE" "$TMP/no.metal" "$TMP/no.c" film.c)
    [ $? = 1 ] && case $said in *"$2"*) pass; return;; esac
    flunk "$1: \"$said\", expected \"$2\""
  }
  refuses "a static variable in a function" "film.c:10: paint keeps the static variable n from one call" \
    "" "static int n; n++;"
  refuses "a static variable of the file that is written" "film.c:10: paint changes count" \
    "static int count;" "count++;"
  refuses "printf" "film.c:10: paint uses printf, which the graphics chip does not have" \
    "" 'printf("%d", s->tone);'
  refuses "printf in a helper" "film.c:7: help uses printf, which the graphics chip does not have; paint needs help (film.c:10)" \
    'static void help(void) { printf("x"); }' "help();"
  refuses "a call through a field" "film.c:10: paint calls through scene" "" "if (f->n < 0) f->shot->scene(0);"
  refuses "a call through a local pointer" "film.c:10: paint has a pointer to a function, g" "" \
    "float (*g)(float) = sinf; c.x = g(1);"
  refuses "a list of functions" "holds a pointer to a function" \
    "static float one(float x) { return x; } static float (*const all[1])(float) = {one};" "c.x = all[0](1);"
  refuses "a name nobody defines" "film.c:10: paint uses nowhere, which is declared but not defined anywhere" \
    "float nowhere(float x);" "c.x = nowhere(1);"
  refuses "writing the state" "film.c:10: paint changes total" "int total;" "total++;"
  refuses "writing a part of the state" "film.c:10: paint changes list" "V list[3];" "list[1].x = 2;"
  refuses "a pointer in the state" "film.c:10: paint uses the variable way, a pointer" "const V *way;" "c = *way;"
  refuses "a pointer deeper in the state" "film.c:10: paint follows the pointer to in there" \
    "struct { const V *to; } there;" "c = *there.to;"
  refuses "a double in the state" "has a double in it" "struct { double d; } big;" "c.x = big.d;"
  # what would lie in another place on the chip
  ELSEWHERE="the graphics chip would look for the film's variables in the wrong places"
  refuses "_Alignas" "film.c:10: paint uses al, which has _Alignas in it (film.c:7): $ELSEWHERE" \
    "_Alignas(16) float al[3];" "c.x = al[2];"
  refuses "an aligned field" "uses al, which has _Alignas in it (film.c:7)" \
    "struct { char a; _Alignas(16) float b; } al;" "c.x = al.b;"
  refuses "a packed type" "film.c:10: paint uses pk, which has packed in it (film.c:7): $ELSEWHERE" \
    "typedef struct __attribute__((unused, packed)) { char k; float v; } Pk; Pk pk[3];" "c.x = pk[1].v;"
  refuses "a packed type, said behind it" "uses pk, which has __packed__ in it (film.c:7)" \
    "struct Pk { char k; float v; } __attribute__((__packed__)); struct Pk pk[3];" "c.x = pk[1].v;"
  refuses "a packed field" "uses pk, which has packed in it (film.c:7)" \
    "struct { char k; float v __attribute__((packed)); } pk;" "c.x = pk.v;"
  refuses "an aligned type" "uses al, which has aligned in it (film.c:7)" \
    "typedef struct { float v; } __attribute__((aligned(16))) Al; typedef struct { Al a[2]; } In; In al;" \
    "c.x = al.a[1].v;"
  refuses "an aligned variable" "uses al, which has aligned in it (film.c:7)" \
    "static void other(void) {} float a = 1, al __attribute__((aligned(16)));" "c.x = al;"
  refuses "[[gnu::packed]]" "uses pk, which has packed in it (film.c:7)" \
    "struct [[gnu::packed]] Pk { char k; float v; }; struct Pk pk;" "c.x = pk.v;"
  refuses "an enum of another size" "film.c:7: small uses enum Small, whose names are not known" \
    "enum Small : uint8_t { NO, YES }; enum Small small;" "c.x = small;"
  refuses "#pragma pack" "uses pk, which has #pragma pack in it (film.c:8)" \
    '#pragma pack(push, 1)\ntypedef struct { char k; float v; } Pk; Pk pk[3];\n#pragma pack(pop)' \
    "c.x = pk[1].v;"
  refuses "a type of several numbers" "film.c:7: Four has vector_size, which Metal does not know" \
    "typedef float Four __attribute__((vector_size(16)));" "Four four = {1, 2}; c.x = four[1];"

  # what would be another number on the chip
  refuses "a double" "film.c:10: paint has a double, x; the graphics chip has only float" \
    "" "double x = sin(s->p.x * 12.9898) * 43758.5453; c.x = x - floor(x);"
  refuses "a const double" "paint has a double, x" "" "const float y = 1; const double x = y; c.x = x;"
  refuses "a double parameter" "film.c:7: part has a double, x; the graphics chip has only float; paint needs part" \
    "static float part(float y, double x) { return x - y; }" "c.x = part(1, 2);"
  refuses "a double result" "film.c:7: part gives back a double" \
    "static double part(float x) { return x; }" "c.x = part(1);"
  refuses "a cast to double" "film.c:10: paint works with double" "" "c.x = (double)s->id / 3;"
  refuses "a table of double" "film.c:7: list has a double, list" "static const double list[2] = {.1, .2};" \
    "c.x = list[s->id & 1];"
  CUT="film.c:10: paint cuts to a whole number what C works out in double. The graphics chip has only \
float, and there it can be the next whole number: write"
  THING="typedef struct { V v; int n[2]; float f; } Thing;"
  LESS="film.c:10: paint compares what C works out in double. The graphics chip has only float, and there it can be a little more or less: write"
  refuses "a loop up to a double" "$LESS .01f" "" "for (int k = 0; k < s->id % 100 * .01 * 100; k++) c.x++;"
  refuses "a loop while a double" "$LESS .1f" "" "for (int k = 9; k - s->p.x * .1; k = 0) c.x++;"
  refuses "while with a double" "$LESS sinf" "" "while (c.x < s->p.x + sin(s->p.x)) c.x++;"
  refuses "do while with a double" "$LESS .1f" "" "do c.x++; while (s->p.x * .1 - c.x);"
  refuses "== with a double" "$LESS .01f" "" "c.x = s->id % 100 * .01 * 100 == s->id % 100;"
  refuses ">= with a double" "$LESS .01f" "" "c.x = s->id % 100 >= s->id % 100 * .01 * 100;"
  refuses "< with a double" "$LESS .01f" "" "c.x = (s->id % 100) * .01 < .29;"
  refuses "a double after if ()" "$LESS .1f" "" "if (s->id) s->p.x * .1 < c.y ? c.x++ : c.x--;"
  refuses "if with a double" "$LESS .1f" "" "if (s->p.x - .1) c.x = 1;"
  refuses "! of a double" "$LESS .1f" "" "c.x = !(s->p.x * .1);"
  refuses "&& with a double" "$LESS .1f" "" "c.x = s->id && s->p.x * .1;"
  refuses "|| with a double" "$LESS .1f" "" "c.x = s->p.x * .1 || s->id;"
  refuses "? of a double" "$LESS .1f" "" "c.x = s->p.x * .1 ? 1 : 2;"
  refuses "floorf of a double under a cast" "$CUT .01f" "" "c.x = (int)floorf(s->id % 100 * .01 * 100);"
  refuses "fminf of a double under a cast" "$CUT .1f" "" "c.x = (int)fminf(s->p.x * .1, 3);"
  refuses "(int)(float) of a double" "$CUT .01f" "" "c.x = (int)(float)(s->id % 100 * .01 * 100);"
  refuses "lroundf of a double" "$CUT .1f" "" "c.x = lroundf(s->p.x * .1);"
  refuses "a switch on a double" "$CUT .1f" "" "switch ((int)(s->p.x * .1)) { case 1: c.x = 1; }"
  refuses "a cast from double" "$CUT .29f" "" "c.x = (int)(.29 * 100);"
  refuses "a cast from what a double function gives" "$CUT powf" "" "c.x = (int)pow(s->p.x, 2);"
  refuses "(int)floor() of a double" "$CUT .1f" "" "c.x = (int)floor(s->p.x * .1);"
  refuses "a first value from double" "$CUT 100.f" "" "int n = s->id % 100 / 100. * 100; c.x = n;"
  refuses "a first value in a loop" "$CUT .1f" "" "for (int k = s->p.x * .1; k < 3; k++) c.x++;"
  refuses "an entry of a list" "$CUT .1f" "" "int n[2] = {1, s->p.x * .1}; c.x = n[1];"
  refuses "a field" "$CUT .1f" "$THING" "Thing t = {{1, 2, .5}, .f = .3, .n = {1, s->p.x * .1}}; c.x = t.n[1];"
  refuses "a field, the braces left out" "$CUT .1f" "$THING" \
    "Thing t = {1, .5, 2, 1, s->p.x * .1, .3}; c.x = t.n[1];"
  refuses "a table" "film.c:7: things cuts to a whole number" \
    "$THING static const Thing things[2] = {[1].n[1] = .29 * 100};" "c.x = things[s->id & 1].n[1];"
  refuses "an assignment from double" "$CUT .1f" "$THING" "Thing t, *p = &t; p->n[1] = s->p.x * .1; c.x = t.n[1];"
  refuses "+= with a double" "$CUT 1.1f" "" "int n = s->id; n *= 1.1; c.x = n;"
  refuses "an index" "$CUT .1f" "" "int n[2] = {1}; c.x = n[(int)(s->p.x * .1) & 1];"
  refuses "a parameter" "$CUT .1f" "static int same(int n) { return n; }" "c.x = same(s->p.x * .1);"
  refuses "a parameter of the engine's" "$CUT .1f" "" "c.x = rnd(1, s->p.x * .1, 2);"
  refuses "a parameter of C's" "$CUT .1f" "" "c.x = lround(s->p.x) + lround(s->p.x * .1);"
  refuses "a result" "film.c:7: part cuts to a whole number" \
    "static int part(float x) { return x * .1; }" "c.x = part(s->p.x);"
  refuses "counting with a pointer of the state" "paint counts with the pointer to in the film's variables" \
    "struct There { const V *to; } there;" "struct There now = there; c.x = now.to - now.to;"
  refuses "the same behind the sign" "film.c:10: paint" "struct There { const V *to; } there;" \
    "struct There now = there; c.x = (1 + now.to) != 0;"
  refuses "a size made from a list of functions" "uses lit, whose size is made from all, a list that names functions" \
    "static float one(float x) { return x; } static const struct { float (*go)(float); } all[1] = {{one}}; float lit[COUNT(all)];" \
    "c.x = lit[0];"

  refuses "a table of small numbers that names a function" "paint uses all, a table with numbers smaller than an int" \
    "static float one(float x) { return x; } static const struct { uint8_t k; float (*go)(float); } all[1] = {{1, one}};" \
    "c.x = all[s->id & 1].k;"
  refuses "such a table that points at a variable" "paint uses all, a table with numbers smaller than an int" \
    "static int one; static const struct { uint8_t k; const int *at; } all[1] = {{1, &one}};" "c.x = all[s->id & 1].k;"
  refuses "such a table and its type in a function" "paint has a table and its type, Small, in one: move them out" \
    "" "static const struct Small { uint8_t r, g, b; } rows[2] = {{1, 2, 3}}; c.x = rows[s->id & 1].g;"
  # pointers that lead into the Mac's memory
  NAME="paint uses the pointer name of the engine's Shot. It leads into the Mac's memory, where the graphics chip cannot read. Tell shots apart by f->shot->id"
  refuses "a letter of the shot's name" "$NAME" "" "c.x = f->shot->name[0] == 'w';"
  refuses "the first letter of the name, asked for" "$NAME" "" "c.x = *f->shot->name && s->id;"
  refuses "the same after a &&" "$NAME" "" "c.x = s->id && f->shot->name[0];"
  refuses "the shot's name in a local" "$NAME" "" "const char *n = f->shot->name; c.x = n[0];"
  refuses "the shot's name passed on" "$NAME" "static int first(const char *t) { return t[0]; }" "c.x = first(f->shot->name);"
  refuses "the name of a copy of the shot" "$NAME" "" "Shot own = *f->shot; c.x = own.name[0];"
  refuses "f->shot - shots" "paint compares or counts with the pointer shot of the engine's Frame" \
    "static const Shot shots[1];" "c.x = f->shot - shots == 0;"
  refuses "f->shot == &shots[0]" "paint compares or counts with the pointer shot of the engine's Frame" \
    "static const Shot shots[1];" "c.x = f->shot == &shots[0];"
  refuses "a list of shots" "paint uses shots, a list of shots" "static const Shot shots[1];" \
    "const Shot *now = f->shot, *first = shots; c.x = now == first;"
  ROWS='static const Row rows[] = {{"abc", 1}, {"def", 2}};'
  refuses "a text in a table" "paint uses the pointer name of the film's Row" \
    "typedef struct { const char *name; int k; } Row; $ROWS" "const Row *row = &rows[s->id & 1]; c.x = row->name[1];"
  refuses "a text in a table of the engine's structs" "own holds a name in a struct of the engine's" \
    'static const Material own[] = {{"a", .gap = 1}, {"b", .gap = 2}};' "c.x = own[s->id & 1].gap;"
  refuses "a text in a nameless struct" "paint uses the pointer name of the film's struct" \
    'static const struct { int k; const char *name; } rows[] = {{1, "abc"}, {2, "def"}};' "c.x = rows[s->id & 1].name[1];"
  # Not C. The bridge asks cc and stops there, but what reads the text must not look for ever.
  not_c() { # NAME WORDS TOP BODY
    local pull i
    mkdir -p "$TMP/endless"
    awk -v top="$3" -v body="$4" '/TOP$/ { print top; next } /BODY$/ { print body; next } { print }' \
      "$HERE/bridge/refused.c" > "$TMP/endless/film.c"
    (cd "$TMP/endless" && PATH=$TMP/open:$PATH exec "$TMP/pull" "$ENGINE" "$TMP/no.metal" "$TMP/no.c" film.c) > "$TMP/said" & pull=$!
    for ((i = 0; i < 100; i++)); do kill -0 $pull 2> /dev/null || break; sleep .1; done
    kill -9 $pull 2> /dev/null; wait $pull 2> /dev/null
    case $(cat "$TMP/said") in *"$2"*) pass;; *) flunk "$1: \"$(head -c 300 "$TMP/said")\"";; esac
  }
  not_c "a value for a list of no size" "film.c:7: gaps gives a value to something that has no room for one" \
    "typedef struct { int none[0]; } Gap; static const Gap gaps[2] = {1};" "c.x = gaps[1].none[0];"
  not_c "a case without its :" "film.c:10: paint has a statement without an end" "" "switch (s->id) { case 1 c.x = 1; }"
  not_c "a statement without its ;" "film.c:" "" "c.x = 1 }  { c.y = 1"
  not_c "a bracket too many" "cc does not understand its code" "" "c.x = (1));"
  not_c "a text without an end" "cc does not understand its code" "" "c.x = 'a;"

  # A file may break off anywhere. cc has to notice that, and what reads the text must not go beyond
  # its words, nor hang, if cc does not: this build of the bridge tells.
  cc $FLAGS -O1 -fsanitize=address,undefined -fno-sanitize-recover=all "$HERE/bridge/pull.c" \
    $(ls "$REPO"/cli/*.c | grep -v /onda.c) -o "$TMP/careful" || flunk "the careful bridge does not compile"
  mkdir "$TMP/cuts"
  sed -e 's/^\/\/ TOP$/extern const int cut;/' -e 's/^  \/\/ BODY$/  c.x = cut;/' "$HERE/bridge/refused.c" > "$TMP/cuts/film.c"
  LONG="const int cut = - sizeof ( int [ 2 ] ) + 2.5f < 7 ? ! 2 : 3"
  cut_files() { # one text in a line
    local text="" word
    printf '%s\n' typedef "const int cut < 2;" "= 2; const int cut = 1" "typedef struct" "static const" "const int cut = 1; enum {" "'"
    set -f; for word in $LONG; do text="$text $word"; echo "$text"; done; set +f
    for word in "[[a" "__attribute__((" "asm("; do
      printf '%s\n' "const int cut = 1 < 2 $word" "const int cut = 1 < 2 $word; int more = 3;"
    done
  }
  endless_types() { # whoever follows these from one to the next never ends; \n is the end of a line
    printf '%s\n' 'typedef Tree Tree; static const Tree trees[2]; const int cut = 1;' \
      'struct Node { struct Node next; char a; }; static const struct Node list[2]; const int cut = 1;' \
      'struct Tree { int a; }; enum Tree t; const int cut = 1;' \
      '#define HASH #\nHASH 12 "abc\nconst int cut = 1;'
  }
  export TMP ENGINE
  cut_file() { # TEXT PATH: says "status what", or what the careful build found
    local here said status
    here=$(mktemp -d "$TMP/cuts/XXXXXX") && cd "$here" && cp ../film.c . && printf %b "$1" > cut.c
    ulimit -t 20 # seconds of work
    said=$(PATH=$2 "$TMP/careful" "$ENGINE" text.metal text.c film.c cut.c 2>&1); status=$?
    case $said in *[Ee]rror*|*ERROR*) said=$(echo "$said" | grep -m1 -E "ERROR|error");; esac
    echo "$status $said"
  }
  export -f cut_file
  cuts() { while IFS= read -r line; do printf '%s\0' "$line"; done | xargs -0 -n 1 -P 3 bash -c "$1"; }
  { cut_files; endless_types; } | cuts 'said=$(cut_file "$0" "$PATH")
    [ "$said" = "1 cc does not understand its code" ] && echo good || echo "a file with only \"$0\": $said"' > "$TMP/said"
  cut_files | cuts 'said=$(cut_file "$0" "$TMP/open:$PATH")
    case $said in
      "0 "|"1 "*.c:[0-9]*|"1 cc does not understand its code") echo good ;;
      *) echo "past cc, a file with only \"$0\": $said" ;;
    esac' >> "$TMP/said"
  [ "$(wc -l < "$TMP/said")" -eq $(($(cut_files | wc -l) * 2 + 4)) ] || flunk "not every cut file was tried"
  while IFS= read -r line; do [ "$line" = good ] && pass || flunk "$line"; done < "$TMP/said"

  # What cc takes in a file it has to take in the text that the bridge reads, or a good film stops
  # there: macros called like what they stand for, lines for the compiler, texts with a #define.
  cp "$HERE/bridge/refused.c" "$TMP/cuts/film.c"
  cp "$HERE/bridge/good.c" "$TMP/cuts/good.c"
  said=$(cd "$TMP/cuts" && "$TMP/careful" "$ENGINE" text.metal text.c film.c good.c 2>&1) && pass ||
    flunk "good.c, which is C: $(echo "$said" | head -c 300)"

  cp -R "$ENGINE" "$TMP/new_field" &&
    sed -i '' 's/^  void (\*scene)(Frame \*f);/  const V *unheard;&/' "$TMP/new_field/onda.h"
  said=$(cd "$REPO/templates" && "$TMP/pull" "$TMP/new_field" "$TMP/no.metal" "$TMP/no.c" film.c)
  case $said in
    *"does not know whether the chip can follow the engine's Shot.unheard"*) pass;;
    *) flunk "a new pointer in the engine's structs is not noticed: \"$said\"";;
  esac

  refuses "a pointer in such a table" "paint follows the pointer name in rows" \
    "static const struct { const char *name; uint8_t r; } rows[2] = {{\"a\", 1}, {\"b\", 2}};" \
    "c.x = rows[s->id & 1].name[0];"

  refuses "x == .1" "film.c:10: paint compares with .1, which no float is: write .1f" "" "if (s->p.x == .1) c.x = 1;"
  refuses "(-.1) != x" "compares with .1, which no float is" "" "if ((-.1) != s->p.x) c.x = 1;"
  refuses "sizeof('a')" "film.c:10: paint asks for the size of something it works out" "" "c.x = sizeof('a');"
  refuses "sizeof 1.5" "asks for the size of something it works out" "" "c.x = sizeof 1.5;"
  refuses "sizeof(a < b)" "asks for the size of something it works out" "" "c.x = sizeof(c.x < c.y);"
  refuses "sizeof(sin(x))" "asks for the size of something it works out" "" "c.x = sizeof(sin(c.x));"
  refuses "a function that calls itself" "no function can call itself" \
    "static int down(int n) { return n ? down(n - 1) : 0; }" "c.x = down(3);"
  refuses "a pointer without a value" "has the pointer q without a first value" "" "const V *q; q = &s->p; c = *q;"
  LINKED="has a name that the engine needs for the graphics chip"
  refuses "a variable called onda_film_state" "film.c:7: onda_film_state $LINKED" "int onda_film_state;" "c.x = 1;"
  refuses "a function called onda_chip_text" "film.c:7: onda_chip_text $LINKED" \
    "int onda_chip_text(void) { return 1; }" "c.x = 1;"
  refuses "a function called like a type" "calls something ptrdiff_t, which is a type as well" \
    "static int ptrdiff_t(int x) { return x * 3; }" "c.x = ptrdiff_t(2);"
  refuses "a struct called like one of the engine's" "film.c:7: Scene has the name of a struct of the engine" \
    "struct Scene { int a; }; static struct Scene own;" "c.x = own.a;"
  refuses "a local called like a type" "film.c:10: paint calls something size_t, which is a type as well" \
    "" "int size_t = 3; c.x = size_t + 1;"
  refuses "a double after a name of an enum" "$LESS .5f" "typedef enum { ASH, ELM } Tree;" \
    "if (ELM * .5 + s->p.x > 3) { c.x = 1; }"
  refuses "a double in the first half of ?:" "$CUT .01f" "" "int r = s->id & 1 ? s->id % 100 * .01 * 100 : 3; c.x = r;"
  refuses "a double after a comma" "$CUT .1f" "" "int r = (c.y = 1, s->p.x * .1); c.x = r;"
  refuses "+= .5" "$CUT .5f" "" "int r = s->id; r += .5; c.x = r;"
  refuses "a number that no float is" "$CUT 16777217.f" "" "int r = 16777217.; c.x = r;"
  refuses "the second argument of ldexpf" "$CUT .01f" "" "c.x = ldexpf(1, s->id % 100 * .01 * 100);"
  refuses "the second parameter" "$CUT .1f" "static int part(float x, int n) { return x + n; }" "c.x = part(1, s->p.x * .1);"
  refuses "a double in the other half of ?:" "$CUT .01f" "" "int r = s->id & 1 ? 3 : s->id % 100 * .01 * 100; c.x = r;"
  refuses "a list called like a type" "calls something ptrdiff_t, which is a type as well" \
    "static int ptrdiff_t[2] = {1, 2};" "c.x = ptrdiff_t[1];"
  refuses "a type called like another" "film.c:7: ptrdiff_t calls something ptrdiff_t, which is a type as well" \
    "typedef float ptrdiff_t;" "c.x = (ptrdiff_t)c.y;"
  for type in "int ptrdiff_t[4]" "int own, ptrdiff_t" "int (*ptrdiff_t)(int)" "struct { int a; } ptrdiff_t"; do
    refuses "typedef $type" "calls something ptrdiff_t, which is a type as well" "typedef $type;" "c.x = sizeof(ptrdiff_t);"
  done
  refuses "a field of a compound constant" "$CUT .1f" "$THING" \
    "Thing t = {.f = 1}; t = (Thing){.f = .3, .n = {1, s->p.x * .1}}; c.x = t.n[1];"
  EITHER="typedef struct { union { int a; float b; }; float c; } Either;"
  refuses "a field of a union without a name" "$CUT .1f" "$EITHER" "Either e = {.c = 1}; e.a = s->p.x * .1; c.x = e.a;"
  refuses "its first value" "$CUT .1f" "$EITHER" "Either e = {.a = s->p.x * .1}; c.x = e.a;"
  takes() { # NAME TOP BODY: is not refused
    local said
    mkdir -p "$TMP/yes"
    awk -v top="$2" -v body="$3" '/TOP$/ { print top; next } /BODY$/ { print body; next } { print }' \
      "$HERE/bridge/refused.c" > "$TMP/yes/film.c"
    said=$(cd "$TMP/yes" && "$TMP/pull" "$ENGINE" "$TMP/yes.metal" "$TMP/yes.c" film.c) && pass || flunk "$1: $said"
  }
  takes "a float beside a double in it" "$EITHER" "Either e = {.b = s->p.x * .1, .c = c.x * .1}; c.x = e.b;"
  takes "a value behind a union without braces" "typedef struct { union { float b; int a; } x; float c; } Pair;" \
    "Pair e = {1, s->p.x * .1}; c.x = e.c;"
  takes "a pointer in a struct of its own" "typedef struct { const int *at; } Way;" \
    "int n[2] = {1, 2}; Way way = {n}; c.x = way.at[s->id & 1];"
  takes "a pointer to a function, asked for" "" "c.x = f->shot->scene != 0;"
  REF="typedef const struct Node *Ref; struct Node { Ref next; int value; };"
  LIST="static struct Node list[2] = {{list + 1, 1}, {list, 2}};"
  refuses "following a pointer by its type" "paint follows the pointer next in list" "$REF $LIST" "c.x = list[s->id & 1].next->value;"
  refuses "counting with one" "paint follows the pointer next in list" "$REF $LIST" "c.x = list[0].next - list[1].next;"
  refuses "a variable that is one" "paint uses the variable now, a pointer" "$REF static Ref now;" "c.x = now ? now->value : 2;"
  refuses "a table of them" "all makes all of pointers. On the graphics chip pointers in tables are lost" \
    "typedef const int *Way; static const int one[2] = {1, 2}; static const Way all[2] = {one, one + 1};" "c.x = all[s->id & 1][0];"
  refuses "a double behind a list by its type" "film.c:7: rows cuts to a whole number" \
    "typedef int Row[3]; static const struct { Row a; int n; } rows[2] = {{1, 2, 3, 4}, {5, 6, 7, .29 * 100}};" "c.x = rows[s->id & 1].n;"
  SYSTEM='# 1 "sys.h" 3\ntypedef int Grid[2][2]; typedef struct { int m[2][2]; } Sys;\n# 9 "film.c"\n'
  refuses "[1][1] in a struct of the system" "film.c:9: rows uses Sys, which the graphics chip does not have" \
    "${SYSTEM}static const struct { int k; Sys s; } rows[2] = {[0].s.m[1][1] = 4, [1].k = 5};" "c.x = rows[s->id & 1].k;"
  refuses "[1][1] in a list by a type of the system" "film.c:9: rows uses Grid, which the graphics chip does not have" \
    "${SYSTEM}static const struct { int k; Grid m; } rows[2] = {[0].m[1][1] = 4, [1].k = 5};" "c.x = rows[s->id & 1].k;"
  refuses "a struct inside that hides an outer one" "$CUT .1f" "struct Node { int a; }; struct Box { struct Node n; };" \
    "struct Node { struct Box b; float f; } own = {{{3}}, .5f}; own.b.n.a = s->id * .1; c.x = own.b.n.a;"
  BITS="typedef struct { int n : 5, k; } Few; typedef struct { int n; } Whole;"
  refuses "/= on a few bits" "paint uses /= on the field n, which has only a few bits" "$BITS" "Few x = {9, 2}; x.n /= s->id | 1; c.x = x.n;"
  refuses "the same through a pointer" "paint uses %= on the field n, which has only a few bits" "$BITS" \
    "Few x = {9, 2}, *p = &x; p->n %= s->id | 1; c.x = x.n;"
  takes "/= on a whole field, called like one of a few bits" "$BITS" "Whole x = {900}; x.n /= s->id | 1; c.x = x.n;"
  takes "/= on the field beside it" "$BITS" "Few x = {9, 200}; x.k /= s->id | 1; c.x = x.k;"
  many_files() { # more than one program may have open
    mkdir "$TMP/many" && cp "$HERE/bridge/refused.c" "$TMP/many/film.c" && cd "$TMP/many" || return
    for ((i = 0; i < 150; i++)); do echo "int many_$i = $i;" > "many_$i.c"; done
    ulimit -n 256; "$TMP/pull" "$ENGINE" text.metal text.c *.c
  }
  said=$(many_files 2>&1) && pass || flunk "a film of 151 files: $said"
  many_names() { # 40,000 took a minute when each was looked for among all
    mkdir "$TMP/names" && cd "$TMP/names" || return
    { awk 'BEGIN { while (i < 40000) print "static const int d" i " = " i++ ";" }'; cat "$HERE/bridge/refused.c"; } > film.c
    ulimit -t 20; PATH=$TMP/open:$PATH "$TMP/pull" "$ENGINE" text.metal text.c film.c
  }
  said=$(many_names 2>&1) && pass || flunk "a film with 40,000 tables: $said"
  takes "_Atomic and typeof of a plain type" \
    "typedef __typeof__(int) T; typedef typeof(float) S; static _Atomic(int) n; static _Atomic unsigned m; static int _Atomic k;" \
    "T a = n + k; S b = m; __typeof__(unsigned char) d = a; c.x = a + b + d;"
  refuses "typeof of something else" "film.c:10: paint uses typeof, which Metal does not have" "" "int a = 1; typeof(a) b = a; c.x = b;"
  refuses "a type made with it" "film.c:7: T uses __typeof__, which Metal does not have" \
    "static int a; typedef __typeof__(a) T;" "T b = 1; c.x = b;"
  refuses "_Atomic with a struct" "film.c:7: v uses _Atomic, which Metal does not have" \
    "static _Atomic(V) v;" "V b = v; c = b;"
  takes "a number called like a pointer elsewhere" \
    "typedef struct { const int *to; int k; } Far; static Far far; static struct { int to; } near[2];" \
    "c.x = far.k + near[s->id & 1].to;"
  # the same outside the statements of a function; with .29f it is right, in every one of these places
  constant() { # NAME LINE TOP BODY: @ is .29 or .29f
    refuses "$1" "film.c:$2 compares what C works out in double. The graphics chip has only float, and there it can be a little more or less: write .29f" \
      "${3//@/.29}" "${4//@/.29}"
    takes "$1, with .29f" "${3//@/.29f}" "${4//@/.29f}"
  }
  constant "a double compared in an enum" "7: N" "enum { N = @ * 100 < 29 };" "c.x = N;"
  constant "in a constant" "7: M" "static const int M = @ * 100 < 29;" "c.x = M;"
  constant "in a table" "7: T" "static const int T[2] = {@ * 100 < 29, 5};" "c.x = T[s->id & 1];"
  constant "in a table in a function" "10: paint" "" "static const int T[2] = {@ * 100 < 29, 5}; c.x = T[s->id & 1];"
  constant "in a table of floats" "7: T" "static const float T[2] = {@ * 100 < 29 ? 1.f : 2.f, 5};" "c.x = T[s->id & 1];"
  constant "in the size of a field" "7: Q" "typedef struct { int a[@ * 100 < 29 ? 3 : 7]; } Q;" "Q t; c.x = COUNT(t.a);"
  constant "in the bits of a field" "7: Q" "typedef struct { int a : @ * 100 < 29 ? 3 : 4; } Q; static Q t;" "c.x = t.a;"
  constant "in an enum in a struct" "7: LOW" "typedef struct { enum { LOW = @ * 100 < 29 } k; } Q; static Q t;" "c.x = t.k;"
  constant "in the size of a variable" "7: now" "static int now[@ * 100 < 29 ? 3 : 7];" "c.x = COUNT(now);"
  constant "in the place in a table" "7: T" "static const int T[8] = {[@ * 100 < 29 ? 1 : 2] = 5};" "c.x = T[s->id & 7];"
  constant "! in an enum" "7: N" "enum { N = !(@ * 100 - 29) };" "c.x = N;"
  constant "&& in an enum" "7: N" "enum { N = 1 && @ * 100 - 29 };" "c.x = N;"
  constant "? : in an enum" "7: N" "enum { N = @ * 100 - 29 ? 3 : 4 };" "c.x = N;"
  refuses "a double cut in an enum" "film.c:7: N cuts to a whole number" "enum { N = (int)(.29 * 100) };" "c.x = N;"
  refuses "in the size of a field" "film.c:7: Q cuts to a whole number" "typedef struct { int a[(int)(.29 * 100)]; } Q;" \
    "Q t; c.x = COUNT(t.a);"
  LINK="typedef struct Link Link; struct Link { float x; const Link *next; };"
  refuses "a table that points into itself" "film.c:7: list holds a pointer to list" \
    "$LINK static const Link list[2] = {{1, &list[1]}};" "c.x = list[0].next->x;"
  refuses "a table that points into another" "film.c:7: list holds a pointer to end" \
    "$LINK static const Link end = {1}, list[2] = {{1, &end}};" "c.x = list[0].next->x;"
  refuses "a table of pointers" "film.c:7: rows makes rows of pointers" \
    'static const char *const rows[] = {"x x", " x "};' "c.x = rows[0][s->id & 1] > 32;"
  FEW="typedef struct { unsigned a : 9, b : 3; int c; } Few;"
  refuses "/= on a field of a few bits" "film.c:10: paint uses /= on the field a, which has only a few bits: write x.a = x.a / n" \
    "$FEW" "Few x = {300, 1, 5}; x.a /= s->id % 7 + 1; c.x = x.a;"
  refuses "%= on another, through a pointer" "paint uses %= on the field b, which has only a few bits: write x.b = x.b % n" \
    "$FEW" "Few x = {300, 1, 5}, *p = &x; p->b %= s->id % 7 + 1; c.x = x.b;"
  takes "the same written out, or by a constant" "$FEW" \
    "Few x = {300, 1, 5}; x.a = x.a / (s->id % 7 + 1); x.b /= 2; x.c /= s->id % 7 + 1; c.x = x.a + x.b + x.c;"
  refuses "goto" "paint uses goto" "" "if (c.x > 1) goto out; c.y = 0; out:;"
  refuses "an engine variable" "film.c:10: paint uses n_marks, a variable of the engine" "extern int n_marks;" \
    "c.x = n_marks;"
  refuses "a function that only the processor has" \
    "film.c:10: paint uses seen_ever, which the engine has only for the processor" "" "c.x = seen_ever(f, s->p, 1);"
fi

echo "bridge: $GOOD passed, $BAD failed, $((SECONDS - STARTED)) s"
[ $BAD = 0 ] && echo PASSED || { echo FAILED; exit 1; }
