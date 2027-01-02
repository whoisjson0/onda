#!/bin/bash
# Tests the onda command: every command, option, message and exit status, and what happens when
# programs fail, hang or are stopped.
#
#   tests/cli.sh           with the small stand-in engine in tests/cli_engine
#   tests/cli.sh --real    with engine/ and templates/ of this repository
#
# Needs bin/onda (run make) and ffmpeg. Works in a temporary folder under build/.
# Exit status: 0 all tests passed, 1 some failed, 2 the tests could not run.
set -u
# Started with & in a script, or with nohup, everything here would ignore signals that the tests
# send, and a shell cannot undo that.
[ "${CLI_TEST:-}" = ready ] ||
  CLI_TEST=ready exec perl -e '@SIG{qw(INT TERM HUP)} = ("DEFAULT") x 3; exec @ARGV' bash "$0" "$@"
unset CLI_TEST
unset ONDA_TEST ONDA_HOME CDPATH
HERE=$(cd "$(dirname "$0")" && pwd) || exit 2
REPO=$(dirname "$HERE")
REAL=0
case "${1:-}" in
  '') ;;
  --real) REAL=1;;
  *) sed -n '5,6s/^# *//p' "$0" >&2; exit 2;;
esac
[ -x "$REPO/bin/onda" ] || { echo "cli: there is no bin/onda. Run make" >&2; exit 2; }
FFMPEG=$(command -v ffmpeg) && command -v ffprobe > /dev/null || { echo "cli: needs ffmpeg" >&2; exit 2; }
mkdir -p "$REPO/build"
# A space and a quote in every path of every test.
TMP=$(mktemp -d "$REPO/build/cli's test.XXXXXX") && TMP=$(cd "$TMP" && pwd -P) || exit 2
# A test that hangs is stopped from outside; onda ends what it started.
LIMIT=$((REAL ? 900 : 600))
(sleep $LIMIT && { echo "FAILED: the tests hang, stopped after $LIMIT s"; pkill -TERM -f "$TMP/onda"; kill $$; }) 2> /dev/null & WATCH=$!
trap 'pkill -P $WATCH; chmod -R u+w "$TMP"; rm -rf "$TMP"' EXIT
trap "exit 1" TERM INT

HOME_DIR=$TMP/home
mkdir -p "$HOME_DIR/bin"
/bin/cp -f "$REPO/bin/onda" "$HOME_DIR/bin/"
if [ $REAL = 1 ]; then
  /bin/cp -Rf "$REPO/engine" "$REPO/templates" "$HOME_DIR/" || exit 2
  mkdir "$HOME_DIR/language" && /bin/cp -Rf "$REPO/language/own" "$HOME_DIR/language/" &&
    /bin/cp -f "$REPO/bin/onda-language" "$HOME_DIR/bin/" || exit 2 # for the engine's files in Onda
else
  /bin/cp -Rf "$HERE/cli_engine" "$HOME_DIR/engine"
  /bin/cp -Rf "$REPO/templates" "$HOME_DIR/templates"
  /bin/cp -f "$HERE/cli_film.c" "$HOME_DIR/templates/film.c"
fi
ln -s "$HOME_DIR/bin/onda" "$TMP/linked"
ln -s linked "$TMP/onda" # a link to a link, as with /opt/homebrew/bin
onda() { PATH=${ONDA_PATH:-$PATH} "$TMP/onda" "$@"; }

GOOD=0 BAD=0
pass() { GOOD=$((GOOD + 1)); }
flunk() {
  BAD=$((BAD + 1))
  echo "FAILED: $1"
  sed 's/^/    out: /' "$TMP/out"
  sed 's/^/    err: /' "$TMP/err"
}
check() { # NAME COMMAND...: the command must succeed
  local name=$1; shift
  if "$@"; then pass; else flunk "$name"; fi
}
run() { # NAME STATUS ARGUMENTS...
  local name=$1 want=$2 got; shift 2
  onda "$@" > "$TMP/out" 2> "$TMP/err"; got=$?
  if [ $got = "$want" ]; then pass; else flunk "$name: status $got, not $want"; fi
}
out() { grep -qF -- "$1" "$TMP/out" && pass || flunk "standard output lacks: $1"; }
err() { grep -qF -- "$1" "$TMP/err" && pass || flunk "standard error lacks: $1"; }
wrong() { # MESSAGE ARGUMENTS...: status 2, the message, nothing on standard output
  local message=$1; shift
  run "$*" 2 "$@"
  err "onda: "
  err "$message"
  check "silent standard output: $*" test ! -s "$TMP/out"
}
no() { ! "$@"; }
edit() { sed "$@" film.c > f && mv f film.c; }
frames() { ffprobe -v error -count_frames -select_streams v -show_entries stream=nb_read_frames -of csv=p=0 "$1"; }
size_of() { ffprobe -v error -select_streams v -show_entries stream=width,height -of csv=p=0 "$1"; }
is() { [ "$1" = "$2" ] || { echo "    got \"$1\", not \"$2\""; false; }; }
parts() { find . -name '*.part*' | grep .; }
until_seen() { # TEXT FILE: waits up to 10 seconds, or a minute for the real engine
  local i
  for ((i = 0; i < (REAL ? 1200 : 200); i++)); do
    grep -qF -- "$1" "$2" 2>/dev/null && return; sleep .05
  done
  false
}
WIDTH=$((162 + $$ % 500 * 2)) # only renders that hang use this size, so two runs of these tests can tell theirs apart
running() {
  pgrep -f "[s]cale=$WIDTH:90|[f]ilm $WIDTH 90|[n]v12 -s ${WIDTH}x90|[f]ilm -chip -nv12 $WIDTH 90" > /dev/null
}
workspace() { # FOLDER: a fresh one with the test film, entered
  cd "$TMP" && rm -rf "$1" && onda new workspace -n "$1" --language c > /dev/null &&
    /bin/cp -f "$HERE/cli_film.c" "$1/film.c" && cd "$1" &&
    printf 'title = Test\nsize = 160x90\nquality = draft\nengine = c\n' > onda.conf || { echo "cli: no workspace" >&2; exit 2; }
}
: > "$TMP/out"; : > "$TMP/err"

# ---- help and wrong use
cd "$TMP" || exit 2
run "help" 0 help; out "onda new workspace -n NAME"; out "--engine E"; out "--encoder E"
out "onda check"; out "onda explain NAME"; out "--language L"
run "--help" 0 --help; /bin/cp -f "$TMP/out" help.txt
for command in new add render still sheet compare play live gif sound check explain ask shots what \
  guide help; do
  run "$command --help" 0 $command --help; /bin/cp -f "$TMP/out" one.txt
  check "$command: its name first" is "$(head -1 one.txt | cut -d' ' -f1,2)" "onda $command"
  check "$command: an example" grep -q "^example: onda $command" one.txt
  check "$command stands in onda help" grep -q "^onda $command" help.txt
  run "help $command" 0 help $command; check "help $command is the same" cmp -s "$TMP/out" one.txt
done
version=$(sed -n 's/^#define ONDA_VERSION "\([^"]*\)".*/\1/p' "$REPO/cli/cli.h")
check "the version is three numbers" grep -qxE '[0-9]+\.[0-9]+\.[0-9]+' <<< "$version"
for option in --version -v; do run "$option" 0 $option; check "$option: the version" is "$(cat "$TMP/out")" "onda $version"; done
check "--version stands in onda help" grep -q "^onda --version" help.txt
wrong '"5" is one argument too many. Write: onda --version' --version 5
wrong 'no command "rendr". There are: new, add, render, ' help rendr
run "no command" 2; err "onda render"
wrong 'no command "paint"' paint
wrong "this is not a workspace (no onda.conf here or above). Make one with: onda new workspace -n \"Name\"" render
wrong "not a workspace" still 1
wrong "not a workspace" shots

# ---- new workspace
title="The squirrel and his wonderous forest"
folder=the-squirrel-and-his-wonderous-forest
run "new" 0 new workspace -n "$title" --language c; out "$folder"
check "its files" is "$(cd $folder && find . | sort | tr '\n' ' ')" \
  ". ./.gitignore ./AGENTS.md ./CLAUDE.md ./film.c ./onda.conf "
check "title in onda.conf" grep -qx "title = $title" $folder/onda.conf
check "title in CLAUDE.md" grep -qx "# $title" $folder/CLAUDE.md
check "no path of this machine" no grep -rqF -e "$HOME_DIR" -e "$REPO" -e "$HOME" $folder
check "no mark is left" no grep -rqE '@(TITLE|ENGINE|ONDA|DRAW)@' $folder
drawn=c; [ "$(uname)" != Darwin ] || drawn=metal
check "engine in onda.conf" grep -qx "engine = $(printf '%-9s' $drawn) # c, or metal: the graphics chip of a Mac" \
  $folder/onda.conf
check "AGENTS.md is a link" is "$(readlink $folder/AGENTS.md)" CLAUDE.md
check ".gitignore" is "$(tr '\n' ' ' < $folder/.gitignore)" "/.onda/ /out/ "
check "CLAUDE.md is short" test "$(wc -l < $folder/CLAUDE.md)" -lt 70
echo mine > $folder/film.c
wrong "$folder exists already" new workspace -n "$title"
check "nothing was overwritten" is "$(cat $folder/film.c)" mine
name() { run "new: $1" 0 new workspace -n "$1"; check "folder of: $1" test -f "$2/onda.conf"; }
name "Don't  STOP!" dont-stop
name "It’s late" its-late
name "--jobs 3" jobs-3
name "Größe & Überfluß/..: 7" "größe-Überfluß-7"
name '$(touch hacked) `x` "q" \n' touch-hacked-x-q-n
name "Track #9 @ENGINE@" track-9-engine
check "a # in the title" grep -qx "title = Track #9 @ENGINE@" track-9-engine/onda.conf
name "$(printf 'word%.0s-' 1 2 3 4 5 6 7 8 9 10 11 12 13 14)" \
  word-word-word-word-word-word-word-word-word-word-word-word
name "$(printf 'ö%.0s' {1..40})" "$(printf 'ö%.0s' {1..30})"
# a film in Onda: only its folder. What onda does with the film: tests/language.sh
run "new, in C" 0 new workspace -n "In C" --language c; check "in C" test -f in-c/film.c
run "new, Onda is named" 0 new workspace -n "In Onda" --language onda; check "in Onda" test -f in-onda/film.onda; rm -r in-onda
run "new, in Onda" 0 new workspace -n 'In "Onda" {n} @ENGINE@'
folder=in-onda-n-engine
check "in Onda: its files" is "$(cd $folder && find . | sort | tr '\n' ' ')" \
  ". ./.gitignore ./AGENTS.md ./CLAUDE.md ./film.onda ./onda.conf "
check "in Onda: the title is quoted" grep -qF 'film "In \"Onda\" \{n} @ENGINE@" {' $folder/film.onda
check "in Onda: title in CLAUDE.md" grep -qxF '# In "Onda" {n} @ENGINE@' $folder/CLAUDE.md
check "in Onda: no path of this machine" no grep -rqF -e "$HOME_DIR" -e "$REPO" -e "$HOME" $folder
check "in Onda: its CLAUDE.md is short" test "$(wc -l < $folder/CLAUDE.md)" -le 90
before=$(find . | sort)
wrong '--language must be c or onda, not "sea"' new workspace -n x --language sea
wrong "--language needs a value" new workspace -n x --language
wrong "no letter or digit" new workspace -n "?! ..."
wrong "no letter or digit" new workspace -n ""
wrong "no letter or digit" new workspace -n "$(printf '\200%.0s' {1..70})" # not UTF-8
wrong "line break" new workspace -n "one
two"
wrong "needs a name" new workspace
wrong "-n needs a value" new workspace -n
wrong "onda new workspace -n" new
wrong "not expected" new workspace -n a b
: > taken; ln -s nowhere dangling
wrong "taken exists already" new workspace -n Taken
wrong "dangling exists already" new workspace -n Dangling
rm taken dangling
# A disk that cannot rename without replacing, like exFAT: a library gives its answer. With a file
# "meanwhile" somebody else makes the folder just then.
cat > disk.c <<'X'
#include <errno.h>
#include <stdio.h>
#include <sys/stat.h>
#include <unistd.h>
static int no(const char *to, int why) {
  if (!access("meanwhile", F_OK))
    mkdir(to, 0700);
  return mkdir("asked", 0700), errno = why, -1;
}
#ifdef __APPLE__
static int rename_on(const char *from, const char *to, unsigned how) { return no(to, ENOTSUP); }
__attribute__((used, section("__DATA,__interpose"))) static const void *const swap[] = {rename_on, renamex_np};
#else
int renameat2(int a, const char *from, int b, const char *to, unsigned how) { return no(to, EINVAL); }
#endif
X
cc -w -shared -fPIC -o disk.so disk.c
on_exfat() { DYLD_INSERT_LIBRARIES=./disk.so LD_PRELOAD=./disk.so run "$@"; check "$1: asked" rmdir asked; }
on_exfat "new on exFAT" 0 new workspace -n exFAT
check "its files" is "$(find exfat | wc -l | tr -d ' ')" 6; rm -r exfat; : > meanwhile
on_exfat "new on exFAT, too late" 1 new workspace -n exFAT; err "cannot make the folder exfat: File exists"
check "nothing was replaced" rmdir exfat; rm disk.* meanwhile
mkdir shut && chmod 555 shut
if [ -w shut ]; then echo "skipped: a folder that cannot be written, for root may write everywhere"; else
  cd shut && run "a folder that cannot be written" 1 new workspace -n x; err "cannot make a folder here"; cd ..
fi
rmdir shut
mkdir -p broken/templates && /bin/cp -f "$HOME_DIR/templates/onda.conf" broken/templates/
ONDA_HOME=broken run "missing templates" 1 new workspace -n x --language c
err "templates/film.c"; err "Nothing was changed"
rm -r broken
check "failures leave nothing behind" is "$(find . | sort)" "$before"
ONDA_HOME=nowhere wrong "ONDA_HOME is nowhere" new workspace -n x

# ---- the first render
if [ $REAL = 1 ]; then # the film from the template, as a new user gets it
  onda new workspace -n as-it-is > /dev/null
  cd as-it-is && run "a new workspace as it is: a still" 0 still 1 --size 320x180
  run "and a video of it" 0 render --size 160x90 --quality draft # a still does not say what drew it
  if [ "$(uname)" = Darwin ]; then
    out "on the graphics chip"; check "the chip is not refused" no grep -q "cannot" "$TMP/err"
  fi
  cd ..
  onda new workspace -n fresh --language c > /dev/null
  cd fresh && sed 's/^engine = [a-z]*/engine = c/' onda.conf > f && mv f onda.conf
  run "the template's still" 0 still 1 --size 320x180
  check "its size" is "$(size_of out/still-0001.00.png)" 320,180
  run "what its still shows" 0 what 1 50%,95% 50%,2%; out "at 640,684: grass, id 1; "; out "at 640,14: the sky."
  run "why one sees its roof" 0 why roof 1; out "roof is seen at 0:01.00: "; out "  triangles 24"; out "hut hides "
  wrong 'there is no thing and no material "rof". The nearest: roof' why rof 1
  /bin/cp -f out/still-0001.00.png with.png
  run "its still without the roof" 0 still 1 --size 320x180 --without roof; out "out/still-0001.00-without-roof.png"
  check "is another picture" no cmp -s with.png out/still-0001.00-without-roof.png
  run "its still without an unknown thing" 2 still 1 --without rof; err 'there is no material "rof" to leave out'
  run "the template's sheet" 0 sheet; out "done: out/fresh-sheet.png (12 pictures of 480x270, 1472x1312)"
  out "nothing jumps"; check "nothing jumps in the template" no grep -q "something jumps" "$TMP/out"
  # a crate that is there from 3 s on, and at 5 s is three metres further at once; from 6 s on speed lines
  edit 's|^static void world(Frame \*f) {|&\
  if (f->t >= 6)\
    f->focus.amount = .5f, f->focus.x = .5f, f->focus.y = 1;\
  if (f->t >= 3)\
    box(f, v3(f->t < 5 ? 9 : 12, height(9, 0) + 2, -4), v3(2, 0, 0), v3(0, 2, 0), v3(0, 0, 2), (Part){HUT, GRAIN_Y, 9});|'
  run "a sheet of a film with two faults" 0 sheet --count 3; out "(3 pictures of "
  out "something jumps, the worst first:"; out "  0:03.00 (shot 1), "; out "  0:05.00 (shot 1), "
  out "speed lines, or what \`over\` draws, begin or end: 0:06.00 (shot 1)"
  check "only these" is "$(grep -c "^  " "$TMP/out")" 2
  cd ..
fi
workspace plain
run "shots" 0 shots
check "four shots and a heading" is "$(wc -l < "$TMP/out" | tr -d ' ')" 5
out '1  0:00.00  0:00.50     0.50  First, "quoted"'; out '3  0:01.50  0:03.00     1.50  Third; $(touch hacked) %d'
err "building the film"
run "shots again" 0 shots; check "no second build" test ! -s "$TMP/err"
run "render" 0 render
out "4 shots, 160x90, draft, "; out " at a time"
out "shot 2 done"; out "(4 of 4)"; out '  Third; $(touch hacked) %d'; out "done: out/plain-160x90.mp4 (0:03.5, "
check "a log for each piece" is "$(ls .onda/log | tr '\n' ' ')" "01-1.txt 02-1.txt 03-1.txt 04-1.txt "
check "no part is left" no parts
check "84 frames" is "$(frames out/plain-160x90.mp4)" 84
check "size" is "$(size_of out/plain-160x90.mp4)" 160,90
if [ $REAL = 0 ]; then # the colour of the first frame of each shot
  colours=$(ffmpeg -v error -i out/plain-160x90.mp4 -vf "select='eq(n,0)+eq(n,12)+eq(n,36)+eq(n,72)',scale=1:1" \
    -fps_mode passthrough -f rawvideo -pix_fmt rgb24 - | od -An -v -tu1 | tr -s ' \n' ' ' |
    awk '{for (i = 1; i <= NF; i += 3) printf "%s%s%s ", ($i > 100 ? "R" : ""), ($(i + 1) > 100 ? "G" : ""), ($(i + 2) > 100 ? "B" : "")}')
  check "shots in film order" is "$colours" "R G B RGB "
fi
run "render again" 0 render; out "; 4 already done"; check "nothing drawn" no grep -q "^shot" "$TMP/out"

# ---- one shot, ranges, passes, sizes, rate, quality
run "one shot" 0 render 2; out "1 shot, 160x90"; out "1 already done"; out "done: out/plain-160x90-shot02.mp4 (0:01.0, "
check "24 frames" is "$(frames out/plain-160x90-shot02.mp4)" 24
run "range" 0 render 2-3 --pass 2; out "pass 2"
check "range and pass in the name" is "$(frames out/plain-160x90-shots02-03-pass2.mp4)" 60
run "options" 0 render 1 --size 200x100 --quality normal --jobs 1; out "200x100, normal, 1 at a time"
check "scaled down to size" is "$(size_of out/plain-200x100-shot01.mp4)" 200,100
run "480p by numbers" 0 render 4 --size 854x480 --quality high
check "named 480p" is "$(size_of out/plain-480p-shot04.mp4)" 854,480
run "--jobs 2" 0 render 1 --jobs 2; out ", 2 at a time"
printf '# a comment\n\n title=Test \r\nfps = 12 # slow\nsize = 160x90\t# small\nquality = draft\nengine = c\n' > onda.conf
run "12 a second" 0 render; check "42 frames" is "$(frames out/plain-160x90.mp4)" 42
printf 'title = Test\nsize = 160x90\nquality = draft\nengine = c\n' > onda.conf

wrong "no shot 5. This film has shots 1 to 4" render 5
wrong "no shot 9" render 3-9
for bad in 0 3-2 x 1- 1.5; do wrong "is no shot" render $bad; done
wrong "too many" render 1 2
wrong "too many" shots 1
wrong "too many" check 1
wrong "which name?" explain
wrong "onda explain is for films written in Onda" explain height
wrong "what, and at which moment?" ask; wrong "what, and at which moment?" ask t
wrong "what, and at which moment?" ask " " 1
wrong "is no time" ask t soon
wrong "ends before it begins" ask t 0:03-0:02
wrong "is one argument too many" ask t + 1 0:03
wrong "--every is for a stretch" ask t 1 --every 3
wrong "no option --fit" ask t 1 --fit 3MB
wrong "onda ask is for films written in Onda" ask t 1
for bad in 721p 161x90 160x 8x8 x 99999x90 160x90x2; do wrong "--size must be" render --size $bad; done
wrong "--quality must be" render --quality best
for bad in 0 5 x; do wrong "--pass must be" render --pass $bad; done
for bad in 0 -1 many 1.5; do wrong "--jobs must be" render --jobs $bad; done
wrong "--size needs a value" render --size
wrong "no option --fast" render --fast
wrong "no option --language" still 1 --language onda
wrong '--engine must be c or metal, not "gpu"' render --engine gpu
wrong '--engine must be c or metal, not "C"' still 1 --engine C
wrong '--encoder must be x264 or hevc, not "h264"' render --encoder h264
wrong "--engine needs a value" render --engine
wrong "--encoder needs a value" render --encoder

# ---- what a picture shows at a place
run "what" 0 what 1.25 100,50; out "0:01.25 at 100,50: "
check "always the same facts" is "$(grep '^  ' "$TMP/out" | cut -c3-12 | sed 's/ *$//' | tr '\n' ,)" \
  "material,id,thing,line,library,called at,place,distance,tone,light,to light,shadow of,colour,behind,over,"
run "several places" 0 what 1.25 1,0 2,3 3,3 4,4
check "a sentence for each" is "$(grep -c "^0:01.25 at " "$TMP/out")" 4
check "the facts for each" is "$(grep -c "^  material " "$TMP/out")" 4
out "this film is written in C, which does not tell by which function a thing is made"
run "in hundredths" 0 what 1.25 50%,100% 0%,0%; out "at 80,89: "; out "at 0,0: "
if [ $REAL = 0 ]; then # what the stand-in answers
  run "what" 0 what 1.25 100,50; out "0:01.25 at 100,50: Ground, id 1; 9.50 m away. The sun lights it, in the lit tone."
  out "  place     1.00 0.00 -2.50"; out "  shadow of -"
  run "several places" 0 what 1.25 1,0 2,3 3,3 4,4
  out "0:01.25 at 1,0: the sky. Drawn over it: a line."
  out "at 2,3: Veil, id 7, made by curtain at film.onda:7, called at film.onda:9; 3.00 m away. It lies in the shadow of Roof, id 2, made by roof at library/hut/hut.onda:3, in the library hut. It is a veil; behind it is Wall, id 4."
  out "  thing     curtain"; out "  called at film.onda:9"
  out "It lies in the shadow of Hill, id 6, which only casts it."
  out "It faces away from the light, so it is in the shade tone."
  ONDA_CALLS=$PWD/calls run "asks once" 0 what 1.25 7,8 9,9
  check "asks once" is "$(cat calls)" "160 90 4 -report 30 24 7,8 9,9"; rm -f calls
  check "nothing is said of short work" no grep -q "works out" "$TMP/out"
  ONDA_TEST=slow run "long work of the film" 0 what 1.25 7,8
  out "the film works out its own values first, before any picture: 7.1 s"
  ONDA_TEST=mute run "no answer" 1 what 1.25 7,8; err "the film ended by itself before the answer"
else # the hut on the hill
  cd ../as-it-is; run "what: the land and the sky" 0 what 1 50%,40% 50%,2%
  out "0:01.00 at 640,288: Ground, id 1; "; out "The sun lights it, in the lit tone."; out "0:01.00 at 640,14: the sky."
  run "what: a wall of the hut" 0 what 1 47%,56%; line=film.onda:$(grep -n "Hut(grain: .y, id: 1)" film.onda | cut -d: -f1); out ": Hut, id 1, made by world at $line; "
  out "  thing     world"; out "  line      $line"; cd ../plain
fi
wrong "which moment, and where in the picture?" what
wrong "which moment, and where in the picture?" what 1.25
wrong "is no time" what x 1,1
wrong "its last picture is at" what 9:00 1,1
for bad in 160,0 0,90 5 5,5,5 -5,5 x,1 101%,0% 1.5,2; do
  case $bad in -*) wrong "has no option" what 1 $bad;; *) wrong "is no place in a picture of 160x90" what 1 $bad;; esac
done

# ---- why one sees a thing or not
if [ $REAL = 0 ]; then # what the stand-in answers
  run "why" 0 why Cloud 1.25
  out "Cloud is there at 0:01.25, but nothing of it is seen: Dust hides 33 % of it, Sail hides under 1 % of it, 67 % lies outside the picture."
  check "always the same numbers" is "$(grep '^  ' "$TMP/out" | cut -c3-12 | sed 's/ *$//' | tr '\n' ,)" \
    "triangles,seen,points,hidden,by,outside,faded,small,off,"
  out "  triangles 3,000"; out "  by        Dust 998, Sail 2"
  /bin/cp -f "$TMP/out" one.txt; run "by the library's name" 0 why cumulus.puffs 1.25
  check "the same numbers" is "$(sed 1d "$TMP/out")" "$(sed 1d one.txt)"
  run "what is seen" 0 why sail 1.25
  out "sail is seen at 0:01.25: it covers 10 % of the picture. Of its triangles 40 % are seen; Dust hides 30 % of it, 20 % lies behind others of its own, 10 % lies outside the picture."
  run "all of it is seen" 0 why Dust 1.25; out "Dust is seen at 0:01.25: it covers under 1 % of the picture."
  run "one thing hides it" 0 why Door 1.25
  out "Door is there at 0:01.25, but nothing of it is seen: Dust hides 98 % of it, 3 % has faded. onda still 0:01.25 --without Dust shows what lies behind Dust."
  run "nothing makes it" 0 why kite 1.25; out "kite is not there at 0:01.25: nothing makes it then."
  wrong 'there is no thing and no material "Clod". The nearest: Cloud, ' why Clod 1.25
else # the hut on the hill, with a door that is there from 3 s on
  cd ../as-it-is; sed 's/^  box(.*Door(.*/  if t > 3 {\
  &\
  }/' film.onda > f && mv f film.onda
  run "why: what is seen" 0 why Hut 1; out "Hut is seen at 0:01.00: it covers "; out "Roof hides "
  check "always the same numbers" is "$(grep '^  ' "$TMP/out" | cut -c3-12 | sed 's/ *$//' | tr '\n' ,)" \
    "triangles,seen,points,hidden,by,outside,faded,small,off,"
  run "why: not yet there" 0 why Door 1; out "Door is not there at 0:01.00: nothing makes it then."
  run "why: there by now" 0 why Door 3.5; out "Door is seen at 0:03.50"
  wrong 'there is no thing and no material "Hot". The nearest: ' why Hot 1; err "Hut"; cd ../plain
fi
wrong "which thing or material, and when?" why
wrong "which thing or material, and when?" why Cloud
wrong "one argument too many" why Cloud 1 2
wrong "is no time" why Cloud soon

# ---- without some things, or with some only
if [ $REAL = 0 ]; then
  rm -f calls; ONDA_CALLS=$PWD/calls run "without" 0 still 1.25 --without Cloud --without cumulus.puffs
  out "out/still-0001.25-without-Cloud-cumulus.puffs.png"
  check "the film is told" grep -q "^\[without	Cloud	cumulus.puffs\] 160 90 4 30 31" calls; rm -f calls
  run "only" 0 still 1.25 --only sail --pass 2; out "out/still-0001.25-pass2-only-sail.png"
  ONDA_PICK=$(printf 'without\tSail') ONDA_CALLS=$PWD/calls run "without the option" 0 still 1.25
  check "one from outside does not count" no grep -q '^\[' calls; rm -f calls
  run "a video without" 0 render 1 --without Cloud; out "without-Cloud.mp4"
  run "another without" 0 render 1 --without Sail; check "is drawn anew" no grep -q "nothing to draw" "$TMP/out"
else
  cd ../as-it-is; run "a plain still" 0 still 1 --size 320x180; run "without" 0 still 1 --size 320x180 --without Hut
  run "only" 0 still 1 --size 320x180 --only Hut; out "out/still-0001.00-only-Hut.png"
  check "three pictures that differ" is "$(for f in out/still-0001.00{,-without-Hut,-only-Hut}.png; do cksum < $f; done | sort -u | wc -l | tr -d ' ')" 3
  run "a video without" 0 render 1 --size 160x90 --quality draft --without Hut; out "without-Hut.mp4"; cd ../plain
fi
for command in still render sheet; do wrong 'a name after --without or --only is wrong' $command 1 --without Clod; done
err 'material "Clod" to leave out or to keep'
wrong "--without and --only do not go together" still 1 --without a --only b
wrong "takes the name of a thing or of a material" still 1 --without ../a
wrong "--without needs a value" still 1 --without
wrong "has no option --without" shots --without a

# ---- stills
run "still" 0 still 1.25; out "done: out/still-0001.25.png (0:01.25, shot 2 \"Zweite Größe\", t = 0.75 s of 1.00)"
check "size of the still" is "$(size_of out/still-0001.25.png)" 160,90
run "still with minutes" 0 still 0:03.4 --pass 1 --size 320x180
check "its name and size" is "$(size_of out/still-0003.40-pass1.png)" 320,180
if [ $REAL = 0 ]; then
  is_still() { is "$(ffmpeg -v error -i "$1" -vf scale=1:1 -f rawvideo -pix_fmt rgb24 - | od -An -tu1 | tr -s ' ' | sed 's/ *$//')" "$2"; }
  check "colour of the still" is_still out/still-0001.25.png " 0 200 0"
  onda still 0.4999 > /dev/null; check "last frame of shot 1" is_still out/still-0000.49.png " 200 0 0"
  onda still .5 2> /dev/null; onda still 0.5 > /dev/null; check "first frame of shot 2" is_still out/still-0000.50.png " 0 200 0"
fi
wrong "the film ends at 0:03.50; its last picture is at 0:03.46" still 3.5
run "that last picture" 0 still 0:03.46; out "done: out/still-0003.46.png (0:03.46, shot 4 \"Last\", t = 0.42 s of 0.50)"
wrong "the film ends" still 1:00
wrong "which moment" still
for bad in x 1:60 1:2:3 1. :5 1e3 0x1 "1 "; do wrong "is no time" still "$bad"; done

# ---- old pieces
pieces() { find .onda/pieces -name '*.mp4' | wc -l | tr -d ' '; }
onda render > /dev/null # the run at 12 a second replaced the pieces
touch ".onda/pieces/160x90-draft-pass4/03-dead.part.mp4" out/plain-x.2000000000.part.mp4 \
  out/plain-mine.part.mp4 out/still-x.2000000000.part.png \
  out/still-x.$$.part.png out/yours.part.mp4 out/yours.2000000000.part.mp4
n=$(pieces)
(echo "// a comment"; cat film.c) > f && mv f film.c
run "after a new comment" 0 render; err "building"; out "4 already done"
check "left parts are gone, others' files are not" is "$(parts | sort | tr '\n' ' ')" "./out/plain-mine.part.mp4 ./out/still-x.$$.part.png ./out/yours.2000000000.part.mp4 ./out/yours.part.mp4 "
rm out/*.part.*
edit 's/"Last"/"Very last"/'
run "after a change" 0 render; out "(1 of 4)"; out "Very last"
check "old pieces of this size are gone, others stay" is "$(pieces)" $((n - 1))
check "one build is kept" is "$(ls .onda/build | wc -l | tr -d ' ')" 1

# ---- onda.conf
conf() { printf "$1" > onda.conf; wrong "$2" shots; }
conf 'title = a\ncolour = red\n' 'onda.conf line 2: unknown key "colour"'
err "Known are title, size, fps, quality, engine and encoder"
conf 'title = a\nengine = gpu' 'onda.conf line 2: engine must be c or metal, not "gpu"'
conf 'title = a\nencoder = h265' 'onda.conf line 2: encoder must be x264 or hevc, not "h265"'
conf 'title = a\nengine = c\nengine = c' 'onda.conf line 3: engine is given a second time'
conf 'title = a\nencoder = hevc\n\nencoder = x264' 'onda.conf line 4: encoder is given a second time'
conf 'title = a\n\n#\nsize\n' 'onda.conf line 4: there is no "="'
conf 'title = a\nsize = 721x90\n' 'onda.conf line 2: size must be'
conf 'title = a\nfps = 11' 'onda.conf line 2: fps must be'
conf 'title = a\nfps = 61' 'onda.conf line 2: fps must be'
conf 'title = a\nfps = # none' 'onda.conf line 2: fps must be'
conf 'title = a\nquality = Best' 'onda.conf line 2: quality must be'
conf 'title = a\ntitle = b' 'onda.conf line 2: title is given a second time'
conf 'title =\n' 'onda.conf line 1: title must be'
conf 'size = 720p\n' 'onda.conf has no title'
printf 'title = Test\nsize = 160x90#\n' > onda.conf; wrong 'not "160x90#"' shots
conf '\xef\xbb\xbftitle = a\ncolour = red\n' 'onda.conf line 2: unknown key "colour"'
printf '\xef\xbb\xbftitle = Test\nsize = 160x90\n' > onda.conf; run "a byte order mark" 0 shots

# ---- messages of the compiler and the linker
workspace compile
line=$(($(wc -l < film.c) + 1))
echo 'static int heights = heigth;' >> film.c
run "a compile error" 1 render
# clang's words or gcc's; a quote may be up to 3 bytes
check "where and what" grep -qE "film.c:$line:22: error: (use of undeclared identifier .{1,3}heigth|.{1,3}heigth.{1,3} undeclared)" "$TMP/err"
err "onda: the film did not compile"
check "no build is left" no grep -rq . .onda/build --include=film
edit '$d'; echo 'static int unused_thing;' >> film.c
run "a compile warning" 0 shots
check "the warning" grep -qE "film.c:$line:12: warning: (unused variable .{1,3}unused_thing|.{1,3}unused_thing.{1,3} defined but not used)" "$TMP/err"
edit -e '$d' -e 's/^const Film film/const Film movie/'
run "no film" 1 shots; err "the film did not compile"; err 'onda: some .c file must define "const Film film"'
# a public variable with the name of one of the engine's; the builds from before are of no use here
/bin/cp -f "$HERE/cli_film.c" film.c
/bin/cp -Rf "$HOME_DIR" "$TMP/canvas-home"; rm -rf .onda/build
[ $REAL = 1 ] || echo 'int canvas;' >> "$TMP/canvas-home/engine/main.c" # the real engine has one
engines=c; [ "$(uname)" != Darwin ] || engines="c metal" # elsewhere metal says that there is no chip
for e in $engines; do
  echo 'float canvas;' >> film.c
  ONDA_HOME=$TMP/canvas-home run "a name of the engine's, $e" 1 render 1 --engine $e
  err canvas; err "onda: the film did not compile"
  err "onda: two files, or the film and the engine, have something of the same name. Write static before it"
  check "no word of the chip, $e" no grep -q "graphics chip" "$TMP/err"
  check "nothing is kept, $e" is "$(find .onda/build -name no-chip.txt; ls .onda/build/*/film 2> /dev/null)" ""
  edit '$d'; echo 'static float canvas;' >> film.c
  ONDA_HOME=$TMP/canvas-home run "the same, but static, $e" 0 render 1 --engine $e
  [ $e != metal ] || out "on the graphics chip"
  edit '$d'; rm -rf .onda/build
done
rm film.c; run "no .c file" 1 shots; err "there is no .c file"
/bin/cp -f -- "$HERE/cli_film.c" "-film @1.c"; echo 'int other(void) { return 1; }' > "@b c.c"
echo 'not C' > ._film.c; mkdir sub; echo 'not C' > sub/x.c
run "odd names of source files" 0 shots
ONDA_HOME=$TMP/plain wrong "there is no engine at $TMP/plain/engine" shots
mkdir "$TMP/few"
[ "$(uname)" = Darwin ] && hint=": brew install ffmpeg" || hint=" your package manager"
ONDA_PATH=$TMP/few wrong "ffmpeg is missing. Install it with$hint" render
ln -s "$FFMPEG" "$TMP/few/ffmpeg"
ONDA_PATH=$TMP/few wrong "cc is missing" render

# ---- odd folder names, subfolders, ONDA_HOME
cd "$TMP"
odd="-odd 'n\"ame é %d: \$(touch hacked)"
mv -- plain "$odd"; cd "./$odd"; /bin/cp -f "$HERE/cli_film.c" film.c
printf 'title = Test\nsize = 160x90\nquality = draft\nengine = c\n' > onda.conf
run "odd folder name" 0 render 1; out "done: out/$odd-160x90-shot01.mp4"
check "its video" test -s "out/$odd-160x90-shot01.mp4"
mkdir -p sub/deep; cd sub/deep
run "from a subfolder" 0 still 1; out "done: $TMP/$odd/out/still-0001.00.png"
(cd "$TMP" && ONDA_HOME=home "$TMP/home/bin/onda" shots 2>&1 | grep -q "not a workspace")
check "a relative ONDA_HOME" [ $? = 0 ]
cd ../..; check "nothing in the subfolder" is "$(find sub | wc -l | tr -d ' ')" 2
check "no shell ran anything" is "$(find "$TMP" -name hacked)" ""

# ---- a picture taken apart (engine/layers.c finds it out: tests/engine.sh; real films: tests/layers.sh)
workspace apart
if [ $REAL = 0 ]; then
  ONDA_TEST=layers run "layers" 0 layers 1.25
  out "0:01.25, from far to near"; out "done: out/apart-layers-0001.25.png (1120x"
  check "from far to near, with numbers" is "$(sed -n 's/.*   \([1-9] [a-z ]*\).*/\1/p' "$TMP/out" | tr '\n' ,)" "1 rain,2 cloud,3 the ground,1 more,"
  out "2.9 to 3.2 km          2.0 %     75 %   still     1 rain, film.onda:9 (material Veil), goes through cloud, film.onda:8"
  out "2.5 to 4.3 km           10 %      0 %   32 m/s    2 cloud, film.onda:8"; out "20 %"; out "1 more: bird"
  out "rain (film.onda:9) goes through cloud (library/sky/sky.onda:3, library sky): 1.5 % of the picture lie before it, 0.2 % behind. It is from 2.9 to 3.2 km, cloud from 2.5 to 4.3 km. Move it, end it at the edge of the other, or lift the other before it, \`f->layer = 1\` for cloud: onda guide layers. If it is meant, as mist among trees: the flag THROUGH in the material Veil"
  out "the strokes of Veil, rain (film.onda:9), stay where they are, only some of them come and go: 2.0 % of the picture."
  /bin/cp -f out/apart-layers-0001.25.png wrong.png
  run "layers, nothing wrong" 0 layers 1.25; out "nothing goes through anything, nothing stands still that should move"
  check "the picture says it, too" no cmp -s wrong.png out/apart-layers-0001.25.png
  ONDA_TEST=early run "layers of an early film" 0 layers 1; out "this film cannot have see-through things (early = 1)"
  ONDA_TEST=plain run "layers without a veil" 0 layers 1; out "nothing in it is see-through, so there was nothing to look at"
  ONDA_TEST=mute run "layers, no answer" 1 layers 1; err "the film ended by itself before the answer"
  # the same in the sheet
  ONDA_TEST=layers run "a sheet with faults" 0 sheet 1; out "2 see-through things looked at in 14 pictures. Something lies wrong, the worst first:"
  out "  0:00.00 to 0:01.46, most at 0:00.50: rain (film.onda:9) goes through cloud"; out "  0:00.00 to 0:01.96, most at 0:01.00: the strokes of Veil"
  check "what is small and passes is left out" is "$(grep -c "^  " "$TMP/out")" 2
  ONDA_TEST=layers run "with --all" 0 sheet 1 --all; check "it is told" is "$(grep -c "^  " "$TMP/out")" 3
  run "a sheet without" 0 sheet 1; out "2 see-through things looked at in 14 pictures: none goes through a thing or stands still"
  ONDA_TEST=early run "of an early film" 0 sheet 1; out "this film cannot have see-through things (early = 1)"
  ONDA_TEST=plain run "of one without a veil" 0 sheet 1; out "nothing in it is see-through"
  ONDA_TEST=mute run "a sheet, no answer" 1 sheet 1; err "the film ended by itself before it was looked through"
  rm -f calls; ONDA_CALLS=$PWD/calls run "part of the film" 0 sheet 0:01-0:02
  check "looks there only" grep -q -- "-faults 24 48 24$" calls; rm -f calls
fi
wrong "which moment? Write for example: onda layers 1:18.5" layers
wrong "is no time" layers soon
wrong "its last picture is at" layers 9:00
wrong "one argument too many" layers 1 2

# ---- the sheet
workspace looking
run "sheet" 0 sheet; out "done: out/looking-sheet.png (12 pictures of 480x270, 1472x1312)"
check "its size" is "$(size_of out/looking-sheet.png)" 1472,1312
check "nothing jumps, and it says so" is "$(sed -n 2p "$TMP/out")" "nothing jumps"
check "no part is left" no parts
run "sheet of one shot" 0 sheet 2 --count 5 --size 320x180 --pass 2
out "done: out/looking-sheet-shot02-pass2.png (5 pictures of 320x180, "
run "of some shots, fewer pictures than shots" 0 sheet 2-4 --count 1 --engine c --jobs 1
out "done: out/looking-sheet-shots02-04.png (1 picture of 480x270, "
run "more than there are drawings" 0 sheet 4 --count 200; out "(6 pictures of "
run "small" 0 sheet --size 32x32; out "(12 pictures of 32x32, 208x278)"
run "many" 0 sheet --count 60
check "never more than 4000 points" awk -F, '{exit !($1 <= 4000 && $2 <= 4000)}' <<< "$(size_of out/looking-sheet.png)"
wrong "no shot 5. This film has shots 1 to 4" sheet 5
wrong "there is no shot 10. This film has shots 1 to 4. For seconds write 0:08-0:10" sheet 8-10
wrong "no shot 75. This film has shots 1 to 4. For seconds write 0:02-1:15" render 2-75
run "a time without a 0" 0 still .5; out "out/still-0000.50.png"
wrong '"." is no time' still .
run "a stretch without a 0" 0 sheet .25-2 --count 6; out "looking-sheet-0000.25-0002.00.png (6 pictures of "
run "of a stretch by time" 0 sheet 0:00.25-0:02 --count 6; out "done: out/looking-sheet-0000.25-0002.00.png (6 pictures of "
run "to the very end" 0 sheet 3.0-3.5; out "(6 pictures of "
wrong "\"1:21\" is no shot. Write 5 for one shot, 5-9 for several or 1:21-1:31 for a stretch" sheet 1:21
wrong "\"0:03-0:02\" ends before it begins" sheet 0:03-0:02
wrong "\"0:0x\" is no time" sheet 0:01-0:0x
wrong "the film ends at 0:03.50; its last picture is at 0:03.46" sheet 0:01-0:04
wrong "the film ends at 0:03.50" sheet 0:09-0:10
wrong "\"0:1x\" is no time" render 0:09-0:1x
wrong "the film ends at 0:03.50" render 0:01-0:04
wrong "no option --all" render --all
wrong "--count must be" sheet --count 0
wrong "--count must be" sheet --count 201
wrong "no option --count" render --count 3
run "a still and its cost" 0 still 1; check "two lines" is "$(wc -l < "$TMP/out" | tr -d ' ')" 2
if [ $REAL = 0 ]; then
  out "1,234,567 triangles, 80,005 of them still; the film program needs 2.6 GB"
  ONDA_TEST=silent run "a film program that does not say it" 0 still 1; err "has not said what the picture costs"
  ONDA_TEST=nonsense run "one that says nonsense" 0 still 1; err "has not said what the picture costs"
else
  check "its cost" grep -qE "^[0-9,]+ triangles, [0-9,]+ of them still; the film program needs [0-9]+\.[0-9] GB$" "$TMP/out"
fi
check "nothing is left of it" no parts
cp out/still-0001.00.png one.png
for more in "--jobs 3" "--encoder x264" "--quality draft"; do
  run "a still with $more" 0 still 1 $more; check "the same picture with $more" cmp -s one.png out/still-0001.00.png
done
run "the list with what changes nothing" 0 shots --size 720p --engine c --jobs 2
wrong "no option --every" render --every 3
wrong "no option --crop" still 1 --crop 0,0,20,20
wrong "--every must be" sheet --every 0
wrong "do not go together" sheet --every 3 --count 4
for bad in 1,2,3 1,2,30,40,5 1,2,30,15 1,,30,40 1,2,30,40, -1,2,30,40 1,2,30x,40 ""; do wrong "--crop must be X,Y,WIDTH,HEIGHT" sheet --crop "$bad"; done
wrong "--crop 100,0,61,20 leaves the picture, which is 160x90" sheet --crop 100,0,61,20
wrong "leaves the picture" sheet --crop 0,71,20,20
run "a part of a picture larger than the engine draws" 0 sheet 1 --count 1 --size 10000x100 --crop 0,0,50,50; out "(1 picture of 40x40, "
wrong "a part of 16x16 is too small in a picture of 12288x120. Take at least 25x25, or a smaller --size" sheet --size 12288x120 --crop 0,0,16,16
wrong "too many" sheet 1 2
if [ $REAL = 0 ]; then
  onda sheet > /dev/null
  of_sheet() { ffmpeg -v error -i out/looking-sheet.png -vf "crop=1:1:$1:$2" -f rawvideo -pix_fmt rgb24 - | od -An -tu1 | tr -s ' ' | sed 's/ *$//'; }
  check "the first picture is of shot 1" is "$(of_sheet 200 100)" " 200 0 0"
  check "the last is of shot 4" is "$(of_sheet 1300 1100)" " 200 200 200"
  check "the ground between" is "$(of_sheet 2 2)" " 24 24 24"
  onda sheet 1-4 > /dev/null; check "all shots, asked for or not" cmp out/looking-sheet.png out/looking-sheet-shots01-04.png
  ONDA_TEST=box:3 run "something appears" 0 sheet; out "something jumps, the worst first:"
  out "0:02.25 (shot 3), "; check "only that" is "$(grep -c "^  " "$TMP/out")" 1
  ONDA_TEST=box:3 run "in a shot not asked for" 0 sheet 2; check "not told" is "$(sed -n 2p "$TMP/out")" "nothing jumps"
  ONDA_TEST=box:3 run "in a stretch" 0 sheet 0:02.25-0:03 --all; out "0:02.25 (shot 3), "
  ONDA_TEST=box:3 run "beside a stretch" 0 sheet 0:01-0:02.25; check "not told either" is "$(sed -n 2p "$TMP/out")" "nothing jumps"
  rm -f calls; ONDA_CALLS=$PWD/calls run "part of a shot" 0 sheet 0:02-0:02.5 --count 2 --jobs 1
  check "its own pictures" is "$(grep -m 1 -- -as calls)" "960 540 4 -as 0 24 3:12 3:23"
  ONDA_CALLS=$PWD/calls run "a hold is not cut" 0 sheet 0:03.1-0:03.5 --count 2 --jobs 1
  check "its first drawing" grep -q -- "-as 0 24 4:2 4:10$" calls
  rm -f calls; ONDA_CALLS=$PWD/calls run "every third picture" 0 sheet 0:02.5-0:03.5 --every 3 --jobs 1
  out "(8 pictures of 480x270"; check "on twos each drawing once" grep -q -- "-as 0 24 3:24 3:27 3:30 3:33 4:0 4:2 4:6 4:8$" calls
  # the box covers the second quarter of the picture, both ways
  values() { ffmpeg -v error -i out/looking-sheet-0002.50-0003.00.png -f rawvideo -pix_fmt rgb24 - | od -An -v -tu1 | tr -s ' ' '\n' | grep -c "^$1$"; }
  ONDA_TEST=box:3 run "a part: the box" 0 sheet 0:02.5-0:03 --every 4 --crop 40,24,40,20; out "(3 pictures of 40x20"
  check "all of it" is "$(values 120)" 7200; check "nothing else" is "$(values 200)" 0
  ONDA_TEST=box:3 run "a part beside the box" 0 sheet 0:02.5-0:03 --every 4 --crop 80,24,40,20
  check "none of it" is "$(values 120)" 0; check "but the ground" is "$(values 200)" 2400
  run "a corner of a larger picture" 0 sheet 1 --count 2 --size 1920x1080 --crop 1800,1000,120,80; out "(2 pictures of 120x80"
  # what the film says is shown for the sheet's own pictures only
  edit 's/^static void scene(Frame \*f) {/&\n  fprintf(stderr, "seen %.2f\\n", f->t);/;1i\
#include <stdio.h>'
  run "a film that speaks" 0 sheet 1 --count 2 --jobs 1; check "only for the sheet" is "$(grep -c "^seen" "$TMP/err")" 2
  rm -r out; ONDA_TEST=hang:2 "$TMP/onda" sheet > /dev/null 2> "$TMP/err" & BG=$!
  for i in {1..50}; do [ -e .onda/log/still-sheet-0.$BG.part.txt ] && break; sleep .1; done
  kill -TERM $BG; wait $BG; check "a stopped sheet" is $? 143
  check "leaves no picture" is "$(ls out)" ""
  # labels as long as "shot 101  10:03.00" under small pictures: each stays in its column
  edit '/^static const Shot shots/,/"Last"/c\
static const Shot shots[] = {[0 ... 100] = {6, scene, "One of many"}};'
  run "101 shots, more than ten minutes" 0 sheet 100-101 --size 32x32 --count 30
  out "looking-sheet-shots100-101.png (30 pictures of 32x32, 365x462)"
  wrong "that would be 14544 pictures, and a sheet holds 200. Take a shorter stretch, or --every 73" sheet --every 1
  between() { ffmpeg -v error -i out/looking-sheet-shots100-101.png -vf "crop=2:ih:$1:0" -f rawvideo -pix_fmt rgb24 - | od -An -v -tu1 | tr -s ' ' '\n' | sort -u | tr '\n' ' '; }
  for i in 0 1 2 3; do check "nothing between the labels, $i" is "$(between $((i * 121)))" " 24 "; done
  edit 's/\[0 ... 100\] = {6,/{.2f,/'; run "a film of five pictures" 0 sheet; out "too few pictures in a row to say whether something jumps"
fi

# ---- an older file does not pass for the new one
if [ $REAL = 0 ]; then
  workspace older; onda render > /dev/null; onda still 1 > /dev/null; onda sheet > /dev/null; onda gif 2 > /dev/null; onda render 0:01-0:02 > /dev/null
  old() { err "out/$1 is still the old one, made $(date +%Y-)"; check "$1 is there" test -s "out/$1"; }
  ONDA_TEST=exit:3 run "a still that fails" 1 still 2; check "there was none" no grep -q "still the old one" "$TMP/err"
  edit 's/^static void scene(Frame \*f) {/&\n  if (f->t > .2f) exit(3);/;1i\
#include <stdlib.h>'
  run "a render that fails" 1 render; old older-160x90.mp4
  run "a stretch that fails" 1 render 0:01-0:02; old older-160x90-0001.00-0002.00.mp4
  run "a sheet that fails" 1 sheet; old older-sheet.png
  run "a GIF that fails" 1 gif 2; old older-shot02.gif
  run "a still that fails now" 1 still 1; old still-0001.00.png
  edit 's/exit(3)/exit(3/'; run "a film that does not compile" 1 render; old older-160x90.mp4
  edit 's/  if (f->t > .2f) exit(3;//; s/exit(3;/exit(3);/'
  echo 'int film;' > twice.c; run "two things of one name" 1 render; err "have something of the same name"; old older-160x90.mp4; rm twice.c
  check "there is one way out when something fails" is "$(cd "$REPO/cli" && grep -l 'exit(FAILED)' *.c)" util.c
  run "well again" 0 render; check "no word of an old one" no grep -q "old one" "$TMP/err"
fi

# ---- a film that fails while ffmpeg ends well
workspace failing
ONDA_TEST=exit:2 run "the film ends with status 3" 1 render --jobs 1
err 'onda: shot 2 "Zweite Größe" failed: the film ended with status 3 (0:00.50-0:01.50)'
err "complaint 12."; err "complaint 3."; check "only the last 10 lines" no grep -q "complaint 2\." "$TMP/err"
err "(2 lines are left out here. All of it: .onda/log/02-1.txt)"
err "no video was made"; out "shot 3 done (1 of 4)"
check "no older video" no grep -q "still the old one" "$TMP/err"
check "no new shot was started" no grep -q "shot 1 done" "$TMP/out"
check "no part, no video" is "$(parts; ls out)" ""
check "the log is kept" grep -q "complaint 1\." .onda/log/02-1.txt
ONDA_TEST=crash:4 run "the film crashes" 1 render 4; err "the film was stopped by signal 11"
ONDA_TEST=exit:2 run "a still that fails" 1 still 1.3; err 'the still of shot 2'; err "status 3"
check "no still" is "$(ls out)" ""
ONDA_TEST=exit:2 run "a sheet that fails" 1 sheet; err "the sheet failed: the film ended with status 3"
err "complaint 12."; err "no sheet was made"; check "no sheet" is "$(ls out)" ""
err "All of it: .onda/log/sheet.txt)"; check "all of it is there" grep -q "complaint 1\." .onda/log/sheet.txt
run "the next run goes on" 0 render; out "1 already done"
rm -r .onda; ONDA_TEST=warn:1 run "a film that warns" 0 render 1; err "too much powder"

# ---- an ffmpeg that fails
mkdir "$TMP/fake"
cat > "$TMP/fake/ffmpeg" <<'X'
#!/bin/sh
case "$FAKE $*" in
  *-version*) ;;
  none*) exit 1;;
  note*) echo "$* MallocSpaceEfficient=$MallocSpaceEfficient" >> "$CALLS";;
  # less than the five frames a hanging film writes, so that only onda can end it
  early*/02-*) head -c 170000 > /dev/null; echo "disk is full" >&2; exit 1;;
  full*/02-*) sleep 1; echo "never read" >&2; exit 1;; # the pipe is full by then
  join*concat*) echo "cannot join" >&2; exit 1;;
  wait*concat*) : > joining; sleep 2;;
  version*) exit 1;;
esac
[ "$FAKE" = version ] && exit 1
exec "$REAL_FFMPEG" "$@"
X
chmod +x "$TMP/fake/ffmpeg"
export REAL_FFMPEG=$FFMPEG CALLS=$TMP/calls
fake() { # KIND NAME STATUS ARGUMENTS...
  local kind=$1; shift
  FAKE=$kind ONDA_PATH=$TMP/fake:$PATH run "$@"
}
workspace ffmpegs
fake early "ffmpeg dies early" 1 render 2; err 'shot 2 "Zweite Größe" failed: ffmpeg ended with status 1'; err "disk is full"
fake full "ffmpeg never reads" 1 render 2; err "never read"
ONDA_TEST=hang:2 fake early "ffmpeg dies, the film hangs" 1 render 2; err "ffmpeg ended with status 1"
ONDA_TEST=hang:2 fake early "the same with others at work" 1 render --jobs 4; err "ffmpeg ended with status 1"
check "no part is left" no parts
fake join "joining fails" 1 render; err "cannot join the pieces"
check "no part, no video" is "$(parts; ls out)" ""
fake version "a broken ffmpeg" 2 render; err "ffmpeg does not work"
mkdir out/ffmpegs-160x90.mp4
run "the video cannot be written" 1 render; err "cannot write out/ffmpegs-160x90.mp4"
check "no part is left" no parts
rmdir out/ffmpegs-160x90.mp4; run "all is well again" 0 render; out "4 already done"

# ---- what the qualities mean, and how many pieces at a time
told() { # QUALITY OPTIONS OF X264
  : > "$CALLS"
  fake note "render in $1" 0 render 2 --quality $1 --size 200x100
  check "$1 is $2" grep -qF -- "-c:v libx264 $2 -threads 1 " "$CALLS"
}
told draft "-preset veryfast -crf 23"
told normal "-preset veryfast -crf 19"
told high "-preset medium -crf 14 -rc-lookahead 20"
check "ffmpeg gives freed memory back" grep -q "MallocSpaceEfficient=1$" "$CALLS"
if memory=$(sysctl -n hw.memsize 2> /dev/null); then
  cores=$(sysctl -n hw.perflevel0.physicalcpu 2> /dev/null)
else
  memory=$(($(getconf _PHYS_PAGES) * $(getconf PAGE_SIZE))) cores=$(getconf _NPROCESSORS_ONLN)
fi
if [ -n "$cores" ]; then
  at_once() { # QUALITY SIZE MB: what a piece needs, as in ENGINE.md section 7
    local n=$((memory / 2 / ($3 * 1000000)))
    fake none "$1 at $2" 1 render --quality $1 --size $2
    out ", $1, $((n < 1 ? 1 : n < cores ? n : cores)) at a time"
  }
  at_once normal 720p 402
  at_once normal 1080p 599
  at_once draft 4k 1282
  at_once normal 4k 1661
  at_once high 4k 1911
else
  echo "skipped: how many at a time needs a Mac with Apple silicon"
fi

# ---- macOS stops a drawing on the graphics chip: it is drawn again
if [ $REAL = 0 ]; then
  workspace stopped
  run "never stopped" 0 render --jobs 1; mv out/stopped-160x90.mp4 right.mp4
  run "never stopped, a GIF" 0 gif 2; mv out/stopped-shot02.gif right.gif
  run "never stopped, a sheet" 0 sheet 2 --count 6; mv out/stopped-sheet-shot02.png right.png
  again() { # NAME STATUS SHOT:TIMES ARGUMENTS...
    rm -rf .onda/pieces out stopped
    ONDA_STOPPED=$3 run "$1" $2 "${@:4}"
  }
  told="macOS stopped a drawing on the graphics chip. Nothing is wrong with the film: it is drawn again, "
  again "stopped once" 0 2:1 render --jobs 3; out "$told"; out "shot 2 done"
  check "one fewer at a time" grep -qE "again, [12] at a time from now on$" "$TMP/out"
  check "the same video" cmp -s right.mp4 out/stopped-160x90.mp4; check "nothing failed" test ! -s "$TMP/err"
  check "no part is left" no parts
  again "stopped three times" 0 3:3 render --jobs 4; check "said once" is "$(grep -c "macOS stopped" "$TMP/out")" 1
  check "the same video again" cmp -s right.mp4 out/stopped-160x90.mp4
  again "stopped always" 1 2:99 render --jobs 1; err 'shot 2 "Zweite Größe" failed: macOS stopped it on the graphics chip 4 times'
  err "because the screen could not keep up"; err "no video was made"
  check "tried four times" is "$(wc -c < stopped | tr -d ' ')" 4; check "nothing is left of it" no parts
  ONDA_TEST=exit:3 again "beside a shot that is wrong" 1 2:1 render --jobs 1
  err 'shot 3 "Third; $(touch hacked) %d" failed: the film ended with status 3'; check "only that" no grep -q 'shot 2 .* failed' "$TMP/err"
  again "a GIF" 0 2:1 gif 2; out "$told"; check "the same GIF" cmp -s right.gif out/stopped-shot02.gif
  again "a sheet" 0 2:1 sheet 2 --count 6; out "$told"; check "the same sheet" cmp -s right.png out/stopped-sheet-shot02.png
  again "a sheet, always" 1 2:99 sheet 2 --count 6; err "the sheet failed: the film ended with status 75"
  again "a still" 0 2:1 still 1; out "$told"; out "done: out/still-0001.00.png"
  again "a still, always" 1 2:99 still 1; err "the still of shot 2"; check "tried four times, too" is "$(wc -c < stopped | tr -d ' ')" 4
fi

# ---- an alarm that comes late, while the pieces are joined
workspace alarm
FAKE=wait PATH=$TMP/fake:$PATH "$TMP/onda" render > "$TMP/out" 2> "$TMP/err" & BG=$!
for ((i = 0; i < 400; i++)); do [ -e joining ] && break; sleep .05; done
kill -ALRM $BG; wait $BG; check "a late alarm" is $? 0
check "it says nothing" no grep -q " for [0-9]*:" "$TMP/out"

# ---- texts that are not UTF-8
workspace old
printf 'title = \260C \260\nsize = 160x90 # \260\nquality = draft\nengine = c\n' > onda.conf
LC_ALL=C edit -e "s/\"Last\"/\"$(printf '\260x\351')\"/"
run "a title and a shot's name in Latin-1" 0 render; out "shot 4 done"; run "its shots" 0 shots; run "its sheet" 0 sheet
wrong "--size must be" render --size "$(printf 'x\260')"
wrong "--size must be" render --size "$(printf '\260x\260')"
wrong "--fit must be" render --fit "$(printf '1.\260MB')"
wrong "--fit must be" render --fit "$(printf '1.12345678\303\251MB')"
printf 'title = T\nsize = 7\260x\260\n' > onda.conf; wrong "onda.conf line 2" render
printf 'title = T\n\260\n' > onda.conf; wrong "onda.conf line 2" render
cd "$TMP" && onda new workspace --language c -n "$(printf 'Caf\351 \260')" > "$TMP/out" 2> "$TMP/err"; got=$?
if [ "$(uname)" = Darwin ]; then # its file system takes only UTF-8
  check "a name in Latin-1" is $got 1; err "cannot make the folder"
else
  check "a name in Latin-1" is $got 0
  check "the folder's name" test -d "$(printf 'caf\351-\260')"
  cd "$(printf 'caf\351-\260')" && /bin/cp -f "$HERE/cli_film.c" film.c && run "in a folder with such a name" 0 render 1 --size 160x90
fi
check "nothing is left" is "$(find "$TMP" -maxdepth 1 -name '.onda-new*')" ""

# ---- a film that needs more memory than its size tells: ended, and drawn again later
if [ $REAL = 0 ]; then
  workspace heavy
  ONDA_CALLS=$PWD/calls run "a light film" 0 render --engine c --jobs 1; mv out/heavy-160x90.mp4 light.mp4
  third=$(tail -n 2 calls | head -n 1)
  heavy() { # NAME SHOT:MB SHOTS OPTIONS: three at a time, and room for 750 MB
    rm -rf .onda/pieces out calls
    ONDA_CALLS=$PWD/calls ONDA_MEMORY=1500000000 ONDA_TEST=memory:$2 run "$1" 0 render $3 --engine c "${@:4}"
  }
  twice() { sort calls | uniq -d; }
  heavy "just enough room" 0:130 1-3
  if grep -q ", 3 at a time" "$TMP/out"; then
    check "nothing is said" no grep -q "this film needs" "$TMP/out"
    check "none was ended" is "$(twice)" ""
    heavy "too many at a time" 0:300 ""
    check "said once" is "$(grep -c "^this film needs 0\.[34] GB for each piece: 2 at a time from now on$" "$TMP/out")" 1
    check "no other number" is "$(grep -c "this film needs" "$TMP/out")" 1
    check "the one begun last was ended and drawn again" is "$(twice)" "$third"
    check "each shot is counted once" is "$(sed -n 's/^shot . done (\(. of 4\)).*/\1/p' "$TMP/out" | tr '\n' ,)" "1 of 4,2 of 4,3 of 4,4 of 4,"
    check "all four are named" is "$(sed -n 's/^shot \(.\) done.*/\1/p' "$TMP/out" | sort | tr -d '\n')" 1234
    check "nothing is told as failed" test ! -s "$TMP/err"
    check "the same video" cmp -s light.mp4 out/heavy-160x90.mp4
    check "no part is left" no parts
    heavy "one that is too large alone goes on" 3:800 ""; out " GB for each piece: 1 at a time from now on"
    check "the same video with a large one" cmp -s light.mp4 out/heavy-160x90.mp4
    heavy "--jobs 3 with heavy pieces" 0:300 1-3 --jobs 3
    check "--jobs is a word" no grep -q "this film needs" "$TMP/out"
    check "none was ended with --jobs" is "$(twice)" ""
    run "a light sheet" 0 sheet 2 --count 7 --size 160x90 --engine c; mv out/heavy-sheet-shot02.png light.png; grep -v "^done" "$TMP/out" > light.txt
    rm calls; ONDA_CALLS=$PWD/calls ONDA_MEMORY=1800000000 ONDA_TEST=memory:0:320 run "a heavy sheet" 0 sheet 2 --count 7 --size 160x90 --engine c
    check "said once for the sheet" is "$(grep -c "GB for each piece: 2 at a time from now on" "$TMP/out")" 1
    check "a program of the sheet was ended and begun again" is "$(sort calls | uniq -d | grep -c -- -as)" 1
    check "the same sheet" cmp -s light.png out/heavy-sheet-shot02.png
    check "the same jumps" is "$(grep -v "^done\|this film needs" "$TMP/out")" "$(cat light.txt)"
    rm -rf .onda/pieces out; : > "$TMP/bg"; set -m
    ONDA_MEMORY=1700000000 ONDA_TEST=memory:0:300 "$TMP/onda" render --engine c --size ${WIDTH}x90 > "$TMP/bg" 2>&1 & BG=$!
    set +m; until_seen "this film needs" "$TMP/bg"; kill -INT $BG; wait $BG 2> /dev/null
    check "a stop after one was ended" is $? 130
    check "no film or ffmpeg is left" no running
  else
    echo "skipped: heavy films need three fast cores"
  fi
fi

# ---- what the help says of an option is so, and it leaves none out
workspace options
for command in render still sheet compare play gif sound; do
  taken=$(onda $command --help | sed -n 's/^  \(--[a-z]*\).*/\1/p' | tr '\n' ' '); check "$command has options" test -n "$taken"
  for option in $taken; do onda $command $option > "$TMP/out" 2> "$TMP/err" < /dev/null; check "$command takes $option" no grep -q "has no option" "$TMP/err"; rm -rf out; done
done
known=$(sed -n 's/.*strcmp(o, "\(--[a-z]*\)").*/\1/p' "$REPO/cli/onda.c" | sort -u)
check "the help has every option" is "$(onda help | sed -n 's/^  \(--[a-z]*\).*/\1/p' | sort -u)" "$known"

# ---- onda guide
mkdir -p "$HOME_DIR/guide" && mv "$HOME_DIR/guide" "$HOME_DIR/guide.kept" && mkdir "$HOME_DIR/guide"
printf '# camera: moves that work\n\nText with "quotes" and {braces}\n\n    onda still 1\n' > "$HOME_DIR/guide/camera.md"
printf '# weight: things that tip\n' > "$HOME_DIR/guide/weight.md"; echo "no page" > "$HOME_DIR/guide/notes.txt"
mkdir -p library/rain library/empty; printf '# rain: drops and what they hit\nlast line without an end' > library/rain/GUIDE.md
run "the pages" 0 guide; check "Onda's, then the film's" is "$(cut -d' ' -f1 "$TMP/out" | tr '\n' ' ')" "camera weight rain onda in in "
out "camera  moves that work"; out "in Onda: $HOME_DIR/docs/LANGUAGE.md is the manual, $HOME_DIR/language/own/film.onda has"
out "in C: $HOME_DIR/docs/ENGINE.md is the manual, $HOME_DIR/engine/onda.h has"; check "no detour in a path" no grep -q "/\.\./" "$TMP/out"
mkdir -p a/b; (cd a/b && onda guide) > sub.txt; check "from a subfolder" cmp -s sub.txt "$TMP/out"
(cd "$TMP" && onda guide) > outside.txt; check "outside a workspace only Onda's" is "$(wc -l < outside.txt | tr -d ' ')" 5
run "a page" 0 guide camera; check "as it stands" cmp -s "$TMP/out" "$HOME_DIR/guide/camera.md"
run "in capitals" 0 guide Camera; check "the same" cmp -s "$TMP/out" "$HOME_DIR/guide/camera.md"
run "a library's page" 0 guide rain; out "last line without an end"
wrong "a library cannot be called weight: onda guide weight is a page of Onda's own" new library -n weight
check "no library of Onda has the name of a page" is "$(cd "$REPO" && for name in library/*/; do name=$(basename "$name"); [ ! -f "guide/$name.md" ] || echo "$name"; done)" ""
mkdir library/weight && printf '# weight: of a library\n' > library/weight/GUIDE.md
run "a page and a library of one name" 0 guide weight; out "# weight: of a library"
run "the list has it once" 0 guide; check "that of the library" is "$(grep '^weight' "$TMP/out")" "weight  of a library"; rm -r library/weight
wrong 'there is no page "wieght". There are: weight, ' guide wieght
wrong 'too many' guide camera weight
echo "no title" > "$HOME_DIR/guide/bad.md"; run "a page without its first line" 0 guide; err "bad.md: its first line is not # NAME: one sentence"
rm -r "$HOME_DIR/guide"; mv "$HOME_DIR/guide.kept" "$HOME_DIR/guide"
if [ -d "$REPO/guide" ]; then
  rm -r "$HOME_DIR/guide"; /bin/cp -Rf "$REPO/guide" "$HOME_DIR/guide"; run "Onda's own pages" 0 guide; check "all have a first line" test ! -s "$TMP/err"
  check "one line for each and three more" is "$(cd "$TMP" && onda guide | wc -l | tr -d ' ')" $(($(ls "$REPO"/guide/*.md | wc -l) + 3))
fi
for path in docs/LANGUAGE.md language/own/film.onda docs/ENGINE.md engine/onda.h; do check "there is $path" test -f "$REPO/$path"; done

# ---- the commands that the pages begin with work in a new film: one shot of eight seconds
commands_of() { # PAGE...: each once; not those that need a window, or a name in the place of NAME
  (cd "$REPO" && sed -nE 's/^    (onda [^#]*[^# ]) *(#.*)?$/\1/p' "$@") | grep -vE '^onda (play|live)|NAME' | sort -u
}
follow() { # WORDS PAGE...: does what the pages say in this film, after a change
  local words=$1 line; shift; commands_of "$@" | grep -E "^onda ($words)( |\$)" > commands.txt
  check "commands to try" test "$(wc -l < commands.txt)" -gt 6
  while read -r line; do run "a new film: $line" 0 ${line#onda } < /dev/null; done < commands.txt
}
check "the hut in C: 1 shot of 8 s" grep -qF 'shots[] = {{8, hut, "The hut on the hill"}};' "$REPO/templates/film.c"
check "in Onda, too" is "$(grep '^shot ' "$REPO/templates/onda/film.onda")" 'shot "The hut on the hill" 8s {'
PAGES="guide/work.md guide/faults.md guide/motion.md guide/speed.md"
if [ $REAL = 0 ]; then
  workspace starts; /bin/cp -f "$HOME_DIR/templates/onda.conf" . && onda new workspace -n conf --language c > /dev/null
  sed 's/^engine = [a-z]*/engine = c/' conf/onda.conf > onda.conf; rm -r conf
  edit '/^static const Shot shots/,/};$/c\
static const Shot shots[] = {{8, scene, "The hut on the hill"}};'
  run "one shot" 0 shots; out "0:08.00"; edit 's/, 40, 0, 0)/, 41, 0, 0)/'
  follow "shots|still|sheet|compare|render|gif|what|why" templates/CLAUDE.md templates/onda/CLAUDE.md $PAGES
else
  cd "$TMP" && onda new workspace -n starts > /dev/null && cd starts
  run "one shot" 0 shots; out "0:08.00"; sed 's/8s {/8s {  \/\/ so/; s/\.93, \.55/.83, .55/' film.onda > f && mv f film.onda
  words="check|help|guide|shots|still|sheet|what|why"; [ "$(uname)" != Darwin ] || words="$words|compare|render|gif" # quick there
  follow "$words" templates/CLAUDE.md templates/onda/CLAUDE.md $PAGES
  run "all calls of the engine" 0 explain engine; out "thing box("; out "fn height("
fi

# ---- onda add: libraries, with small ones made here
STORE=$HOME_DIR/library; [ ! -d "$STORE" ] || mv "$STORE" "$STORE.kept"
library() { # FOLDER NAME VERSION NEEDS
  mkdir -p "$1/$2/example/out" "$1/$2/example/.onda"; printf 'version = %s # so\nneeds = %s\n' "$3" "$4" > "$1/$2/library.conf"
  printf '# %s: what %s draws\n' $2 $2 > "$1/$2/GUIDE.md"; echo "thing $2 $3" > "$1/$2/$2.onda"
  echo film > "$1/$2/example/film.onda"; printf 'a\0b\377' > "$1/$2/example/picture.png"; echo made > "$1/$2/example/out/x.png"
}
run "no library at all" 0 add; out "there is no library in $STORE"
library "$STORE" wind 1 ""; library "$STORE" rain 1 wind; library "$STORE" storm 2 "rain wind"; mkdir "$STORE/no-library"
(cd "$TMP" && onda add) > "$TMP/out" 2> "$TMP/err"; check "the list, outside a workspace" is "$(sed 's/ .*//' "$TMP/out" | tr '\n' ' ')" "rain storm wind onda "
out "rain   what rain draws. Version 1"; check "nothing to say" test ! -s "$TMP/err"
cd "$TMP" && wrong "not a workspace" add rain; cd options || exit 2
wrong "libraries are for films written in Onda" add rain
cd "$TMP" && onda new workspace -n adds > /dev/null && cd adds
run "a library" 0 add storm
out "added library/storm, version 2"; out "added library/rain, version 1"; out "added library/wind, version 1"
out 'use it: `use storm` at the top of the film'; out "example: library/storm/example"; check "how is last" is "$(tail -1 "$TMP/out")" "how: onda guide storm"
check "its files, nothing hidden or made" is "$(cd library/storm && find . -type f | sort | tr '\n' ' ')" \
  "./.added ./GUIDE.md ./example/film.onda ./example/picture.png ./library.conf ./storm.onda "
check "whole, whatever the bytes" cmp -s library/storm/example/picture.png "$STORE/storm/example/picture.png"
check "nothing is left" is "$(find .onda -name 'library-*')" ""
# tar and cp on a Mac make such a file beside each file: nothing may change
told() { (onda guide; onda add; onda add storm; onda guide storm) 2>&1; }
beside() { for i in "$@"; do printf '\0\5\26\7# no' > "${i%/*}/._${i##*/}"; done; }
told > "$TMP/before"; cat "$HOME_DIR"/guide/*.md > /dev/null && beside "$HOME_DIR"/guide/*.md ./film.onda ./library/*/*.* "$STORE"/*/*.* ./library/storm "$STORE/storm"
told > "$TMP/after"; check "hidden files are not read" cmp "$TMP/before" "$TMP/after"
find . "$HOME_DIR/guide" "$STORE" -name '._*' -exec rm {} +
run "once more" 0 add rain; out "library/rain is there already, the same: version 1"
run "the list knows" 0 add; out "wind   what wind draws. Version 1. This film has it"
run "its page" 0 guide storm; out "# storm: what storm draws"
library "$STORE" rain 3 wind; run "a new version is told" 0 add; out "This film has version 1"
run "a new version" 0 add rain; out "replaced library/rain: version 3, before 1"; check "it is that" grep -q "thing rain 3" library/rain/rain.onda
echo "// a word" >> "$STORE/rain/rain.onda"; echo more > "$STORE/rain/more.onda"
run "other files, the same version" 0 add rain; out "replaced library/rain: version 3 as before, but 2 files are different"
rm "$STORE/rain/more.onda"; run "one file less" 0 add rain; out "version 3 as before, but one file is different"
check "nothing of the old is left" is "$(ls -A library | tr '\n' ' ')$(find .onda -name 'library-*')" "rain storm wind "
mkdir -p library/rain/example/out library/rain/example/.onda; echo x > library/rain/example/out/still.png
library "$STORE" rain 4 wind; run "a picture of the example is no change" 0 add rain; out "version 4, before 3"
echo mine >> library/rain/rain.onda; library "$STORE" rain 5 wind
run "changed by hand" 1 add rain; err "library/rain has been changed by hand. Nothing was done. To lose the changes: onda add rain --replace"
check "the change is still there" grep -q mine library/rain/rain.onda
library "$STORE" storm 6 "rain wind"; run "needed and changed by hand" 0 add storm --replace; out "library/rain has been changed by hand and stays as it is"
check "still there" grep -q mine library/rain/rain.onda; out "replaced library/storm: version 6, before 2"
run "the list knows that, too" 0 add; out "This film has it, changed by hand"
run "to lose the changes" 0 add rain --replace; check "lost" no grep -q mine library/rain/rain.onda
wrong 'there is no library "strom". There are: storm, ' add strom; wrong "onda add has no option --force" add rain --force
printf '# rain: what rain draws\n\nText\n\n```onda\nworld { rain((0, 9, 0)) }\n  // two\n```\n\n```onda\nno\n```\n' > "$STORE/rain/GUIDE.md"
printf '# wind: what wind draws\n\n```onda hut\nuse rain; use wind\nshot "A" 1s { }\n```\n' > "$STORE/wind/GUIDE.md"
rm -r library/rain library/wind; before=$(find . | sort)
wrong 'there is no library "wnd"' add rain wnd storm; check "one is wrong: nothing is added" is "$(find . | sort)" "$before"
run "several" 0 add rain wind rain; check "what to write stands there" is "$(tail -n +3 "$TMP/out")" "use it: \`use rain\` at the top of the film, and then:
world { rain((0, 9, 0)) }
  // two
example: library/rain/example
how: onda guide rain
use it:
use rain; use wind
shot \"A\" 1s { }
example: library/wind/example
how: onda guide wind"
echo mine >> library/wind/wind.onda; library "$STORE" storm 7 "rain wind"; run "one of several changed by hand" 1 add storm wind
err "library/wind has been changed by hand. Nothing was done"; check "nothing was done" grep -q "version = 6" library/storm/library.conf
run "to lose the changes of that one" 0 add wind storm --replace; check "that is gone" no grep -q mine library/wind/wind.onda
library "$TMP/else where" fog 1 mist; library "$TMP/else where" mist 1 ""
run "from another folder" 0 add "../else where/fog"; out "added library/fog"; out "added library/mist"
run "the film's own are in the list" 0 add; out "Only this film has it"
mkdir sub; (cd sub && onda add "$TMP/else where/mist") > "$TMP/out"; out "$PWD/library/mist is there already"
wrong "is no library: there is no library.conf in it" add ./sub; wrong "cannot find ./nowhere" add ./nowhere
library "$STORE" bad 1 nothing; run "one that needs what is not there" 1 add bad; err "bad needs nothing, and there is no such library"; check "nothing was added" test ! -e library/bad
library "$STORE" bad 0 ""; run "no version" 1 add bad; err "library.conf needs a line such as: version = 1"
printf 'x\n' > "$STORE/wind/GUIDE.md"; run "a page without its first line" 0 add; err "GUIDE.md: its first line is not # NAME: one sentence"
rm -r "$STORE"; [ ! -d "$STORE.kept" ] || mv "$STORE.kept" "$STORE"
run "a new library in the film" 0 new library -n post
out "made library/post: post.onda, library.conf, GUIDE.md and example/"; out "next: cd library/post/example && onda still 1"
check "no mark is left in it" no grep -rqE '@(NAME|DRAW)@' library/post; check "its files" is "$(cd library/post && find . -type f | sort | tr '\n' ' ')" \
  "./GUIDE.md ./example/.gitignore ./example/film.onda ./example/onda.conf ./library.conf ./post.onda "
wrong "library/post exists already" new library -n post; wrong 'small letters, digits and _ only, not "Big-One"' new library -n Big-One
(cd "$TMP" && onda new library -n alone) > "$TMP/out"; out "made alone: "; check "beside no film" test -f "$TMP/alone/alone.onda"
run "one of its own can be added" 0 add "$TMP/alone"

# ---- onda add PICTURE. How it looks in a film: tests/picture.sh
cd "$TMP" && onda new workspace -n pictures > /dev/null && cd pictures; mkdir ../drawn
draw() { ffmpeg -v error -y -f lavfi -i "color=$2,format=rgba${3:+,$3}" -frames:v ${4:-1} "$1"; } # FILE COLOUR:SIZE BOXES COUNT
hole=drawbox=8:8:48:32:red:fill:replace=1,drawbox=20:16:16:16:black@0:fill:replace=1
draw ../drawn/fox.png black@0:s=64x48 $hole; draw ../drawn/ink.png white:s=64x48 drawbox=8:8:48:32:blue:fill
left() { find . -name 'library-*.*' -o -name 'pictures.*'; }
state() { left; find . -type f | sort | while read -r file; do cksum "$file"; done; }
run "a picture" 0 add ../drawn/fox.png
out "fox.png: 64x48 points, one piece with one hole, painted from 48x32 colours"; out "added library/fox, version 1"
check "what to write stands there" is "$(sed '1,/^use it:$/d;/^example:/,$d' "$TMP/out" | grep -v '^  ' | tr '\n' ' ')" 'use fox shot "fox" 8s { } '
out "world { fox(foot, size: 3) }"; out "example: library/fox/example"; check "how is last" is "$(tail -1 "$TMP/out")" "how: onda guide fox"
check "its files" is "$(cd library/fox && find . -type f | sort | tr '\n' ' ')" \
  "./.added ./GUIDE.md ./example/film.onda ./example/onda.conf ./fox.onda ./library.conf ./points.onda "
check "no mark is left in it" no grep -rqE '@[A-Z]+@' library/fox; check "nothing is left" is "$(left)" ""
check "no path of this machine" no grep -rqF -e "$HOME_DIR" -e "$TMP" library/fox; check "red" grep -q 0xFF0000 library/fox/points.onda
run "its page" 0 guide fox; out "# fox: the picture fox.png"; run "the list knows it" 0 add; out "Only this film has it"
run "once more" 0 add ../drawn/fox.png; out "library/fox is there already, the same"
draw ../drawn/fox.png black@0:s=64x48 ${hole/red/blue}; run "another picture now" 0 add ../drawn/fox.png
out "replaced library/fox: version 1 as before, but one file is different"; check "it is that" no grep -q 0xFF0000 library/fox/points.onda
echo "// mine" >> library/fox/fox.onda; draw ../drawn/fox.png black@0:s=64x48 $hole
run "changed by hand" 1 add ../drawn/fox.png
err "library/fox has been changed by hand. Nothing was done. To lose the changes: onda add ../drawn/fox.png --replace"
check "the change is still there" grep -q "// mine" library/fox/fox.onda; check "nothing is left" is "$(left)" ""
run "to lose the change" 0 add ../drawn/fox.png --replace; check "lost" no grep -q "// mine" library/fox/fox.onda
strange='-we%03d?[x]:$(touch hacked).png'
for name in "My Fox-2.PNG" "$strange" 12.png tan.png rain.png balloon.png bird.png; do /bin/cp ../drawn/fox.png "../drawn/$name"; done
run "a name with signs" 0 add "../drawn/My Fox-2.PNG"; out "added library/my_fox_2"
run "one that a shell or ffmpeg could misread" 0 add "../drawn/$strange"; out "added library/we_03d_x_touch_hacked"; check "none did" test ! -e hacked
/bin/cp ../drawn/fox.png ./-bare.png; run "one that begins with -" 0 add ./-bare.png; out "added library/bare"
wrong "the name of 12.png holds no letter from a to z. Give the picture another name: onda add ../drawn/12.png --name my_picture" add ../drawn/12.png
wrong "it cannot be called tan: that is a word of Onda's own. Give the picture another name: onda add ../drawn/tan.png --name my_tan" add ../drawn/tan.png
run "another name" 0 add ../drawn/tan.png --name my_tan; out "added library/my_tan"; out "world { my_tan("
wrong 'small letters, digits and _ only, not "A-b"' add ../drawn/fox.png --name A-b
wrong "--name is for one picture, and here are 2" add ../drawn/fox.png ../drawn/ink.png --name x
mkdir other; /bin/cp ../drawn/ink.png other/fox.png; wrong "two of these would be library/fox. Add the picture alone, with --name NAME" add ../drawn/fox.png other/fox.png
library "$TMP/kept" balloon 1 ""; run "a library that is no picture" 0 add ../kept/balloon
wrong "library/balloon is there, and it is no picture" add ../drawn/balloon.png
echo "thing robin(p: vec3) { }" >> film.onda; /bin/cp ../drawn/fox.png ../drawn/robin.png; wrong "film.onda has something of that name" add ../drawn/robin.png
[ ! -d "$STORE" ] || mv "$STORE" "$STORE.kept"; library "$STORE" rain 1 ""
wrong "it cannot be called rain: Onda has a library of that name" add ../drawn/rain.png
run "pictures and libraries" 0 add ../drawn/ink.png rain ../drawn/fox.png ../drawn/fox.png
check "each once, as they were named" is "$(grep '^how' "$TMP/out" | tr '\n' ' ')" "how: onda guide ink how: onda guide rain how: onda guide fox "
out "its edge has one colour all round. To cut out what is drawn on it, add --cut"
before=$(state); wrong 'there is no library "wnd"' add ../drawn/ink.png --cut wnd; wrong "cannot find gone.png" add gone.png
wrong "--cut is for pictures, and here is none" add rain --cut
no_picture() { # FILE WHY [--cut]
  run "$2" 1 add "../drawn/$1" ${3:-}; err "$1: $2. Nothing was done"; check "nothing is left of $1" is "$(state)" "$before"
}
echo no > ../drawn/no.png; : > ../drawn/empty.png; draw ../drawn/clear.png black@0:s=9x9; draw ../drawn/faint.png red@.3:s=9x9
draw ../drawn/snow.png white:s=20x20; draw ../drawn/film.avi red:s=16x16:r=25 "" 700
for name in photo.png half.jpg; do ffmpeg -v error -y -f lavfi -i testsrc=s=300x200 -frames:v 1 ../drawn/$name; done
head -c 3000 ../drawn/half.jpg > ../drawn/torn.jpg
no_picture no.png "ffmpeg cannot read it as a picture"; no_picture empty.png "the file is empty"
chmod 0 ../drawn/no.png; [ -r ../drawn/no.png ] || no_picture no.png "cannot read it: Permission denied"
no_picture torn.jpg "the file is damaged or cut short: ffmpeg cannot read all of it"
for name in clear.png faint.png; do no_picture $name "there is nothing to see in it: no point is more than half opaque"; done
no_picture photo.png "--cut takes away paper of one colour round a drawing, and the edge of this picture has many" --cut
no_picture fox.png "--cut is of no use: a part of the picture is transparent already" --cut
no_picture snow.png "nothing is left of it without its paper" --cut
draw ../drawn/thin.png red:s=3000x1; dots=drawbox=20:20:1:1:red:fill:replace=1,drawbox=300:200:1:1:red:fill:replace=1
draw ../drawn/specks.png black@0:s=400x300 $dots; moving="split[a][b];[a]palettegen=reserve_transparent=1[p];[b][p]paletteuse"
draw ../drawn/dots.gif black@0:s=400x300:r=5:d=0.6 "$dots,drawbox=200:90:1:1:blue:fill:replace=1:enable='eq(n,1)',$moving" 3
for name in thin.png specks.png dots.gif; do
  no_picture $name "all of it is too thin or too small to cut out. Draw it with bolder lines, or larger"
done
no_picture film.avi "it has more than 600 pictures: that is a video. Cut out a piece, such as its first two seconds: ffmpeg -i film.avi -t 2 piece.gif"
mkdir ../without; ONDA_PATH=$TMP/without run "no ffmpeg" 2 add ../drawn/ink.png; err "ffmpeg is missing"
check "the libraries are as before" is "$(state | grep library/)" "$(grep library/ <<< "$before")"
run "cut out of its paper" 0 add ../drawn/ink.png --cut; out "one piece, painted from 48x32 colours"; out "replaced library/ink"
check "what the one before left is gone" is "$(left)" ""
draw ../drawn/many.gif black@0:s=40x30:r=50 drawbox=4:4:20:20:red:fill:replace=1 200; run "a GIF of 200 pictures" 0 add ../drawn/many.gif
out "of its 200 pictures 67 are kept: it moves as fast as before, in larger steps"
check "each with its time" grep -qF "let begins: [float] = [0, 0.06, 0.12," library/many/points.onda
draw ../drawn/blink.gif black@0:s=400x300:r=5:d=0.6 "drawbox=40:40:90:90:red:fill:replace=1:enable='not(eq(n,1))',$moving" 3
run "a GIF with an empty picture: it blinks" 0 add ../drawn/blink.gif; out "blink.gif: 400x300 points, 3 pictures in 0.6 s"
check "the empty one is empty" grep -qx '  \[\],' library/blink/points.onda
rm -r "$STORE"; [ ! -d "$STORE.kept" ] || mv "$STORE.kept" "$STORE"
cd "$TMP" && wrong "not a workspace" add drawn/fox.png; cd options && wrong "libraries are for films written in Onda" add ../drawn/fox.png

# ---- the first code of a new library goes to the end of a new film as it stands
if [ $REAL = 1 ] && ! grep -qa "Put it there with: onda add" "$HOME_DIR/bin/onda-language"; then
  echo "skipped: the frame of a library needs a compiler that knows libraries"
elif [ $REAL = 1 ]; then
  cd "$TMP" && onda new workspace -n frame > /dev/null && cd frame && onda new library -n post > /dev/null
  run "it is printed" 0 add "$PWD/library/post"; check "with its use" grep -qx "use post" "$TMP/out"
  sed -n '/^```onda/,/^```$/p' library/post/GUIDE.md | sed '1d;$d' >> film.onda
  run "in the hut's film" 0 check; out "all is right"
  (cd library/post/example && onda check) > "$TMP/out" 2> "$TMP/err"; check "its example" is $? 0; out "all is right"
fi

# ---- what onda check and onda explain say of a film in Onda
if [ $REAL = 1 ]; then
  cd "$TMP" && onda new workspace -n prints > /dev/null && cd prints
  run "a film that prints nothing" 0 check; check "nothing more is said" is "$(cat "$TMP/out")" "all is right"
  printf "\\0\\5no" | tee ._film.onda > ._film.c; run "beside it what a Mac leaves" 0 check; check "is not of the film" is "$(cat "$TMP/out" "$TMP/err")" "all is right"
  cat >> film.onda <<'E'
fn loud(x: float) -> float { print("x is {x}"); return x }    // print("a comment")
fn quiet(x: text) -> text = "print(\"{x}\") \{ print(1) }"
fn inside(x: float) -> text = "a {loud(x)} text"
E
  run "a film that prints" 0 check; at=$(($(wc -l < film.onda) - 2))
  out "film.onda:$at prints: what is worked out for a shot or a picture is seen with onda still. \
onda ask says any value without a print"
  check "still right" is "$(tail -1 "$TMP/out")" "all is right"
  onda explain height > one.txt; onda explain trail_x > two.txt; run "two names" 0 explain height trail_x
  check "one after the other" is "$(cat "$TMP/out")" "$(cat one.txt; echo; cat two.txt)"
  run "one that is not there" 2 explain hoight trail_x; err "there is no hoight"; out "trail_x"
fi

# ---- onda compare. In the stand-in's pictures a grey box stands where the film's camera has 41 degrees
if [ $REAL = 0 ]; then
  workspace compared
  builds() { ls -d .onda/versions/c-* | wc -l | tr -d ' '; }
  run "nothing before" 1 compare 1; err "there is no earlier version to compare with"
  echo "// a word" >> film.c; run "a comment is no version" 1 compare; err "no earlier version"
  /bin/cp -f film.c first.txt; /bin/cp -R . ../copy
  box() { sed "s/^static void world.*/&\\
  if (f->shot == \&shots[2] \&\& f->t > $1 \&\& f->t < $2) camera(f, (V){0, 0, 0}, (V){0, 0, 0}, 41, 0, 0);/" first.txt > film.c; }
  box .4f .8f
  run "a moment" 0 compare 0:02; check "first what is compared" grep -qE '^before: [0-9:]{8} today, since then changed: film.c$' "$TMP/out"
  out "different: 6.2 % of the picture, by 120 of 255 on average, 120 at most"; out "where: nine tenths of it lie in --crop 40,22,38,23"
  out "done: out/compared-compare-0002.00.png (3 pictures of 640x360, 1960x440)"
  points() { ffmpeg -v error -i "$1" -vf "crop=1:1:$2:$3" -f rawvideo -pix_fmt rgb24 - | od -An -tu1 | xargs; }
  check "before, now, difference" is "$(for x in 200 850 1500; do points out/compared-compare-0002.00.png $x 120; done | tr '\n' ' ')" "0 0 200 120 120 120 167 104 30 "
  run "where nothing has changed" 0 compare 0:01; out "the same: not one point of the picture differs"
  run "the film" 0 compare; out "looking at 78 moments, one about every 0.04 s, in pictures of 480x270"
  out 'different: 0:01.92-0:02.33, shot 3 "Third; $(touch hacked) %d"; most at 0:01.92, 6.3 % of the picture'; out "everything else is the same"
  out "done: out/compared-compare.png ("
  run "another shot" 0 compare 1-2; out "the same: not one point of these pictures differs. No picture was made"
  run "a stretch" 0 compare 0:02-0:03; out "different: 0:02.00-0:02.33"
  run "a part of the picture" 0 compare 0:02 --crop 100,40,40,40; out "the same"
  run "its size" 0 compare 0:02 --size 320x180; out "(3 pictures of 320x180"
  echo "// two" >> film.c; run "a comment more" 0 compare 0:02; out "different: 6.2 %"
  onda shots > /dev/null; check "two builds are there" is "$(builds)" 2
  run "marked" 0 compare --keep; run "since then nothing" 0 compare; out "marked with --keep"; out "the same: all that draws the film is as it was"
  box .4f .5f; onda shots > /dev/null; box .4f .6f; onda shots > /dev/null; box 9 9
  run "since the mark" 0 compare; out ", marked with --keep, since then changed: film.c"; out 'different: 0:01.92-0:02.33, shot 3'
  mkdir -p .onda/versions/c-00000000000000aa; touch .onda/versions/c-00000000000000aa/film # as after a crash
  box .4f .7f; onda shots > /dev/null; check "last, before, marked" is "$(builds)" 3; box 9 9; onda shots > /dev/null
  rm -r .onda/build; run "without the builds" 0 compare; out ", marked with --keep"; out "different: 0:01.92-0:02.33, shot 3"
  /bin/cp -f "$HOME_DIR/engine/main.c" main.txt; echo "// new" >> "$HOME_DIR/engine/main.c"
  run "Onda has changed" 0 compare; out "changed: film.c, and Onda itself, which may show, too"; mv main.txt "$HOME_DIR/engine/main.c"
  check "no picture is a part file" no parts
  cd ../copy; run "with another folder" 0 compare --with ../compared; out "before: $TMP/compared, different there: film.c"; out "the same: not one point"
  box .4f .8f; onda shots > /dev/null; box 9 9; run "it is as of now" 0 compare 0:02 --with "$TMP/compared"; out "the same"
  wrong "cannot find the folder nowhere" compare --with nowhere; wrong "--keep stands alone" compare 3 --keep; wrong "there is no shot 42. This film has shots 1 to 4. For a second write 0:42" compare 42
  run "a folder without a film" 1 compare --with "$TMP"; err "the film in $TMP was not built, so there is nothing to compare with"
  wrong "the film ends at 0:03.50" compare 0:09; wrong "leaves the picture" compare 0:02 --crop 100,0,61,20
  ONDA_TEST=exit:3 run "a film that fails" 1 compare 0:02; err "the picture of the version before failed: the film ended with status 3"

  workspace moved; onda shots > /dev/null; /bin/cp -f film.c first.txt
  edit 's/{1, scene, "Zweite Größe"}/{1.5f, scene, "Zweite Größe"}, {.5f, scene, "New"}/; s/"Last"/"The end"/'
  run "shots that moved" 0 compare
  out 'shot 2 "Zweite Größe" is 0.50 s longer than before: compared as far as both go'; out 'shot 3 "New" is new: nothing to compare it with'
  out "shots begin at other times than before: compared by name and time within the shot"
  out 'shot 5 "The end" was called "Last"'
  ONDA_CALLS=$PWD/calls run "each beside its own" 0 compare 4
  check "the third of before beside the fourth of now" is "$(grep -oE ' [0-9]:5( |$)' calls | tr -d ' ' | sort -u | tr '\n' ' ')" "3:5 4:5 "
  run "a new shot" 1 compare 3; err "before had nothing there"
  onda shots > /dev/null; edit 's/"Zweite Größe"/"Two"/; s/, {.5f, scene, "New"}//'; run "a name and a shot less" 0 compare
  out 'shot 2 "Two" was called "Zweite Größe"'; out 'shot 3 of before, "New", is gone'
fi

# ---- a video that is too large to send
if [ $REAL = 0 ]; then
  workspace large; mkdir "$TMP/padding"
  cat > "$TMP/padding/ffmpeg" <<E # the joined video gets 60 MB of nothing at its end
#!/bin/bash
"$FFMPEG" "\$@" || exit
case "\${@: -1}" in out/*.part.mp4) printf '\3\223\207\0free' > zeros; head -c 59999992 /dev/zero >> zeros; cat zeros >> "\${@: -1}"; rm zeros;; esac
E
  chmod +x "$TMP/padding/ffmpeg"
  ONDA_PATH="$TMP/padding:$PATH" run "a large video" 0 render 1; out "(0:00.5, 60."; out "to send it: --fit 28MB makes a smaller one beside it"
  rm -r "$TMP/padding"; run "a small one" 0 render 1; check "nothing of sending" no grep -q "to send it" "$TMP/out"
fi

# ---- a shot long enough for several pieces
workspace long
edit -e 's/{\.5f, scene, "First/{5, scene, "First/' -e 's/{\.5f, scene, "Last", 2}/{8, scene, "Last", 2}/'
run "a film with long shots" 0 render --jobs 3
check "3 pieces, 1, 1 and 3 on twos" is "$(ls .onda/pieces/* | cut -c1-2 | tr '\n' ' ')" "01 01 01 02 03 04 04 04 "
check "every shot is announced once" is "$(grep '^shot' "$TMP/out" | cut -d' ' -f2 | sort | tr '\n' ' ')" "1 2 3 4 "
out "(4 of 4)"; out "done: out/long-160x90.mp4 (0:15.5, "
out "to draw: 0:15.5 of film in 8 pieces"
check "what is drawn so far" is "$(sed -n 's/ drawn, .* pieces, after [0-9]:[0-9][0-9]$//p' "$TMP/out" | wc -l | tr -d ' ')" 4
check "372 frames" is "$(frames out/long-160x90.mp4)" 372
times=$(ffprobe -v error -select_streams v -show_entries packet=pts_time -of csv=p=0 out/long-160x90.mp4 |
  sort -n | awk -v OFS= '{n += ($1 - (NR - 1) / 24) ^ 2 > 1e-9} END {print NR, " ", n + 0}')
check "none is missing, doubled or late" is "$times" "372 0"
# a stretch: 24 to 216 of these pictures. Whole pieces are those of the film, at its ends it has its own
if [ $REAL = 0 ]; then
  mv out/long-160x90.mp4 whole.mp4; ls .onda/pieces/*/ > whole.txt; rm -r .onda/pieces
  drew() { grep -c "^160 90 4 [0-9]* [0-9]* 24$" calls; }
  part() { rm -f calls; ONDA_CALLS=$PWD/calls run "$@"; }
  part "a stretch" 0 render 0:01-0:09 --engine c; out "0:08.0 of 4 shots, 160x90, draft, "
  out "done: out/long-160x90-0001.00-0009.00.mp4 (0:08.0, "; check "its pictures" is "$(frames out/long-160x90-0001.00-0009.00.mp4)" 192
  check "it draws no more than that" is "$(sed -n 's/^160 90 4 \([0-9]* [0-9]*\) 24$/\1/p' calls | sort -n | tr '\n' ,)" "24 40,40 80,80 120,120 144,144 180,180 216,"
  check "two ends of its own" is "$(ls .onda/pieces/* | grep -c cut-)" 2
  part "the same again" 0 render 0:01-0:09 --engine c; out "; 4 already done"; check "nothing is drawn" is "$(drew)" 0
  part "then the whole film" 0 render --engine c; check "it draws what is missing" is "$(drew)" 4
  check "the same bytes as at once" cmp -s whole.mp4 out/long-160x90.mp4
  check "the same pieces, and no end is left" is "$(ls .onda/pieces/*/)" "$(cat whole.txt)"
  part "a stretch of a finished film" 0 render 0:01-0:09 --engine c; check "only its ends" is "$(drew)" 2
  part "the whole film after it" 0 render --engine c; check "nothing at all" is "$(drew)" 0
  check "the same bytes again" cmp -s whole.mp4 out/long-160x90.mp4
  part "a stretch inside a piece" 0 render 0:00.5-0:01 --engine c; check "half a second" is "$(frames out/long-160x90-0000.50-0001.00.mp4)" 12
  part "on twos, whole drawings" 0 render 0:07.55-0:08 --engine c; check "from the drawing that stands there" grep -q "^160 90 4 180 192 24$" calls
  part "a GIF of a stretch" 0 gif 0:01-0:02 --engine c; out "done: out/long-0001.00-0002.00.gif"
  check "its seam" grep -q -- "-as 25 25 1:50 1:49 1:48 1:25 1:26$" calls
  rm -r .onda/pieces; run "as before these" 0 render
fi
run "one long shot has the same pieces" 0 render 4; out "1 shot, "; out "1 already done"
for one in .onda/pieces/*/04-*; do rm "$one"; break; done
run "one piece is missing" 0 render; out "; 3 already done"; out "shot 4 done (4 of 4)"
edit 's/if (f->t < .2f)/if (f->t < 1.8f)/' # the second and third piece of shot 1
ONDA_TEST=exit:1 run "two pieces fail" 1 render 1 --jobs 3
check "the shot is named once" is "$(grep -c 'shot 1 "First, "quoted"" failed: the film ended' "$TMP/err")" 1
err "1 of 1 shots are missing"; check "the good piece is kept" is "$(ls .onda/pieces/*/01-* | wc -l | tr -d ' ')" 4
run "the next run goes on" 0 render 1; out "shot 1 done (1 of 1)"
check "old pieces are gone" is "$(ls .onda/pieces/* | wc -l | tr -d ' ')" 3

# ---- stopping, going on, the lock
start_hanging() { # prints to $TMP/bg; its process number is in $BG
  : > "$TMP/bg"
  set -m # as in a terminal: background work has its own group and minds Ctrl-C
  ONDA_TEST=hang:2 "$TMP/onda" render --size ${WIDTH}x90 --jobs 2 "$@" > "$TMP/bg" 2>&1 & BG=$!
  set +m
  until_seen "(3 of 4)" "$TMP/bg" || echo "    the background render is late"
}
after_stop() { # NAME STATUS WANTED
  /bin/cp -f "$TMP/bg" "$TMP/out"
  check "$1: status" is "$2" "$3"
  check "$1: no film or ffmpeg runs" no running
  check "$1: one part is left" is "$(parts | wc -l | tr -d ' ')" 1
  check "$1: no video" is "$(ls out)" ""
}
for how in INT:130 TERM:143 HUP:129 GROUP:130; do
  workspace stopping
  start_hanging
  check "film and ffmpeg run" running
  if [ $how = INT:130 ]; then
    run "a second render" 1 render; err "onda: another onda is at work here"
    (workspace elsewhere; onda render) > "$TMP/out" 2>&1; check "another workspace meanwhile" [ $? = 0 ]
  fi
  if [ $how = TERM:143 ]; then # as after 30 seconds without a line
    kill -ALRM $BG; until_seen "pieces drawn" "$TMP/bg"
    check "a sign of life" grep -qE "^at work for 0:[0-9]+, 3 of 4 pieces drawn" "$TMP/bg"
  fi
  if [ $how = GROUP:130 ]; then kill -INT -- -$BG; else kill -${how%:*} $BG; fi
  wait $BG 2> /dev/null; after_stop $how $? ${how#*:}
  check "$how: it says so" grep -q "^onda: stopped" "$TMP/bg"
  check "$how: no failure is reported" no grep -q failed "$TMP/bg"
done
run "the next run goes on" 0 render --size ${WIDTH}x90; out "3 already done"; out "shot 2 done (4 of 4)"
check "no part is left" no parts
check "84 frames" is "$(frames out/stopping-${WIDTH}x90.mp4)" 84

workspace killed
start_hanging; kill -KILL $BG; wait $BG 2> /dev/null
run "after kill -9" 0 render --size ${WIDTH}x90; out "3 already done"; check "no part is left" no parts
pkill -f "[f]ilm $WIDTH 90" # nobody was left to end this one

workspace typed
if command -v expect > /dev/null; then
  ONDA_TEST=hang:2 expect -c "log_user 1; set timeout 20; spawn {$TMP/onda} render --size ${WIDTH}x90 --jobs 2
    expect {(3 of 4)}; send \003; expect eof; exit [lindex [wait] 3]" > "$TMP/bg" 2>&1
  after_stop "Ctrl-C in a terminal" $? 130
  check "no failure is reported" no grep -q failed "$TMP/bg"
else
  echo "skipped: Ctrl-C in a terminal needs expect"
fi

# ---- stills and shots beside a render, and beside each other
drawing() { kill -0 $BG && find .onda/pieces -name '03-*.part.mp4' 2> /dev/null | grep -q .; }
waiting_render() { # stops in shot 3, the first it draws, until there is a file "go"
  rm -f go
  ONDA_TEST=wait:3 onda render --jobs 1 > "$TMP/bg" 2>&1 & BG=$!
  local i
  for ((i = 0; i < 200; i++)); do drawing && return; sleep .05; done
}
workspace beside
waiting_render
run "a still during a render" 0 still 1; check "its picture" test -s out/still-0001.00.png
run "shots during a render" 0 shots; out "Zweite"
check "no second build" test ! -s "$TMP/err"
check "the render still draws shot 3" drawing
: > go; wait $BG; check "the render ends well" [ $? = 0 ]
check "84 frames" is "$(frames out/beside-160x90.mp4)" 84

rm -r .onda; waiting_render
edit 's/{1, scene/{2, scene/' # the render has yet to start this shot
run "a still of newer code during a render" 0 still 3.9; err "building"; out "shot 3"
check "both builds are there" is "$(ls .onda/build | wc -l | tr -d ' ')" 2
check "the render still draws shot 3" drawing
: > go; wait $BG; check "the render ends well with its old build" [ $? = 0 ]
check "frames of the old code" is "$(frames out/beside-160x90.mp4)" 84
run "the next render" 0 render; out "shot 2 done"; check "nothing is built twice" test ! -s "$TMP/err"
check "frames of the new code" is "$(frames out/beside-160x90.mp4)" 108
check "the old build is gone" is "$(ls .onda/build | wc -l | tr -d ' ')" 1

rm -r .onda out; all=
for t in 0 1 2 2; do onda still $t > "$TMP/still$t$all.txt" 2>&1 & all="$all $!"; done
ended=; for p in $all; do wait $p; ended="$ended$? "; done
cat "$TMP"/still*.txt > "$TMP/out"
check "four stills at once" is "$ended" "0 0 0 0 "
check "one of them builds" is "$(grep -c building "$TMP/out")" 1
check "their pictures" is "$(ls out | tr '\n' ' ')" "still-0000.00.png still-0001.00.png still-0002.00.png "
check "no part is left" no parts

ONDA_TEST=hang:2 "$TMP/onda" still 1.3 --size ${WIDTH}x90 > /dev/null 2>&1 & BG=$!
for ((i = 0; i < 200; i++)); do running && break; sleep .05; done
kill -KILL $BG; wait $BG 2> /dev/null
pkill -f "[f]ilm $WIDTH 90"
: > out/still-0001.30.$BG.part.png # ffmpeg makes it only when a frame arrives
check "a killed still leaves its log" test -e .onda/log/still-log.$BG.part.txt
run "a still after kill -9" 0 still 1; check "no part is left" no parts

# cc made slow, or the film saved while cc is at work
cat > "$TMP/fake/cc" <<'X'
#!/bin/sh
case "$FAKE $*" in
  slow*' -c '*film.c*) sleep 2;;
  glue*' -c '*chip-text.c*) printf 'chip-text.c:1:1: error: a fault made for this test\nsecond line\n' >&2; exit 1;;
  save*' -c '*film.c*) "$REAL_CC" "$@"; s=$?; [ ! -e new ] || mv new film.c; exit $s;;
  # killed: cc itself; its linker; the compiler proper, which waits for a pipe nobody writes to
  dies-read*' -E '*|dies-part*' -c '*gpu_metal.m*|dies-link*/film) kill -9 $$;;
  # crashed: cc itself; only the link with the chip; its linker; or it says so of the compiler proper
  crash-read*' -E '*|crash-part*' -c '*gpu_metal.m*|crash-film*' -c '*film.c*) kill -SEGV $$;;
  crash-link*Metal*/film) kill -ABRT $$;;
  linker-crashes*Metal*/film) exec "$REAL_CC" $NODIAG "-B$DEADLY/crash" "$@";;
  crash-text*' -c '*chip-text.c*) echo "clang: error: clang frontend command failed with exit code 139 (use -v)" >&2; exit 1;;
  # one is killed while another does not mind a TERM: onda needs two seconds to end
  late*' -c '*gpu_metal.m*) sleep .5; kill -9 $$;;
  late*' -c '*film.c*) trap '' TERM; for i in 1 2 3 4 5 6 7 8 9 10; do sleep .5; done; exit 1;;
  stops-read*' -E '*|stops-link*/film) kill -TERM $$;;
  says*' -E '*film.c*) printf "$SAYS\n" >&2; exit 1;;
  linker-dies*/film) exec "$REAL_CC" $NODIAG "-B$DEADLY" "$@";;
  # gcc's own programs; and a cc that says who was killed and then aborts, as clang does on Linux
  cc1-dies*' -c '*film.c*) exec "$REAL_CC" "-B$DEADLY/cc1dir" "$@";;
  lto1-dies*/film) exec "$REAL_CC" "-B$DEADLY/lto1dir" "$@";;
  aborts*' -c '*film.c*) echo "clang: error: unable to execute command: $KILLED" >&2; kill -ABRT $$;;
  dies-film*' -c '*film.c*) kill -9 $$;;
  inside-dies-read*' -E '*film.c*|inside-dies-part*' -c '*gpu_metal.m*)
    "$REAL_CC" $NODIAG "$@" -include "$DEADLY/pipe" & cc=$!
    n=0; until inside=$(pgrep -P $cc -f -- -cc1) || [ $((n += 1)) = 200 ]; do sleep .05; done
    kill -9 ${inside:-$cc}; wait $cc; exit;;
esac
exec "$REAL_CC" "$@"
X
chmod +x "$TMP/fake/cc"
export REAL_CC=$(command -v cc) DEADLY=$TMP/deadly
export NODIAG=; if "$REAL_CC" --version | grep -q clang; then NODIAG=-fno-crash-diagnostics; fi
export KILLED=Killed; [ "$(uname)" != Darwin ] || KILLED="Killed: 9" # as the system names it
mkdir "$DEADLY" && mkfifo "$DEADLY/pipe" && printf '#!/bin/sh\nkill -9 $$\n' > "$DEADLY/ld" && chmod +x "$DEADLY/ld"
mkdir "$DEADLY/crash" && printf '#!/bin/sh\nkill -SEGV $$\n' > "$DEADLY/crash/ld" && chmod +x "$DEADLY/crash/ld"
rm -r .onda
fake slow "a slow build" 0 shots & SLOW=$!
for ((i = 0; i < 200; i++)); do ls .onda/build 2> /dev/null | grep -q part && break; sleep .05; done
set -m; "$TMP/onda" shots > "$TMP/bg" 2>&1 & BG=$!; set +m
sleep .5; check "another waits for it" kill -0 $BG
kill -INT $BG; wait $BG 2> /dev/null; check "Ctrl-C while waiting" is $? 130
check "the build goes on" no ls .onda/build/*/film 2> /dev/null
wait $SLOW; run "and is used" 0 shots; check "no second build" test ! -s "$TMP/err"
/bin/cp -f film.c old; sed 's/"Last"/"Saved late"/' film.c > new
echo '// so that it is built' >> film.c; /bin/cp -f film.c old
fake save "the film changes during the build" 0 shots; out "Saved late"
mv old film.c; run "the code from before" 0 shots; out "  Last"
if [ "$(uname)" = Darwin ]; then # what is made for the chip is made anew as well
  /bin/cp -f film.c old; sed 's/"Last"/"Saved later"/' film.c > new
  echo '// so that it is built again' >> film.c
  fake save "the film changes during the build for the chip" 0 render --engine metal
  out "on the graphics chip"; check "no word against the chip" no grep -q "cannot draw" "$TMP/err"
  check "the late version was put in place" test ! -e new
  check "and is what was built" grep -q "Saved later" $(ls -td .onda/build/*/film | head -1)
  mv old film.c
fi

# Two at a time: each must be alive while the other is.
(workspace one; ONDA_TEST=slow:3 onda render; : > end) > "$TMP/one.txt" 2>&1 & A=$!
(workspace two; ONDA_TEST=slow:3 onda render; : > end) > "$TMP/two.txt" 2>&1 & B=$!
until_seen "(3 of 4)" "$TMP/one.txt"; until_seen "(3 of 4)" "$TMP/two.txt"
/bin/cp -f "$TMP/one.txt" "$TMP/out"
check "both are at work" test ! -e "$TMP/one/end" -a ! -e "$TMP/two/end"
wait $A; wait $B
check "two workspaces at a time" is "$(frames "$TMP/one/out/one-160x90.mp4") $(frames "$TMP/two/out/two-160x90.mp4")" "84 84"

# ---- the C engine has nothing to do with the graphics chip
mkdir "$TMP/noted"
printf '#!/bin/sh\necho "$*" >> "$CCS"\nexec "$REAL_CC" "$@"\n' > "$TMP/noted/cc"
chmod +x "$TMP/noted/cc"
export CCS=$TMP/ccs
workspace plainly
: > "$CCS"; ONDA_PATH=$TMP/noted:$PATH run "a render with the C engine" 0 render --engine c
check "cc was asked" grep -q "film.c" "$CCS"
check "nothing about the chip is built" no grep -qE -e '-DONDA_METAL|-framework|-E |-fsyntax-only|\.m( |$)|chip-text' "$CCS"
check "no word of it" no grep -qi "graphics chip" "$TMP/out" "$TMP/err"
check "no file of it" is "$(find .onda -name 'chip*' -o -name '*.m.o' -o -name no-chip.txt)" ""

# ---- without a line in onda.conf: the graphics chip on a Mac, else the C engine
workspace unsaid; grep -v engine onda.conf > f; mv f onda.conf
run "no engine is named" 0 render 1
if [ "$(uname)" = Darwin ]; then out ", on the graphics chip"; else check "the C engine draws" no grep -q "graphics chip" "$TMP/out" "$TMP/err"; fi
run "c is asked for" 0 render 1 --engine c; check "then the C engine draws" no grep -q "graphics chip" "$TMP/out"

# ---- drawing with the graphics chip, and the Mac's video encoder
tags() { ffprobe -v error -select_streams v -show_entries stream=pix_fmt,color_range,color_space,color_transfer,color_primaries -of csv=p=0 "$1"; }
codec() { ffprobe -v error -select_streams v -show_entries stream=codec_name,codec_tag_string -of csv=p=0 "$1"; }
decodes() { local said; said=$(ffmpeg -v error -i "$1" -f null - 2>&1) && [ -z "$said" ] || { echo "    $said"; false; }; }
pixels() { ffmpeg -v error -i "$1" -vf scale=16:9:flags=area -f rawvideo -pix_fmt rgb24 - | od -An -v -tu1 | tr -s ' ' '\n' | grep .; }
alike() { # FILE FILE: every frame, made small, has the same colours but for a few levels
  paste <(pixels "$1") <(pixels "$2") | awk 'NF != 2 { bad = 1 } { d = $1 - $2; if (d * d > 36) bad = 1 }
    END { exit bad || !NR }'
}
folders() { ls .onda/pieces | tr '\n' ' '; }
called() { grep -qx -e "$1" "$ONDA_CALLS"; }

chip_tests() {
  local cores video=out/chip-160x90.mp4
  export ONDA_CALLS=$TMP/film-calls
  workspace chip
  run "with the C engine" 0 render; /bin/cp -f $video c.mp4
  : > "$ONDA_CALLS"
  run "with the chip" 0 render --engine metal
  out "4 shots, 160x90, draft, on the graphics chip, "; out "(4 of 4)"; out "done: $video"
  check "84 frames" is "$(frames $video)" 84
  check "size" is "$(size_of $video)" 160,90
  check "the colour tags of the C engine's video" is "$(tags $video)" "$(tags c.mp4)"
  check "the colours of the C engine's video" alike $video c.mp4
  check "it decodes" decodes $video
  if [ $REAL = 0 ]; then
    check "the chip was asked first" called "-chip -check"
    check "and drew the frames for the video" called "-chip -nv12 160 90 160 90 4 0 12 24"
  fi
  run "again" 0 render --engine metal; out "; 4 already done"; check "nothing drawn" no grep -q "^shot" "$TMP/out"
  check "pieces of both engines" is "$(folders)" "160x90-draft-pass4 160x90-draft-pass4-metal "
  run "the C engine's are still there" 0 render --engine c; out "; 4 already done"
  run "the chip's too" 0 render --engine metal; out "; 4 already done"

  sed 's/^engine = c/engine = metal/' onda.conf > f && mv f onda.conf
  run "engine = metal" 0 render; out "on the graphics chip"; out "; 4 already done"
  run "--engine c against onda.conf" 0 render --engine c; check "no chip" no grep -q "graphics chip" "$TMP/out"
  [ $REAL = 1 ] || : > "$ONDA_CALLS"
  run "shots with the chip's build" 0 shots; out "Zweite Größe"
  [ $REAL = 1 ] || check "a list needs no chip" no grep -q -e -chip "$ONDA_CALLS"
  run "and no other build" 0 render; check "built once" no grep -q building "$TMP/err"
  sed -i '' 's/"Last"/"Very last"/' film.c
  run "after a change" 0 render; err "building"; out "Very last"; out "on the graphics chip"
  check "it drew again" no grep -q "already done" "$TMP/out"
  run "one job, a range, pass 2" 0 render 2-3 --pass 2 --jobs 1
  out "2 shots, 160x90, draft, pass 2, on the graphics chip, 1 at a time"
  check "60 frames" is "$(frames out/chip-160x90-shots02-03-pass2.mp4)" 60
  check "its folder" test -d .onda/pieces/160x90-draft-pass2-metal
  run "scaled down" 0 render 1 --size 200x100 --quality normal; out "200x100, normal, on the graphics chip"
  check "200x100" is "$(size_of out/chip-200x100-shot01.mp4)" 200,100
  [ $REAL = 1 ] || check "drawn a third larger" called "-chip -nv12 200 100 266 134 4 0 12 24"

  run "a still with the chip" 0 still 1.25; out "done: out/still-0001.25.png (0:01.25, shot 2 \"Zweite Größe\", t = 0.75 s of 1.00)"
  check "its size" is "$(size_of out/still-0001.25.png)" 160,90
  [ $REAL = 1 ] || check "it was drawn by the chip" called "-chip 160 90 4 30 31 24"
  /bin/cp -f out/still-0001.25.png chip.png
  run "a still with the C engine" 0 still 1.25 --engine c
  check "the same colours" alike chip.png out/still-0001.25.png

  cores=$(sysctl -n hw.perflevel0.physicalcpu 2> /dev/null || sysctl -n hw.physicalcpu)
  : > "$CALLS"; rm -r .onda/pieces
  fake note "x264 beside the chip" 0 render 2 --jobs 3
  check "x264 has a thread for each fast core" grep -qF -- "-c:v libx264 -preset veryfast -crf 23 -threads $cores -g 48 " "$CALLS"

  # ---- how many pieces at a time, by what one needs in MB
  local memory most
  if memory=$(sysctl -n hw.memsize) && most=$(sysctl -n hw.perflevel0.physicalcpu 2> /dev/null); then
    chip_at_once() { # ENCODER SIZE MOST MB
      local n=$((memory / 2 / ($4 * 1000000))) m=$3
      n=$((n < 1 ? 1 : n < m ? n : m))
      fake none "$1 at $2" 1 render --engine metal --quality normal --encoder $1 --size $2
      out "on the graphics chip, $n at a time"
    }
    chip_at_once x264 720p $most 767
    chip_at_once x264 1080p $most 1026
    chip_at_once x264 4k $((most < 2 ? most : 2)) 2423
    chip_at_once hevc 4k $((most < 3 ? most : 3)) 1510
  else
    echo "skipped: how many at a time on the chip needs a Mac with Apple silicon"
  fi

  # ---- hevc
  local e q
  for e in c metal; do
    run "hevc, $e" 0 render --engine $e --encoder hevc
    out "160x90, draft, hevc, "; check "$e: hevc with the tag hvc1" is "$(codec $video)" hevc,hvc1
    check "$e: 84 frames" is "$(frames $video)" 84
    check "$e: it decodes" decodes $video
    check "$e: the colour tags of x264's video" is "$(tags $video)" "$(tags c.mp4)"
    check "$e: the colours of x264's video" alike $video c.mp4
  done
  check "four pieces were joined" is "$(ls .onda/pieces/160x90-draft-pass4-metal-hevc | wc -l | tr -d ' ')" 4
  check "a folder for hevc" test -d .onda/pieces/160x90-draft-pass4-hevc
  echo 'encoder = hevc' >> onda.conf
  run "encoder = hevc" 0 render; out "draft, hevc, on the graphics chip"; out "; 4 already done"
  run "--encoder x264 against onda.conf" 0 render --encoder x264; check "no hevc" no grep -q hevc "$TMP/out"
  check "h264" is "$(codec $video)" h264,avc1
  for q in draft:60 normal:75 high:85; do
    : > "$CALLS"
    fake note "hevc in ${q%:*}" 0 render 2 --quality ${q%:*} --size 200x100
    check "${q%:*} is -q:v ${q#*:}" grep -qF -- "-c:v hevc_videotoolbox -q:v ${q#*:} -g 48 -tag:v hvc1 -colorspace" "$CALLS"
  done

  # ---- a film that fails while the chip draws
  workspace chip-failing
  ONDA_TEST=exit:2 run "the film fails on the chip" 1 render --engine metal --jobs 1
  err 'onda: shot 2 "Zweite Größe" failed: the film ended with status 3'; err "complaint 12."; err "no video was made"
  err "onda: if the graphics chip is at fault: --jobs 1 needs less memory, --engine c draws without the chip"
  check "no part, no video" is "$(parts; ls out)" ""
  ONDA_TEST=exit:2 run "a still that fails on the chip" 1 still 1.3 --engine metal; err 'the still of shot 2'; err "status 3"
  err "onda: if the graphics chip is at fault: --engine c draws without it"
  ONDA_TEST=exit:2 run "the same with the C engine" 1 render --jobs 1
  check "has nothing to say about the chip" no grep -q "graphics chip" "$TMP/err"
  run "the next run goes on" 0 render --engine metal; out "1 already done"

  # ---- pieces of 96 drawings and more
  workspace chip-long
  sed -i '' -e 's/{1\.5f, scene, "Third/{9, scene, "Third/' -e 's/{\.5f, scene, "Last", 2}/{8, scene, "Last", 2}/' film.c
  run "long shots on the chip" 0 render --engine metal
  check "216 drawings are 2 pieces, 96 are 1" is "$(ls .onda/pieces/*/* | sed 's|.*/||' | cut -c1-2 | tr '\n' ' ')" "01 02 03 03 04 "
  check "444 frames" is "$(frames out/chip-long-160x90.mp4)" 444

  # ---- stopping and going on
  workspace chip-stopping
  start_hanging --engine metal
  check "film and ffmpeg run" running
  kill -INT $BG; wait $BG 2> /dev/null; after_stop "the chip, Ctrl-C" $? 130
  check "it says so" grep -q "^onda: stopped" "$TMP/bg"
  run "the next run goes on" 0 render --engine metal --size ${WIDTH}x90; out "3 already done"; out "shot 2 done (4 of 4)"
  check "84 frames" is "$(frames out/chip-stopping-${WIDTH}x90.mp4)" 84
}

# Films the chip cannot draw: the C engine's pieces are used, and it says why, every time.
refusal() { # what every refusal has
  err "onda: the graphics chip cannot draw this film: $1"; err "onda: the C engine draws it instead"
  out "4 shots, 160x90, draft, "; check "not on the chip" no grep -q "on the graphics chip" "$TMP/out"
  out "; 4 already done"; check "the video is there" is "$(frames out/refused-160x90.mp4)" 84
}
refusal_tests() {
  local line plain
  workspace refused
  sed -i '' 's/^static const Material materials\[\] = .*/static V paint(const Frame *f, Spot *s) { static int n; n++; (void)f, (void)s; return (V){0, 0, 0}; }\
static const Material materials[] = {[GROUND] = {"grass", 0, .paint = paint}};/' film.c
  line=$(grep -n '^static V paint' film.c | cut -d: -f1)
  run "the film with the C engine" 0 render
  plain=$(shasum < "$(echo .onda/build/c-*/film)")
  run "the bridge refuses" 0 render --engine metal
  refusal "film.c:$line: paint keeps the static variable n"
  check "the program of the C engine, byte for byte" is "$(shasum < "$(echo .onda/build/metal-*/film)")" "$plain"
  run "and says so again" 0 render --engine metal
  refusal "film.c:$line: paint keeps the static variable n"; check "without building" no grep -q building "$TMP/err"
  run "a still all the same" 0 still 1 --engine metal; err "the graphics chip cannot draw this film"
  check "its picture" test -s out/still-0001.00.png
}

chip_check_tests() { # with the stand-in, whose answer a test chooses
  workspace refused
  run "the film with the C engine" 0 render
  rm -f stopped; ONDA_STOPPED=0:3 run "macOS stops the check three times" 0 render 1 --engine metal
  out "on the graphics chip"; check "no word against the chip then" no grep -q "cannot draw" "$TMP/err"
  check "it was asked again" is "$(wc -c < stopped | tr -d ' ')" 3
  rm -f stopped; ONDA_STOPPED=0:99 run "macOS stops every check" 0 render 1 --engine metal
  err "the graphics chip cannot draw this film: macOS stopped a drawing"; err "the C engine draws it instead"
  check "it was asked four times" is "$(wc -c < stopped | tr -d ' ')" 4
  ONDA_TEST=nocheck run "the check refuses" 0 render --engine metal
  refusal "the stand-in chip says no"
  ONDA_TEST=nocheck run "and says so again" 0 render --engine metal
  refusal "the stand-in chip says no"; check "without building" no grep -q building "$TMP/err"
  ONDA_TEST=badcode run "a long complaint" 0 render --engine metal
  refusal "program_source:7:1: error: no such thing"; check "one line of it" no grep -qx more "$TMP/err"
  run "it can after all" 0 render --engine metal; out "on the graphics chip"
  check "nothing is said" no grep -q "cannot" "$TMP/err"

  /bin/cp -Rf "$HOME_DIR" "$TMP/no-chip-home" && rm "$TMP/no-chip-home/engine/chip.metal"
  ONDA_HOME=$TMP/no-chip-home run "an engine without chip.metal" 0 render --engine metal
  refusal "this engine has nothing to draw with it"

  # tools that cannot compile the engine's part for the chip
  /bin/cp -Rf "$HOME_DIR" "$TMP/other-tools-home"
  echo "static MTLNoSuchType *missing;" >> "$TMP/other-tools-home/engine/gpu_metal.m"
  local plain
  ONDA_HOME=$TMP/other-tools-home run "the C engine does without it" 0 render --engine c
  plain=$(shasum < "$(echo .onda/build/c-*/film)")
  ONDA_HOME=$TMP/other-tools-home run "the engine's part for the chip does not compile" 0 render --engine metal
  refusal "the engine's part for it does not compile"; err "error: unknown type name 'MTLNoSuchType'"
  check "one line of the compiler's" is "$(grep -c "gpu_metal.m" "$TMP/err")" 1
  check "the program of the C engine, byte for byte" is "$(shasum < "$(echo .onda/build/metal-*/film)")" "$plain"
  ONDA_HOME=$TMP/other-tools-home run "and says so again" 0 render --engine metal
  refusal "the engine's part for it does not compile"
  check "without building" no grep -q building "$TMP/err"
  echo "static int widths = width;" > wrong.c
  ONDA_HOME=$TMP/other-tools-home run "and the film does not either" 1 render --engine metal
  err "use of undeclared identifier 'width'"; err "onda: the film did not compile"
  check "no word of the chip" no grep -q -e "graphics chip" -e gpu_metal "$TMP/err"
  rm wrong.c

  # what onda makes of the film does not compile, or cannot be put together
  /bin/cp -f film.c before
  echo "// so that it is built" >> film.c
  fake glue "the text for the chip does not compile" 0 render --engine metal
  refusal "what onda makes of the film for it does not compile"; err "error: a fault made for this test"
  check "one line of it" no grep -q "second line" "$TMP/err"
  echo "int onda_chip_text = 3;" >> film.c # what the engine asks the linker for
  run "a film with a name that the chip's part needs" 0 render --engine metal
  refusal "film.c:$(grep -n "^int onda_chip_text" film.c | cut -d: -f1): onda_chip_text has a name that the engine needs for the graphics chip"
  /bin/cp -f before film.c
  echo "int gpu_name = 3;" >> film.c
  run "a film with a name of the chip's part" 0 render --engine metal
  refusal "the program with it cannot be put together"; err "duplicate symbol '_gpu_name'"
  check "no word of a film that does not compile" no grep -q "did not compile" "$TMP/err"
  echo "extern int nowhere; __attribute__((used)) int *use(void) { return &nowhere; }" >> film.c
  run "a film that cannot be linked" 1 render --engine metal
  err "_nowhere"; err "onda: the film did not compile"; check "no word of the chip" no grep -q "graphics chip" "$TMP/err"
  mv before film.c

  sed -i '' 's/^static const Material materials\[\] = .*/extern const int last; static V paint(const Frame *f, Spot *s) { (void)f, (void)s; return (V){last, 0, 0}; }\
static const Material materials[] = {[GROUND] = {"grass", 0, .paint = paint}};/' film.c
  printf 'const int last = 1 < 2' > last.c
  run "a film that ends without its ;" 1 render --engine metal
  err "last.c:1:23: error: expected ';'"; err "onda: the film did not compile"
  echo ';' >> last.c
  run "and with it" 0 render --engine metal; out "on the graphics chip"

  /bin/cp -f film.c before
  sed -i '' 's/^extern const int last; static V paint(\(.*\){last,/extern const int last; static float small[3], heights[3000000];\
static V paint(\1{last + heights[s->tone \& 7] + small[s->tone \& 1],/' film.c
  run "a variable too large for the chip" 0 render --engine metal
  refusal "the film's variable heights is too large: all that is read for each stroke may take 10 MB together"
  mv before film.c

  echo 'static int heights = heigth;' >> film.c
  run "a film that does not compile" 1 render --engine metal
  err "use of undeclared identifier 'heigth'"; err "onda: the film did not compile"
  check "no word of the chip" no grep -q "graphics chip" "$TMP/err"
}

killed_compiler_tests() { # that says nothing about the film
  local how
  workspace unlucky
  for how in "dies-read:cc -E" "dies-part:cc for the engine's part" "dies-link:cc for the program" \
    "linker-dies:the linker" "inside-dies-read:the compiler in cc -E" \
    "inside-dies-part:the compiler in cc for the engine's part"; do
    rm -rf .onda/build; echo "// $how" >> film.c
    fake ${how%%:*} "${how#*:} is killed" 1 render 1 --engine metal
    err "onda: the compiler was stopped by signal 9 (Killed"
    check "${how#*:}: nothing is said of the film" no grep -qE "graphics chip|did not compile" "$TMP/err"
    check "${how#*:}: nothing is kept" is "$(find .onda/build -name no-chip.txt; ls .onda/build/*/film 2> /dev/null)" ""
    run "${how#*:}: the next run" 0 render 1 --engine metal; out "on the graphics chip"
    check "${how#*:}: all is well" no grep -q "cannot" "$TMP/err"
  done
  rm -rf .onda/build
  fake aborts "a cc that says who was killed, then aborts" 1 render 1 --engine metal
  err "onda: the compiler was stopped by signal 9 (Killed"
  # one that crashes by itself does say something of what it was given
  for how in "crash-read:cc does not understand its code: the compiler crashed (Segmentation fault" \
    "crash-part:the engine's part for it does not compile: the compiler crashed (Segmentation fault" \
    "crash-text:what onda makes of the film for it does not compile: the compiler crashed (Segmentation fault" \
    "crash-link:the program with it cannot be put together: the compiler crashed (Abort trap" \
    "linker-crashes:the program with it cannot be put together: the compiler crashed (Segmentation fault"; do
    rm -rf .onda/build
    fake ${how%%:*} "${how%%:*}" 0 render 1 --engine metal
    err "onda: the graphics chip cannot draw this film: ${how#*:}"; err "onda: the C engine draws it instead"
    run "${how%%:*}: it is remembered" 0 render 1 --engine metal
    err "onda: the graphics chip cannot draw this film: ${how#*:}"
    check "${how%%:*}: without building" no grep -q building "$TMP/err"
  done
  for how in c metal; do
    rm -rf .onda/build
    fake crash-film "a crash on the film's own C, $how" 1 render 1 --engine $how
    err "cc was stopped by signal 11 (Segmentation fault"; err "onda: the film did not compile"
    check "no word of the chip" no grep -q "chip" "$TMP/err"
    check "nothing is kept" is "$(find .onda/build -name no-chip.txt; ls .onda/build/*/film 2> /dev/null)" ""
  done
  # a stop while onda ends for another reason
  rm -rf .onda/build
  FAKE=late PATH=$TMP/fake:$PATH "$TMP/onda" render 1 --engine metal > "$TMP/bg" 2>&1 & BG=$!
  until_seen "was stopped by signal 9" "$TMP/bg"; kill -TERM $BG; wait $BG 2> /dev/null
  how=$?; /bin/cp -f "$TMP/bg" "$TMP/err"
  check "a stop during a failure" is $how 143; err "onda: stopped"
  # how other compilers, and this one in colour, say it
  export SAYS
  for SAYS in 'clang: \033[0;1;31merror: \033[0m\033[1munable to execute command: Killed: 9\033[0m' \
    'some words\nclang: error: clang frontend command failed with exit code 137 (use -v to see invocation)' \
    'gcc: fatal error: Killed: 9 signal terminated program cc1\ncompilation terminated.' \
    'gcc: internal compiler error: Killed: 9 (program cc1)' \
    'collect2: fatal error: ld terminated with signal 9 [Killed]'; do
    rm -rf .onda/build
    fake says "cc says: $SAYS" 1 render 1 --engine metal; err "onda: the compiler was stopped by signal 9 (Killed"
  done
  for SAYS in 'film.c:3:1: error: unable to execute command: Killed: 9' \
    'clang: error: linker command failed with exit code 1 (use -v to see invocation)'; do
    rm -rf .onda/build
    fake says "no signal: $SAYS" 0 render 1 --engine metal; err "cc does not understand its code"
  done
  # the signal that stops onda has reached cc first
  for how in stops-read stops-link; do
    rm -rf .onda/build
    fake $how "$how" 143 render 1 --engine metal; err "onda: stopped"
    check "$how: nothing is kept" is "$(find .onda/build -name no-chip.txt; ls .onda/build/*/film 2> /dev/null)" ""
  done
}

killed_without_chip_tests() { # where there is no chip, with the words gcc and clang have there
  local how programs=("dies-film:cc for a film file" "dies-link:cc for the program" "linker-dies:the linker"
    "aborts:a program of a cc that then aborts")
  [ -n "$NODIAG" ] || programs+=("cc1-dies:gcc's cc1" "lto1-dies:gcc's lto1")
  mkdir "$DEADLY/cc1dir" "$DEADLY/lto1dir" && /bin/cp -f "$DEADLY/ld" "$DEADLY/cc1dir/cc1" &&
    /bin/cp -f "$DEADLY/ld" "$DEADLY/lto1dir/lto1" || exit 2
  workspace unlucky
  for how in "${programs[@]}"; do
    rm -rf .onda/build; echo "// $how" >> film.c
    fake ${how%%:*} "${how#*:} is killed" 1 render 1
    err "onda: the compiler was stopped by signal 9 (Killed"
    check "${how#*:}: nothing is said of the film" no grep -q "did not compile" "$TMP/err"
    check "${how#*:}: nothing is kept" is "$(ls .onda/build/*/film 2> /dev/null)" ""
    run "${how#*:}: the next run" 0 render 1
  done
}

# Builds are cancelled as a window does it that sees a newer save: a signal to the whole group. The
# signal and the ends of the compilers then reach onda in any order.
now() { perl -MTime::HiRes=time -e 'printf "%.3f", time'; }
cancel_some() { # LANE COUNT SECONDS: a line for each build in $TMP/cancelled.LANE
  local i pid sig want status building how
  workspace "cancel$1"
  sed 's/^engine = c/engine = metal/' onda.conf > f && mv f onda.conf
  set -m
  for ((i = 0; i < $2; i++)); do
    rm -rf .onda; echo "// $i" >> film.c
    sig=TERM want=143; [ $((i % 3)) = 2 ] && sig=HUP want=129
    "$TMP/onda" shots > now.out 2> now.err & pid=$!
    # spread evenly over the time that a build takes
    sleep $(awk -v s=$3 -v i=$((i * 4 + $1)) 'BEGIN { x = i * .618034; printf "%.3f", s * (x - int(x)) }')
    kill -$sig -- -$pid
    # Looked at after the signal: what is not finished now was not finished then.
    building=1; ls -d .onda/build/* | grep -qv '\.part$' && building=0
    wait $pid; status=$?
    how=wrong
    if [ $status = $want ]; then
      how=stopped
      grep -q "^building" now.err && how="stopped at work" && ! grep -q "^onda: stopped" now.err && how="wrong, silent"
    elif [ $building = 0 ] && [ $status = 0 ] && grep -q "Zweite" now.out; then
      how=over
    fi
    [ -z "$(find .onda -name no-chip.txt)" ] || how="wrong, and remembers that the chip cannot"
    echo "$how: $sig, status $status, $(tr '\n' ' ' < now.err)"
  done > "$TMP/cancelled.$1" 2> /dev/null
}
cancel_tests() {
  local began took lane lanes=
  workspace cancel
  began=$(now); run "a build that nobody cancels" 0 shots; took=$(awk -v a=$began -v b=$(now) 'BEGIN { print b - a }')
  for lane in 1 2 3 4; do (cancel_some $lane 10 $took) & lanes="$lanes $!"; done
  wait $lanes
  cat "$TMP"/cancelled.? > "$TMP/out"; : > "$TMP/err"
  check "40 builds were cancelled" is "$(wc -l < "$TMP/out" | tr -d ' ')" 40
  check "a cancelled build stops and keeps nothing" no grep "^wrong" "$TMP/out"
  check "some of them at work" test "$(grep -c "^stopped at work" "$TMP/out")" -ge 5
}

starter_tests() { # the film from the template, as a new user gets it, on the real chip
  cd "$TMP" && rm -rf starter && onda new workspace -n starter > /dev/null && cd starter || exit 2
  local e
  for e in c metal; do
    run "the starter film's still, $e" 0 still 3 --size 640x360 --engine $e; /bin/cp -f out/still-0003.00.png $e.png
    run "the starter film, $e" 0 render --size 640x360 --engine $e; /bin/cp -f out/starter-640x360.mp4 $e.mp4
  done
  out "on the graphics chip"; check "nothing is refused" no grep -q "cannot" "$TMP/err"
  check "stills alike" alike c.png metal.png
  check "the same number of frames" is "$(frames metal.mp4)" "$(frames c.mp4)"
  check "videos alike" alike c.mp4 metal.mp4
  check "the same colour tags" is "$(tags metal.mp4)" "$(tags c.mp4)"
}

if [ "$(uname)" = Darwin ]; then
  chip_tests
  refusal_tests
  if [ $REAL = 0 ]; then chip_check_tests; killed_compiler_tests; cancel_tests; else starter_tests; fi
else
  echo "skipped: drawing with the graphics chip needs a Mac"
  workspace no-mac
  wrong "this is no Mac" render --encoder hevc
  run "a film without a chip to draw it" 0 render --engine metal
  err "onda: the graphics chip cannot draw this film: only a Mac has one that onda can use"
  killed_without_chip_tests
  if [ $REAL = 0 ]; then cancel_tests; fi
fi

echo "$GOOD checks passed, $BAD failed"
[ $BAD = 0 ] && echo "PASSED" || { echo "FAILED"; exit 1; }
