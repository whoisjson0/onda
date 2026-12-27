#!/bin/bash
# Tests how onda builds a film: never with an old file, and only what changed is compiled again.
#
#   tests/build.sh
#
# With the stand-in engine of tests/cli.sh and the film in tests/rebuild, whose list of shots shows
# which files it was made from. ONDA=FILE tests another command than bin/onda.
# Needs bin/onda and bin/onda-language (run make). Works in a temporary folder under build/.
# Exit status: 0 all tests passed, 1 some failed, 2 the tests could not run.
set -u
unset ONDA_TEST ONDA_HOME CDPATH ONDA_CALLS CPATH C_INCLUDE_PATH
HERE=$(cd "$(dirname "$0")" && pwd) || exit 2
REPO=$(dirname "$HERE")
ONDA=${ONDA:-$REPO/bin/onda}
for i in "$ONDA" "$REPO/bin/onda-language"; do
  [ -x "$i" ] || { echo "build: there is no $i. Run make" >&2; exit 2; }
done
mkdir -p "$REPO/build"
TMP=$(mktemp -d "$REPO/build/build's test.XXXXXX") && TMP=$(cd "$TMP" && pwd -P) || exit 2
trap 'chmod -R u+w "$TMP"; rm -rf "$TMP"' EXIT
trap "exit 1" TERM INT
HOME_DIR=$TMP/home
mkdir -p "$HOME_DIR/bin" "$TMP/cc"
/bin/cp -f "$ONDA" "$HOME_DIR/bin/onda"
/bin/cp -Rf "$HERE/cli_engine" "$HOME_DIR/engine"
/bin/cp -Rf "$REPO/templates" "$HOME_DIR/templates"
echo '#define FROM_ENGINE "engine"' > "$HOME_DIR/engine/tone.h"

# Notes every call, one line each, and misbehaves as FAKE says.
cat > "$TMP/cc/cc" <<'Y'
#!/bin/sh
echo "$*" >> "$CCS"
case "$FAKE $*" in
  other*--version) "$REAL_CC" "$@"; echo "another day"; exit;;
  save*' -c film.c '*) "$REAL_CC" "$@"; s=$?; [ ! -e new.h ] || mv new.h parts/tree.h; exit $s;;
  folder*' -c film.c '*) "$REAL_CC" "$@"; s=$?; [ ! -e new ] || { mv parts gone; mv new parts; }; exit $s;;
  back*' -c film.c '*) [ -e new.h ] || exec "$REAL_CC" "$@"
    mv all.h kept.h; mv new.h all.h; "$REAL_CC" "$@"; s=$?; mv kept.h all.h; exit $s;;
  # not before the others have read what they need of it
  engine*' -c film.c '*) "$REAL_CC" "$@"; s=$?; sleep 1; [ ! -e new ] || { mv "$ENGINE_DIR" gone; mv new "$ENGINE_DIR"; }; exit $s;;
  onda*' -c film.c '*) "$REAL_CC" "$@"; s=$?; [ ! -e number.new ] || mv number.new "$ENGINE_DIR/number.onda"; exit $s;;
  link*/film) "$REAL_CC" "$@"; s=$?; [ ! -e new ] || { mv parts gone; mv new parts; }; exit $s;;
  warn*/film) echo "ld: warning: a word of the linker" >&2;;
  # the last to be compiled, when the others are done
  kill*' -c film.c '*) sleep 2; kill -9 $$;;
  crash*' -c film.c '*) sleep 1; kill -SEGV $$;;
  chip-crash*' -c '*gpu_metal.m*) kill -SEGV $$;;
  slow*' -c film.c '*) sleep 1;;
esac
exec "$REAL_CC" "$@"
Y
chmod +x "$TMP/cc/cc"
export ENGINE_DIR=$HOME_DIR/engine
export REAL_CC=$(command -v cc) CCS=$TMP/calls FAKE=

GOOD=0 BAD=0
flunk() {
  BAD=$((BAD + 1))
  echo "FAILED: $1"
  sed 's/^/    out: /' "$TMP/out"
  sed 's/^/    err: /' "$TMP/err"
}
check() { # NAME COMMAND...
  local name=$1; shift
  if "$@"; then GOOD=$((GOOD + 1)); else flunk "$ENGINE: $name"; fi
}
is() { [ "$1" = "$2" ] || { echo "    got \"$1\", not \"$2\""; false; }; }
no() { ! "$@"; }
shots() { # NAME STATUS
  : > "$CCS"
  PATH=$TMP/cc:$PATH "$HOME_DIR/bin/onda" shots > "$TMP/out" 2> "$TMP/err"
  local got=$?
  check "$1: status" is $got $2
}
tones() { sed -n 's/^ *1 .* 1\.00  //p' "$TMP/out"; } # the name of the only shot
sees() { shots "$1" 0; check "$1: what the film was made from" is "$(tones)" "$2"; }
compiled() { grep -e ' -c ' "$CCS" | sed -e 's/.* -c //' -e 's/ -o .*//' -e 's|.*/||' | sort | tr '\n' ' ' | sed 's/ $//'; }
again() { check "$1: compiled" is "$(compiled)" "$2"; }
links() { grep -c -e '/film$' "$CCS"; }
program() { cksum < "$(echo .onda/build/*/film)"; }
workspace() {
  cd "$TMP" && rm -rf "$1" && /bin/cp -Rf "$HERE/rebuild" "$1" && cd "$1" &&
    printf 'title = Test\nengine = %s\n' $ENGINE > onda.conf || exit 2
}
write() { printf '%s\n' "$2" > "$1"; }

all_tests() {
  local first i

  # ---- each file that cc reads counts
  workspace files
  sees "new" "tree shape engine none"
  # The bridge's text of the film is a unit, too, and changes with what the chip needs.
  again "new" "$( (echo film.c; echo main.c; echo other.c; [ $ENGINE = c ] || printf 'chip-text.c\ngpu_metal.m\n') | sort | tr '\n' ' ' | sed 's/ $//')"
  first=$(program)
  sees "unchanged" "tree shape engine none"
  check "unchanged: cc has nothing to do" is "$(grep -vc -e --version "$CCS")" 0
  write parts/tree.h '#define TREE "birch"'
  sees "a header in a subfolder" "birch shape engine none"; again "a header in a subfolder" film.c
  write "parts/a \$shape#.inc" '#define SHAPE "ring"'
  sees "an included file with another ending" "birch ring engine none"
  again "an included file with another ending" film.c
  write parts/tone.h '#define FROM_ENGINE "parts"'
  sees "a file that is now found first" "birch ring parts none"
  again "a file that is now found first" film.c
  rm parts/tone.h
  sees "and no longer" "birch ring engine none"; again "and no longer" ""
  write extra.h '#define EXTRA "extra"'
  sees "a file that __has_include asks for" "birch ring engine extra"
  rm extra.h; sees "and is gone" "birch ring engine none"
  write "$HOME_DIR/engine/tone.h" '#define FROM_ENGINE "engine 2"'
  sees "a header of the engine" "birch ring engine 2 none"; again "a header of the engine" film.c
  write "$HOME_DIR/engine/tone.h" '#define FROM_ENGINE "engine"'
  mv parts/tree.h kept.h
  shots "a header that vanishes" 1
  check "cc's words" grep -qE "^film.c:[0-9]+:[0-9]+: fatal error: .*parts/tree.h" "$TMP/err"
  check "and onda's" grep -qx "onda: the film did not compile" "$TMP/err"
  mv kept.h parts/tree.h
  sees "and is back" "birch ring engine none"; again "and is back" ""

  # who asks for a file in a way that only cc understands is compiled each time
  for i in '#define NAME "odd.h"\n#if __has_include(NAME)' '#if __has_include(/* a word */ "odd.h")' \
    '#if __has_include /* a word */ ("odd.h")' '#if __has_include(\\\n"odd.h")' '#define ASK __has_include\n#if ASK("odd.h")'; do
    printf "$i\\nint is_there = 1;\\n#endif\\n" > odd.c
    shots "an odd question" 0; write odd.h ''; shots "its answer changes" 0
    check "it is compiled again: $i" is "$(compiled)" odd.c
    rm odd.h
  done
  printf '#ifdef __has_include\n#if defined(__has_include) && __has_include("odd.h")\n#endif\n#endif\n' > odd.c
  shots "is there __has_include?" 0; shots "is no such question" 0
  check "is no such question: nothing to do" is "$(grep -vc -e --version "$CCS")" 0
  rm odd.c; sees "without the questions" "birch ring engine none"

  # ---- as little as possible is done
  echo '// a word' >> parts/tree.h
  first=$(program)
  sees "a comment" "birch ring engine none"; again "a comment" film.c
  check "a comment: the program is the same" is "$(program)" "$first"
  check "a comment: and was not linked again" is "$(links)" 0
  write parts/tree.h '#define TREE "elm"'; sees "a change" "elm ring engine none"
  write parts/tree.h '#define TREE "birch"'; sees "and back" "birch ring engine none"
  again "and back" ""
  check "and back: the same program" is "$(program)" "$first"
  echo 'int more_of_it;' >> other.c
  sees "one file" "birch ring engine none"; again "one file" other.c
  echo '#define MORE 1' >> all.h
  sees "a header of all files" "birch ring engine none"; again "a header of all files" "film.c other.c"
  echo 'int third;' > third.c
  sees "a new file" "birch ring engine none"; again "a new file" third.c
  touch film.c other.c all.h
  sees "only new times" "birch ring engine none"
  check "only new times: nothing to do" is "$(grep -vc -e --version "$CCS")" 0

  # ---- the program has the same bytes, whether its objects are new or not
  first=$(program); rm -rf .onda
  sees "from nothing" "birch ring engine none"; check "from nothing: the same program" is "$(program)" "$first"

  # ---- warnings are said at each build, also those of files that are not compiled again
  echo 'static int unused_thing;' >> other.c
  shots "a warning" 0; check "a warning: it is said" grep -q "^other.c:[0-9]*:12: warning: .*unused_thing" "$TMP/err"
  /bin/cp -f "$TMP/err" "$TMP/said"; echo '// a word' >> film.c
  shots "a change elsewhere" 0; again "a change elsewhere" film.c
  check "the warning is said again, word for word" cmp -s "$TMP/said" "$TMP/err"
  shots "no build" 0; check "then nothing is said" is "$(cat "$TMP/err")" ""

  FAKE=warn; echo 'int once;' >> other.c
  shots "a warning of the linker" 0; check "a warning of the linker: it is said" grep -q "^ld: warning: a word" "$TMP/err"
  echo '// a word' >> other.c
  shots "a comment after it" 0; check "a comment after it: it is said again" grep -q "^ld: warning: a word" "$TMP/err"
  FAKE=
  echo 'extern int nowhere; __attribute__((used)) int *use_it(void) { return &nowhere; }' >> other.c
  shots "an error of the linker" 1
  check "an error of the linker: said once" is "$(grep -c "^onda: the film did not compile" "$TMP/err")" 1
  check "an error of the linker: cc's words once" is "$(grep -c "^collect2: error\|: error: linker command failed" "$TMP/err")" 1
  [ $ENGINE = metal ] || check "an error of the linker: one try" is "$(links)" 1
  sed '$d' other.c > f; mv f other.c

  # ---- what else makes an object
  sees "as before" "birch ring engine none"
  CPATH=$TMP shots "another CPATH" 0
  check "another CPATH: all is compiled" is "$(compiled | wc -w | tr -d ' ')" $([ $ENGINE = c ] && echo 4 || echo 6)
  sees "and without it" "birch ring engine none" # the next must not be told apart by its CPATH
  /bin/cp -f "$HOME_DIR/engine/main.c" "$TMP/main.c"
  sed 's/printf("\\t%s\\n", film\.shots\[i\]\.name);/printf("\\t%s, new\\n", film.shots[i].name);/' "$TMP/main.c" > "$HOME_DIR/engine/main.c"
  check "the engine's last file: it was changed" no cmp -s "$TMP/main.c" "$HOME_DIR/engine/main.c"
  sees "the engine's last file" "birch ring engine none, new"; again "the engine's last file" main.c
  /bin/cp -f "$TMP/main.c" "$HOME_DIR/engine/main.c"
  FAKE=other shots "another compiler" 0
  check "another compiler: all is compiled" is "$(compiled | wc -w | tr -d ' ')" $([ $ENGINE = c ] && echo 4 || echo 6)
  # the disk moves to another machine; only Linux lets a test pretend that
  if [ -r /proc/cpuinfo ] && unshare -rm true 2> /dev/null; then
    sees "this processor" "birch ring engine none"
    sed -e 's/^\(model name.*\)/\1 II/' -e 's/^\(CPU part.*\)/\1f/' /proc/cpuinfo > "$TMP/cpuinfo"
    cat > "$TMP/other" <<Y
#!/bin/sh
mount --bind "$TMP/cpuinfo" /proc/cpuinfo && exec "$HOME_DIR/bin/onda" shots
Y
    : > "$CCS"; PATH=$TMP/cc:$PATH unshare -rm sh "$TMP/other" > "$TMP/out" 2> "$TMP/err"
    check "another processor: all is compiled" is "$(compiled | wc -w | tr -d ' ')" 4
    check "another processor: it works" is "$(tones)" "birch ring engine none"
  fi
  for i in .onda/build/.objects/*.o; do echo damaged > "$i"; done; echo '// again' >> film.c
  sees "damaged objects" "birch ring engine none"
  check "damaged objects are not used" is "$(compiled | wc -w | tr -d ' ')" $([ $ENGINE = c ] && echo 4 || echo 6)
  for i in .onda/build/.objects/*.txt .onda/build/*/made-from.txt; do echo 1 >> "$i"; done
  sees "damaged notes" "birch ring engine none"
  check "damaged notes are not believed" is "$(compiled | wc -w | tr -d ' ')" $([ $ENGINE = c ] && echo 4 || echo 6)

  # what Apple's linker keeps is of no use when it is damaged
  echo "int fourth;" >> third.c
  for i in .onda/build/.linked*/*; do [ ! -f "$i" ] || echo damaged > "$i"; done
  sees "a damaged cache of the linker" "birch ring engine none"
  /bin/cp -f .onda/build/*/film "$TMP/kept"; rm -rf .onda; sees "without it" "birch ring engine none"
  check "the program is the same" cmp -s "$TMP/kept" .onda/build/*/film

  # ---- the folder does not grow for ever
  : > .onda/build/.objects/1-1.part-d2ea0f92.o.tmp # so clang calls what it was writing when it was killed
  for i in 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 19 20; do
    echo "int count_$i;" >> third.c; "$HOME_DIR/bin/onda" shots > /dev/null 2>&1
  done
  # at most three times as many as units, and those of the last build
  check "old objects are removed" test "$(ls .onda/build/.objects/*.o | wc -l)" -le 24
  check "with their notes" is "$(ls .onda/build/.objects/*.o | wc -l)" "$(ls .onda/build/.objects/*.txt | wc -l)"
  check "nothing half done is left" is "$(ls -A .onda/build/.objects | grep part)" ""
  check "one build is kept" is "$(ls .onda/build | wc -l | tr -d ' ')" 1

  # ---- a file saved while cc is at work, which onda did not know of before
  workspace saved
  write new.h '#define TREE "saved late"'
  FAKE=save sees "saved while cc is at work" "saved late shape engine none"
  sees "and then" "saved late shape engine none"
  rm -rf .onda; /bin/cp -Rf parts new; write new/tree.h '#define TREE "old file"'
  touch -t 202001010000 new/tree.h
  FAKE=folder sees "a folder put in place of another" "old file shape engine none"
  write new.h '#define SHAPE "a wrong one"'
  # film.c reads this after all.h, so onda knows what was in that one
  printf '#ifndef SHAPE\n#define SHAPE "shape"\n#endif\n' > 'parts/a $shape#.inc'
  FAKE=back sees "changed and changed back" "old file shape engine none"
  check "changed and changed back: it was so" test ! -e new.h
  rm -rf gone; /bin/cp -Rf parts new; write new/tree.h '#define TREE "late"'; touch -t 202001010000 new/tree.h
  echo 'int late;' >> other.c
  FAKE=link sees "a folder put in place during the link" "late shape engine none"
  rm -rf gone .onda; /bin/cp -Rf "$HOME_DIR/engine" new; write new/tone.h '#define FROM_ENGINE "other"'
  touch -t 202001010000 new/*
  FAKE=engine sees "the engine put in place of another" "late shape other none"
  rm -rf "$HOME_DIR/engine"; mv gone "$HOME_DIR/engine"

  # ---- a compiler that is killed or crashes when the others are done
  workspace killed
  FAKE=kill shots "killed" 1
  check "killed: it says so" grep -q "^onda: the compiler was stopped by signal 9 (Killed.*Try again" "$TMP/err"
  check "killed: no program" is "$(ls .onda/build/*/film 2> /dev/null)" ""
  sees "after that" "tree shape engine none"
  check "after that: the finished objects are used" no grep -qw other.c <(compiled)
  again "after that" film.c
  first=$(program); rm -rf .onda; sees "without" "tree shape engine none"
  check "the program is the same" is "$(program)" "$first"
  rm -rf .onda; FAKE=crash shots "crashed" 1
  check "crashed: it says so" grep -q "cc was stopped by signal 11" "$TMP/err"
  sees "after the crash" "tree shape engine none"; again "after the crash" film.c

  # ---- two at once
  workspace two
  (FAKE=slow PATH=$TMP/cc:$PATH "$HOME_DIR/bin/onda" shots > ../one.txt 2>&1) & i=$!
  sleep .3; PATH=$TMP/cc:$PATH "$HOME_DIR/bin/onda" shots > "$TMP/out" 2> "$TMP/err"
  check "the second" is "$(tones)" "tree shape engine none"
  wait $i; /bin/cp -f ../one.txt "$TMP/out"; check "the first" is "$(tones)" "tree shape engine none"
  check "one of them built" is "$(cat ../one.txt "$TMP/err" | grep -c "building the film")" 1

  # ---- a folder that cannot be written
  if [ "$(id -u)" != 0 ]; then
    chmod 555 .onda/build/.objects; echo '// a word' >> film.c
    shots "a folder that cannot be written" 1
    check "it says so" grep -q "^onda: cannot write .*Permission denied" "$TMP/err"
    chmod 755 .onda/build/.objects; sees "and then can" "tree shape engine none"
  fi
}

chip_tests() { # what only a build for the chip reads
  workspace chip
  shots "for the chip" 0
  # the bridge reads the C without the word ONDA_METAL
  write plain.h '#define PLAIN 1'
  printf '#ifndef ONDA_METAL\n#include "plain.h"\n#endif\n' >> other.c
  shots "a header that only the bridge sees" 0
  write plain.h '#define PLAIN 2'
  shots "it changes" 0; check "it changes: a build" grep -q "building" "$TMP/err"
  echo '// a word' >> "$HOME_DIR/engine/chip.metal"
  shots "the engine's Metal text" 0; again "the engine's Metal text" chip-text.c
  check "it is in the program" grep -q "// a word" .onda/build/*/film
  check "it is in the build" grep -qx "// a word" .onda/build/*/chip.metal
  # a film file with a variable for the chip is compiled from a copy, but its files count all the same
  sed -e 's/{"grass", 0}/{"grass", 0, .paint = paint}/' -e '/^static const Look/i\
static float level = 1;\
void set_level(float to) { level = to; }\
static V paint(const Frame *f, Spot *s) { (void)f, (void)s; return (V){level, 0, 0}; }\
' film.c > f; mv f film.c
  sees "a copy" "tree shape engine none"
  check "a copy: it is one" test -f .onda/build/*/film.d/film.c
  write parts/tree.h '#define TREE "birch"'
  sees "a copy, a header in a subfolder" "birch shape engine none"; again "a copy, a header in a subfolder" film.c
  write parts/tone.h '#define FROM_ENGINE "parts"'
  sees "a copy, a file that is now found first" "birch shape parts none"
  sed 's/float level = 1/float level = 2/' film.c > f; mv f film.c
  sees "the copied file" "birch shape parts none"; again "the copied file" film.c
  # a refusal is remembered until a file changes that it came from
  echo '// again' >> "$HOME_DIR/engine/gpu_metal.m"
  FAKE=chip-crash shots "the engine's part crashes the compiler" 0
  check "no chip" is "$(ls .onda/build/*/no-chip.txt | wc -l | tr -d ' ')" 1
  shots "it is remembered" 0; check "without building" is "$(cat "$TMP/err")" ""
  echo '// a word' >> "$HOME_DIR/engine/gpu_metal.m"
  shots "the engine's part changes" 0
  check "it is tried again" no ls .onda/build/*/no-chip.txt 2> /dev/null
  # each engine keeps its last build, and its objects
  engine() { printf 'title = Test\nengine = %s\n' $1 > onda.conf; }
  engine c; shots "the other engine" 0
  engine metal; shots "and back" 0; check "and back: nothing is built" is "$(cat "$TMP/err")" ""
  engine c; shots "and there again" 0; check "nor there" is "$(cat "$TMP/err")" ""
  echo '// a word' >> other.c
  shots "a change" 0; again "a change" other.c
  engine metal; shots "the change for the chip" 0; again "the change for the chip" other.c
  check "one build for each is kept" is \
    "$(ls .onda/build | sed 's/-.*//' | tr '\n' ' ')" "c metal "
}

onda_tests() { # an engine of which a file is written in Onda
  local first own=$HOME_DIR/language/own engine=$HOME_DIR/engine
  /bin/cp -Rf "$engine" "$TMP/engine in C"
  mkdir -p "$own" && /bin/cp -f "$REPO"/language/own/* "$own/" || exit 2
  /bin/cp -f "$REPO/bin/onda-language" "$HOME_DIR/bin/"
  printf '#ifdef ONDA_ENGINE\n#include "engine-onda.c"\n#endif\n' > "$engine/glue.c"
  number() { printf 'use system\nexport fn number_in_onda() -> int = %s\n' "$1"; }
  number 1 > "$engine/number.onda"
  sed -e 's/printf("\\t%s\\n", film\.shots\[i\]\.name);/printf("\\t%s %d\\n", film.shots[i].name, number_in_onda());/' \
    -e 's/^#include "onda.h"/&\nint number_in_onda(void);/' "$TMP/engine in C/main.c" > "$engine/main.c"
  # the C out of Onda wants the engine's vectors and noise, which the stand-in's onda.h does not have
  { echo '#ifdef ONDA_RUN_'
    awk '/^#if __has_include\("onda.h"\)/ {f = 1} /^#endif/ {f = 0} f == 2; f && /^#else/ {f = 2}' "$own/onda-run.h" |
      sed -e '/} V;/d' -e 's/noise_(/noise(/g' -e 's/wander_(/wander(/g'
    echo '#endif'; } >> "$engine/onda.h"
  workspace onda
  sees "Onda" "tree shape engine none 1"; first=$(program)
  check "Onda: glue.c is compiled" grep -qw glue.c <(compiled)
  check "Onda: its C is in the build" grep -q number_in_onda .onda/build/*/engine-onda.c
  sees "Onda, unchanged" "tree shape engine none 1"
  check "Onda, unchanged: nothing to do" is "$(grep -vc -e --version "$CCS")" 0
  number 2 > "$engine/number.onda"
  sees "Onda, a change" "tree shape engine none 2"; again "Onda, a change" glue.c
  number 1 > "$engine/number.onda"
  sees "Onda, and back" "tree shape engine none 1"; again "Onda, and back" ""
  check "Onda, and back: the same program" is "$(program)" "$first"
  echo '// a word' >> "$engine/number.onda"
  sees "Onda, a comment" "tree shape engine none 1"; again "Onda, a comment" ""
  touch "$engine"/* "$own"/* "$HOME_DIR/bin/onda-language"
  shots "Onda, only new times" 0; check "Onda, only new times: no build" is "$(cat "$TMP/err")" ""
  printf 'use system\nfn more() -> int = 3\n' > "$engine/more.onda"
  sed -i.old 's/= 1$/= more()/' "$engine/number.onda"; rm "$engine/number.onda.old"
  sees "Onda, a file more" "tree shape engine none 3"; again "Onda, a file more" glue.c
  mv "$engine/more.onda" "$engine/another.onda"
  sees "Onda, another name for it" "tree shape engine none 3"
  rm "$engine/another.onda"
  shots "Onda, a file less" 1
  check "Onda, a mistake: where" grep -q "engine/number.onda:2:.*nothing here is called more" "$TMP/err"
  check "Onda, a mistake: whose" grep -qx "onda: the engine did not compile" "$TMP/err"
  check "Onda, a mistake: no program" is "$(tones)" ""
  number 1 > "$engine/number.onda"; sees "Onda, without it" "tree shape engine none 1"

  # what the compiler reads, and the compiler
  echo '// a word' >> "$own/system.onda"
  sees "Onda, system.onda" "tree shape engine none 1"; again "Onda, system.onda" ""
  check "Onda, system.onda: a build" grep -q "building" "$TMP/err"
  echo '// a word' >> "$own/shapes.onda"
  shots "Onda, what is only for films" 0; check "Onda, what is only for films: no build" is "$(cat "$TMP/err")" ""
  echo '// a word' >> "$own/onda-run.h"
  sees "Onda, onda-run.h" "tree shape engine none 1"; again "Onda, onda-run.h" glue.c
  mv "$HOME_DIR/bin/onda-language" "$HOME_DIR/bin/before"
  shots "Onda, no compiler" 2
  check "Onda, no compiler: it says so" grep -q "there is no compiler for Onda at .*Run make" "$TMP/err"
  printf '#!/bin/sh\n"%s" "$@" && sed "s/return 1;/return 7;/" "$5" > "$5.new" && mv "$5.new" "$5"\n' \
    "$HOME_DIR/bin/before" > "$HOME_DIR/bin/onda-language"
  chmod +x "$HOME_DIR/bin/onda-language"
  sees "Onda, another compiler" "tree shape engine none 7"; again "Onda, another compiler" glue.c
  mv "$HOME_DIR/bin/before" "$HOME_DIR/bin/onda-language"
  sees "Onda, the first one" "tree shape engine none 1"

  # files that the graphics chip uses, too: a program of their own beside the other
  mkdir "$engine/both"
  printf 'use system\nexport fn half_in_onda() -> int = 6\n' > "$engine/both/half.onda"
  printf '#define BORDER_ static\n#include "both-onda.c"\nint number_of_both(void) { return half_in_onda(); }\n' \
    > "$engine/both.c"
  sed -i.old -e 's/, number_in_onda()/, number_in_onda() + number_of_both()/' \
    -e 's/^int number_in_onda(void);/&\nint number_of_both(void);/' "$engine/main.c"; rm "$engine/main.c.old"
  sees "Onda for both" "tree shape engine none 7"
  check "Onda for both: glue.c is not compiled again" is "$(compiled | grep -cw glue.c)" 0
  check "Onda for both: its C is in the build" grep -q half_in_onda .onda/build/*/both-onda.c
  sed -i.old 's/= 6/= 8/' "$engine/both/half.onda"; rm "$engine/both/half.onda.old"
  sees "Onda for both, a change" "tree shape engine none 9"; again "Onda for both, a change" both.c
  echo '// a word' >> "$engine/both/half.onda"
  sees "Onda for both, a comment" "tree shape engine none 9"; again "Onda for both, a comment" ""
  number 2 > "$engine/number.onda"
  sees "Onda beside both, a change" "tree shape engine none 10"; again "Onda beside both, a change" glue.c
  number 1 > "$engine/number.onda"
  mv "$engine/both/half.onda" "$engine/both/another.onda"
  sees "Onda for both, another name" "tree shape engine none 9"
  echo 'fn' >> "$engine/both/another.onda"
  shots "Onda for both, a mistake" 1
  check "Onda for both, a mistake: where" grep -q "engine/both/another.onda:4:" "$TMP/err"
  rm -r "$engine/both" "$engine/both.c"
  sed -i.old -e 's/ + number_of_both()//' -e '/^int number_of_both/d' "$engine/main.c"; rm "$engine/main.c.old"
  sees "Onda, without both" "tree shape engine none 1"

  # saved while cc is at work
  number 4 > number.new; echo '// a word' >> film.c
  FAKE=onda sees "Onda, saved while cc is at work" "tree shape engine none 4"
  first=$(program); rm -rf .onda
  sees "Onda, from nothing" "tree shape engine none 4"
  check "Onda, from nothing: the same program" is "$(program)" "$first"
  rm -rf "$engine"; mv "$TMP/engine in C" "$engine"
}

engines=c; [ "$(uname)" != Darwin ] || engines="c metal"
: > "$TMP/out"; : > "$TMP/err"
for ENGINE in $engines; do all_tests; onda_tests; done
if [ "$(uname)" = Darwin ]; then chip_tests; else echo "skipped: builds for the graphics chip need a Mac"; fi
echo "$GOOD checks passed, $BAD failed"
[ $BAD = 0 ] && echo "PASSED" || { echo "FAILED"; exit 1; }
