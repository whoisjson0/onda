#!/bin/bash
# Tests what `onda` makes to be sent and heard: render --fit, gif, and sound, with small films
# (tests/films/share.c) and the real engine. Measures the finished files.
#
#   tests/video.sh                  with the C engine, and with the graphics chip if there is one
#   tests/video.sh --base FOLDER    also: a silent film's video is the same as from the Onda in FOLDER
#
# Needs bin/onda (run make) and ffmpeg. Works in a temporary folder under build/.
# Exit status: 0 all tests passed, 1 some failed, 2 the tests could not run.
set -u
unset ONDA_TEST ONDA_HOME CDPATH
HERE=$(cd "$(dirname "$0")" && pwd) || exit 2
REPO=$(dirname "$HERE") BASE=
case "${1:-}" in
  '') ;;
  --base) BASE=$(cd "${2:?needs a folder}" && pwd) || exit 2;;
  *) sed -n '5,6s/^# *//p' "$0" >&2; exit 2;;
esac
for tool in "$REPO/bin/onda" ${BASE:+"$BASE/bin/onda"}; do
  [ -x "$tool" ] || { echo "video: there is no $tool. Run make" >&2; exit 2; }
done
command -v ffmpeg > /dev/null && command -v ffprobe > /dev/null || { echo "video: needs ffmpeg" >&2; exit 2; }
mkdir -p "$REPO/build"
TMP=$(mktemp -d "$REPO/build/video's test.XXXXXX") || exit 2
trap 'rm -rf "$TMP"' EXIT
trap 'exit 1' INT TERM
STARTED=$SECONDS GOOD=0 BAD=0

pass() { GOOD=$((GOOD + 1)); }
flunk() {
  BAD=$((BAD + 1))
  echo "FAILED: $1"
  sed 's/^/    out: /' "$TMP/out"
  sed 's/^/    err: /' "$TMP/err"
}
check() { local name=$1; shift; if "$@"; then pass; else flunk "$name"; fi; }
is() { [ "$1" = "$2" ] || { echo "    got \"$1\", not \"$2\""; false; }; }
near() { # VALUE WANTED MOST_APART
  awk -v a="$1" -v b="$2" -v d="$3" 'BEGIN {exit !(a != "" && a - b <= d && b - a <= d)}' ||
    { echo "    got \"$1\", not $2 +- $3"; false; }
}
run() { # NAME STATUS ARGUMENTS...
  local name=$1 want=$2 got; shift 2
  "$REPO/bin/onda" "$@" > "$TMP/out" 2> "$TMP/err"; got=$?
  [ $got = "$want" ] && pass || flunk "$name: status $got, not $want"
}
out() { grep -qF -- "$1" "$TMP/out" && pass || flunk "standard output lacks: $1"; }
err() { grep -qF -- "$1" "$TMP/err" && pass || flunk "standard error lacks: $1"; }
wrong() { # MESSAGE ARGUMENTS...
  local message=$1; shift
  run "$*" 2 "$@"; err "onda: "; err "$message"
  check "silent standard output: $*" test ! -s "$TMP/out"
}
workspace() { # FOLDER KIND SOUND SIZE: entered
  cd "$TMP" && mkdir "$1" && cd "$1" && cp "$HERE/films/plain.h" . &&
    { echo "#define KIND $2"; [ -z "$3" ] || echo "#define SOUND $3"; cat "$HERE/films/share.c"; } > film.c &&
    printf 'title = Test\nsize = %s\nquality = draft\nengine = c\n' "$4" > onda.conf || exit 2
}
probe() { ffprobe -v error -select_streams "$2" -show_entries "$3" -of csv=p=0 "$1"; }
bytes() { wc -c < "$1" | tr -d ' '; }
place_of() { LC_ALL=C grep -abo "$2" "$1" | head -1 | cut -d: -f1; }
digest() { cksum < "$1"; }

# ---- what is measured in a finished video
white_at() { # the first white picture, in milliseconds
  ffmpeg -v error -i "$1" -vf scale=1:1,format=gray -f rawvideo - | od -An -v -tu1 |
    awk '{for (i = 1; i <= NF; i++) {if ($i > 225 && !f) f = n + 1; n++}} END {if (f) print (f - 1) * 1000 / 24}'
}
click_at() { # the first loud sample on the left, in milliseconds from the start of the video
  ffmpeg -v error -i "$1" -af "aresample=48000:async=1:first_pts=0,pan=mono|c0=${2:-c0}" -f s16le - | od -An -v -td2 |
    awk '{for (i = 1; i <= NF; i++) {if (($i > 12000 || $i < -12000) && !f) f = n + 1; n++}} END {if (f) print (f - 1) / 48}'
}
right_is_quiet() { [ -z "$(click_at "$1" c1)" ]; }
heard() { # how long, in milliseconds
  ffmpeg -v error -i "$1" -ac 1 -f s16le - | wc -c | awk '{print $1 / 96}'
}

# ---- wrong use
workspace wrong 2 "" 160x90
for bad in 10 MB 10GB 10MBit -5MB 1.MB .5MB 0MB "10 MB" 1234567MB; do
  wrong "--fit must be a size such as 10MB, 9.5MB or 8MiB, not \"$bad\"" render --fit "$bad"
done
wrong "--fit needs a value" render --fit
wrong "--fit must be" gif --fit small
for bad in 4 51 x 12.5; do wrong "--fps must be a whole number from 5 to 50" gif --fps $bad; done
wrong "no option --fps" render --fps 25
wrong "no option --fit" still 1 --fit 1MB
wrong "no option --fit" sound --fit 1MB
wrong "is no shot" gif x
wrong "is no shot" sound 3-2
wrong "too many" sound 1 2
wrong "--size must be" gif --size 13
"$REPO/bin/onda" shots > /dev/null 2>&1
wrong "no shot 4. This film has shots 1 to 3" sound 4
wrong "this film has no sound" sound
run "help" 0 help; out "onda gif"; out "onda sound"; out "--fit L"

chip=
"$REPO/bin/onda" still 0 --engine metal 2>&1 | grep -q "the C engine draws it" || chip=metal
[ $chip ] || echo "skipped: the same with the graphics chip, there is none"
rm out/still*

# ---- a film without sound
run "a silent film" 0 render --engine c
silent=out/wrong-160x90.mp4
check "it has no sound" is "$(probe $silent a stream=codec_name)" ""
if [ "$BASE" ]; then
  new=$(digest $silent); rm -r out .onda
  "$BASE/bin/onda" render > /dev/null 2>&1
  check "the same bytes as from $BASE" is "$new" "$(digest $silent)"
else
  echo "skipped: the comparison with an older Onda needs --base"
fi

# ---- files that fit
workspace noise 1 "" 640x360
fits() { # LIMIT BYTES ENGINE
  local file=out/noise-640x360-$1.mp4 size
  run "--fit $1, $3" 0 render --fit $1 --engine $3; out "done: $file ("
  size=$(bytes $file)
  check "$1, $3: $size bytes" test "$size" -le $2 -a "$size" -gt $(($2 * 3 / 4))
  check "$1, $3: 48 pictures of a phone's kind" is \
    "$(ffprobe -v error -count_frames -show_entries stream=codec_name,profile,pix_fmt,nb_read_frames -of csv=p=0 $file)" \
    "h264,High,yuv420p,48"
  check "$1, $3: can play before all is loaded" test "$(place_of $file moov)" -lt "$(place_of $file mdat)"
}
fits 0.5MB 500000 c
fits 0.15MiB 157286 c
check "a second limit draws nothing again" grep -q "1 already done" "$TMP/out"
fits 0.06MB 60000 c
few=$(probe out/noise-640x360-0.06MB.mp4 v stream=height)
check "few bits, a smaller picture ($few high)" test "$few" -lt 360 -a "$few" -ge 144
echo old > out/noise-640x360-900MB.mp4
run "what fits as it is" 0 render --fit 900MB --engine c; out "it fits 900MB as it is ("
check "needs no second file, nor an old one" is "$(ls out | grep 900)" ""
mkdir "$TMP/double" # an ffmpeg that makes the first second pass twice as large as asked for
cat > "$TMP/double/ffmpeg" <<'E'
#!/bin/bash
case "$*" in *"-pass 2"*)
  echo again >> "$TMP_OF_TEST/passes"
  [ $(wc -l < "$TMP_OF_TEST/passes") = 1 ] && for ((i = 1; i < $#; i++)); do
    [ "${!i}" = -b:v ] && n=$((i + 1)) && set -- "${@:1:i}" $((${!n} * 2)) "${@:i+2}"
  done
esac
E
echo "exec \"$(command -v ffmpeg)\" \"\$@\"" >> "$TMP/double/ffmpeg"; chmod +x "$TMP/double/ffmpeg"
export TMP_OF_TEST=$TMP
PATH=$TMP/double:$PATH run "a pass that gets too large" 0 render --fit 0.2MB --engine c
size=$(bytes out/noise-640x360-0.2MB.mp4)
check "is made again until it fits: $size bytes" test "$size" -le 200000 -a "$(wc -l < "$TMP/passes")" -ge 2
run "what cannot fit" 1 render --fit 0.002MB --engine c; err "cannot be as small as 0.002MB"
check "leaves nothing" is "$(ls out | grep 0.002; ls .onda/log | grep fit)" ""

# ---- loops
gif_facts() { # FILE: pictures, whether it repeats for ever
  local n
  n=$(ffprobe -v error -count_frames -show_entries stream=nb_read_frames -of csv=p=0 "$1")
  od -An -v -tx1 -N 2000 "$1" | tr -d ' \n' | grep -q 4e45545343415045322e300301000000 && echo "$n for ever" || echo "$n"
}
workspace loop 0 "" 640x360
for e in c $chip; do
  run "a whole round, $e" 0 gif 1 --engine $e; out "it repeats without a seam"; out "done: out/loop-shot01.gif"
  check "50 pictures, $e" is "$(gif_facts out/loop-shot01.gif)" "50 for ever"
  check "its size, $e" is "$(probe out/loop-shot01.gif v stream=width,height)" 480,270
  check "4 hundredths each, $e" is "$(probe out/loop-shot01.gif v packet=duration_time | sort -u)" 0.040000
  run "half a round, $e" 0 gif 2 --engine $e; err "what would follow the last picture is not the first one"
  check "the file is there, $e" is "$(gif_facts out/loop-shot02.gif)" "50 for ever"
  check "it does not say both, $e" is "$(grep -c seam "$TMP/out")" 0
  run "a round on twos that ends within a hold, $e" 0 gif 3 --fps 15 --size 320x180 --engine $e
  out "it repeats without a seam"
  check "30 pictures, $e" is "$(gif_facts out/loop-320x180-shot03.gif)" "30 for ever"
done
run "the last picture is the first" 0 gif 4 --engine c; err "stands still for a moment"; err "not one picture less"
run "a small thing jumps" 0 gif 5 --engine c; err "one sees where"
run "a flash at the seam" 0 gif 6 --engine c; err "one sees where"
run "chance in a loop" 0 gif 7 --engine c; out "without a seam"
run "no picture at the end" 0 gif 8 --engine c; out "done: "; err "could not be checked: the film"; err "camera()"
check "its GIF is there" is "$(gif_facts out/loop-shot08.gif)" "50 for ever"
run "nothing moves" 0 gif 9 --engine c; out "without a seam"
check "no complaint about that" test ! -s "$TMP/err"
run "one picture" 0 gif 10 --engine c
check "it is there" is "$(ffprobe -v error -count_frames -show_entries stream=nb_read_frames -of csv=p=0 out/loop-shot10.gif)" 1
check "nothing is said of a seam" test -z "$(grep 'seam\|begins again' "$TMP/out" "$TMP/err")"
run "one drawing" 0 gif 11 --engine c
check "nor of one that stays" test -z "$(grep 'seam\|begins again' "$TMP/out" "$TMP/err")"
run "two shots, the first begins what the second does not end" 0 gif 1-2 --engine c; err "one sees where"
run "a GIF that fits" 0 gif 1 --fit 0.6MB --engine c
check "it does" test "$(bytes out/loop-shot01-0.6MB.gif)" -le 600000 -a "$(bytes out/loop-shot01.gif)" -gt 600000
check "and has all it needs" is "$(gif_facts out/loop-shot01-0.6MB.gif)" "50 for ever"
run "a small GIF" 0 gif 1 --fit 0.2MB --engine c; out "every second picture"
check "is small" test "$(bytes out/loop-shot01-0.2MB.gif)" -le 200000
check "and as long" is "$(probe out/loop-shot01-0.2MB.gif v packet=duration_time | awk '{s += $1} END {print NR, s}')" "25 2"
run "a GIF that cannot fit" 1 gif 1 --fit 0.001MB --engine c; err "cannot be a GIF as small as 0.001MB"
least=$(sed -n 's/.*the least was \(0\.[0-9][0-9][0-9]MB\)\. Take.*/\1/p' "$TMP/err")
run "the least that it names ($least)" 0 gif 1 --fit "$least" --engine c
check "nothing is left behind" is "$(find . -name '*.part*')" ""

# ---- sound: 1.02 s are 24 pictures, so the second shot begins at 1 s, and it all happens at 1.5
workspace click 2 1 160x90
for e in c $chip; do
  run "with sound, $e" 0 render --engine $e; out ", with sound"
  film=out/click-160x90.mp4
  check "white at 1.5 s, $e" is "$(white_at $film)" 1500
  check "the click with it, $e" near "$(click_at $film)" 1500 3
  check "only on the left, $e" right_is_quiet $film
  check "both 3 s long, $e" is "$(ffprobe -v error -show_entries stream=codec_name,start_time,duration -of csv=p=0 $film | tr '\n' ' ')" \
    "h264,0.000000,3.000000 aac,0.000000,3.000000 "
  check "heard for 3 s, $e" near "$(heard $film)" 3000 22
  run "a cut, $e" 0 render 2-3 --engine $e
  check "white in it, $e" is "$(white_at out/click-160x90-shots02-03.mp4)" 500
  check "the click with it, $e" near "$(click_at out/click-160x90-shots02-03.mp4)" 500 3
  run "a still, $e" 0 still 1.6 --engine $e
  check "the chip is not refused, $e" is "$(cat "$TMP/err")" ""
done
run "with sound and a limit" 0 render --fit 0.05MB --engine c
file=out/click-160x90-0.05MB.mp4
[ "$(bytes out/click-160x90.mp4)" -gt 50000 ] && pass || flunk "the film is too small for this test"
check "the limit counts the sound" test "$(bytes $file)" -le 50000
check "the click is still in its place" near "$(click_at $file)" "$(white_at $file)" 3
run "little room" 0 render --fit 0.03MB --engine c
check "one channel, at most a third for it" is "$(probe out/click-160x90-0.03MB.mp4 a stream=channels)" 1
near=$(probe out/click-160x90-0.03MB.mp4 a stream=bit_rate)
check "its rate: $near" test "$near" -lt 32000
run "the sound alone" 0 sound; out "0:03.000 long, loudness -"; out "true peak -"; out "done: out/click.wav"
check "24 bits" is "$(ffprobe -v error -show_entries stream=codec_name,sample_rate,channels,duration_ts -of csv=p=0 out/click.wav)" \
  "pcm_s24le,48000,2,144000"
check "no complaint" test ! -s "$TMP/err"
check "one wav is kept for each engine" is "$(ls .onda/sound/*.wav | wc -l | tr -d ' ')" "$([ $chip ] && echo 2 || echo 1)"
run "one shot of it" 0 sound 2; out "0:01.000 long"; out "done: out/click-shot02.wav"
check "the click in it" near "$(click_at out/click-shot02.wav)" 500 .1
check "only on the left" right_is_quiet out/click-shot02.wav
cp out/click-shot02.wav shot.wav; run "a stretch of it" 0 sound 0:01-0:02; out "done: out/click-0001.00-0002.00.wav"
check "it is that shot" cmp -s shot.wav out/click-0001.00-0002.00.wav
run "a stretch with sound" 0 render 0:01-0:02 --engine c; check "its sound" is "$(probe out/click-160x90-0001.00-0002.00.mp4 a stream=codec_name)" aac
run "a silent shot of it" 0 sound 1; out "LUFS"
sed 's/{1.02f, still_life, "still"}/{2, still_life, "still"}/' film.c > f && mv f film.c
run "a longer first shot" 0 sound
check "moves the click" near "$(click_at out/click.wav)" 2500 .1
check "the old wav is gone" is "$(ls .onda/sound/c-*.wav | wc -l | tr -d ' ')" 1

faulty() { rm -rf .onda/sound; export ONDA_TEST=$1; } # its sound is made once more, with this fault
faulty values
run "a sound that cannot be" 0 sound
err "values of the sound that are no numbers: 1, the first at 0:03.000"
err "values of the sound beyond 1: 2, the first at 0:03.001, the largest 1.50"
unset ONDA_TEST
run "it says so each time" 0 sound 1; err "that are no numbers"
rm -rf .onda/pieces
faulty "crash in it"
run "a sound that crashes" 1 render --engine c; err "the sound failed: the film was stopped by signal"
check "nothing is drawn or left" is "$(find . -name '*.part*'; cat "$TMP/out")" ""
faulty "past its end"
run "a sound that writes too far" 0 sound; err "the sound writes 700 samples past its end"
faulty "before it"
run "a sound that writes too early" 0 sound; err "the sound writes 3 samples before its beginning"
faulty "exit in it"
run "a sound function that calls exit(0)" 1 sound; err "the sound failed: the film ended by itself"
err "out/click.wav is still the old one, made $(date +%Y-)"
run "a stretch of it that was never made" 1 sound 0:00.5-0:01; check "there was none" is "$(grep "still the old one" "$TMP/err")" ""
unset ONDA_TEST
run "well again" 0 sound
wav=$(ls .onda/sound/c-*.wav); head -c 5000 "$wav" > f; mv f "$wav"
run "a wav cut short" 0 sound; err "the finished sound is damaged"; out "0:04.000 long"

# ---- many pieces: their lengths are no whole milliseconds, and must not add up
workspace many 4 1 160x90
as_usual() { sed 's/^quality.*/quality = normal/' onda.conf > f && mv f onda.conf; }
as_usual # as films are rendered; the faults looked for here need B-pictures and something that moves
pts() { ffprobe -v error -select_streams v -show_entries packet=pts_time -of csv=p=0 "$1" | sort -n; }
for fps in 30 60 24; do
  echo "fps = $fps" > f; grep -v fps onda.conf >> f; mv f onda.conf
  run "many pieces at $fps" 0 render --engine c
  file=out/many-160x90.mp4
  check "no picture is late at $fps" is "$(pts $file | awk -v fps=$fps '{d = $1 - (NR - 1) / fps; if (d > 2e-6 || d < -2e-6) n++} END {print NR, n + 0}')" \
    "$((fps == 24 ? 178 : fps * 74 / 10)) 0"
  white=$(ffmpeg -v error -i $file -vf scale=1:1,format=gray -f rawvideo - | od -An -v -tu1 |
    awk -v fps=$fps '{for (i = 1; i <= NF; i++) {if ($i > 225 && !f) f = n + 1; n++}} END {print (f - 1) * 1000 / fps}')
  check "the click with the white picture at $fps" near "$(click_at $file)" "$white" 3
  run "a cut at $fps" 0 sound 2
  check "the click in it at $fps" near "$(click_at out/many-shot02.wav)" 500 .1
  [ $fps = 60 ] || continue
  run "a limit at 60" 0 render --fit 0.08MB --engine c
  check "loses no picture" is "$(pts out/many-160x90-0.08MB.mp4 | awk '{d = $1 - (NR - 1) / 60; if (d > 1e-4 || d < -1e-4) n++} END {print NR, n + 0}')" "444 0"
done
if [ "$BASE" ]; then # the same packets as before; only when they are shown is now exact
  grep -v '^#define SOUND' film.c > f && mv f film.c
  packets() { ffmpeg -v error -i "$1" -c copy -f framemd5 - | grep -v '^#' | awk -F, '{print $5, $6}'; }
  onda_with() { "$1/bin/onda" render > /dev/null 2>&1 && packets out/many-160x90.mp4; pts out/many-160x90.mp4 > "$2"; }
  old=$(onda_with "$BASE" old); rm -r out .onda; new=$(onda_with "$REPO" new)
  check "a silent film of many pieces: the same packets" is "$(cksum <<< "$new")" "$(cksum <<< "$old")"
  check "moved by less than a millisecond for each piece" is \
    "$(paste old new | awk '{d = $1 - $2; if (d > .006 || d < -.006) n++} END {print NR, n + 0}')" "178 0"
fi

# ---- shots of one and two pictures: the next one's decoding times begin before theirs end
workspace short 5 "" 160x90
as_usual
sed 's/^quality.*/&\nfps = 25/' onda.conf > f && mv f onda.conf
for how in x264 $([ "$(uname)" = Darwin ] && echo hevc); do
  run "shots of one picture, $how" 0 render --engine c --encoder $how
  check "all pictures are there" is "$(pts out/short-160x90.mp4 | awk '{d = $1 - (NR - 1) / 25; if (d > 1e-4 || d < -1e-4) n++} END {print NR, n + 0}')" "80 0"
  check "and can be read" test -z "$(ffmpeg -v error -i out/short-160x90.mp4 -f null - 2>&1)"
  rm out/short-160x90.mp4
done
run "a GIF of them" 0 gif --engine c; out "done: "

# ---- films that print, end early or hold long; pieces and disks with a fault
counted() { ffprobe -v error -count_frames -select_streams v -show_entries stream=nb_read_frames -of csv=p=0 "$1"; }
workspace talking 3 "" 160x90
run "a name of two lines, holds" 0 shots; out "   3  0:03.00  0:04.00     1.00  by fives"; out "long hold"
for e in c $chip; do
  ONDA_TEST=talk run "a film that prints, $e" 0 render --engine $e
  told=$(ffmpeg -v error -i out/talking-160x90.mp4 -f md5 -); rm -r .onda/pieces
  run "the same, silent, $e" 0 render --engine $e
  check "the same pictures, $e" is "$told" "$(ffmpeg -v error -i out/talking-160x90.mp4 -f md5 -)"
  check "all of them, $e" is "$(counted out/talking-160x90.mp4)" 96
done
ONDA_TEST=talk run "a still of a film that prints" 0 still 0; check "is a picture" is "$(probe out/still-0000.00.png v stream=width,height)" 160,90
program=$(ls .onda/build/c-*/film)
check "five is a hold that does not go into 24" is "$("$program" 160 90 4 -n 24 2> /dev/null | cut -f3 | tr '\n' ' ')" "24 24/60 24/5 "
ONDA_TEST=talk "$program" 160 90 4 0 1 24 2> "$TMP/err" | wc -c | tr -d ' ' > "$TMP/out"
check "only the picture is on standard output" is "$(cat "$TMP/out")" 43200
check "what the film prints is on standard error" grep -q "^picture 0" "$TMP/err"

piece() { ls .onda/pieces/160x90-draft-pass4/0$1-*.mp4; }
run "whole" 0 render --engine c; good=$(digest out/talking-160x90.mp4)
for shot in 1 3; do # the first piece, and one after it
  head -c 900 "$(piece $shot)" > f; mv f "$(piece $shot)"
  run "a piece cut short, $shot" 0 render --engine c
  err "a finished piece of shot $shot"; out "2 already done"; out "done:"
  check "the video is whole again, $shot" is "$(digest out/talking-160x90.mp4)" "$good"
done
for rest in 'xx' '\000\000\000\000\000\000\000\014' '\377\377\377\377\377\377\377\377'; do
  printf "\000\000\000\001mdat$rest" > "$(piece 2)" # only the head of a long box
  run "a piece that is a head, $rest" 0 render --engine c
  err "a finished piece of shot 2"; out "2 already done"; out "done:"
  check "the video is whole again, $rest" is "$(digest out/talking-160x90.mp4)" "$good"
done
size=$(bytes "$(piece 2)")
at=$(($(place_of "$(piece 2)" mdat) + 40)) # as long as before, but the pictures are overwritten
dd if=/dev/zero of="$(piece 2)" bs=1 seek=$at count=$(($(place_of "$(piece 2)" moov) - at - 4)) conv=notrunc 2> /dev/null
check "still as long" is "$(bytes "$(piece 2)")" "$size"
run "a piece with rubbish in it" 0 render --engine c; err "Looking for the one with a fault"; out "2 already done"
check "the video is whole again" is "$(digest out/talking-160x90.mp4)" "$good"

rm out/*; rm -r .onda/pieces
ONDA_TEST=exit run "a film that calls exit(0)" 1 render --engine c; err "the film ended by itself after 10 of 24 pictures"
check "gives no video" is "$(ls out)" ""
ONDA_TEST=exit run "and no still" 1 still 3.45 --engine c; err "ended by itself before the picture"
chmod 555 out
if [ -w out ]; then echo "skipped: a folder out/ that cannot be written, root can"; else
  run "out/ cannot be written" 1 render --engine c; err "cannot write into out"
  check "nothing was drawn for it" test ! -s "$TMP/out"
fi
chmod 755 out

mkdir "$TMP/fake" # an ffmpeg that ends as ffmpeg does when a file cannot be written
printf '#!/bin/sh\ncase "$*" in *-version*) ;; *pipe*|*" - "*) exit $CODE;; esac\nexec "%s" "$@"\n' "$(command -v ffmpeg)" > "$TMP/fake/ffmpeg"
chmod +x "$TMP/fake/ffmpeg"
rm -rf .onda/pieces
CODE=228 PATH=$TMP/fake:$PATH run "a full disk" 1 render --engine c; err "ffmpeg found the disk full"
run "all pieces" 0 render --engine c
rm -r out
kept=$(find .onda/pieces -name '*.mp4' | sort)
sed 's/\*pipe\*|\*" - "\*/*concat*/' "$TMP/fake/ffmpeg" > f && cat f > "$TMP/fake/ffmpeg" && rm f
CODE=228 PATH=$TMP/fake:$PATH run "a disk that fills while joining" 1 render --engine c
err "the disk is full"; err "finished and kept"
check "no piece is searched for a fault" test -z "$(grep 'Looking for\|delete .onda' "$TMP/err")"
check "every piece is kept" is "$(find .onda/pieces -name '*.mp4' | sort)" "$kept"
run "with room again" 0 render --engine c; out "3 already done"
rm -r out
mkdir "$TMP/loses"
cat > "$TMP/loses/ffmpeg" <<E # joins without a complaint, but only the first pictures
#!/bin/bash
case "\$*" in *concat*) set -- "\${@:1:\$#-1}" -frames:v 40 "\${@: -1}";; esac
exec "$(command -v ffmpeg)" "\$@"
E
chmod +x "$TMP/loses/ffmpeg"
PATH=$TMP/loses:$PATH run "a join that loses pictures" 1 render --engine c; err "40 of 96 pictures are in the video"
check "gives no video" is "$(ls out)" ""
sed 's/\*concat\*/*pipe*|*" - "*/' "$TMP/fake/ffmpeg" > f && cat f > "$TMP/fake/ffmpeg" && rm f
rm -rf .onda/pieces
CODE=243 PATH=$TMP/fake:$PATH run "a forbidden file" 1 render --engine c; err "ffmpeg may not write there"

cat > "$TMP/fake/ffmpeg" <<E # says that it is at the long work, and waits there for a word
#!/bin/bash
case "\$*" in *paletteuse*|*"-pass 1"*)
  : > "$TMP/busy"
  for ((i = 0; i < 400; i++)); do [ ! -e "$TMP/go" ] || break; sleep .05; done;;
esac
exec "$(command -v ffmpeg)" "\$@"
E
until_so() { local i; for ((i = 0; i < 600; i++)); do "$@" && return; sleep .05; done; }
for what in "gif 1:making the GIF" "render 1 --fit 0.005MB:making the smaller file"; do # as after 30 seconds
  rm -f "$TMP/busy" "$TMP/go"
  PATH=$TMP/fake:$PATH "$REPO/bin/onda" ${what%%:*} --engine c > "$TMP/out" 2> "$TMP/err" & bg=$!
  until_so test -e "$TMP/busy"; kill -ALRM $bg
  until_so grep -q "^${what#*:} for" "$TMP/out"; : > "$TMP/go"; wait $bg
  check "${what#*:} ends well" [ $? = 0 ]
  check "a sign of life while ${what#*:}" grep -qE "^${what#*:} for 0:0[0-9]" "$TMP/out"
done

echo "video: $GOOD passed, $BAD failed, $((SECONDS - STARTED)) s"
[ $BAD = 0 ]
