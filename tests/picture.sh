#!/bin/bash
# Tests onda add PICTURE from the file to the pixels: ffmpeg makes pictures of which is known what is where, they
# stand before a white wall, and stills are asked for the colours there. The words are tested in tests/cli.sh.
#
#   tests/picture.sh
#
# With the C engine and, on a Mac, with the graphics chip. What onda add writes is also tried by tests/library.sh.
# Needs bin/onda (run make) and ffmpeg. Works in a temporary folder under build/.
# Exit status: 0 all tests passed; 1 some failed; 2 the tests could not run.
set -u
unset ONDA_TEST ONDA_HOME ONDA_CALLS CDPATH
HERE=$(cd "$(dirname "$0")" && pwd) || exit 2
REPO=$(dirname "$HERE") ONDA=$(dirname "$HERE")/bin/onda
[ -x "$ONDA" ] || { echo "picture: there is no bin/onda. Run make" >&2; exit 2; }
command -v ffmpeg > /dev/null || { echo "picture: needs ffmpeg" >&2; exit 2; }
. "$HERE/chip.sh"
mkdir -p "$REPO/build"
TMP=$(mktemp -d "$REPO/build/picture.XXXXXX") || exit 2
trap 'rm -rf "$TMP"' EXIT
STARTED=$SECONDS GOOD=0 BAD=0
pass() { GOOD=$((GOOD + 1)); }
flunk() { BAD=$((BAD + 1)); echo "FAILED: $1"; }
check() { # WHAT COMMAND...
  local what=$1; shift
  if "$@" > "$TMP/said" 2>&1; then pass; else flunk "$what"; sed 's/^/    /' "$TMP/said" | head -20; fi
}
no() { ! "$@"; }

# ---- the pictures
make_picture() { # FILE WIDTHxHEIGHT PAPER X:Y:W:H:COLOUR...: boxes on paper; a box of none@0 is a hole
  local file=$1 size=$2 paper=$3 boxes=format=rgba box; shift 3
  for box; do
    IFS=: read -r x y w h colour <<< "$box"
    boxes="$boxes,drawbox=$x:$y:$w:$h:$colour:fill:replace=1"
  done
  ffmpeg -v error -y -f lavfi -i "color=$paper:s=$size,$boxes" -frames:v 1 "$file" || exit 2
}
RED=0xDC3228 GREEN=0x28B446 BLUE=0x3246DC YELLOW=0xEBD232 PURPLE=0x9632AA
cd "$TMP" || exit 2
# a frame, red to the left, green to the right, purple below; in its hole a blue island; to the right a yellow one
make_picture flag.png 400x300 black@0 40:40:110:220:$RED 150:40:110:220:$GREEN 40:220:220:40:$PURPLE \
  110:110:80:80:black@0 135:135:30:30:$BLUE 300:40:60:60:$YELLOW
make_picture paper.jpg 400x300 white 40:40:320:220:$BLUE 150:100:100:100:white
make_picture dots.png 4x4 black@0 0:0:1:1:$RED 2:0:1:1:$RED 1:1:1:1:$BLUE 3:1:1:1:$BLUE \
  0:2:1:1:$RED 2:2:1:1:$RED 1:3:1:1:$BLUE 3:3:1:1:$BLUE
BOARD=                                             # ten by ten fields that touch only at their corners
for i in 0 1 2 3 4 5 6 7 8 9; do for k in 0 2 4 6 8; do BOARD="$BOARD $((30 * (k + i % 2))):$((30 * i)):30:30:$RED"; done; done
make_picture board.png 300x300 black@0 $BOARD
# three pictures: red to the left for .3 s, green in the middle for .5 s, blue to the right for .2 s
ffmpeg -v error -y -f lavfi -i "color=black@0:s=300x100:r=10:d=1,format=rgba,\
drawbox=0:0:100:100:$RED:fill:replace=1:enable='lt(n,3)',\
drawbox=100:0:100:100:$GREEN:fill:replace=1:enable='between(n,3,7)',\
drawbox=200:0:100:100:$BLUE:fill:replace=1:enable='gt(n,7)',\
select='eq(n,0)+eq(n,3)+eq(n,8)',split[a][b];[a]palettegen=reserve_transparent=1[p];[b][p]paletteuse" \
  -fps_mode passthrough -final_delay 20 walk.gif || exit 2

# ---- the film: 1 m of a picture 3.2 m wide is 127.6 points of the still, its foot 140 points below the middle
"$ONDA" new workspace -n film > /dev/null && cd film || exit 2
printf 'title = Pictures\nsize = 640x360\nfps = 24\nengine = c\n' > onda.conf
cat > film.onda <<'E2'
film "Pictures" { }
ink wall
look day {
  wall 1 1 1 | 1 1 1 | 0 0 0
  sky .34 .72 .94 | .34 .72 .94 | .28 .66 .93 | .24 .62 .93 | .20 .58 .92 | .16 .53 .91 | .10 .42 .86
  sun 1 .97 .80; haze .60 .74 .97; under 1 1 1
}
look night {
  wall .3 .3 .5 | .3 .3 .5 | 0 0 0
  sky .30 .40 .76 | .23 .32 .70 | .17 .25 .62 | .12 .18 .54 | .09 .13 .46 | .06 .09 .38 | .04 .06 .30
  sun 1 .96 .84; haze .22 .30 .66; under .12 .34 .62
}
material Wall 1 { ink = wall; gap = 0 }
world { box((0, 1.1, 2.1), (9, 9, .1), Wall()) }
mood front() { sun = (0, 1, -1); shadow_size = 8; camera = Camera(from: (0, 1.1, -8), to: (0, 1.1, 0), angle: 20°) }
shot "Flag" 1s { use front(); look = day; world { flag((0, 0, 0), size: 2.2) } }
shot "By night" 1s { use front(); look = night; world { flag((0, 0, 0), size: 2.2) } }
shot "Paper" 1s { use front(); look = day; world { paper((0, 0, 0), size: 2.2) } }
shot "Dots" 1s { use front(); look = day; world { dots((0, 0, 0), size: 2.2) } }
shot "Board" 1s { use front(); look = day; world { board((0, 0, 0), size: 2.2) } }
shot "Walk" 3s { use front(); look = day; world { walk((0, 1, 0), size: .8); walk((0, 0, 0), size: .4, time: t + .3) } }
E2
"$ONDA" add ../flag.png ../dots.png ../board.png ../walk.gif > "$TMP/added" 2>&1 && "$ONDA" add ../paper.jpg --cut >> "$TMP/added" 2>&1 ||
  { cat "$TMP/added"; exit 2; }
said() { check "onda add says: $1" grep -qF -- "$1" "$TMP/added"; }
said "flag.png: 400x300 points, 3 pieces with one hole"
said "walk.gif: 300x100 points, 3 pictures in 1 s"
said "paper.jpg: 400x300 points, one piece"
printf 'use flag\nuse dots\nuse board\nuse walk\nuse paper\n' >> film.onda
rm ../*.png ../*.jpg ../*.gif                      # the film does not need them any more
check "onda check" "$ONDA" check

still() { # TIME NAME
  check "a still at $1, $ENGINE" "$ONDA" still "$1" --engine $ENGINE
  ffmpeg -v error -y -i "out/still-000$1.png" -f rawvideo -pix_fmt rgb24 "$TMP/$2"
}
colour() { # X Y: the mean of 7 x 7 points round a place in the last still, "r g b"
  perl -e 'my ($file, $x, $y) = @ARGV; open my $in, "<:raw", $file or die; local $/; my $all = <$in>; my @sum;
    for my $j ($y - 3 .. $y + 3) { for my $i ($x - 3 .. $x + 3) {
      my @c = unpack "C3", substr $all, 3 * ($j * 640 + $i), 3; $sum[$_] += $c[$_] / 49 for 0 .. 2 } }
    printf "%d %d %d\n", @sum' "$TMP/$NOW" "$1" "$2"
}
name_of() { # R G B: the nearest of the colours here
  perl -e 'my %c = (red => [220, 50, 40], green => [40, 180, 70], blue => [50, 70, 220], yellow => [235, 210, 50],
      purple => [150, 50, 170], white => [250, 250, 250], black => [0, 0, 0]); my ($best, $least) = ("", 1e9);
    for my $n (sort keys %c) { my $d = 0; $d += ($ARGV[$_] - $c{$n}[$_]) ** 2 for 0 .. 2;
      ($best, $least) = ($n, $d) if $d < $least } print $best' $1 $2 $3
}
at() { # WHAT X Y COLOUR: X, Y in points of the first pictures, 400 x 300
  local x=$((320 + ($2 - 200) * 1276 / 1000)) y=$((180 + ($3 - 150) * 1276 / 1000)) c
  c=$(colour $x $y)
  if [ "$(name_of $c)" = "$4" ]; then pass; else flunk "$1 at $2,$3 ($ENGINE): $c, not $4"; fi
}
light() { perl -e 'local $/; my $s = 0; $s += $_ for unpack "C*", <STDIN>; print $s' < "$TMP/$1"; }

pictures() {
  NOW=flag; still 0.50 flag
  at "the left" 75 130 red; at "the right" 225 130 green; at "below" 150 240 purple; at "the second island" 330 70 yellow
  at "the island in the hole" 150 150 blue; at "through the hole" 122 122 white; at "through it, below" 178 178 white
  at "beside it" 20 150 white; at "between the pieces" 280 70 white; at "under the island" 330 150 white
  # the sun stands 45 degrees high before it, the wall 2 m behind: the shadow lies 2 m lower there
  at "its shadow" 80 290 black; at "the hole in its shadow" 160 287 white
  still 1.50 dark
  check "by night it is darker, $ENGINE" test $((2 * $(light dark))) -lt $(light flag)
  NOW=paper; still 2.50 paper
  at "the drawing on paper" 80 150 blue; at "the paper is gone" 20 150 white; at "what the drawing encloses stays" 200 150 white
  NOW=dots; still 3.50 dots                       # points that touch at their corners; 4 of them are 220 of 400 wide
  at "the first dot" 117 67 red; at "beside it" 172 67 white; at "the one under that" 172 122 blue
  at "the last" 283 233 blue; at "beside that the shadow of the first row" 228 233 black
  NOW=board; still 4.50 board                     # 281 points high; its holes stand in lines, level and slanting
  local i k filled=0 empty=0
  for i in 0 1 2 3 4 5 6 7 8 9; do for k in 0 1 2 3 4 5 6 7 8 9; do
    if [ "$(name_of $(colour $((320 + (k * 30 - 135) * 935 / 1000)) $((320 - (285 - i * 30) * 935 / 1000))))" = red ]; then
      [ $(((i + k) % 2)) = 0 ] || filled=$((filled + 1))
    elif [ $(((i + k) % 2)) = 0 ]; then empty=$((empty + 1)); fi
  done; done
  check "no hole of the board is filled, $ENGINE" test $filled = 0
  check "no field of it is missing, $ENGINE" test $empty = 0
  NOW=walk; still 5.10 walk
  # .8 m high and 2.4 m wide, its foot 1 m up: its thirds stand at 120, 200 and 280, 120 down; the small one's at 220
  at "at first to the left" 120 120 red; at "nothing in the middle" 200 120 white; at "the small one is ahead" 200 240 green
  /bin/cp "$TMP/walk" "$TMP/first"
  still 5.50 walk; at "then in the middle" 200 120 green; at "no more to the left" 120 120 white
  check "it moves, $ENGINE" no cmp -s "$TMP/walk" "$TMP/first"
  still 5.90 walk; at "then to the right" 280 120 blue
  still 6.10 walk; check "a second later it is the same, $ENGINE" cmp "$TMP/walk" "$TMP/first"
}
ENGINE=c; pictures
NO_CHIP=$(chip_missing)
[ -n "$NO_CHIP" ] || { ENGINE=metal; "$ONDA" still 0.50 --engine metal > "$TMP/chip" 2>&1
  grep -q "cannot draw" "$TMP/chip" && NO_CHIP=$(cat "$TMP/chip")
  case $NO_CHIP in '' | *"no graphics chip"* | *"must be an Apple M1"* | *"needs macOS 15"*) ;;
    *) flunk "the graphics chip cannot draw them: $NO_CHIP";; esac; }
if [ -z "$NO_CHIP" ]; then pictures; else echo "skipped: the graphics chip, $NO_CHIP"; fi

# ---- what tests/library.sh asks of every library
mkdir "$TMP/library" && /bin/cp -R library/flag library/walk "$TMP/library/" && rm "$TMP"/library/*/.added
check "tests/library.sh" /bin/bash "$HERE/library.sh" --in "$TMP/library"

echo "picture: $GOOD checks passed, $BAD failed, $((SECONDS - STARTED)) s"
[ $BAD = 0 ] && echo PASSED || { echo FAILED; exit 1; }
