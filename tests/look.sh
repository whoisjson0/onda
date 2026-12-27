#!/bin/bash
# Proves that the graphics chip draws the same pictures as the C code, though not to the last byte.
# Both are one program built with the flags onda uses, so only the drawing can differ. The C code
# itself is compare.sh's business.
#
#   tests/look.sh                                the listed moments and what else the chip must do
#   tests/look.sh --full SHOT                    every frame of one shot of the train film, 1 to 25
#   tests/look.sh --film FOLDER SHOT:SHARE...    any film: the numbers and the worst places
#
# SHOT of --film is the shot's id; a film in Onda has none, there it is the number that onda shots gives.
# A picture of the worst places is left in build/look/: left C, middle the chip, right the difference.
# Exit status: 0 passed, or there is no graphics chip; 1 failed; 2 could not run.
set -u
unset BLOG # film writes no frames when it is set
HERE=$(cd "$(dirname "$0")" && pwd) || exit 2
REPO=$(dirname "$HERE")
TRAIN=$REPO/workspaces/sierra-night-train
OUT=$REPO/build/look
PICTURE=$OUT/worst.png
SIZE=1706x960 # what a 720p film is drawn in
JOBS=${LOOK_JOBS:-4} # C is the slow side: so many of these draw at once
stop() { echo "look: $*" >&2; exit 2; }
usage() { sed -n '5,7s/^# *//p' "$0" >&2; exit 2; }

# ---- what two good drawings may differ by ----
# Now and then a frame is far from its twin: a mark or one texel of a shadow that falls the other
# way, or the pixel-fine grain of a surface seen very close, which lands on the next pixel. The worst
# of each measure, of all 2864 frames of the train film at 1706x960; of 368 spread over it in each of
# passes 1 to 3; of 50 at 5120x2880; of all 1920 of checks.c at 320x180; of five moments of every
# shot of three other films (30 shots):
#   finished     psnr 36.11  ssim .9681  off .232  area 27.8  thing 11.1
#   4K           psnr 38.13  ssim .9841  off .203  area 19.5  thing  7.9
#   checks.c     psnr 34.59  ssim .9786  off .170  area 10.5  thing  4.3
#   other films  psnr 38.15  ssim .9531  off .527  area 28.4  thing  9.6
#   pass 2, 3    psnr 35.57  ssim .9626  off .285  area 19.4  thing  6.3
#   pass 1       psnr 38.46  ssim .9983  off .043  area 50.2  thing 14.0
FRAME=psnr=32,ssim=.95,off=.6,area=45,thing=20
# Pass 1 is only lines, one pixel wide, over flat paper: it can be held closer.
FRAME1=psnr=35,ssim=.996,off=.15,area=75,thing=22
# flakes.c is made of points of the big shadow map that are only just filled or left empty, so a few
# go the other way even between the strict and the release build of C: a point is a square that breaks
# any limit for area and thing, so only the whole picture is judged. The two builds of C: psnr 33.34,
# ssim .9967, off .109; the chip: 30.53, .9944, .232; a chip that does not decide as C does: 17.2,
# .896, 5.0.
FLAKES=psnr=26,ssim=.985,off=.6
# The middle of many frames is steady and finds a small fault that is everywhere. The worst middle
# of a group as this test draws it: psnr 47.74, ssim .9985, off .034, area 4.45, thing 1.17; of
# pass 1: psnr 42.31, ssim .9992, off .017, area 1.75, thing .20.
MIDDLE=psnr=46,ssim=.998,off=.06,area=6,thing=2
MIDDLE1=psnr=40,ssim=.998,off=.03,area=4,thing=.8
# All frames of one shot (--full) share their faults: a shadow texel that falls the other way stays for
# the whole shot, so blocks say nothing about the middle. Worst of the 25 shots: psnr 41.58,
# ssim .9931, off .101.
MIDDLE_SHOT=psnr=39,ssim=.99,off=.15

MODE=listed SHOT= FILM=
case "${1:-}" in
  '') [ $# = 0 ] || usage;;
  --full) MODE=full SHOT=${2:-}; [ $# = 2 ] || usage;;
  --film) MODE=film FILM=${2:-}; [ $# -ge 3 ] || usage; shift 2;;
  *) usage;;
esac
case $SHOT in *[!0-9]*) usage;; esac
if [ $MODE = film ]; then FILM=$(cd "$FILM" 2> /dev/null && pwd) || stop "there is no such folder"; fi

. "$HERE/chip.sh"
why=$(chip_missing)
[ -z "$why" ] || { echo "look: skipped, $why"; exit 0; }
mkdir -p "$OUT" || exit 2
TMP=$(mktemp -d "$REPO/build/look.XXXXXX") || exit 2
trap 'rm -rf "$TMP"' EXIT
rm -f "$PICTURE"
SECONDS=0
GOOD=0 BAD=0
pass() { GOOD=$((GOOD + 1)); }
flunk() { BAD=$((BAD + 1)); echo "FAILED: $1"; }

# ---- building ----
cc -O2 -Wall -Wextra "$HERE/lookcmp.c" -o "$TMP/lookcmp" -lm && chip_tool &&
  chip_engine "$REPO/engine" "$TMP/engine" || stop "the build failed"
build() { # NAME FOLDER: makes $TMP/NAME
  chip_film "$TMP/$1" "$REPO/engine" "$TMP/engine" "$2" || stop "cannot build the film in $2"
}
check_chip() { # NAME: ends the test if there is no chip that could draw
  why=$(chip_missing "$TMP/$1")
  [ -z "$why" ] || { echo "look: skipped, $why"; exit 0; }
  "$TMP/$1" -chip -check || stop "the chip cannot draw the film $1"
}

# ---- comparing ----
JOB=0
job() { # GROUP PROGRAM W H PASS NAMES_FILE ARGUMENTS...: queues one run of both engines
  JOB=$((JOB + 1))
  local group=$1 limits=$FRAME
  [ "$5" != 1 ] || limits=$FRAME1
  [ "$2" != flakes ] || limits=$FLAKES
  echo "$group" > "$TMP/$JOB.group"
  cp "$6" "$TMP/$JOB.names"
  { echo "$limits $TMP/$2 $3 $4 $5"; shift 6; printf '%s\n' "$@"; } > "$TMP/$JOB.job"
}
run_job() { # NUMBER
  local limits program w h pass n=$1
  read -r limits program w h pass < "$TMP/$n.job"
  set -- $(sed 1d "$TMP/$n.job")
  # The chip is quick, so it draws first: then each job keeps one program busy at a time.
  "$program" -chip "$w" "$h" "$pass" "$@" > "$TMP/$n.chip" 2> "$TMP/$n.err" &&
    "$TMP/lookcmp" -limits "$limits" -places 4 -worst "$TMP/$n.ppm" -names "$TMP/$n.names" \
      -keep "$TMP/$n.kept" "$w" "$h" \
      <("$program" "$w" "$h" "$pass" "$@" 2>> "$TMP/$n.err" | tee "$TMP/$n.c") \
      "$TMP/$n.chip" > "$TMP/$n.out" 2>> "$TMP/$n.err"
  echo $? > "$TMP/$n.status"
  rm -f "$TMP/$n.chip" "$TMP/$n.ppm"
  [ -f "$TMP/$n.keep_c" ] || rm -f "$TMP/$n.c"
}
run_jobs() {
  export -f run_job
  export TMP
  seq $JOB | xargs -P $JOBS -n 1 bash -c 'run_job "$@"' _
}
judge() { # says which frames broke a limit
  local n due
  for ((n = 1; n <= JOB; n++)); do
    due=$(wc -l < "$TMP/$n.names")
    if [ -f "$TMP/$n.kept" ] && [ "$(grep -c '  psnr .* ssim ' "$TMP/$n.out")" = $((due + 2)) ]; then
      grep -v -e '^WORST' -e '^MIDDLE' -e '^place ' "$TMP/$n.out" | grep 'FAIL' > "$TMP/fails"
      if [ -s "$TMP/fails" ]; then
        flunk "$(cat "$TMP/$n.group"): $(wc -l < "$TMP/fails" | tr -d ' ') of $due frames differ too much"
        head -8 "$TMP/fails"
      else pass; fi
    else
      flunk "$(cat "$TMP/$n.group"): not all frames were drawn: $(head -c 2000 "$TMP/$n.err")"
    fi
  done
}
of_group() { # GROUP: the kept runs of its jobs
  local n
  for ((n = 1; n <= JOB; n++)); do
    [ "$(cat "$TMP/$n.group")" != "$1" ] || [ ! -f "$TMP/$n.kept" ] || echo "$TMP/$n.kept"
  done
}
sum_up() { # GROUP [MIDDLE_LIMITS]: prints the worst and the middle of the group
  local kept
  kept=$(of_group "$1")
  [ -n "$kept" ] || return
  echo "== $1"
  if "$TMP/lookcmp" ${2:+-middle "$2"} -sum $kept > "$TMP/sum"; then
    [ -z "${2:-}" ] || pass
  else
    flunk "$1: the middle of the frames differs too much"
  fi
  cat "$TMP/sum"
}
worst_picture() {
  local n kept=
  for ((n = 1; n <= JOB; n++)); do
    # its squares of shade would fill the picture even when all is well
    [ "$(cat "$TMP/$n.group") $(cat "$TMP/$n.status")" != "needle shadows 0" ] || continue
    [ ! -f "$TMP/$n.kept" ] || kept="$kept $TMP/$n.kept"
  done
  [ -n "$kept" ] || return
  "$TMP/lookcmp" -places 8 -worst "$TMP/worst.ppm" -sum $kept | grep '^place ' > "$TMP/places"
  ffmpeg -v error -y -i "$TMP/worst.ppm" "$PICTURE" || { flunk "ffmpeg cannot write $PICTURE"; return; }
  echo "The worst places, top to bottom:"
  sed 's/^place/ /' "$TMP/places"
}
finish() { # NUMBERS
  [ ! -f "$PICTURE" ] || echo "picture: $PICTURE"
  echo "look: $1$GOOD passed, $BAD failed, $SECONDS s"
  [ $BAD = 0 ] && echo PASSED || { echo FAILED; exit 1; }
  exit 0
}
frames_drawn() {
  local n files=
  for ((n = 1; n <= JOB; n++)); do files="$files $TMP/$n.names"; done
  cat $files | wc -l | tr -d ' '
}
command -v ffmpeg > /dev/null || stop "ffmpeg is not there"

# Splits the moments on standard input, one ID:SHARE or "ID:SHARE name" to a line, into jobs.
moments() { # GROUP PROGRAM W H PASS PARTS
  local lines part
  cat > "$TMP/moments"
  lines=$(wc -l < "$TMP/moments")
  [ "$lines" -gt 0 ] || stop "no moments for $1"
  for ((part = 0; part < $6; part++)); do
    awk -v a=$((lines * part / $6)) -v b=$((lines * (part + 1) / $6)) 'NR > a && NR <= b' \
      "$TMP/moments" > "$TMP/part"
    [ -s "$TMP/part" ] || continue
    sed 's/^[^ ]* //' "$TMP/part" > "$TMP/part.names"
    job "$1" "$2" "$3" "$4" "$5" "$TMP/part.names" -s $(cut -d' ' -f1 "$TMP/part")
  done
}

by_name() { # PROGRAM SHOT:SHARE...: lines for moments. A film in Onda says what its shots are called
  local program=$1; shift
  if [ -d "$TMP/$program.d/from-onda" ]; then "$TMP/$program" 320 180 4 -n | cut -f4; fi > "$TMP/called"
  printf '%s\n' "$@" | awk -v called="$TMP/called" '
    BEGIN { while ((getline line < called) > 0) name[++n] = " " line }
    { print $1 " " $1 name[int($1)] }'
}

# ---- any film ----
if [ $MODE = film ]; then
  build given "$FILM"
  check_chip given
  # drawn a third larger than the video, as onda does unless the quality is draft
  conf() { sed -n "s/^$1 *= *\([^ #]*\).*/\1/p" "$FILM/onda.conf" 2> /dev/null; }
  case $(conf size) in
    480p) w=854 h=480;; 1080p) w=1920 h=1080;; 4k) w=3840 h=2160;;
    *x*) size=$(conf size); w=${size%x*} h=${size#*x};; *) w=1280 h=720;;
  esac
  [ "$(conf quality)" = draft ] || { w=$(((w * 4 / 3 + 1) / 2 * 2)); h=$(((h * 4 / 3 + 1) / 2 * 2)); }
  by_name given "$@" > "$TMP/list"
  moments "$(basename "$FILM")" given $w $h 4 $JOBS < "$TMP/list"
  run_jobs
  for ((n = 1; n <= JOB; n++)); do grep -v -e '^WORST' -e '^MIDDLE' -e '^place ' -e ' frames break' "$TMP/$n.out"; done
  judge
  sum_up "$(basename "$FILM")" $MIDDLE
  worst_picture
  finish "$(frames_drawn) frames at ${w}x$h, "
fi

# ---- the train film ----
build train "$TRAIN"
check_chip train
# shot ids in film order; the program does not print them
IDS="0 1 2 3 4 5 6 20 21 22 23 7 8 9 10 11 12 13 14 15 16 17 18 19 25"
"$TMP/train" 320 180 4 -n > "$TMP/shots.n" || stop "the film cannot list its shots"
# id, first frame, end frame, drawings a second
paste <(tr ' ' '\n' <<< "$IDS") <(cut -f1-3 "$TMP/shots.n") > "$TMP/shots"
W=${SIZE%x*} H=${SIZE#*x}
# Turns "ID FRAME" lines into "ID:SHARE name" lines. A frame on twos is the one before it again.
shares() {
  awk 'NR == FNR { n[$1] = $3 - $2; twos[$1] = $4 < 24; next }
       { k = $2 - (twos[$1] ? $2 % 2 : 0)
         if (!(($1, k) in seen)) printf "%d:%.6f shot_id_%d_frame_%d\n", $1, (k + .5) / n[$1], $1, k
         seen[$1, k] = 1 }' "$TMP/shots" -
}

if [ $MODE = full ]; then
  read -r id first end rate < <(sed -n "${SHOT:-0}p" "$TMP/shots" 2> /dev/null)
  [ -n "${id:-}" ] && [ "$SHOT" != 0 ] || stop "there is no shot $SHOT, only 1 to 25"
  for ((part = 0; part < JOBS; part++)); do
    a=$((first + (end - first) * part / JOBS)) b=$((first + (end - first) * (part + 1) / JOBS))
    seq $a $((b - 1)) | sed "s/^/frame_/" > "$TMP/part.names"
    job "shot $SHOT" train $W $H 4 "$TMP/part.names" $a $b
  done
  run_jobs
  judge
  sum_up "shot $SHOT" $MIDDLE_SHOT
  worst_picture
  finish "$((end - first)) frames, "
fi

# ---- 1. pictures ----
mkdir -p "$TMP/src/starter" "$TMP/src/mistake" "$TMP/src/checks" "$TMP/src/later" "$TMP/src/over" \
  "$TMP/src/flakes" "$TMP/src/veils" "$TMP/src/stacked"
cp "$REPO/templates/film.c" "$TMP/src/starter/"
sed 's/smooth(/smoth(/' "$REPO/templates/onda/film.onda" > "$TMP/src/mistake/film.onda"
cp "$HERE/films/checks.c" "$HERE/films/plain.h" "$TMP/src/checks/"
cp "$HERE/films/later.c" "$HERE/films/plain.h" "$TMP/src/later/"
cp "$HERE/films/over.c" "$TMP/src/over/"
cp "$HERE/films/flakes.c" "$HERE/films/plain.h" "$TMP/src/flakes/"
cp "$HERE/films/veils.c" "$HERE/films/plain.h" "$TMP/src/veils/"
cp "$HERE/films/stacked.c" "$HERE/films/plain.h" "$TMP/src/stacked/"
build starter "$TMP/src/starter" &
a=$!
build in_onda "$REPO/templates/onda" &
g=$!
build checks "$TMP/src/checks" &
b=$!
build odd "$HERE/bridge/film" &
c=$!
build later "$TMP/src/later" &
d=$!
build over "$TMP/src/over" &
e=$!
build flakes "$TMP/src/flakes" &
f=$!
build veils "$TMP/src/veils" &
h=$!
build stacked "$TMP/src/stacked" &
i=$!
for p in $a $b $c $d $e $f $g $h $i; do wait $p || exit 2; done

# The moments of compare.sh: pass, size, id, frame. Finished pictures are all drawn at SIZE.
sed 's/#.*//' "$HERE/moments.txt" | awk -v size=$SIZE -v shots="$TMP/shots" '
  BEGIN { while ((getline line < shots) > 0) { split(line, s, "\t"); id[++n] = s[1]; from[n] = s[2]; to[n] = s[3] } }
  NF == 0 { next }
  $3 == "s" { for (i = 5; i <= NF; i++) print $2, ($2 == 4 ? size : $1), $4, $i }
  $3 == "r" { for (k = $4; k < $5; k++) for (i = 1; i <= n; i++)
                if (k >= from[i] && k < to[i]) print $2, ($2 == 4 ? size : $1), id[i], k - from[i] }
' > "$TMP/listed"
for id in $IDS; do
  grep -q "^4 $SIZE $id " "$TMP/listed" || stop "tests/moments.txt has no finished frame of shot id $id"
done

# The size of a 4K film, one moment after the other, for each takes 1 GB: night, powder and travel
# blur, the open valley. First, as it takes longest.
printf '0 80\n9 70\n19 66\n' | shares > "$TMP/big.list"
moments "4K" train 5120 2880 4 1 < "$TMP/big.list"
# one job for each shot, the longest lists first
for id in $(awk '$1 == 4 {n[$3]++} END {for (i in n) print n[i], i}' "$TMP/listed" | sort -rn | cut -d' ' -f2); do
  awk -v id=$id '$1 == 4 && $3 == id {print $3, $4}' "$TMP/listed" | shares > "$TMP/list"
  moments "train" train $W $H 4 1 < "$TMP/list"
done
for kind in $(awk '$1 != 4 {print $1 ":" $2}' "$TMP/listed" | sort -u); do
  p=${kind%:*} size=${kind#*:}
  awk -v p=$p -v s=$size '$1 == p && $2 == s {print $3, $4}' "$TMP/listed" | shares > "$TMP/list"
  group="passes 2 and 3"
  [ $p != 1 ] || group="pass 1"
  moments "$group" train ${size%x*} ${size#*x} $p 1 < "$TMP/list"
done
for share in .1 .3 .5 .7 .9; do echo "1:$share starter_$share"; done > "$TMP/list"
moments "starter film" starter 854 480 4 1 < "$TMP/list"
by_name in_onda 1:.3 1:.7 > "$TMP/list"
moments "starter film in Onda" in_onda 854 480 4 1 < "$TMP/list"
"$TMP/checks" 320 180 4 -n > "$TMP/checks.n" || stop "checks.c cannot list its shots"
for id in 100 $(seq $(($(wc -l < "$TMP/checks.n") - 1))); do
  for share in .3 .8; do echo "$id:$share checks_$id:$share"; done
done > "$TMP/list"
moments "checks.c" checks 320 180 4 2 < "$TMP/list"
for share in .1 .4 .6 .9; do echo "1:$share odd_$share"; done > "$TMP/list"
moments "bridge film" odd 320 180 4 1 < "$TMP/list"
# what film.over changes must not reach what was drawn before it
for id in 1 2 3; do echo "$id:.5 over_$id"; done > "$TMP/list"
moments "after film.over" over 320 180 4 1 < "$TMP/list"
echo "1:.5 needles" > "$TMP/list"
for p in 2 4; do moments "needle shadows" flakes 640 360 $p 1 < "$TMP/list"; done
for id in 1 2 3 4 5; do
  for share in .2 .6 .9; do echo "$id:$share veils_$id:$share"; done
done > "$TMP/list"
moments "veils" veils $W $H 4 2 < "$TMP/list"
moments "veils" veils 854 480 2 1 < "$TMP/list"
"$TMP/stacked" 320 180 4 -n > "$TMP/stacked.n" || stop "stacked.c cannot list its shots"
for id in $(seq $(wc -l < "$TMP/stacked.n")); do echo "$id:.5 layers_$id"; done > "$TMP/list"
moments "layers" stacked $W $H 4 2 < "$TMP/list"
moments "layers" stacked 640 360 1 1 < "$TMP/list"
# Where a small fault of the chip shows best; section 5 puts faults there.
printf '2 36\n3 16\n5 39\n10 72\n25 90\n' | shares > "$TMP/list"
moments "travel blur" train $W $H 4 1 < "$TMP/list"
BLURRED=$JOB
printf '0 86\n1 26\n7 72\n9 70\n17 34\n19 66\n' | shares > "$TMP/list"
moments "haze, lines, tones, powder" train $W $H 4 1 < "$TMP/list"
PLAIN=$JOB
touch "$TMP/$BLURRED.keep_c" "$TMP/$PLAIN.keep_c"

run_jobs
judge
sum_up "train" $MIDDLE
sum_up "passes 2 and 3" $MIDDLE
sum_up "pass 1" $MIDDLE1
sum_up "4K" $MIDDLE
sum_up "checks.c" $MIDDLE
sum_up "starter film" $MIDDLE
sum_up "starter film in Onda" $MIDDLE
sum_up "bridge film" $MIDDLE
sum_up "after film.over" $MIDDLE
sum_up "needle shadows"
sum_up "veils" $MIDDLE
sum_up "layers" $MIDDLE
sum_up "travel blur" $MIDDLE
sum_up "haze, lines, tones, powder" $MIDDLE
FRAMES=$(frames_drawn)

# ---- 2. a picture alone is the picture in a run ----
first_of() { awk -v id=$1 '$1 == id {print $2}' "$TMP/shots"; }
chip() { "$TMP/train" -chip 854 480 4 "$@" 2>> "$TMP/said" || flunk "the chip stopped at $*: $(tail -3 "$TMP/said")"; }
BYTES=$((854 * 480 * 3))
nth() { dd if="$1" bs=$BYTES skip=$2 count=1 2> /dev/null; } # FILE N
run_of() { # ID FIRST END: the frames of a shot, and on into the next, into $TMP/run
  RUN_FROM=$(($(first_of $1) + $2))
  chip $RUN_FROM $(($(first_of $1) + $3)) > "$TMP/run"
}
alone() { # WHAT ID FRAME: that frame by itself is the one of the last run
  local at=$(($(first_of $2) + $3 - RUN_FROM))
  chip -s $(echo "$2 $3" | shares | cut -d' ' -f1) > "$TMP/one"
  if [ "$(wc -c < "$TMP/one")" -eq $BYTES ] && nth "$TMP/run" $at | cmp -s - "$TMP/one"; then pass
  else flunk "$1: shot id $2 frame $3 alone is not what it is in a run"; fi
}
run_of 7 34 46
alone "powder on twos" 7 40
alone "powder on twos" 7 41
run_of 2 32 44
alone "travel blur" 2 40
run_of 25 254 266
alone "a flare" 25 262
run_of 22 20 48 # over the cut into shot id 23
alone "flash and speed lines" 22 26
alone "the first frame after a cut" 23 0
alone "a flash after a cut" 23 8
from=$RUN_FROM
chip $from $((from + 15)) > "$TMP/half"
chip $((from + 15)) $((from + 28)) >> "$TMP/half"
if [ "$(wc -c < "$TMP/run")" -eq $((28 * BYTES)) ] && cmp -s "$TMP/run" "$TMP/half"; then pass
else flunk "a run cut in two pieces is not the same run"; fi
twice=0 moved=0
for ((k = 0; k < 28; k += 2)); do
  ! cmp -s <(nth "$TMP/run" $k) <(nth "$TMP/run" $((k + 1))) || twice=$((twice + 1))
  [ $k = 0 ] || cmp -s <(nth "$TMP/run" $((k - 1))) <(nth "$TMP/run" $k) || moved=$((moved + 1))
done
if [ $twice = 14 ] && [ $moved -gt 6 ]; then pass
else flunk "frames on twos: $twice of 14 pairs are alike, $moved of 13 drawings are new"; fi

# ---- 3. the video's format ----
video() { # ID FRAME W H OW OH
  local at y c bytes
  at=$(echo "$1 $2" | shares | cut -d' ' -f1)
  "$TMP/train" -chip $3 $4 4 -s $at > "$TMP/rgb" 2>> "$TMP/said" &&
    "$TMP/train" -chip -nv12 $5 $6 $3 $4 4 -s $at > "$TMP/nv12" 2>> "$TMP/said" &&
    ffmpeg -v error -y -f rawvideo -pix_fmt rgb24 -s $3x$4 -i "$TMP/rgb" -vf \
      "scale=$5:$6:flags=area+accurate_rnd+full_chroma_int+full_chroma_inp:out_color_matrix=bt709:out_range=tv,format=nv12" \
      -f rawvideo "$TMP/want" || { flunk "nv12 $5x$6: not drawn: $(tail -3 "$TMP/said")"; return; }
  bytes=$(($5 * $6 * 3 / 2))
  if [ "$(wc -c < "$TMP/nv12")" -ne $bytes ] || [ "$(wc -c < "$TMP/want")" -ne $bytes ]; then
    flunk "nv12 $5x$6: not a whole frame"
    return
  fi
  # the largest difference of brightness and of colour; cmp prints the bytes in octal
  read -r y c < <(cmp -l "$TMP/nv12" "$TMP/want" | awk -v luma=$(($5 * $6)) '
    function byte(s) { s = "00" s; l = length(s)
      return 64 * substr(s, l - 2, 1) + 8 * substr(s, l - 1, 1) + substr(s, l, 1) }
    { d = byte($2) - byte($3); if (d < 0) d = -d
      if ($1 <= luma) { if (d > y) y = d } else if (d > c) c = d }
    END { print y + 0, c + 0 }')
  if [ $y -le 2 ] && [ $c -le 1 ]; then pass
  else flunk "nv12 of shot id $1 at $3x$4 to $5x$6: brightness $y apart, colour $c (2 and 1 at most)"; fi
  [ $y -le $LUMA ] || LUMA=$y
  [ $c -le $CHROMA ] || CHROMA=$c
}
LUMA=0 CHROMA=0
video 1 72 $W $H 1280 720
video 7 72 $W $H 640 360
video 19 66 854 480 854 480

# ---- 4. mistakes of a film ----
for shot in 1 2; do
  first=$(((shot - 1) * 48))
  "$TMP/later" 320 180 4 $first $((first + 48)) > "$TMP/c" 2> "$TMP/c.err"
  c=$?
  "$TMP/later" -chip 320 180 4 $first $((first + 48)) > "$TMP/chip" 2> "$TMP/chip.err"
  chip=$?
  frames=$(($(wc -c < "$TMP/c") / (320 * 180 * 3)))
  if [ $c = 1 ] && [ $chip = 1 ] && [ $frames = 36 ] && cmp -s "$TMP/c.err" "$TMP/chip.err" &&
    [ "$(wc -c < "$TMP/chip")" = "$(wc -c < "$TMP/c")" ]; then pass
  else
    flunk "mistake $shot: C status $c, $frames frames, \"$(cat "$TMP/c.err")\"; chip status $chip," \
      "$(($(wc -c < "$TMP/chip") / (320 * 180 * 3))) frames, \"$(cat "$TMP/chip.err")\""
  fi
done

chip_film "$TMP/mistake" "$REPO/engine" "$TMP/engine" "$TMP/src/mistake" > "$TMP/said" 2>&1
if [ $? = 1 ] && grep -q '^film\.onda:.* nothing here is called smoth' "$TMP/said"; then pass
else flunk "a mistake in a film in Onda: $(head -c 2000 "$TMP/said")"; fi

# ---- 5. does this test notice anything? ----
# A copy of the engine with a fault, of which only the chip is told, drawn at the moments of one group
# above, which the good chip has just passed. The limits must not let it through.
CAUGHT=0 FAULTS=0
fault() { # NAME JOB FILE SED_SCRIPT
  local name=$1 job=$2 file=$3 dir=$TMP/fault$((FAULTS += 1))
  cp -R "$REPO/engine" "$dir"
  sed -i '' "$4" "$dir/$file"
  if cmp -s "$REPO/engine/$file" "$dir/$file"; then
    flunk "the fault \"$name\" no longer fits engine/$file"
    return
  fi
  (case $file in *.onda) engine_from_onda "$dir" "$dir/made" "$REPO/bin/onda-language" || exit;; esac
   chip_text "$dir" "$TRAIN" "$dir/text") 2> "$dir/said" &&
    chip_compile "$dir" "$dir/chip.c" "$dir/chip.o" 2>> "$dir/said" &&
    chip_link "$dir/film" $(ls "$TMP"/engine/*.o | grep -v '/chip\.c\.o') "$dir/chip.o" \
      "$TMP"/train.d/film*.o "$dir/text.o" 2>> "$dir/said" &&
    "$dir/film" -chip $W $H 4 -s $(sed 1d "$TMP/$job.job" | sed 1d) > "$dir/out" 2>> "$dir/said" ||
    { flunk "the fault \"$name\" cannot be built or drawn: $(head -c 2000 "$dir/said")"; return; }
  "$TMP/lookcmp" -limits $FRAME -middle $MIDDLE -names "$TMP/$job.names" $W $H "$TMP/$job.c" \
    "$dir/out" > "$dir/report"
  if [ $? = 1 ]; then
    pass
    CAUGHT=$((CAUGHT + 1))
  else
    flunk "the fault \"$name\" is not noticed"
    grep '^MIDDLE' "$dir/report"
  fi
  rm -rf "$dir"
}
fault "travel blur 20% longer" $BLURRED chip.metal 's/int2(m \* along);/int2(m * along * 1.2f);/'
fault "haze 10% stronger" $PLAIN both/surface.onda 's/haze_range\.most \* m\.haze$/& * 1.1/'
fault "lines half a pixel thinner" $PLAIN chip.c 's/^  double drawn = seconds();$/  for (int i = 0; i < pen_marks.n; i++) if (!pen_marks.list[i].disc) { pen_marks.list[i].w0 -= .5f; pen_marks.list[i].w1 -= .5f; }\
&/'
fault "the middle tone 3% darker" $PLAIN both/paint.onda 's/^  c = film_light(f, s, c)$/  if s.tone == 1 { c = c * .97 }\
&/'
fault "no paper" $PLAIN chip.metal 's/ \* code\.paper_at(f, x, y))/)/'
fault "powder without its shadow side" $PLAIN chip.metal 's/^    Tones tones = code\.powder_tones(c\.frame);$/&\
    tones.v[2] = tones.v[3] = tones.v[1];/'

sum_line="$FRAMES pictures compared, worst nv12 $LUMA and $CHROMA apart, $CAUGHT of $FAULTS faults caught; "
worst_picture
finish "$sum_line"
