#!/bin/bash
# Tests onda play without a window: keys come from a script, and what the window would show is
# compared (the script's words: cli/window.m, section "script").
#
#   tests/play.sh            all groups of checks, six at a time
#   tests/play.sh GROUP...   only these, one after the other
#
# The pictures with engine/, all that can go wrong with the small stand-in engine in
# tests/cli_engine. Needs bin/onda (run make) and ffmpeg. Works in a temporary folder under build/.
# Exit status: 0 all tests passed, or this is no Mac or its chip cannot draw; 1 some failed; 2 the
# tests could not run.
set -u
GROUPS_OF_CHECKS="pictures camera numbers turning own_file helper keys clock saving faults \
no_chip floods signals beside live library"
for name; do
  case " $GROUPS_OF_CHECKS " in
    *" $name "*) ;;
    *) echo "play: no group \"$name\". There are: $GROUPS_OF_CHECKS" >&2; exit 2;;
  esac
done
unset ONDA_TEST ONDA_HOME ONDA_PLAY_SCRIPT ONDA_PLAY_LOG ONDA_PLAY_PATIENCE ONDA_PLAY_BEHIND CDPATH
HERE=$(cd "$(dirname "$0")" && pwd) || exit 2
REPO=$(dirname "$HERE")
[ -x "$REPO/bin/onda" ] || { echo "play: there is no bin/onda. Run make" >&2; exit 2; }
command -v ffmpeg > /dev/null || { echo "play: needs ffmpeg" >&2; exit 2; }
mkdir -p "$REPO/build"
ALL=$(mktemp -d "$REPO/build/play's test.XXXXXX") && ALL=$(cd "$ALL" && pwd -P) || exit 2
TMP=$ALL # each group has its own, in there
LANES=()
tidy_up() { # each lane is a process group: the windows in it get the signal, too, and end their films
  local lane
  for lane in ${LANES[@]+"${LANES[@]}"}; do kill -TERM -- "-$lane"; done
  wait
  rm -rf "$ALL"
}
trap 'tidy_up 2> /dev/null' EXIT
trap "exit 1" TERM INT HUP
STARTED=$SECONDS

GOOD=0 BAD=0
pass() { GOOD=$((GOOD + 1)); }
flunk() {
  BAD=$((BAD + 1))
  echo "FAILED: $1"
  sed 's/^/    out: /' "$TMP/out" | cut -c1-300 | head -40
  sed 's/^/    err: /' "$TMP/err" | cut -c1-300 | head -40
}
check() { # NAME COMMAND...
  local name=$1; shift
  if "$@"; then pass; else flunk "$name"; fi
}
no() { ! "$@"; }
is() { [ "$1" = "$2" ] || { echo "    got \"$1\", not \"$2\""; false; }; }
out() { check "standard output has: $1" grep -qF -- "$1" "$TMP/out"; }
err() { check "standard error has: $1" grep -qF -- "$1" "$TMP/err"; }
line() { check "line $1 is: $2" is "$(sed -n "$1p" "$TMP/out")" "$2"; }
says() { check "line $1 ends with: $2" is "$(sed -n "$1s/.* stops | //p" "$TMP/out")" "$2"; }

home() { # NAME ENGINE FILM: an onda with this engine
  mkdir -p "$ALL/$1/bin" "$ALL/$1/language" && cp "$REPO"/bin/onda* "$ALL/$1/bin/" &&
    cp -R "$REPO/language/own" "$ALL/$1/language/" &&
    cp -R "$2" "$ALL/$1/engine" && cp -R "$REPO/templates" "$ALL/$1/" &&
    cp -f "$3" "$ALL/$1/templates/film.c"
}
film() { # HOME FOLDER: a new one, entered
  ONDA=$ALL/$1/bin/onda
  cd "$TMP" && rm -rf "$2" && "$ONDA" new workspace -n "$2" --language c > /dev/null && cd "$2" || exit 2
  printf 'title = Test\nsize = 160x90\n' > onda.conf
  cp film.c good.txt
}
does() { # CODE: from its sixth frame on shot 2 does this
  sed "s|^static void world.*|&\n  if (f->shot == \&shots[1] \&\& f->t > .2f) { $1 }|" good.txt > film.c
}

# ---- a window: open_play and closed, or play for both
open_play() { # ARGUMENTS...: beside this script; what it shall do comes on standard input
  cat > "$TMP/script"
  : > "$TMP/log"
  ONDA_PLAY_SCRIPT=$TMP/script ONDA_PLAY_LOG=$TMP/log "$ONDA" play "$@" > "$TMP/out" 2> "$TMP/err" &
  WINDOW=$!
  perl -e 'sleep 120; kill KILL => @ARGV' $WINDOW & WATCH=$! # should it hang
}
until_noted() { # TEXT: the window's log has it, or the window is gone
  until grep -qF " $1" "$TMP/log" || ! kill -0 $WINDOW 2> /dev/null; do sleep .05; done
}
groups() { awk '$2 == "started" {print $3}' "$TMP/log"; } # of the programs that it started
left() { for pid in $(groups); do pgrep -g "$pid"; done; }
gone() { # SECONDS: by then none of them is left, nor one of their own
  local i pid
  for ((i = 0; i < 10 * $1; i++)); do [ -n "$(left)" ] || return 0; sleep .1; done
  for pid in $(left); do ps -o pid=,command= -p "$pid"; done
  for pid in $(groups); do kill -KILL -- "-$pid" 2> /dev/null; done
  false
}
closed() { # NAME STATUS [SIGNAL]: it ends so, when it gets the signal, and leaves nothing behind
  local got time=2
  {
    [ -z "${3:-}" ] || kill "-$3" $WINDOW
    wait $WINDOW; got=$?
    kill $WATCH; wait $WATCH
  } 2> /dev/null
  if [ $got = "$2" ]; then pass; else flunk "$1: status $got, not $2"; fi
  if [ "${3:-}" = KILL ]; then rm -f slow; time=30; fi # a build is not stopped then, but ends
  check "$1: nothing is left behind" gone $time
}
play() { local name=$1 want=$2; shift 2; open_play "$@"; closed "$name" "$want"; }

ONDA=$REPO/bin/onda
if [ "$(uname)" != Darwin ]; then
  mkdir "$TMP/film" && cd "$TMP/film" && echo "title = Test" > onda.conf
  "$ONDA" play > "$TMP/out" 2> "$TMP/err"
  check "status without a Mac" is $? 2
  check "the sentence" is "$(cat "$TMP/err")" "onda: onda play needs a Mac, for its window and its graphics chip"
  "$ONDA" live 0:01 > "$TMP/out" 2> "$TMP/err"
  check "onda live: status without a Mac" is $? 3
  check "its sentence" is "$(cat "$TMP/err")" "onda: no window shows this film: onda play needs a Mac"
  echo "play: the rest skipped, there is no Mac"
  [ $BAD = 0 ] && echo "PASSED" || { echo "FAILED"; exit 1; }
  exit
fi

# ---- the pictures -----------------------------------------------------------------
answered() { # TEXT: within ten seconds
  local i
  for ((i = 0; i < 200; i++)); do ! grep -qx "$1" answers || return 0; sleep .05; done
  echo "    no answer to: $1"
  false
}
same_again() { # PROGRAM [-chip]: the picture that it gave last is asked for once more, now that it rests
  local film ok=1 page=$(((320 * 180 * 3 + 16383) / 16384 * 16384)) # in the memory a place has whole pages
  rm -f orders && mkfifo orders && : > answers && head -c $((2 * page)) /dev/zero > places || return 1
  "$@" -live 5 2 320 180 < orders > answers 2>> "$TMP/err" 5<> places &
  film=$!
  exec 6> orders
  echo "30 4 0" >&6 && answered "30 4 0" && echo "30 4 1" >&6 && answered "30 4 1" && ok=0
  exec 6>&-
  wait $film
  [ $ok = 0 ] && cmp <(head -c $page places) <(tail -c $page places) &&
    no cmp -s places <(head -c $((2 * page)) /dev/zero)
}
to_and_fro() { # PROGRAM [-chip]: each picture as in a program that draws only this one
  local film ok=0 k page=$(((320 * 180 * 3 + 16383) / 16384 * 16384)) all=(12 60 13 90 12) # 48 to a shot
  rm -f orders && mkfifo orders && : > answers && head -c $((5 * page)) /dev/zero > places || return 1
  "$@" -live 5 5 320 180 < orders > answers 2>> "$TMP/err" 5<> places &
  film=$!
  exec 6> orders
  for k in 0 1 2 3 4; do
    echo "${all[k]} 4 $k" >&6 && answered "${all[k]} 4 $k" || ok=1
  done
  exec 6>&-
  wait $film
  for k in 0 1 2 3 4; do
    cmp <("$@" 320 180 4 ${all[k]} $((all[k] + 1))) \
      <(tail -c +$((k * page + 1)) places | head -c $((320 * 180 * 3))) || ok=1
  done
  return $ok
}
# A moment, size and pass in the window: the same bytes as the film program and `onda still` give.
# In pass 2 the scenery has one thing more. With a file "hang" the film never comes back.
pictures() {
  film real hut
  sed 's|^static void scenery.*|&\
  if (f->pass == 2)\
    box(f, v3(0, height(0, 0) + 14, 0), v3(9, 0, 0), v3(0, 3, 0), v3(0, 0, 3), (Part){ROOF});|
    s|^static void world.*|#include <stdio.h>\
#include <unistd.h>\
&\
  if (!access("hang", F_OK))\
    for (fclose(fopen("hangs", "w"));;)\
      ;|' good.txt > film.c
  local program p
  {
    printf 'until picture\nkey space\nkey left 999\nkey right 30\nuntil picture\n'
    printf 'size 426 240\nview whole.png\nraw whole.rgb\n'
    for p in 1 2 3 4; do
      printf 'key %d\nuntil picture\nraw pass%d.rgb\nkey s\nuntil saved\n' $p $p
      printf 'do mv out/still-0001.25%s.png pass%d.png\n' "$([ $p = 4 ] || echo -pass$p)" $p
    done
    # after other shots and passes the picture is still the same one
    printf 'key 2\nkey up\nuntil picture\nkey 4\nkey shift+right\nkey right 6\nuntil picture\nraw again.rgb\n'
    printf 'size 640 200\nmove\nview view.png\nkey q\n'
  } > "$TMP/keys"
  play "pictures" 0 --size 320x180 < "$TMP/keys"
  if grep -qE "graphics chip (cannot draw|for a window)" "$TMP/err"; then
    : > "$TMP/no-chip"
    return
  fi
  program=$(ls .onda/build/metal-*/film)
  for p in 1 2 3 4; do
    "$program" -chip 426 240 $p 30 31 > want.rgb
    check "pass $p as the film draws it" cmp want.rgb pass$p.rgb
    "$ONDA" still 1.25 --size 320x180 --pass $p --engine metal > /dev/null 2>&1
    check "S in pass $p as onda still" cmp out/still-0001.25*.png pass$p.png
    rm -f out/*
  done
  check "the same after other pictures" cmp pass4.rgb again.rgb
  check "the view is the picture, where it has its size" cmp whole.rgb \
    <(ffmpeg -v error -i whole.png -f rawvideo -pix_fmt rgb24 -)
  check "the view is a PNG of its size" is \
    "$(ffprobe -v error -show_entries stream=width,height -of csv=p=0 view.png)" 640,200
  check "black beside the picture, not in it" is "$(ffmpeg -v error -i view.png -vf \
    "split[a][b];[a]crop=100:100:0:50,scale=1:1,format=gray[a];[b]crop=100:100:270:50,scale=1:1,format=gray[b];[a][b]hstack" \
    -f rawvideo - | od -An -tu1 | awk 'NF {print ($1 <= 16) ($2 > 40)}')" 11
  check "the film says when it can draw" awk '$2 == "open" {open[$3] = 1}
    $2 == "got" {n++; if (!open[$5]) bad = 1} END {exit bad || !n}' "$TMP/log"
  for p in "" -chip; do check "asked again the film answers again $p" same_again "$program" $p; done
  (cd "$TMP" && "$ALL/real/bin/onda" new workspace --language onda -n parts > /dev/null && cd parts &&
    cp "$HERE/language/films/parts.onda" film.onda &&
    "$ALL/real/bin/onda" still 0 --engine metal > /dev/null 2>> "$TMP/err")
  program=$(ls "$TMP"/parts/.onda/build/metal-*/film)
  for p in "" -chip; do check "to and fro between two shots $p" to_and_fro "$program" $p; done
  # the guard in engine/live.c: a film that hangs ends even when nobody is there to stop it
  open_play --size 320x180 <<'EOF'
until picture
do touch hang
until file hangs
note now
wait 99
EOF
  until_noted now
  closed "a killed window and a film that hangs" 137 KILL
}

# ---- the camera in the hand --------------------------------------------------------
# C takes it, the mouse moves it, K copies the line for the film. A film with that line draws the
# very picture that was in the window.
copied() { sed -n "s/^[0-9.]* copied //p" "$TMP/log" | sed -n "$1p"; } # the line of the Nth K
as_copied() { # NAME N PICTURE: a film with the Nth line that was copied draws PICTURE
  local line; line=$(copied "$2")
  [ -n "$line" ] || { flunk "$1: nothing was copied"; return; }
  cp "$FILM" kept.txt
  LINE=$line perl -0pi -e 's/^  camera\b.*?(;|shake: \.2\))\n/  $ENV{LINE}\n/ms' "$FILM"
  check "$1: the line is in the film" grep -qF "$line" "$FILM"
  "$ONDA" still 1.25 --size 320x180 --engine metal > /dev/null 2> "$TMP/err"
  "$(ls -t .onda/build/metal-*/film | head -1)" -chip 426 240 4 30 31 > want.rgb
  check "$1: the film draws that picture" cmp want.rgb "$3"
  rm -f out/*
  cp kept.txt "$FILM"
}
one_camera() { # LANGUAGE
  play "camera in $1" 0 --size 320x180 <<'EOF'
until picture
key space
key left 999
key right 30
until picture
raw film.rgb
key k
state
wait 3.1
key c
until picture
state
press .5 .5
drag .55 .52
drag .6 .55
until picture
shift+drag .5 .7
wheel 4
release
until picture
raw moved.rgb
key k
wait 3.1
state
key s
state
press .5 .5
shift+drag .5 5
release
until picture
wait .5
until picture
raw ground.rgb
key k
key right 2
key c
until picture
raw back.rgb
wait 4.1
state
key space
until frame 60
key c
wait .3
wheel -5
until picture
key space
until frame 70
key escape
state
until frame 90
EOF
  local c='camera = Camera(from: (' at='| at 30 shown 30 pass 4 stops | '
  [ "$1" = c ] && c='camera(f, v3('
  says 1 "K copies the line of a camera in your hand. C takes it"
  check "the bar has the line" grep -qF "$at$c" <(sed -n 2p "$TMP/out")
  check "the bar has the line that was copied" \
    grep -qF "$at$(copied 1)   K copies it, C gives the camera back" "$TMP/out"
  says 4 "this camera is not the film's: put its line into the film, or give it back with C"
  check "no picture was saved" no grep -q " saved " "$TMP/log"
  check "the camera has moved" no cmp -s film.rgb moved.rgb
  as_copied "camera in $1" 1 moved.rgb
  as_copied "in the ground in $1" 2 ground.rgb
  check "given back, it is the picture from before" cmp film.rgb back.rgb
  line 5 "$(sed -n 1p "$TMP/out" | sed 's/stops | .*/stops | /')"
  check "Esc gives it back, and the film plays on from where it was taken" awk '
    $2 == "key" && $3 == 99 && ++n == 3 {taken = last}
    $2 == "show" {last = $3; if (back) exit !(last >= taken - 1 && last <= taken + 12)}
    $2 == "key" && $3 == 5 {back = 1}
    END {if (!back) exit 1}' "$TMP/log"
}
camera() {
  film real hut
  FILM=film.c; one_camera c
  cd "$TMP" && "$ONDA" new workspace --language onda -n hut2 > /dev/null && cd hut2 || exit 2
  printf 'title = Test\nsize = 160x90\n' > onda.conf
  # what is worked out once for a shot can lean on the way of its camera
  perl -0pi -e 's/^world \{\n/let near = cells(5, reach: 40, seed: 3)\n$&  for c in near { box((c.x, height(c.x, c.z) + 1, c.z), (.4, 1, .4), Roof()) }\n/m' film.onda
  FILM=film.onda; one_camera onda
  film small none
  play "no camera" 0 <<'EOF'
until picture
key space
until picture
key c
state
EOF
  says 1 "there is no picture whose camera could be taken"
}

# ---- numbers at once ---------------------------------------------------------------
# A save that changes only numbers is shown by a second program, which is told them, until the
# ordinary build is there. Its pictures are those of such a program that is built with them.
by_table() { # NAME FILM PICTURE: a program that is built anew with the numbers of FILM draws PICTURE
  local program
  cp "$2" film.onda; rm -rf .onda/build/numbers-*
  program=$("$ONDA" -play-numbers < /dev/null 2> "$TMP/err" | head -1)
  [ -x "$program" ] || { flunk "$1: there is no such program"; return; }
  "$program" -chip 426 240 4 30 31 > want.rgb
  check "$1" cmp want.rgb "$3"
}
now_and_then() { sed "$1" film.onda > "$2"; no cmp -s film.onda "$2" || flunk "sed $1 changes nothing"; }
numbers() {
  cd "$TMP" && ONDA=$ALL/real/bin/onda && "$ONDA" new workspace --language onda -n hut > /dev/null &&
    cd hut || exit 2
  printf 'title = Test\nsize = 160x90\n' > onda.conf
  cp film.onda first.txt
  sed -i '' 's/^\(material Hut.*\) }$/\1; nib = 15; model = rgb(.4, .3, .8) }/
    s/^\(material Tree.*\) }$/\1; fade = .2 }/' film.onda
  # what is worked out only once, for the film and for a shot, leans on numbers, too
  perl -0pi -e 's/^world \{\n/fn swing(from: float) -> float {
  var x = from
  for i in 0..3000 { let y = 11 * sin(9 * x) + 3.7 * x; x = y - floor(y) }
  return x
}
let posts = [swing(.25 + i * .01) for i in 0..5]
let leaning = [swing(p + shot.length * .01) for p in posts]
$&  for x, i in leaning { box((9 * x - 4, height(0, 14) + 2, 14 + i), (.3, 2, .3), Roof()) }
/m' film.onda
  # An ink that is a formula, by way of a let that the picture shows, too. In the second look it is another
  # one, which must not stay when a number of the picture is turned
  perl -0pi -e 's/^\/\/ ---- the land/look night { rest from day; sun .2 .3 .5 }\n
let warm = look.sun * .6\nink dawn = warm | look.haze | look.under\nmaterial Block { ink = dawn }\n$&/m;
    s/^world \{\n/$&  box((9, height(0, 0) + 3, 2), (2, 3, 2), Block())
  line((-8, height(0, 0), 0), (-8, height(0, 0) + 9, 0), .8, warm)\n/m;
    s/^shot .*\{\n/$&  look = day\n/m' film.onda
  # the shot is set up anew
  now_and_then 's/sun = (-.6,/sun = (-.25,/; s/angle: 46°/angle: 38°/; s/nib = 15/nib = 6/
    s/swing(.25 /swing(.26 /' one.txt
  # only the picture
  now_and_then 's/^\( *roof *\)[.0-9]*/\1.15/; s/, .22, rgb(.16/, .50, rgb(.90/; s/in 0\.\.5 /in 0..9 /
    s/fade = .2 /fade = .6 /' two.txt
  now_and_then 's/sun = (-.6,.*/sun = (  .3, .45, -.5)  \/\/ from the other side/' three.txt
  now_and_then 's/id: 1)/id: 7)/' other.txt                                       # it is in the C
  play "numbers" 0 --size 320x180 <<'EOF'
until picture
key space
key left 999
key right 30
until picture
until table
do cp one.txt film.onda
until numbers
raw one.rgb
key s
state
until built
do ls -d .onda/build/metal-* > kept.txt
until picture
state
until saved
raw built.rgb
do mv out/still-0001.25.png s.png
until table
do cp two.txt film.onda
until numbers
raw two.rgb
wait 1
do cp three.txt film.onda
wait .3
until numbers
raw three.rgb
until built
until table
key c
press .5 .5
drag .55 .52
release
until picture
key k
do cp one.txt film.onda
until numbers
raw held.rgb
key c
until picture
until built
until table
note other
do cp other.txt film.onda
until built
until picture
raw other.rgb
until table
key q
EOF
  check "the build before the numbers is kept for the next one" is "$(wc -l < kept.txt | tr -d ' ')" 2
  says 1 "the picture is saved when the film is built with these numbers"
  check "it is shown before the build is there" awk '$2 == "numbers" && /after the save/ {n++}
    $2 == "changed" && !n {bad = 1} END {exit bad || n < 4}' "$TMP/log"
  check "other text is a build" awk '$2 == "other" {on = 1}
    on && /after the save/ && $2 == "numbers" {bad = 1}
    on && $2 == "changed" {n++} END {exit bad || !n}' "$TMP/log"
  "$ONDA" still 1.25 --size 320x180 --engine metal > /dev/null 2>&1
  "$(ls -t .onda/build/metal-*/film | head -1)" -chip 426 240 4 30 31 > want.rgb
  check "then the ordinary build shows it" cmp want.rgb other.rgb
  cp one.txt film.onda
  rm -f out/*; "$ONDA" still 1.25 --size 320x180 --engine metal > /dev/null 2>&1
  check "S waits for the ordinary build" cmp out/still-0001.25.png s.png
  "$(ls -t .onda/build/metal-*/film | head -1)" -chip 426 240 4 30 31 > want.rgb
  check "after the numbers the ordinary build shows it" cmp want.rgb built.rgb
  by_table "numbers of the shot" one.txt one.rgb
  by_table "numbers and colours of the picture" two.txt two.rgb
  by_table "a number turned past 0, and a comment" three.txt three.rgb
  LINE=$(copied 1) perl -0pe 's/^  camera\b.*?(;|shake: \.2\))\n/  $ENV{LINE}\n/ms' one.txt > held.txt
  by_table "with the camera in the hand" held.txt held.rgb
}

# ---- the number in the hand ---------------------------------------------------------
# N takes the number that was changed last, keys and wheel turn it, and it goes into the file.
one_change() { # NAME OLD NEW LINE: the files differ in one line, and NEW has this one
  check "$1: one line is another" is "$(diff "$2" "$3" | grep -c '^>')" 1
  check "$1: it is right" is "$(diff "$2" "$3" | sed -n 's/^> *//p')" "$4"
}
turning() {
  cd "$TMP" && ONDA=$ALL/real/bin/onda && "$ONDA" new workspace --language onda -n hut > /dev/null &&
    cd hut || exit 2
  printf 'title = Test\nsize = 160x90\n' > onda.conf
  cat > edit.sh <<'EOF'
sed "$1" film.onda > new.txt && ! cmp -s film.onda new.txt && cat new.txt > film.onda
EOF
  sh edit.sh 's/sun = (-.6,.*/sun = (-.2 - .4, .45, -.5)/'
  play "turning" 0 --size 320x180 <<'EOF'
until picture
key space
key left 999
key right 30
until picture
until table
key n
until picture
state
key up
until picture
state
key z
key tab
state
key n
until written
do sh edit.sh 's/angle: 46°/angle: 50°/'
until numbers
until built
until table
do cp film.onda before.txt
key n
until picture
state
key up 2
key shift+down
key option+up 5
until picture
state
raw angle.rgb
do cmp film.onda before.txt
until written
do cp film.onda angle.txt
wheel .5
wheel .6
key s
until written
do cp film.onda wheel.txt
until built
until saved
do mv out/still-0001.25.png wheel.png
key z
until picture
state
until written
do cmp film.onda before.txt
key n
state
until built
until table
do sh edit.sh 's/- .4, .45/- .3, .45/'
until numbers
key n
key shift+down 4
key down
until picture
raw minus.rgb
until written
do cp film.onda minus.txt
until built
until table
key up 42
until written
do cp film.onda plus.txt
key escape
until built
state
EOF
  local at='film.onda:104  angle  50' keys='Up, down or the wheel turn it'
  says 1 "film.onda:105  sun  -.2   $keys. Another one: Tab, or change it in the file, then N"
  says 2 "film.onda:105  sun  -.2 -> -.19   $keys, Z brings -.2 back, N lays it down"
  says 3 "film.onda:105  sun  .4   $keys, Z brings .4 back, N lays it down"
  says 4 "$at   $keys, Z brings 50 back, N lays it down"
  says 5 "$at -> 42.5   $keys, Z brings 50 back, N lays it down"
  says 6 "$at   $keys, Z brings 50 back, N lays it down"
  says 7 ''
  says 8 ''
  one_change "keys" before.txt angle.txt 'angle: 42.5° ~> 40°, shake: .2)'
  one_change "wheel" before.txt wheel.txt 'angle: 43.5° ~> 40°, shake: .2)'
  one_change "below 0" before.txt minus.txt 'sun = (-.2 - (-.11), .45, -.5)'
  one_change "above 0 again" before.txt plus.txt 'sun = (-.2 - (.31), .45, -.5)'
  by_table "a turned number" angle.txt angle.rgb
  by_table "a number below 0" minus.txt minus.rgb
  cp wheel.txt film.onda; rm -f out/*
  "$ONDA" still 1.25 --size 320x180 --engine metal > /dev/null 2>&1
  check "S saves the number that was turned" cmp out/still-0001.25.png wheel.png
  # beside an editor
  cp before.txt film.onda
  play "turning beside an editor" 0 --size 320x180 <<'EOF'
until picture
key space
key left 999
key right 30
key 1
until picture
until table
do sh edit.sh 's/^  heath  .98/  heath  .97/'
until numbers
key n
until picture
key down 9
until picture
state
key tab
state
key shift+tab
state
key up
do sh edit.sh 's/^thing bird(i: int) {/&   \/\/ the editor/'
until written
do cp film.onda both.txt
until built
until table
key down 3
do sh edit.sh 's/^  heath *[.0-9]*/  heath  .11/'
wait 1
until written
state
do cp film.onda editor.txt
key down 2
key escape
until written
key n
key z
until written
do cp film.onda back.txt
key n
key 4
do sh edit.sh 's/in 0\.\.5 /in 0..6 /'
until numbers
key n
key up 2
key option+up
until picture
state
raw birds.rgb
until written
do cp film.onda birds.txt
key down 20
until picture
state
key up 2
key q
EOF
  at='film.onda:6  heath'
  says 1 "$at red  .97 -> .88   Nothing in this picture changes. Tab takes the next one.   $keys, Z brings \
.97 back, N lays it down"
  says 2 "$at green  .70   $keys, Z brings .70 back, N lays it down"
  says 3 "$at red  .97 -> .88   $keys, Z brings .97 back, N lays it down"
  says 4 "$at red  .11   $keys, Z brings .11 back, N lays it down"
  check "both changes are in the file" is "$(diff before.txt both.txt | sed -n 's/^> *//p')" \
    "$(printf 'heath  .89 .70 .34 | .70 .48 .46 | .28 .26 .56\nthing bird(i: int) {   // the editor')"
  check "what the editor writes goes before the hand" grep -q '^  heath  .11 .70' editor.txt
  check "laid down and taken again, Z still brings it back" cmp editor.txt back.txt
  local birds=$(($(sed -n '/in 0\.\.5 /=' before.txt) + 0))
  says 5 "film.onda:$birds  i up to  6 -> 9   $keys, Z brings 6 back, N lays it down"
  says 6 "film.onda:$birds  i up to  6 -> 1   $keys, Z brings 6 back, N lays it down"
  check "at the end it is written, too" grep -q ' i in 0\.\.3 ' film.onda
  by_table "more birds" birds.txt birds.rgb
}

# ---- what is written into the user's own file, and when it is not ---------------------------------
# Just before a file changes its place somebody else saves: this library does that, if there is a file
# "now". With "stuck" the two files then cannot change back, with "later" somebody saves once more before
# they do, and with "killed" the window ends there. It notes what comes first, the flush to the disk or the
# change of places, and counts the queues for the orders to the film's programs.
meddler() { # makes ../meddle.dylib
  cat > ../meddle.c <<'EOF'
#include <dispatch/dispatch.h>
#include <errno.h>
#include <fcntl.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
static void put(const char *file, const char *s) {
  int fd = open(file, O_WRONLY | O_APPEND | O_CREAT, 0644);
  if (write(fd, s, strlen(s)) < 0)
    perror(file);
  close(fd);
}
static int has_saved;
static void before(const char *to) {
  if (!strstr(to, "film.onda"))
    return;
  put("order.txt", "rename\n");
  if ((has_saved = !unlink("now")))
    put("film.onda", "// the editor\n");
}
static int renames(const char *from, const char *to) { return before(to), rename(from, to); }
static int swaps(const char *from, const char *to, unsigned how) {
  if (has_saved && !unlink("stuck"))
    return has_saved = 0, errno = EIO, -1;
  if (has_saved && !unlink("later"))
    put("film.onda", "// and again\n");
  before(to);
  int bad = renamex_np(from, to, how);
  if (!unlink("killed"))
    _exit(9);
  return bad;
}
static int flushes(int fd) { return put("order.txt", "flush\n"), fsync(fd); }
static int controls(int fd, int what, ...) {
  va_list more;
  va_start(more, what);
  void *x = va_arg(more, void *);
  va_end(more);
  if (what == F_FULLFSYNC)
    put("order.txt", "flush\n");
  return fcntl(fd, what, x);
}
static void ends(void *x) { (void)x, put("queues.txt", "gone\n"); }
static dispatch_queue_t queues(const char *name, dispatch_queue_attr_t how) {
  dispatch_queue_t q = dispatch_queue_create(name, how);
  if (name && !strcmp(name, "orders")) {
    dispatch_set_context(q, q);
    dispatch_set_finalizer_f(q, ends);
    put("queues.txt", "made\n");
  }
  return q;
}
#define INSTEAD(new, old) \
  __attribute__((used, section("__DATA,__interpose"))) static struct { \
    const void *a, *b; \
  } in_##new = {(const void *)new, (const void *)old};
INSTEAD(renames, rename)
INSTEAD(swaps, renamex_np)
INSTEAD(flushes, fsync)
INSTEAD(controls, fcntl)
INSTEAD(queues, dispatch_queue_create)
EOF
  cc -dynamiclib -o ../meddle.dylib ../meddle.c
}
own_file() {
  cd "$TMP" && ONDA=$ALL/real/bin/onda && "$ONDA" new workspace --language onda -n hut > /dev/null &&
    cd hut || exit 2
  printf 'title = Test\nsize = 160x90\n' > onda.conf
  check "the meddler is there" meddler
  cp film.onda before.txt; echo mine > film.onda.onda-new
  xattr -w com.onda.test hello film.onda; chmod 640 film.onda
  export DYLD_INSERT_LIBRARIES=$TMP/meddle.dylib
  play "the user's file" 0 --size 320x180 <<'EOF'
until picture
key space
key left 999
key right 30
until picture
until table
key n
until picture
key s
until saved
do ls out > saved.txt; rm -f out/*
key up
key z
key s
until saved
do ls out > back.txt; rm -f order.txt
key up
until written
do cp film.onda up.txt; xattr -p com.onda.test film.onda > has.txt; stat -f %Lp film.onda >> has.txt
until built
until table
do cp order.txt first.txt; touch now
key up
wait 1.5
state
do cp film.onda edited.txt
until built
until table
key n
do chmod 444 film.onda
key up
wait 1.5
state
do cp film.onda closed.txt; chmod 640 film.onda; ln film.onda second
until table
key n
key up
wait 1.5
state
do rm second
key s
until saved
until built
until table
key n
do sed 's/angle: 46° ~> 40°/angle: 46.25° ~> 40° +/' film.onda > broken.txt; cat broken.txt > film.onda
until error
key up
wait 1
state
do ! cmp -s film.onda broken.txt || touch as_it_was
key s
until saved
state
EOF
  unset DYLD_INSERT_LIBRARIES
  local made gone
  made=$(grep -c made queues.txt); gone=$(grep -c gone queues.txt)
  check "the queues of $made programs end with them, but for the last builds: $gone" \
    test $made -ge 12 -a $((made - gone)) -le 6
  check "S with a number that was only taken" test -s saved.txt
  check "S with a number that was turned and brought back" test -s back.txt
  one_change "the number" before.txt up.txt 'sun = (-.59, .45, -.5)'
  check "tags and rights stay" is "$(tr '\n' ' ' < has.txt)" "hello 640 "
  check "first to the disk, then in its place" is "$(head -2 first.txt | tr '\n' ' ')" "flush rename "
  check "a file that is called like a new one stays" is "$(cat film.onda.onda-new)" mine
  says 1 'not written: film.onda was changed just now'
  check "what is saved in the last moment stays" is \
    "$(diff up.txt edited.txt | grep '^[<>]')" "> // the editor"
  says 2 'not written: film.onda is protected against writing'
  check "a protected file stays" cmp edited.txt closed.txt
  says 3 "not written: film.onda has a second name on the disk (a hard link), so only an editor should \
change it"
  says 4 'the film has a mistake: its numbers can be turned when that is put right'
  check "a file with a mistake stays as the editor saved it" test -e as_it_was
  says 5 'not saved: the film has a mistake and cannot be built'
  # what somebody has saved is never deleted, whatever comes between
  cp before.txt film.onda
  export DYLD_INSERT_LIBRARIES=$TMP/meddle.dylib
  play "saves in the last moment" 9 --size 320x180 <<'EOF'
until picture
key space
until picture
until table
do touch now stuck
key n
key up
wait 1.5
state
do cp film.onda stuck.txt; cat .onda/put-* > stuck2.txt; rm .onda/put-*; cp before.txt film.onda
until built
until table
do touch now later
key n
key up
wait 1.5
state
do cp film.onda later.txt; cat .onda/put-* > later2.txt; rm .onda/put-*; cp before.txt film.onda
until built
until table
do touch now killed
key n
key up
wait 30
EOF
  unset DYLD_INSERT_LIBRARIES
  sed -i '' 's/\(put-film\.onda-\)....../\1X/' "$TMP/out"
  echo '// the editor' | cat before.txt - > editor.txt
  check "it cannot change back: what was saved is kept" cmp stuck2.txt editor.txt
  one_change "it cannot change back" before.txt stuck.txt 'sun = (-.59, .45, -.5)'
  says 1 '.onda/put-film.onda-X has what somebody saved just now, film.onda the number of the hand'
  check "a second save: the first is in the film" cmp later.txt editor.txt
  check "a second save is kept" is "$(tail -1 later2.txt)" "// and again"
  says 2 '.onda/put-film.onda-X has what somebody saved into film.onda just after another save'
  check "stopped in between: what was saved is kept" cmp .onda/put-film.onda-* editor.txt
  cp film.onda .onda/put-film.onda-aaaaaa
  play "what a stopped window left" 0 --size 320x180 <<'EOF'
state
EOF
  check "the terminal says where it lies" is "$(sed -n 's/\(put-film\.onda-\)....../\1X/p' "$TMP/err")" \
    "onda: .onda/put-film.onda-X: another text of the film, left when a window was stopped. Look into it, \
then delete it"
  check "that text stays, and a copy of the film goes" is "$(ls -A .onda | grep -c '^put-')" 1
  check "it is the right one that stays" cmp .onda/put-film.onda-* editor.txt
  rm .onda/put-*
  play "closed with a number that cannot be written" 0 --size 320x180 <<'EOF'
until picture
key space
until picture
until table
key n
do chmod 444 film.onda
key up
quit
EOF
  chmod 640 film.onda
  err "onda: not written: film.onda is protected against writing"
  # the three bytes with which some editors begin a file
  (printf '\xef\xbb\xbf'; sed 's/^\(  heath *\)[.0-9]* [.0-9]*/\1.7 .7/' before.txt) > film.onda
  sed 's/^\(  heath *\).7 .7/\1.7 .71/' film.onda > want.txt
  play "a file with a mark" 0 --size 320x180 <<'EOF'
until picture
key space
until picture
until table
do sed 's/^\(  heath *\).7 .7/\1.7 .75/' film.onda > n; cat n > film.onda
until numbers
key n
until table
key down 4
until written
EOF
  check "behind the mark the right number is changed" cmp film.onda want.txt
  # a look is at work in its folder when another build tidies up
  local program
  program=$(ls "$PWD"/.onda/build/numbers-*/film | head -1)
  mkdir -p "$TMP/home/language" && cp -R "$ALL/real/." "$TMP/home/"
  cat > "$TMP/home/bin/onda-language" <<EOF
#!/bin/sh
case " \$* " in *" --numbers "*) "$ONDA" shots > /dev/null 2>&1;; esac
exec "$ALL/real/bin/onda-language" "\$@"
EOF
  "$ONDA" shots > /dev/null 2>&1
  check "another build leaves the folder of a look" is \
    "$("$TMP/home/bin/onda" -play-numbers "${program#"$PWD/"}" < /dev/null 2>&1 | tail -1)" "done"
}

# ---- the numbers of a library -------------------------------------------------------
library() {
  cd "$TMP" && ONDA=$ALL/real/bin/onda && "$ONDA" new workspace --language onda -n hut > /dev/null &&
    cd hut || exit 2
  printf 'title = Test\nsize = 160x90\n' > onda.conf
  mkdir -p library/balls/example library/unused
  printf 'version = 1\n' | tee library/balls/library.conf > library/unused/library.conf
  echo 'let nothing = 1' > library/unused/unused.onda
  cat > library/balls/film.onda <<'EOF'
let wide = 1.5
material Ball { ink = ball }
ink ball = look.sun | look.haze | look.under
export thing balls(p: vec3) { lump(p + (0, wide, 0), wide, Ball()) }
EOF
  sed -i '' '1,/^film /s/^film /use balls\
film /' film.onda
  sed -i '' 's/^world {/& ball_pit();/' film.onda
  echo 'thing ball_pit() { balls((0, height(0, -6), -6)) }' > zoo.onda
  cp film.onda film.txt; cp library/balls/film.onda balls.txt
  sed 's/wide = 1.5/wide = 1.51/' balls.txt > want.txt
  sed 's/wide = 1.5/wide = 2.5/' balls.txt > saved.txt
  sed 's/look.haze/look.sun/' saved.txt > other.txt
  play "a library's number" 0 --size 320x180 <<'EOF'
until picture
key space
until picture
until table
do cat saved.txt > library/balls/film.onda
until numbers
note a number was saved
until picture
raw saved.rgb
do cat other.txt > library/balls/film.onda
until built
until picture
note other code was saved
raw other.rgb
do cat balls.txt > library/balls/film.onda
until built
until table
do sed 's/1.5/1.7/' balls.txt > library/balls/film.onda
until numbers
do cat balls.txt > library/balls/film.onda
until numbers
key n
until picture
state
raw before.rgb
key up
until picture
raw after.rgb
until written
do cp library/balls/film.onda is.txt
until built
until table
key shift+tab
state
key n
do echo '// hers' > library/unused/unused.onda
wait .3
until built
until table
key u
wait .3
state
do cmp library/balls/film.onda balls.txt && touch back
until built
until table
do mv library/balls ../elsewhere && ln -s ../../elsewhere library/balls
until built
until table
do sed 's/1.5/1.7/' balls.txt > library/balls/film.onda
until numbers
do cat balls.txt > library/balls/film.onda
until numbers
key n
key up
wait 1.5
state
EOF
  check "a number saved in a library shows" no cmp -s saved.rgb before.rgb
  check "other code saved in a library shows" no cmp -s other.rgb saved.rgb
  check "behind the film's numbers come the library's" grep -qF \
    '| library/balls/film.onda:1  wide  1.5   In the library balls: for all that use it.   Up' \
    <(sed -n 1p "$TMP/out")
  check "it can be turned" no cmp -s before.rgb after.rgb
  check "and is written into the library" cmp is.txt want.txt
  check "before the library's comes the last one of the film" \
    grep -q ' stops | zoo\.onda:1 ' <(sed -n 2p "$TMP/out")
  says 3 "taken back: library/balls/film.onda:1  wide  1.51 -> 1.5"
  check "U takes it back there" test -e back
  says 4 "not written: library/balls/film.onda lies outside of the film's folder, and other films may \
use it: change it in an editor"
  check "a library behind a link stays" cmp ../elsewhere/film.onda balls.txt
  check "the film's file stays" cmp film.onda film.txt
  # what a stopped window left of a library's file is no text of the film's file of the same name
  rm library/balls && mv ../elsewhere library/balls
  cp library/balls/film.onda '.onda/put-library%2Fballs%2Ffilm.onda-aaaaaa'
  cp library/balls/film.onda .onda/put-film.onda-bbbbbb
  play "what was left of a library" 0 --size 320x180 <<< state
  check "a copy of the library's file goes, any other text stays" is \
    "$(ls -A .onda | grep '^put-')" put-film.onda-bbbbbb
  # the example of a library reads the library that lies above it
  cp film.onda zoo.onda onda.conf library/balls/example/ && cd library/balls/example || exit 2
  play "the example of a library" 0 --size 320x180 <<'EOF'
until picture
key space
until picture
until table
raw before.rgb
do cat ../../../saved.txt > ../film.onda
until numbers
until picture
raw saved.rgb
key n
key up
wait 1.5
state
EOF
  check "a save in the library itself shows in its example" no cmp -s before.rgb saved.rgb
  says 1 "not written: ../../balls/film.onda lies outside of the film's folder, and other films may \
use it: change it in an editor"
}

# ---- keys -------------------------------------------------------------------------
keys() { # shots of the stand-in's film: 12, 24, 36 and 12 frames, the last with 6 drawings
  film small keys
  play "keys" 0 0:01 <<'EOF'
until picture
key space
key up 5
until picture
state
key right
until picture
state
key left 3
until picture
state
key shift+right
until picture
state
key down
until picture
state
key down 9
key right
until picture
state
key right 99
until picture
state
key left
until picture
state
key shift+left
until picture
state
key 2
until picture
state
key l
key 4
until picture
state
press .5 .02
until picture
state
drag 1
release
until picture
state
refuse 3
key up
until picture
state
raw refused.rgb
size 214 120
absent 3
key right
until picture
until drawn
view late.png
key escape
EOF
  line 1 'Test — 1 First, "quoted" — 0:00.00 | at 0 shown 0 pass 4 stops | '
  line 2 'Test — 1 First, "quoted" — 0:00.05 | at 1 shown 1 pass 4 stops | '
  line 3 'Test — 1 First, "quoted" — 0:00.00 | at 0 shown 0 pass 4 stops | '
  line 4 'Test — 2 Zweite Größe — 0:01.00 | at 24 shown 24 pass 4 stops | '
  line 5 'Test — 3 Third; $(touch hacked) %d — 0:01.50 | at 36 shown 36 pass 4 stops | '
  line 6 'Test — 4 Last — 0:03.09 | at 74 shown 74 pass 4 stops | '
  line 7 'Test — 4 Last — 0:03.42 | at 82 shown 82 pass 4 stops | '
  line 8 'Test — 4 Last — 0:03.34 | at 80 shown 80 pass 4 stops | '
  line 9 'Test — 3 Third; $(touch hacked) %d — 0:02.34 | at 56 shown 56 pass 4 stops | '
  line 10 'Test — 3 Third; $(touch hacked) %d — 0:02.34 — pass 2, colour | at 56 shown 56 pass 2 stops | '
  line 11 'Test — 3 Third; $(touch hacked) %d — 0:02.34 — repeats this shot | at 56 shown 56 pass 4 stops | '
  line 12 'Test — 3 Third; $(touch hacked) %d — 0:01.75 — repeats this shot | at 42 shown 42 pass 4 stops | '
  line 13 'Test — 4 Last — 0:03.42 — repeats this shot | at 82 shown 82 pass 4 stops | '
  # the chip had failed to draw it: it is not taken for shown before it is there
  line 14 'Test — 3 Third; $(touch hacked) %d — 0:01.50 — repeats this shot | at 36 shown 36 pass 4 stops | '
  check "the second program starts when the first has shown that it can draw" awk '
    $2 == "key" {exit} $2 == "built" {built = 1} $2 == "open" && $3 == last {last = 0}
    built && $2 == "started" {n++; if (last) bad = 1; last = $3} END {exit bad || n < 2}' "$TMP/log"
  check "the picture after a fault of the chip" is "$(od -An -tu1 -N2 refused.rgb | xargs)" "36 4"
  # the view has the picture's own size here: its first pixel, too, tells frame and pass
  check "a picture that had nothing to be drawn on comes later" is "$(ffmpeg -v error -i late.png \
    -vf crop=1:1:0:0 -f rawvideo -pix_fmt rgb24 - | od -An -tu1 -N2 | xargs)" "37 4"
  check "the fault is told once" is "$(grep -c "the window could not be drawn" "$TMP/err")" 1
  play "a time after the end" 2 9 <<< 'wait 9'; err "onda: the film ends at 0:03.50"
  "$ONDA" play --engine c > "$TMP/out" 2> "$TMP/err"; check "no --engine" is $? 2
}

# ---- the clock --------------------------------------------------------------------
# Most pictures between two lines of the log were due when they are at 24 a second: a picture's
# number and the moment it was due, both counted from the very first. Being shown late is no fault.
on_time() { # FROM TO
  awk -v from="$1" -v to="$2" '
    index($0, " " from) {on = 1}
    index($0, " " to) {on = 0}
    $2 == "show" && $4 == "late" {
      due = $1 - ($9 + $5) / 1000
      if (!n++) {first = $3; zero = due}
      off = ((due - zero) * 24 - ($3 - first)) / 84 # rounds of the film
      off = 84 * (off - int(off + 1000.5) + 1000)   # frames
      if (on) {if (off < .5 && off > -.5) good++; else bad++}
    }
    END {exit !(good > bad)}' "$TMP/log"
}
clock() {
  film small clock
  play "it plays" 0 3 <<'EOF'
until picture
note plays
wait .8
until picture
cover
note covered
wait 1.2
note seen
uncover
until picture
wait .3
until picture
key l
wait 1.2
until picture
EOF
  check "at 24 pictures a second, and from its end to its beginning" on_time plays covered
  check "it started again" awk '$2 == "show" && $3 < 72 {n++} $2 == "covered" {exit} END {exit !n}' "$TMP/log"
  # up to three were on the way from each of the two programs
  check "nobody sees it: no new pictures are asked for" awk '$2 == "covered" {on = 1}
    $2 == "seen" {exit} on && $2 == "got" {n++} END {exit n > 6}' "$TMP/log"
  check "seen again it goes on at the right moment" on_time seen "key 108"
  check "no picture is drawn twice" awk '$2 == "covered" {exit}
    $2 == "got" && drawn[$3]++ {bad = 1} END {exit bad}' "$TMP/log"
  check "L stays in the shot" is \
    "$(awk '$2 == "key" {on = 1} on && $2 == "show" {print $7}' "$TMP/log" | sort -u | wc -l | tr -d ' ')" 1
}

# ---- saving the code, and films that go wrong -------------------------------------
saving() {
  film small saving
  play "saves" 0 <<'EOF'
until picture
key space
key down 2
key right 5
until picture
do echo 'int wrong = ;' >> film.c
until built
state
do cp good.txt f && mv f film.c
until built
state
do sed 's/{.5f, scene, "First/{1, scene, "New"},{1, scene, "First/' good.txt > f && mv f film.c
until built
until picture
state
do rm film.c
until built
state
do for i in 1 2 3 4 5 6 7 8 9; do echo "// $i" >> good.txt; cp good.txt film.c; sleep .1; done
do sed 's/"Third/"Tenth/' good.txt > film.c
until built
until picture
state
key up
do sed 's/"Third/NAME "/; s/^#include "onda.h"/&\n#include "name.h"/' good.txt > film.c
until built
state
do echo '#define NAME "Dritte"' > name.h
until built
until picture
state
do echo '#define NAME "Drei"' > name.h
until built
until picture
state
do echo 'int wrong = ;' > more.c
until built
state
do rm more.c
until built
state
do echo 'colour = red' >> onda.conf
until built
state
do echo 'title = Test' > onda.conf
until built
state
do ls .onda/build > builds
do echo '// bye' >> film.c
wait .3
quit
EOF
  local third='Test — 3 Third; $(touch hacked) %d — 0:01.71' four='Test — 4 Third; $(touch hacked) %d — 0:03.21'
  check "a compiler error" grep -qE '^ +[0-9]+ \| int wrong = ;' "$TMP/err"
  line 1 "$third | at 41 shown 41 pass 4 stops | film.c:$(($(wc -l < good.txt) - 9 + 1)):13: error: expected expression"
  line 2 "$third | at 41 shown 41 pass 4 stops | "
  line 3 "$four | at 77 shown 77 pass 4 stops | "
  check "no film.c" grep -qF 'stops | onda: there is no .c file' "$TMP/out"
  # the name is another one, so the moment is kept by its time: frame 77, in a drawing from 76 on
  line 5 'Test — 4 Last — 0:03.17 | at 76 shown 76 pass 4 stops | '
  check "a header that is not there" grep -q "stops | film.c:[0-9:]* fatal error: 'name.h' file not found" "$TMP/out"
  line 7 'Test — 3 Dritte; $(touch hacked) %d — 0:01.50 | at 36 shown 36 pass 4 stops | '
  line 8 'Test — 3 Drei; $(touch hacked) %d — 0:01.50 | at 36 shown 36 pass 4 stops | '
  says 9 'more.c:1:13: error: expected expression'
  says 10 ''
  check "a mistake in onda.conf" grep -qF 'onda.conf line 3: unknown key "colour"' <(sed -n 11p "$TMP/out")
  says 12 ''
  check "old builds are deleted" test "$(wc -l < builds)" -le 2
}

wrong() { # CODE MESSAGE
  does "$1"
  mv film.c bad.txt; cp good.txt film.c
  ONDA_PLAY_PATIENCE=${3:-10} play "$2" 0 <<EOF
until picture
key space
key down
key right 7
until picture
do cp bad.txt film.c
until built
state
key up
until picture
state
key down
key right 7
until error
do cp good.txt film.c
until built
until picture
state
EOF
  check "the picture stays" grep -qF "at 19 shown 19 pass 4 stops | $2" <(sed -n 1p "$TMP/out")
  line 2 'Test — 1 First, "quoted" — 0:00.00 | at 0 shown 0 pass 4 stops | '
  line 3 'Test — 2 Zweite Größe — 0:00.80 | at 19 shown 19 pass 4 stops | '
}
faults() {
  film small wrong
  wrong "*(volatile int *)0 = 1;" 'shot 2 "Zweite Größe" was stopped by signal 11'
  wrong 'fprintf(stderr, "film: too many trees\\n"); exit(1);' "too many trees"
  wrong "for (;;) usleep(9);" 'shot 2 "Zweite Größe" has given no picture for 3 seconds' 3
  # Eight films that end one after the other: their pictures, 60 MB for each, are given back.
  {
    printf 'until picture\nkey space\n'
    for ((i = 0; i < 9; i++)); do
      printf 'key down\nkey right 7\nuntil error\nkey up\nuntil picture\n'
      printf 'do ps -o vsz= -p $PPID >> memory\n'
    done
  } > "$TMP/keys"
  ONDA_TEST=exit:2 play "many ends" 0 --size 1080p < "$TMP/keys"
  check "their memory is given back" awk 'NR == 1 {first = $1} END {exit !(NR == 9 && $1 - first < 200000)}' memory
}

no_chip() {
  film small no-chip
  ONDA_TEST=nocheck play "a film the chip cannot draw" 0 <<'EOF'
until picture
wait .5
state
EOF
  err "onda: the graphics chip cannot draw this film: the stand-in chip says no"
  out "drawn by the C engine, not live"
}

# ---- the build with the numbers in a table, beside the others ----------------------
within() { # SECONDS COMMAND...: onda takes no notice of an alarm while it waits
  perl -e '$s = shift; $p = fork; exec @ARGV if !$p; $SIG{ALRM} = sub { kill KILL => $p };
    alarm $s; waitpid $p, 0' "$@"
}
helps() { # it works, and is not told to end
  rm -f hold; mkfifo hold
  "$ONDA" -play-numbers < hold > list.txt 2> "$TMP/err" & HELPER=$!
  exec 8> hold
}
helped() { # NAME: it has come to its end, and an ordinary build does not wait for it
  local i
  for ((i = 0; i < 400; i++)); do ! grep -qx "done" list.txt || break; sleep .1; done
  check "$1: the helper has done its work" is "$(tail -1 list.txt)" "done"
  check "$1: there is no program" is "$(head -1 list.txt)" ""
  check "$1: the helper is still there" kill -0 $HELPER
  check "$1: an ordinary build does not wait for it" \
    test -x "$(within 30 "$ONDA" -play-build < /dev/null 2> "$TMP/err" | head -1)"
  exec 8>&-
  { sleep 1; kill -KILL $HELPER; wait $HELPER; } 2> /dev/null
}
helper() {
  cd "$TMP" && ONDA=$ALL/real/bin/onda && "$ONDA" new workspace --language onda -n hut > /dev/null &&
    cd hut || exit 2
  printf 'title = Test\nsize = 160x90\n' > onda.conf
  # somebody saves another film after the helper has read this one, and before it builds
  mkdir -p "$TMP/home" && cp -R "$ALL/real/." "$TMP/home/"
  cat > "$TMP/home/bin/onda-language" <<EOF
#!/bin/sh
case " \$* " in *" --numbers "*)
  if [ ! -e read.txt ]; then : > read.txt
  elif [ ! -e refuse.txt ]; then sed -i '' '/^shot/s/ 8s/ 7s/' film.onda; fi;;
esac
"$ALL/real/bin/onda-language" "\$@" || exit
[ ! -e refuse.txt ] || for a; do
  if [ -f "\$a/film.c" ]; then printf '\n// no chip: film.onda:7: a test\n' >> "\$a/film.c"; fi
done
EOF
  ONDA=$TMP/home/bin/onda
  helps
  helped "a save before the build"
  check "it was saved" grep -q '^shot.* 7s' film.onda
  : > refuse.txt
  helps
  helped "a film that the chip cannot draw"
  play "a save of a film that the chip cannot draw" 0 --size 160x90 <<'EOF'
until picture
do sed 's/angle: 46°/angle: 38°/' film.onda > n; cat n > film.onda
until built
until picture
note shown
state
EOF
  check "the save is built and shown" test "$(grep -c '^[0-9. ]*built ' "$TMP/log")" = 2
  err "onda: the graphics chip cannot draw this film: film.onda:7: a test"
  out "drawn by the C engine, not live"
}

# ---- films that print without end -------------------------------------------------
floods() { # the lines go through the window, which must not have eyes for them only
  film small floods
  does 'for (;;) fprintf(stderr, "a tree\\n");'
  ONDA_PLAY_PATIENCE=3 open_play <<'EOF'
until picture
key space
key down
until picture
key right 7
wait .5
key 2
state
until error
state
key 4
key up
until picture
state
key down
key right 7
note prints
wait 99
EOF
  until_noted prints; sleep .5
  closed "Ctrl-C while a film prints" 130 INT
  line 1 'Test — 2 Zweite Größe — 0:00.50 — pass 2, colour | at 19 shown 12 pass 4 stops | '
  says 2 'shot 2 "Zweite Größe" has given no picture for 3 seconds. Does its code never come back?'
  line 3 'Test — 1 First, "quoted" — 0:00.00 | at 0 shown 0 pass 4 stops | '
  err "onda: the film prints more than 1000 lines in a second. The rest is left out"
  check "not all of it is passed on" test "$(wc -l < "$TMP/err")" -lt 9000
  # By both ways, and nobody reads what the window writes.
  does 'for (;;) { printf("a bush\\n"); fprintf(stderr, "%99d\\n", 1); }'
  mkfifo "$TMP/full"
  sleep 200 < "$TMP/full" & local reader=$!
  rm -f "$TMP/err"; ln -s full "$TMP/err"
  open_play <<'EOF'
until picture
key space
key down
until picture
key right 7
wait .5
key 2
state
note prints
wait 99
EOF
  until_noted prints; sleep .5
  rm "$TMP/err"; : > "$TMP/err"
  closed "an end while a film prints and the terminal stands still" 143 TERM
  { kill $reader; wait $reader; } 2> /dev/null
  line 1 'Test — 2 Zweite Größe — 0:00.50 — pass 2, colour | at 19 shown 12 pass 4 stops | '
}

# ---- the end by a signal ----------------------------------------------------------
stopped() { until_noted now; closed "$2 $1" $3 $2; } # NAME SIGNAL STATUS
signals() {
  local n=0 s
  film small signals
  for s in "INT 130" "TERM 143" "HUP 129"; do # a film that hangs is ended with it
    ONDA_TEST=hang:1 open_play <<< $'until picture\nnote now\nwait 99'
    stopped "while it plays" $s
  done
  open_play <<< $'until picture\nnote now\nwait 99'
  stopped "while it plays" KILL 137
  # A compiler that takes as long as there is a file "slow".
  mkdir "$TMP/path"
  cat > "$TMP/path/cc" <<EOF
#!/bin/bash
if [ -f slow ]; then
  : > compiling
  while [ -f slow ]; do sleep .05; done
  echo \$PPID >> compiled
fi
exec "$(command -v cc)" "\$@"
EOF
  chmod +x "$TMP/path/cc"
  for s in "INT 130" "TERM 143" "HUP 129" "KILL 137"; do
    PATH=$TMP/path:$PATH open_play <<EOF
until picture
do : > slow; echo '// $((n += 1))' >> film.c
until file compiling
note now
wait 99
EOF
    stopped "while the film is built" $s
    rm -f slow compiling compiled
  done
  # What the window says meanwhile.
  cp good.txt film.c
  PATH=$TMP/path:$PATH play "a long build" 0 <<'EOF'
until picture
key space
do echo 'int wrong = ;' >> film.c
until built
state
do : > slow; echo '// good' >> good.txt; cp good.txt film.c
until building
state
do rm compiling; echo '// better' >> good.txt; cp good.txt film.c
until file compiling
do rm slow
until built
state
EOF
  check "an error" grep -q "stops | film.c:.* expected expression" <(sed -n 1p "$TMP/out")
  check "then that it is being built" grep -qE \
    "stops \| building the film: [0-9]+ s   \(a film in Onda shows changed numbers at once\)$" \
    <(sed -n 2p "$TMP/out")
  says 3 ''
  check "a new save stops the build at work" is "$(sort -u compiled | wc -l | tr -d ' ')" 1
}

# ---- beside other programs --------------------------------------------------------
beside() {
  film small beside
  open_play <<'EOF'
until picture
note now
until file rendered
key s 12
until saved
do sed 's|^static void world.*|&\n  for (fclose(fopen("started", "w")); access("go", F_OK);) usleep(9000);|' good.txt > film.c
until file started
note old one
key s
until saved
until building
state
do : > go
until built
EOF
  until_noted now
  "$ONDA" render --quality draft > render.txt 2>&1
  check "a render beside the window" is "$? $(ffprobe -v error -count_frames \
    -show_entries stream=nb_read_frames -of csv=p=0 out/*.mp4)" "0 84"
  : > rendered
  closed "a render beside the window" 0
  check "S held down saves four at a time" is \
    "$(awk '$2 == "old" {exit} $2 == "saved" {n += $3 == "saved"} END {print n}' "$TMP/log")" 4
  check "the bar tells a film that takes long from a build" \
    grep -qE 'plays \| waiting for the first picture: [0-9]+ s$' "$TMP/out"
  check "S while a new version is not ready" is "$(grep -c ' saved saved out/' "$TMP/log")" 5
  rm go started
  play "a film that takes long at the start" 0 <<'EOF'
until file started
state
do : > go
until picture
EOF
  check "the bar tells it from a build, too" \
    grep -qE 'shown -1 .* \| waiting for the first picture: [0-9]+ s$' "$TMP/out"
  # The window stands for longer than a film may take for a picture, by Ctrl-Z. The film stood, too.
  cp good.txt film.c; rm go
  ONDA_TEST=wait:1 ONDA_PLAY_PATIENCE=4 open_play <<'EOF'
until picture
note now
until file go
wait 1
until picture
state
EOF
  until_noted now; kill -STOP $WINDOW; sleep 5; kill -CONT $WINDOW; : > go
  closed "a window that stood" 0
  check "the film is not blamed" no grep "has given no picture" "$TMP/err"
}

# ---- all of it --------------------------------------------------------------------
home real "$REPO/engine" "$REPO/templates/film.c"
home small "$HERE/cli_engine" "$HERE/cli_film.c"
group() { # NAME
  TMP=$ALL/$1
  mkdir "$TMP" && : > "$TMP/out" && : > "$TMP/err" && : > "$TMP/log" || exit 2
  "$1"
  echo "$GOOD $BAD" > "$TMP/count"
}
live() { # onda live beside the window
  ask() { "$ONDA" live "$@" > "$TMP/said" 2>&1; STATUS=$?; } # the window's own words stay in out and err
  told() { # NAME STATUS LINE...: it said just this
    local name=$1 want=$2; shift 2
    check "$name" is "$STATUS $(cat "$TMP/said")" "$want $(printf '%s\n' "$@")"
  }
  fact() { check "$1" is "$(sed -n "s/^$1  *//p" "$TMP/said")" "$2"; }
  first() { check "it begins: $1" is "$(head -1 "$TMP/said")" "$1"; }
  local i none="onda: no window shows this film; \`onda play\` opens one"
  # A folder whose name alone is longer than that of a socket may be.
  local long="a $(printf 'very %.0s' {1..24})long name"
  mkdir "$TMP/$long" && cd "$TMP/$long" && ONDA=$ALL/real/bin/onda &&
    "$ONDA" new workspace --language onda -n hut > /dev/null && cd hut || exit 2
  printf 'title = The hut\nsize = 160x90\n' > onda.conf
  cp film.onda first.txt
  ask; told "no window" 3 "$none"
  ask 0:01; told "no window to move" 3 "$none"
  mkdir .onda && perl -MSocket -e 'socket(S, AF_UNIX, SOCK_STREAM, 0);
    bind(S, sockaddr_un(".onda/live")) or die; listen(S, 1)'
  check "an old socket is there" test -S .onda/live
  ask; told "an old socket" 3 "$none"
  ask later; told "an unknown word" 2 \
    'onda: onda live knows a time, stop, go, picture and changes, not "later"'
  ask picture a b; told "a word too many" 2 'onda: "b" is one argument too many. See: onda help'
  ask picture ../a; told "a picture elsewhere" 2 \
    "onda: the window writes only into out/. Give a name without another folder"
  ask 1:99; told "no time" 2 'onda: "1:99" is no time. Write seconds or minutes:seconds, such as 1:18.5'
  open_play <<'EOF'
until picture
until table
note ready
until file a
key c
press .5 .5
drag .6 .55
release
until picture
raw turned.rgb
note turned
until file b
key c
until picture
note back
until file c
key n
until picture
key up
until picture
note number
until file d
key n
until written
until built
until table
note laid down
until file e
key u
until written
until built
until table
note taken back
until file structure
until built
until table
key n
until picture
note structure
until file lay_down
key n
note without a number
until file closed
until built
until table
key u
wait .2
state
until built
until table
key n
key up
key u
wait .2
state
note tried twice
until file f
until built
until table
key u
until written
until built
press .25 .4
release
wait 2.1
state
note clicked
until file g
cover
note covered
until file h
uncover
until picture
quit
EOF
  until_noted ready
  check "only the user may ask" is "$(stat -f %Lp .onda/live)" 600
  ask stop; check "stop" is "$STATUS" 0
  ask 0:01.25; told "go to a moment" 0 "The hut, 0:01.25 of 0:08.00, stands still."
  ask; check "what is shown: status" is "$STATUS" 0
  first "The hut, 0:01.25 of 0:08.00, stands still."
  check "the facts" is "$(sed 1d "$TMP/said" | awk '{printf "%s ", $1}')" \
    "film shot moment clock pass size camera view number click seen save error "
  fact film "The hut"; fact moment "0:01.25 of 0:08.00"; fact clock stands; fact pass "4, finished"
  fact size 160x90; fact view "the film's"; fact number "none in the hand"; fact click none
  fact seen "not known"
  fact save shown; fact error none
  check "the camera of the film" \
    grep -qE '^camera   Camera\(from: \(.*\), to: \(.*\), angle: .*°\)$' "$TMP/said"
  ask 9:00; told "past the end" 1 "onda: not done: the film ends at 0:08.00"
  ask go; check "let it run" is "$STATUS" 0
  check "it runs" grep -qE '^The hut, 0:0[0-7]\.[0-9]{2} of 0:08\.00, runs\.$' "$TMP/said"
  ask stop; ask 0:01.25; check "and stands again" is "$STATUS" 0
  # The picture is as large as a still, and never takes the place of another file.
  ask picture; line_1=$(head -1 "$TMP/said"); check "a picture" is "$line_1" "done: out/live-0001.25.png"
  ask picture; check "a second one" is "$(head -1 "$TMP/said")" "done: out/live-0001.25-2.png"
  ask picture out/mine.png; check "with a name" is "$(head -1 "$TMP/said")" "done: out/mine.png"
  ask picture mine; told "it is there" 1 "onda: not done: out/mine.png is there already. Give another name"
  check "its size" is "$(ffprobe -v error -show_entries stream=width,height -of csv=p=0 out/mine.png)" 160,90
  check "no parts are left" is "$(ls out | tr '\n' ' ')" "live-0001.25-2.png live-0001.25.png mine.png "
  # Whatever else comes in: known words, short lines, and nothing is run.
  send() { perl -MSocket -e 'socket(S, AF_UNIX, SOCK_STREAM, 0); connect(S, sockaddr_un(".onda/live")) or die;
    $SIG{PIPE} = "IGNORE"; syswrite S, $ARGV[0]; shutdown S, 1; local $/; print <S>' "$1" > "$TMP/said"; }
  send "do touch ran"$'\n'; first "no	the window does not know that order"
  send "picture	../over"$'\n'; first "no	that is no name for a picture in out/"
  send "picture	/tmp/over"$'\n'; first "no	that is no name for a picture in out/"
  send "go	1x"$'\n'; first "no	that is no time"
  send "$(printf 'x%.0s' {1..5000})"$'\n'; check "a line too long gets no answer" test ! -s "$TMP/said"
  send "state"; check "half a line gets no answer" test ! -s "$TMP/said"
  send $'\n'; first "no	the window does not know that order"
  check "nothing was written" is "$(ls -d ran out/../../over /tmp/over 2> /dev/null)" ""
  # The hand goes first.
  : > a; until_noted turned; sleep 2.1
  ask 0:02; told "the camera is in the hand" 1 "onda: not done: the camera is in the hand there"
  ask; first "The hut, 0:01.25 of 0:08.00, stands still; the camera is in the hand."
  fact view "turned by hand"; fact click none
  local view; view=$(sed -n 's/^camera  *//p' "$TMP/said")
  ask --size 80x40; check "it has no options" is "$STATUS" 2
  ask picture turned; check "the turned view as a picture" is "$STATUS" 0
  : > b; until_noted back
  ask 0:02; told "a key was pressed just now" 1 "onda: not done: somebody uses the window just now"
  : > c; until_noted number; sleep 2.1
  ask stop; told "a number is in the hand" 1 "onda: not done: a number is in the hand there"
  ask; check "the number in the sentence" grep -qE \
    ' stands still; in the hand: film\.onda:[0-9]+, [^ ]+ -> [^ ]+, (not )?saved\.$' \
    "$TMP/said"
  check "and among the facts" \
    grep -qE '^number   film\.onda:[0-9]+  .*  [^ ]+ -> [^ ]+, (not )?saved$' "$TMP/said"
  : > d; until_noted "laid down"
  cp film.onda later.txt
  ask changes; check "what was changed" is "$(sed 's/[0-9:]*$//' "$TMP/said" | head -1)" \
    "1 change since the window was opened at "
  check "by the hand" grep -qE '^[0-9:]{8}  film\.onda:[0-9]+  .*  [^ ]+ -> [^ ]+  by hand$' "$TMP/said"
  : > e; until_noted "taken back"
  check "U brings the old text back" cmp film.onda first.txt
  ask changes; check "and the list says so" grep -qE '  by hand, taken back$' "$TMP/said"
  # Saves by an editor: a number, then something else.
  sed 's/angle: 46°/angle: 50°/' film.onda > new.txt && cat new.txt > film.onda
  saved_as() {
    local i
    for i in {1..200}; do ask; grep -q "^save  *$1\$" "$TMP/said" && return; sleep .1; done
    false
  }
  sleep .3; check "a number that was saved is shown" saved_as shown
  ask changes; check "the number is in the list" \
    grep -qE '^[0-9:]{8}  film\.onda:[0-9]+  .*  46 -> 50  saved$' "$TMP/said"
  echo "let nonsense =" >> film.onda
  check "a mistake is not shown" saved_as "not shown"
  first "The hut, 0:01.25 of 0:08.00, stands still; there is a mistake."
  check "the mistake is told" grep -qE '^error    .*film\.onda:[0-9]+' "$TMP/said"
  ask changes; check "the save is in the list" grep -qE '^[0-9:]{8}  film\.onda  saved$' "$TMP/said"
  cat new.txt > film.onda; check "and put right" saved_as shown; fact error none
  # Saved is more than a number, and then a number is taken: the window shows the program with the table.
  echo 'let more = 2.5' >> film.onda
  sleep .3; check "other code is shown" saved_as shown
  : > structure; until_noted structure
  ask; fact save shown
  check "and with a number in the hand" grep -q '^number   film' "$TMP/said"
  : > lay_down; until_noted "without a number"
  cat new.txt > film.onda; sleep .3; check "without that code" saved_as shown
  # U cannot write: then nothing was taken back, neither that change nor one before it.
  chmod 444 film.onda
  : > closed; until_noted "tried twice"
  chmod 644 film.onda
  says 1 "not written: film.onda is protected against writing"
  says 2 "not written: film.onda is protected against writing"
  check "a protected film stays" cmp film.onda new.txt
  ask changes; check "and the list does not say that it is taken back" \
    grep -qE '^[0-9:]{8}  film\.onda:[0-9]+  .*  46 -> 50  saved$' "$TMP/said"
  : > f; until_noted clicked
  check "U takes back what an editor changed" cmp film.onda first.txt
  ask changes; check "and the list says it" \
    grep -qE '^[0-9:]{8}  film\.onda:[0-9]+  .*  46 -> 50  saved, taken back$' "$TMP/said"
  ask; fact click "40,54 at 0:01.25"
  # but for the distance: the window's film draws larger, so the middles of its pixels lie elsewhere
  no_metres() { sed -E 's/[0-9.]+ m away/some m away/'; }
  check "what lies there, as onda what says it" is \
    "$(sed -n 's/^seen  *//p' "$TMP/said" | no_metres)" \
    "$("$ONDA" what 1.25 40,54 | sed -n '1s/.*40,54: //p' | no_metres)"
  check "and in the bar" grep -qE ' stops \| 40,54: Ground, [0-9.]+ m away' <(sed -n 3p "$TMP/out")
  # Nobody sees the window: it answers all the same.
  : > g; until_noted covered
  ask 0:03; told "a covered window" 0 "The hut, 0:03.00 of 0:08.00, stands still."
  ask picture; check "its picture" is "$(head -1 "$TMP/said")" "done: out/live-0003.00.png"
  for i in {2..999}; do : > out/live-0001.00-$i.png; done; : > out/live-0001.00.png
  ask 0:01; ask picture; told "all names are taken" 1 \
    "onda: not done: out/live-0001.00-999.png is there already. Give another name"
  ask 0:03; rm out/live-0001.00*
  # A second window on the same film leaves the first one its socket, and gets it when that is closed.
  echo 'until file i' > "$TMP/second"
  ONDA_PLAY_SCRIPT=$TMP/second "$ONDA" play 0:05 > /dev/null 2> "$TMP/second.err" & local second=$!
  until [ -s "$TMP/second.err" ] || ! kill -0 $second 2> /dev/null; do sleep .05; done
  check "the second says so" is "$(cat "$TMP/second.err")" \
    "onda: another window shows this film. \`onda live\` asks that one"
  ask; fact moment "0:03.00 of 0:08.00"
  : > h; closed "onda live beside a window" 0
  for i in {1..100}; do ask; grep -q '^moment   0:0[5-7]' "$TMP/said" && break; sleep .1; done
  check "then the second is asked" grep -q '^moment   0:0[5-7]' "$TMP/said"
  : > i; wait $second
  check "the socket goes with the window" test ! -e .onda/live
  ask; told "all windows are closed" 3 "$none"
  # The view that was turned by hand is that of a film with this line.
  LINE=$view perl -0pe 's/camera = Camera\(.*?shake: \.2\)/camera = $ENV{LINE}/s' first.txt > film.onda
  check "the line fits into the film" grep -qF "camera = $view" film.onda
  play "the film with that line" 0 0:01.25 <<'EOF'
key space
until picture
raw line.rgb
EOF
  check "it is the view that was turned" cmp turned.rgb line.rgb
}
lane() { # GROUP...: one after the other
  set +m
  for name; do (group "$name") > "$ALL/$name.txt" 2>&1; done
}
set -m
if [ $# -gt 0 ]; then
  GROUPS_OF_CHECKS=$*
  lane "$@" & LANES+=($!)
else
  lane pictures clock no_chip & LANES+=($!)
  lane camera & LANES+=($!)
  lane numbers & LANES+=($!)
  lane turning & LANES+=($!)
  lane own_file library & LANES+=($!)
  lane helper & LANES+=($!)
  lane faults keys floods & LANES+=($!)
  lane saving signals beside & LANES+=($!)
  lane live & LANES+=($!)
fi
set +m
wait
LANES=()
if [ -f "$ALL/pictures/no-chip" ]; then
  echo "play: skipped, the graphics chip cannot draw here"
  exit 0
fi
for name in $GROUPS_OF_CHECKS; do
  cat "$ALL/$name.txt"
  read -r good bad < "$ALL/$name/count" || { echo "FAILED: $name did not come to its end"; good=0 bad=1; }
  GOOD=$((GOOD + good)) BAD=$((BAD + bad))
done
echo "$GOOD checks passed, $BAD failed, $((SECONDS - STARTED)) s"
[ $BAD = 0 ] && echo "PASSED" || { echo "FAILED"; exit 1; }
