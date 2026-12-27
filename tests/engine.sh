#!/bin/bash
# Tests the engine with small films (tests/films/) that the comparison with the train film cannot
# replace: lights, lenses, sizes and mistakes that film does not have. Looks at the raw pixels.
#
#   tests/engine.sh [--chip] [ENGINE_FOLDER]     engine/ by default
#
# --chip draws with the graphics chip, by the program onda builds for it (release flags). The
# sanitizers are left out there, as they only look at C.
# Exit status: 0 all checks passed, or --chip and there is no graphics chip; 1 some failed; 2 the
# tests could not run.
set -u
HERE=$(cd "$(dirname "$0")" && pwd) || exit 2
REPO=$(dirname "$HERE")
CHIP=
[ "${1:-}" != --chip ] || { CHIP=-chip; shift; }
ENGINE=${1:-$REPO/engine}
[ -f "$ENGINE/onda.h" ] || { echo "engine: there is no engine in $ENGINE" >&2; exit 2; }
ENGINE=$(cd "$ENGINE" && pwd) || exit 2
if [ $CHIP ]; then
  . "$HERE/chip.sh"
  why=$(chip_missing)
  [ -z "$why" ] || { echo "engine: skipped, $why"; exit 0; }
fi
mkdir -p "$REPO/build"
TMP=$(mktemp -d "$REPO/build/engine.XXXXXX") || exit 2
trap 'rm -rf "$TMP"' EXIT
STARTED=$SECONDS
W=320 H=180

# ---- building ----
SAFE="-O1 -g -fsanitize=address,undefined,float-cast-overflow -fno-sanitize-recover=undefined,float-cast-overflow"
objects() { # NAME FLAGS...
  local name=$1 file jobs=; shift
  mkdir "$TMP/$name"
  for file in "$ENGINE"/*.c; do
    cc -std=gnu11 "$@" ${ENGINE_FLAGS[@]+"${ENGINE_FLAGS[@]}"} -c "$file" -o "$TMP/$name/$(basename "$file" .c).o" & jobs="$jobs $!"
    [ $(($(wc -w <<< "$jobs") % 4)) = 0 ] && { wait $jobs || return 1; jobs=; }
  done
  [ -z "$jobs" ] || wait $jobs
}
film() { # NAME SOURCE FLAGS...
  local name=$1 source=$2; shift 2
  [ -z "$CHIP" ] || { chip_case "$name" "$source" "$@"; return; }
  cc -std=gnu11 -Wall -I "$ENGINE" "$@" "$HERE/films/$source.c" -o "$TMP/$name" -lm
}
chip_case() { # NAME SOURCE FLAGS...: of the flags only -D counts, written into a copy of the film
  local name=$1 source=$2 flag dir=$TMP/src/$1; shift 2
  mkdir -p "$dir" && cp "$HERE/films/plain.h" "$dir/" || return
  for flag; do
    case $flag in -D*) flag=${flag#-D}; echo "#define ${flag%%=*} ${flag#*=}";; esac
  done > "$dir/film.c"
  cat "$HERE/films/$source.c" >> "$dir/film.c"
  chip_film "$TMP/$name" "$ENGINE" "$TMP/chip" "$dir"
}
STRICT=$(cat "$HERE/strict.flags")
case $(uname -m) in arm64 | aarch64) CPU=-mcpu=native ;; *) CPU=-march=native ;; esac
RELEASE="-O3 $CPU -ffast-math -flto -fno-common" # what onda builds with
if [ $CHIP ]; then
  chip_tool && chip_engine "$ENGINE" "$TMP/chip" && film checks checks
else
  . "$HERE/onda.sh"
  engine_from_onda "$ENGINE" "$TMP" "$REPO/bin/onda-language" &&
    objects strict $STRICT && objects safe $SAFE && objects release $RELEASE $CASTS &&
    film checks checks $STRICT "$TMP"/strict/*.o && film checks.safe checks $SAFE "$TMP"/safe/*.o
fi && cc -O2 -Wall -Wextra "$HERE/pixels.c" -o "$TMP/pixels" ||
  { echo "engine: the build failed" >&2; exit 2; }
if [ $CHIP ]; then
  why=$(chip_missing "$TMP/checks")
  [ -z "$why" ] || { echo "engine: skipped, $why"; exit 0; }
  "$TMP/checks" -chip -check || { echo "engine: the chip cannot draw checks.c" >&2; exit 2; }
fi

# ---- helpers ----
GOOD=0 BAD=0
pass() { GOOD=$((GOOD + 1)); }
flunk() { BAD=$((BAD + 1)); echo "FAILED: $1"; }
draw() { # PASS ID:SHARE...: many pictures from one start of the program; picture() finds them
  local pass=$1 all size=$((W * H * 3)) n=0 moment; shift
  all=$(mktemp "$TMP/all.XXXXXX")
  "$TMP/checks" $CHIP $W $H "$pass" -s "$@" > "$all" 2>> "$TMP/errors"
  for moment; do
    [ "$(wc -c < "$all")" -ge $(((n + 1) * size)) ] || break
    dd if="$all" of="$TMP/checks-$pass-$moment.rgb" bs=$size skip=$n count=1 2> /dev/null
    n=$((n + 1))
  done
  rm "$all"
}
picture() { # PASS ID:SHARE [PROGRAM]: draws it if nobody has yet, prints its file
  local program=${3:-checks} file
  file=$TMP/$program-$1-$2.rgb
  [ -f "$file" ] || "$TMP/$program" $CHIP $W $H "$1" -s "$2" > "$file" 2>> "$TMP/errors"
  echo "$file"
}
frame() { # PASS ID NUMBER RATE NAME: that frame of a shot, drawn after all those before it
  local pass=$1 first; shift
  first=$("$TMP/checks" $CHIP $W $H 2 -n "$3" | awk -F'\t' -v name="$4" '$4 == name { print $1 }')
  "$TMP/checks" $CHIP $W $H "$pass" "$first" $((first + $2 + 1)) "$3" > "$TMP/run-$1-$2.rgb" 2>> "$TMP/errors"
  echo "$TMP/run-$1-$2.rgb"
}
compare() { # NAME NUMBER -gt|-lt|-eq LIMIT
  if [ -n "$2" ] && [ "$2" "$3" "$4" ]; then pass; else flunk "$1: ${2:-no picture}, expected $3 $4"; fi
}
count() { # NAME PASS ID:SHARE COLOUR X0 Y0 X1 Y1 -gt|-lt|-eq LIMIT [PROGRAM]
  compare "$1" "$("$TMP/pixels" $W $H count "$4" "$5" "$6" "$7" "$8" < "$(picture "$2" "$3" "${11:-checks}")" 2>&1)" "$9" "${10}"
}
# Names that a film has never been able to have, as the engine made them public from the start. No new ones:
# what the engine's files share is OWN(name) in internal.h, and the linker knows it as onda_name.
TAKEN="ball_of big_shadow_map blur_tile blur_travel buffer build_ground canvas draw_flare draw_flash draw_focus
  draw_lines draw_marks draw_paper draw_powder draw_surfaces fail flare_place give_sound grow
  haze_range kind_mistakes land live_give live_open live_order live_ready live_shot make_buffers make_grain
  marks materials n_marks pen_marks place_marks plan_views plan_way rasterize sample_at shadow_moving shadow_still
  shadows_new_shot show_groups small_shadow_map still_shadows_fit surface write_out"
own_names() { # what the engine makes public and neither onda.h offers nor TAKEN names
  local name
  nm -g "$TMP"/strict/*.o | awk 'NF == 3 && $2 ~ /^[A-TV-Z]$/ { sub(/^_/, "", $3); print $3 }' | grep -v '^onda_' |
    sort -u | while read -r name; do
      grep -qE "[ *]$name\(" "$ENGINE/onda.h" || [[ " $TAKEN " = *[[:space:]]$name[[:space:]]* ]] || echo "$name"
    done
}
differ() { # NAME FILE FILE -gt|-lt|-eq LIMIT
  compare "$1" "$("$TMP/pixels" $W $H differ "$2" "$3" 2>&1)" "$4" "$5"
}
edge() { # NAME PASS ID:SHARE x|y X0 Y0 X1 Y1 -gt|-lt LIMIT [PROGRAM]
  compare "$1" "$("$TMP/pixels" $W $H edge "$4" "$5" "$6" "$7" "$8" < "$(picture "$2" "$3" "${11:-checks}")" 2>&1)" "$9" "${10}"
}
same() { # NAME TEXT EXPECTED
  if [ -n "$2" ] && [ "$2" = "$3" ]; then pass; else flunk "$1: \"$2\", expected \"$3\""; fi
}
# The numbers of the shots, from the list in checks.c.
eval "$(tr ',{}' '\n\n\n' < "$HERE/films/checks.c" |
  awk '/^ *STILL_LINE = 1/ { on = 1 } /^ *\/\// || /;/ { on = 0 }
       on && match($0, /[A-Z][A-Z_]+/) { print substr($0, RSTART, RLENGTH) "=" ++n }')"
PLAIN=100
for quarter in 0 1 2 3; do
  draw 2 $(seq $((quarter + 1)) 4 $HIDES_MADE | sed 's/$/:.5/') &
done
wait
draw 3 $PLAIN:.5 $STILL_LINE:.5 $FADING:.5 $ZERO_LINE:.5 $SMALL_POWDER:.5 $DEEP:.5 &
draw 4 $PLAIN:.5 $FLARE_BEHIND:.5 $SIDEWAYS:.5 & draw 2 $CLIMB:.3 $CLIMB:.9 $PLAIN:.5 $SUN_MOVES:.8334 &
draw 2 $PAN:.0417 $PAN:.2084 $PAN:.5417 $SIDEWAYS_RUN:.0417 $SIDEWAYS_RUN:.375 $SIDEWAYS_RUN:.7084 &
draw 2 $(for shot in $CLOUDS_GO $RINGS_STAY $STARS_TURN $STARS_CLOSE $STARS_BEHIND; do
  echo $shot:.{1,3,5,7,9}
done) &
draw 4 $GREAT_DISC:.5 $FAR_ENDS:.5 & draw 2 $THIRD_SECOND:.99 $NEXT:0 $SUN_STEPS:0 $SUN_STEPS:.26 $SUN_STEPS:.7 &
wait

# ---- the engine's files in Onda ----
if [ -z "$CHIP" ] && [ -f "$TMP/strict/both.o" ]; then
  extra=$(own_names)
  [ -z "$extra" ] && pass || flunk "a film cannot have these names, the engine makes them public: $(echo $extra)"
fi
# Every film there is must link: a function of its own may have the name of one of the engine's.
if [ -z "$CHIP" ]; then
  OWN=$REPO/language/own
  while read -r dir <&3; do
    name=$(basename "$dir") at=$dir
    if ls "$dir"*.onda > /dev/null 2>&1; then
      at=$TMP/from-onda-$name/
      mkdir -p "$at" && (cd "$dir" && "$REPO/bin/onda-language" film --rate 24 "$OWN" "$at" *.onda) ||
        { flunk "$name does not go through the compiler for Onda"; continue; }
    fi
    cc -std=gnu11 -O0 -w -I "$ENGINE" -I "$OWN" -iquote "$dir" "$at"*.c "$TMP"/strict/*.o -o "$TMP/linked" -lm \
      2> "$TMP/linking" && pass || flunk "$name does not link with the engine: $(head -c 400 "$TMP/linking")"
  done 3< <(films_of "$REPO")
fi

# ---- shapes, lines, powder ----
count "a line in scenery is drawn" 3 $STILL_LINE:.5 red 0 0 100 100 -gt 500
count "a fade begins solid" 3 $FADING:.5 red 15 0 30 100 -gt 300
count "the last line of a fade is gone" 3 $FADING:.5 red 70 0 85 100 -eq 0
differ "a line without length draws nothing" "$(picture 3 $ZERO_LINE:.5)" "$(picture 3 $PLAIN:.5)" -eq 0
count "a box without depth is lit" 2 $FLAT_BOX:.5 red 0 0 100 100 -gt 2000
count "small puffs of powder are drawn" 3 $SMALL_POWDER:.5 blue 0 0 100 100 -gt 500
count "a shape made of ground is drawn as ground" 2 $GROUND_SHAPE:.5 green 20 0 40 25 -gt 300
count "pass 1 has edges in a small picture" 1 $FLAT_BOX:.5 red 0 0 100 100 -gt 100

count "a line a metre behind a wall is hidden" 3 $LINE_BEHIND:.5 blue 25 35 75 55 -eq 0
count "a line on a wall is seen" 3 $LINE_ON:.5 blue 25 35 75 55 -gt 80
count "a line on the ground is seen" 3 $LINE_ON:.5 blue 25 62 75 75 -gt 80

"$TMP/checks" 1920 1080 2 -s $SQUARE:.1 $SQUARE:.8 > "$TMP/square.rgb" 2>> "$TMP/errors"
for part in head tail; do # the size at which it had 17 of them
  compare "no cracks along the diagonal of a square" "$($part -c 6220800 "$TMP/square.rgb" |
    "$TMP/pixels" 1920 1080 count white 25 0 75 100)" -eq 0
done

edge "a material may have strokes that are all alike" 2 $EVEN_WALL:.5 y 40 40 60 60 -lt 21

# ---- light and shadow ----
count "a 30 cm thing that moves has a shadow" 2 $SMALL_MOVER:.5 blue 0 0 100 100 -gt 300
count "the ground beside it has no specks" 2 $SMALL_MOVER:.5 blue 0 0 35 100 -eq 0
count "a 30 cm thing in scenery has a shadow" 2 $SMALL_STILL:.5 blue 0 0 100 100 -gt 300
differ "a sun moved by one degree changes little" "$(picture 2 $SUN_MOVES:.5)" "$(picture 2 $SUN_MOVES:.8334)" -lt 600
differ "the length of f->sun does not matter" "$(picture 2 $SUN_UNIT:.5)" "$(picture 2 $SUN_LONG:.5)" -eq 0
differ "not even one that is nearly 1: the disc in the sky" \
  "$(picture 2 $DISC_UNIT:.5)" "$(picture 2 $DISC_SHORT:.5)" -eq 0
count "a sun straight overhead throws a shadow" 2 $OVERHEAD:.5 blue 0 0 100 100 -gt 500
count "and leaves the rest lit" 2 $OVERHEAD:.5 blue 0 0 20 100 -eq 0
differ "inside, the sun throws no shadow" "$(picture 2 $INSIDE_A:.5)" "$(picture 2 $INSIDE_B:.5)" -eq 0
count "OWNLIGHT has no dark side" 2 $OWN_LIGHT:.5 purple 0 0 100 100 -eq 0
differ "shadow_at may be set before camera()" "$(picture 2 $AIMED_BEFORE:.5)" "$(picture 2 $AIMED_AFTER:.5)" -eq 0
count "above the sunline it is lit" 2 $SUNLINE:.5 red 35 5 65 25 -gt 2500
count "below the sunline it is not" 2 $SUNLINE:.5 purple 35 70 65 90 -gt 2500
differ "a flare behind the camera is not seen" "$(picture 4 $FLARE_BEHIND:.5)" "$(picture 4 $PLAIN:.5)" -eq 0

# ---- camera ----
count "ground to the lower edge at 90 degrees" 2 $WIDE:.5 white 0 75 100 100 -eq 0
for u in .0417 .2084 .5417; do
  count "things are there in a fast pan, $u" 2 $PAN:$u red 0 0 100 100 -gt 300
  count "ground is there in a fast pan, $u" 2 $PAN:$u white 0 60 100 100 -eq 0
done
for u in .0417 .375 .7084; do
  count "things are there when running past, $u" 2 $SIDEWAYS_RUN:$u red 0 0 100 100 -gt 2000
done
count "straight down: ground everywhere" 2 $DOWN:.5 white 0 0 100 100 -eq 0
count "straight down: z is up, x is right" 2 $DOWN:.5 red 50 0 100 50 -gt 50
count "straight up: x is right" 2 $UP:.5 red 50 0 100 100 -gt 50

# ---- land ----
for shot in $DEEP:.5 $CLIMB:.3 $CLIMB:.9; do
  count "ground far from height 0, $shot" 2 $shot white 0 60 100 100 -eq 0
  differ "marks on it, $shot" "$(picture 2 $shot)" "$(picture 3 $shot)" -gt 300
done
count "haze goes by the closest the camera comes" 2 $HAZE_NEAR:.95 red 0 0 100 100 -gt 500

# ---- groups ----
differ "hidden groups: a frame alone and in a run" "$(picture 2 $HIDES:.8334)" "$(frame 2 $HIDES 60 24 groups)" -eq 0
count "a hidden group is gone" 2 $HIDES:.5 red 0 0 50 100 -eq 0
count "the other one is not" 2 $HIDES:.5 red 50 0 100 100 -gt 500
differ "groups made every frame: alone and in a run" "$(picture 2 $HIDES_MADE:.75)" "$(frame 2 $HIDES_MADE 36 24 "groups made every frame")" -eq 0

# ---- travel, focus, looks ----
edge "travel to the side smears along x" 4 $SIDEWAYS:.5 x 40 45 60 55 -lt 300
edge "but not along y" 4 $SIDEWAYS:.5 y 47 30 53 45 -gt 200
differ "focus lines last a twelfth of a second at 48 a second" "$(frame 4 $FOCUS 0 48 focus)" "$(frame 4 $FOCUS 3 48 focus)" -eq 0
count "clouds have a colour of their own" 2 $CLOUDS:.5 black 0 0 100 100 -eq 0
count "Look.lit has a default" 2 $TINTS:.5 black 0 0 100 100 -eq 0
differ "a look past the last is the last" "$(picture 2 $LOOK_HIGH:.5)" "$(picture 2 $PLAIN:.5)" -eq 0

# ---- a sky that goes round ----
sky() { differ "$1" "$(picture 2 "$2:.1")" "$(picture 2 "$2:$3")" "$4" "$5"; } # NAME ID SHARE -gt|-lt|-eq LIMIT
sky "clouds and strokes go a quarter round, the camera too" $CLOUDS_GO .3 -lt 60
sky "a whole turn of them is the first picture" $CLOUDS_GO .5 -eq 0
sky "a million turns later" $CLOUDS_GO .7 -lt 60
sky "without the camera they are elsewhere" $CLOUDS_GO .9 -gt 5000
for u in .3 .5; do
  sky "clouds pass the sun, $u" $RINGS_STAY $u -gt 5000
  count "its ring stays, $u" 2 $RINGS_STAY:$u red 40 25 60 75 -gt 1300
  count "its disc stays, $u" 2 $RINGS_STAY:$u blue 45 40 55 60 -gt 280
done
sky "stars go a quarter round, the camera too" $STARS_TURN .3 -lt 30
sky "they do not go with the clouds" $STARS_TURN .5 -eq 0
sky "a million turns of the stars later" $STARS_TURN .7 -lt 30
sky "without the camera stars are elsewhere" $STARS_TURN .9 -gt 150
sky "a whole turn of the stars is the first picture" $STARS_CLOSE .3 -eq 0
sky "also with 2 pi" $STARS_CLOSE .7 -eq 0
sky "stars where the turn ends are whole, whether it ends there or not" $STARS_CLOSE .5 -lt 5
count "also those of the last column" 2 $STARS_CLOSE:.5 white 47 0 53 100 -gt 20

# ---- what stands before the stars ----
# Of clouds and stars together, no stars, and stars alone: for the pixels of clouds, disc and the rest
# how many of them have a star when alone, and in how many the first picture is not as it should be.
read -r cloud cloud_wrong disc disc_wrong beside beside_wrong <<< "$(for part in .1 .3 .5; do
  od -An -v -tu1 "$(picture 2 $STARS_BEHIND:$part)"
done | awk -v size=$((W * H)) '
  { for (i = 1; i <= NF; i++) { colour = colour " " $i; if (++n % 3 == 0) { take(colour); colour = "" } } }
  function take(c) { picture[int(k / size), k % size] = c; k++ }
  END {
    if (k != 3 * size) exit
    for (i = 0; i < size; i++) {
      split(picture[1, i], bare, " ")
      where = bare[1] < 60 ? 3 : bare[2] > 100 ? 1 : 2
      starry[where] += picture[2, i] !~ /^ 0 0 0$/
      wrong[where] += picture[0, i] != picture[where == 3 ? 2 : 1, i]
    }
    print starry[1], wrong[1], starry[2], wrong[2], starry[3], wrong[3]
  }')"
compare "there are stars behind clouds" "$cloud" -gt 20
compare "clouds hide them" "$cloud_wrong" -eq 0
compare "there are stars behind the disc" "$disc" -gt 20
compare "the disc hides them" "$disc_wrong" -eq 0
compare "there are stars beside them" "$beside" -gt 60
compare "and those are as without clouds" "$beside_wrong" -eq 0

# ---- haze of one shot ----
count "fog hides what is 20 m away" 2 $FOG:.5 yellow 40 20 60 60 -gt 2000
count "the next shot has the film's own haze" 2 $FOG_OFF:.5 yellow 40 20 60 60 -eq 0

# ---- strokes that stick to a thing ----
count "its strokes are seen" 2 $STUCK_HERE:.5 yellow 0 0 100 100 -gt 2000
count "a shadow falls on it" 2 $STUCK_HERE:.5 blue 0 0 100 100 -gt 1000
differ "strokes and shadow edges turn and move with it" "$(picture 2 $STUCK_HERE:.5)" "$(picture 2 $STUCK_THERE:.5)" -lt 3000
differ "a material with the seed of another has its strokes" "$(picture 2 $STUCK_HERE:.5)" "$(picture 2 $SAME_SEED:.5)" -eq 0
differ "without a seed its number is the seed" "$(picture 2 $STUCK_HERE:.5)" "$(picture 2 $OTHER_SEED:.5)" -gt 2000

# ---- tones ----
count "level ground under a low sun is half lit" 2 $LOW_SUN:.5 yellow 0 70 100 100 -gt 15000
count "or lit, if the film says so" 2 $LOW_SUN_LIT:.5 green 0 70 100 100 -gt 15000

# ---- light at the edge of a round thing ----
count "a round thing is lit up to its edge" 2 $ROUND_EDGE:.5 purple 60 0 100 45 -eq 0

# ---- round bodies ----
if [ $CHIP ]; then film lathe lathe && film loose lathe -DBALL_FLAGS=0 && film time time
else
  film lathe lathe $STRICT "$TMP"/strict/*.o && film time time $STRICT "$TMP"/strict/*.o &&
    film whole time -DCUTS=0 $STRICT "$TMP"/strict/*.o && film corners corners $STRICT "$TMP"/strict/*.o &&
    film lathe.safe lathe $SAFE "$TMP"/safe/*.o && film time.safe time $SAFE "$TMP"/safe/*.o
fi || { echo "engine: the build of lathe.c, time.c or corners.c failed" >&2; exit 2; }
eval "$(tr ',{}' '\n\n\n' < "$HERE/films/lathe.c" | # the numbers of its shots
  awk '/^ *BALL = 1/ { on = 1 } /;/ { on = 0 }
       on && match($0, /[A-Z][A-Z_]+/) { print "L_" substr($0, RSTART, RLENGTH) "=" ++n }')"
# How often red and yellow strokes take turns in 100 pixels of a picture, along x, along y, or round a
# circle of so many pixels about the middle.
turns() { # ID x|y|RADIUS
  od -An -v -tu1 "$(picture 2 "$1:.5" lathe)" | awk -v w=$W -v h=$H -v way="$2" '
    { for (i = 1; i <= NF; i++) if (n++ % 3 == 1) yellow[int((n - 1) / 3)] = $i > 128 }
    function at(x, y) { return yellow[int(y) * w + int(x)] }
    END {
      if (way == "x") for (y = 20; y < 160; y++) for (x = 130; x < 190; x++) add(at(x, y), at(x + 1, y))
      else if (way == "y") for (x = 130; x < 190; x++) for (y = 20; y < 160; y++) add(at(x, y), at(x, y + 1))
      else for (i = 0; i < 6.2832 * way; i++) {
        a = i / way; b = (i + 1) / way
        add(at(w / 2 + way * cos(a), h / 2 + way * sin(a)), at(w / 2 + way * cos(b), h / 2 + way * sin(b)))
      }
      printf "%d", 100 * turned / steps
    }
    function add(a, b) { steps++; turned += a != b }'
}
differ "a ball turned from a profile is lump()'s" "$(picture 2 $L_BALL:.5 lathe)" "$(picture 2 $L_LUMP:.5 lathe)" -lt 30
first=$("$TMP/lathe" $CHIP $W $H 2 -n | awk -F'\t' '$4 == "shells" { print $1 }')
"$TMP/lathe" $CHIP 960 540 2 $first $((first + 24)) > "$TMP/shells.rgb" 2>> "$TMP/errors"
all() { "$TMP/pixels" 960 $((24 * 540)) count "$1" 0 0 100 100 < "$TMP/shells.rgb" 2>&1; } # one under the other
compare "no crack in a turned body from any side" "$(all blue)" -eq 0
compare "all of them are there" "$(all red)" -gt 1000000
count "a crack would show" 2 $L_CORES:.5 blue 0 0 100 100 -gt 5000 lathe
count "a pipe can be seen through" 2 $L_PIPE:.5 white 42 38 58 62 -gt 1500 lathe
count "its inside is seen" 2 $L_PIPE:.5 purple 30 20 70 80 -gt 500 lathe
count "radius 0 closes it" 2 $L_CUP:.5 white 42 38 58 62 -eq 0 lathe
edge "a corner of the profile is an edge" 2 $L_CORNER:.5 y 45 62 55 80 -gt 200 lathe
edge "a bend is not" 2 $L_BEND:.5 y 45 42 55 80 -lt 60 lathe
edge "it is one where a point stands twice" 2 $L_TWICE:.5 y 45 42 55 80 -gt 140 lathe
edge "FACETS gives it flat sides" 2 $L_FLAT_SIDES:.5 x 40 20 60 80 -gt 150 lathe
edge "without it even six sides are round" 2 $L_ROUND_SIDES:.5 x 40 20 60 80 -lt 60 lathe
differ "pieces of the profile along the axis change neither shape nor light" "$(picture 2 $L_ON_AXIS:.5 lathe)" "$(picture 2 $L_OFF_AXIS:.5 lathe)" -eq 0
count "the bodies beside them are there" 2 $L_ON_AXIS:.5 white 0 0 100 100 -lt 54000 lathe
count "3 sides, 1000 and one squashed flat" 2 $L_ODD:.5 red 0 0 100 100 -gt 4000 lathe
differ "strokes stay when a part of it shrinks to nothing" "$(picture 2 $L_SHRUNK:.5 lathe)" "$(picture 2 $L_GONE:.5 lathe)" -lt 60
compare "strokes run round it" $(turns $L_ROUND_IT x) -lt $(($(turns $L_ROUND_IT y) / 2))
compare "strokes run along it" $(turns $L_ALONG_IT y) -lt $(($(turns $L_ALONG_IT x) / 2))
differ "they stick to it" "$(picture 2 $L_ALONG_IT:.5 lathe)" "$(picture 2 $L_ELSEWHERE:.5 lathe)" -lt 100
# for the chip only the flags that are in use are compiled, and lathe() needs LOCAL without its name
[ -z "$CHIP" ] || differ "they do so in a film without LOCAL" "$(picture 2 $L_ALONG_IT:.5 loose)" "$(picture 2 $L_ELSEWHERE:.5 loose)" -lt 100
compare "they do not crowd at a pole" $(turns $L_POLE 14) -lt $(($(turns $L_POLE 56) * 2))
count "Spot.local gives metres and an angle" 2 $L_MEASURED:.5 red 0 0 100 100 -gt 3000 lathe
count "everywhere, also on long thin and stretched bodies" 2 $L_MEASURED:.5 blue 0 0 100 100 -eq 0 lathe
if [ -z "$CHIP" ]; then # the triangles are the same for the chip
  "$TMP/corners" 64 36 1 0 1 2> "$TMP/corners.said" > /dev/null
  same "normals look outwards and have length 1" "$(grep -v crack "$TMP/corners.said")" "normals: 18936 right, 0 wrong"
  same "its triangles meet to the last digit" "$(grep crack "$TMP/corners.said")" "cracks: in 0 of 9 bodies"
fi

# ---- layers ----
if [ $CHIP ]; then film stacked stacked && film anylayer anylayer
else
  film stacked stacked $STRICT "$TMP"/strict/*.o && film stacked.safe stacked $SAFE "$TMP"/safe/*.o &&
    film anylayer anylayer $STRICT "$TMP"/strict/*.o
fi || { echo "engine: the build of stacked.c or anylayer.c failed" >&2; exit 2; }
eval "$(tr ',{}' '\n\n\n' < "$HERE/films/stacked.c" | # the numbers of its shots
  awk '/^ *DEEP = 1/ { on = 1 } /;/ { on = 0 }
       on && match($0, /^ *[A-Z][A-Z_]+/) { gsub(/[ =1]/, ""); print "S_" $0 "=" ++n }')"
# Two shots drawn as if they were the same picture of the film, so that paper and focus lines are the same.
alike() { # NAME SHOT SHOT -lt|-eq|-gt LIMIT [W H [PROGRAM]]
  local w=${6:-$W} h=${7:-$H} program=$TMP/${8:-stacked}
  "$program" $CHIP $w $h 4 -as 12 24 "$2:12" > "$TMP/one.rgb" 2>> "$TMP/errors"
  "$program" $CHIP $w $h 4 -as 12 24 "$3:12" > "$TMP/other.rgb" 2>> "$TMP/errors"
  compare "$1" "$("$TMP/pixels" $w $h differ "$TMP/one.rgb" "$TMP/other.rgb" 2>&1)" "$4" "$5"
}
stacked() { count "$1" 4 "$2:.5" "${@:3}" stacked; } # NAME SHOT COLOUR X0 Y0 X1 Y1 -gt|-lt|-eq LIMIT
alike "4 km away and 3 m away, as far apart as layers go" $S_DEEP $S_DEEP_APART -eq 0
alike "the same in a large picture" $S_DEEP $S_DEEP_APART -eq 0 3840 2160
stacked "the near one is there" $S_DEEP_APART yellow 0 0 100 60 -gt 800
alike "what lies in the highest layer hides what is 3 m away" $S_FAR_FRONT $S_FAR_ALONE -eq 0
stacked "a near veil in a lower layer" $S_VEIL_UNDER blue 41 26 59 54 -eq 0
stacked "is seen beside the thing before it" $S_VEIL_UNDER blue 0 0 38 36 -gt 1000
stacked "a far veil in a higher layer" $S_VEIL_OVER blue 41 26 59 54 -gt 1000
stacked "a near line in a lower layer" $S_LINE_UNDER blue 41 26 59 54 -eq 0
stacked "a far line in a higher layer" $S_LINE_OVER blue 41 26 59 54 -gt 150
stacked "near powder in a lower layer" $S_POWDER_UNDER blue 41 26 59 54 -eq 0
stacked "is seen beside the thing before it" $S_POWDER_UNDER blue 60 20 80 38 -gt 100
stacked "far powder in a higher layer" $S_POWDER_OVER blue 41 26 59 54 -gt 700
stacked "near disc, star and line of over in a lower layer" $S_PEN_UNDER blue 41 26 59 54 -eq 0
stacked "far ones in a higher layer" $S_PEN_OVER blue 41 26 59 54 -gt 200
stacked "line and disc of over: the highest is on top" $S_PENS_CROSS yellow 41 37 45 42 -gt 5
stacked "and what over draws below a line of world is covered by it" $S_PENS_CROSS red 47 39 52 41 -eq 0
stacked "though it is seen above and below it" $S_PENS_CROSS red 47 5 52 65 -gt 300
stacked "far powder covers a near line of a lower layer" $S_POWDER_ON_LINE red 42 36 58 44 -eq 0
stacked "a far line covers near powder of a lower layer" $S_LINE_ON_POWDER red 42 36 58 44 -gt 80
stacked "powder before and behind a wall" $S_POWDERS red 41 26 59 54 -gt 700
stacked "in three layers" $S_POWDERS blue 41 26 59 54 -gt 300
alike "haze, strokes, shadow and focus lines, layer 2" $S_PLAIN_LAND $S_HIGH_LAND -eq 0
alike "the same, layer -2" $S_PLAIN_LAND $S_LOW_LAND -eq 0
alike "travel blur goes by the true distance" $S_TRAVELS $S_TRAVELS_HIGH -lt $([ $CHIP ] && echo 40 || echo 1)
alike "nothing nearer than .25 m, in no layer" $S_CLOSE_NONE $S_CLOSE_UNDER -eq 0
stacked "a near still thing in a lower layer" $S_STILL_UNDER blue 41 26 59 54 -eq 0
stacked "a far one in a higher layer" $S_STILL_OVER blue 41 26 59 54 -gt 150
stacked "scenery begins in layer 0, whatever the shot has left" $S_STILL_UNDER yellow 41 26 59 54 -eq 0
alike "travel blur between two neighbours in two layers" $S_NEIGHBOURS $S_NEIGHBOURS_APART -eq 0
alike "two veils in two layers" $S_VEILS $S_VEILS_APART -eq 0
stacked "one sees both" $S_VEILS yellow 0 0 100 100 -gt 100
alike "hidden groups and casters in all layers" $S_GROUPS $S_GROUPS_APART -eq 0
alike "over draws by the camera that it had at the call" $S_OWN_PLACE $S_OWN_CAMERA -eq 0
stacked "left of the middle" $S_OWN_CAMERA blue 20 20 50 60 -gt 200
stacked "and by the camera of the shot when it is back" $S_OWN_CAMERA red 60 20 80 60 -gt 100
stacked "over makes so many lines that the list moves: those of world stay" $S_GROWS blue 10 30 90 50 -gt 1500
stacked "and its own come too late" $S_GROWS red 0 0 100 100 -eq 0
for i in 1 2 4 5 6 7 9 10; do
  alike "all things in layer $(((i - 1) % 5 - 2)) or in 0, shot $i" $((i < 6 ? 3 : 8)) $i -eq 0 640 360 anylayer
done
# The hand's camera asks how far away is what the middle of the picture shows: here the far thing in the highest layer.
: > "$TMP/answers"
head -c 65536 /dev/zero > "$TMP/shared"
{
  printf '%s\n' "hand 0 4 -20 0 4.4 -10 45" "$((24 * S_FAR_FRONT - 12)) 1 0"
  for i in $(seq 100); do grep -q "^$((24 * S_FAR_FRONT - 12)) 1 0" "$TMP/answers" && break; sleep .1; done
} | "$TMP/stacked" $CHIP -live 3 1 64 36 3<> "$TMP/shared" > "$TMP/answers" 2>> "$TMP/errors"
compare "the live window's hand turns about what one sees" "$(awk '$1 == "hand" { print int($2) }' "$TMP/answers")" -gt 3900
# A thing that is left out keeps its number in the list, so all others keep their layers.
ONDA_PICK=$(printf 'without\tflat') "$TMP/stacked" $CHIP $W $H 4 -s $S_DEEP_APART:.5 > "$TMP/picked.rgb" 2>> "$TMP/errors"
picked() { compare "$1" "$("$TMP/pixels" $W $H count $2 0 0 100 60 < "$TMP/picked.rgb" 2>&1)" "$3" "$4"; }
picked "without a thing of the lowest layer" red -eq 0
picked "one sees the thing behind it there" blue -gt 2000
picked "and what lies in the highest layer" yellow -gt 800
if [ -z "$CHIP" ]; then
  far=$("$TMP/stacked" 640 360 4 -report 25 24 320,145 2> /dev/null | tr '\t\n' '  ')
  [[ $far == *"seen yellow"*"distance 3.0"* ]] && pass || flunk "-report, the near thing in layer 2: $far"
  far=$("$TMP/stacked" 640 360 4 -report 25 24 235,145 2> /dev/null | tr '\t\n' '  ')
  [[ $far == *"seen flat"*"distance 40"??.* ]] && pass || flunk "-report, the far thing in layer -2: $far"
  said=$("$TMP/stacked.safe" 160 90 4 -s $(seq -f '%g:.5' $S_GROWS) 2>&1 > /dev/null)
  [ -z "$said" ] && pass || flunk "layers, the sanitizers: $(head -c 600 <<< "$said")"
fi

# ---- values through keys, the clock of the whole film ----
said() { "$TMP/$1" $CHIP 64 36 "${@:2}" 2>&1 > /dev/null; }
drawn() { awk '$1 == "world" { print $3, $5 }'; } # number of the frame, the clock
off() { awk -v rate="$1" '{ d = $2 - $1 / rate; bad += d * d > 1e-12 } END { print NR " drawings, " bad + 0 " wrong" }'; }
said time 1 0 60 > "$TMP/run"
same "values through keys" "$(grep '^keys' "$TMP/run")" "keys: 65 right"
same "the clock in a run, one shot on twos" "$(drawn < "$TMP/run" | off 24)" "48 drawings, 0 wrong"
same "the clock at 30 a second" "$(said time 1 0 76 30 | drawn | off 30)" "61 drawings, 0 wrong"
same "a frame alone" "$(said time 1 -s 2:.5 | drawn)" "$(drawn < "$TMP/run" | grep '^36 ')"
same "on twos the clock stands as f->t does" "$(said time 1 -s 2:.55 | drawn)" "36 1.5"
same "a piece from the middle" "$(said time 1 30 34 | drawn | tr '\n' ' ')" "30 1.25 32 1.33333337 "
same "a picture for the live window" "$(head -c 65536 /dev/zero > "$TMP/shared"
  "$TMP/time" $CHIP -live 3 1 64 36 3<> "$TMP/shared" <<< "58 1 0" 2>&1 > /dev/null | drawn)" "$(drawn < "$TMP/run" | grep '^58 ')"
same "while a shot is planned and set up" "$(awk '/^(plan|scenery|casters)/ {
  n++; d = $5 - ($2 - 1) - $4; bad += d * d > 1e-12 } END { print (n > 40), bad + 0 }' "$TMP/run")" "1 0"
same "scenery sees the middle of the shot" "$(grep '^scenery 2' "$TMP/run")" "scenery 2 0 0.5 1.5"
[ $CHIP ] || same "however the film is cut" "$(said whole 1 0 60 | drawn | grep -cFxf <(drawn < "$TMP/run"))" 48
count "painting reads the clock" 2 2:.5 yellow 0 0 100 100 -gt 2850 time
count "and nothing else" 2 2:.5 yellow 0 0 100 100 -lt 3150 time
count "painting uses keys" 2 2:.5 red 0 0 100 100 -gt 14900 time
count "smooth ones in a list" 2 1:.5 red 0 0 100 100 -gt 21400 time
count "a little less than this" 2 1:.5 red 0 0 100 100 -lt 21900 time

# ---- paper ----
# With Film.early the paper is made of soft squares, 8 pixels wide at this size, and comes again after
# 1024 rows. From one row of 4x4 blocks to the next it changes much inside a square, little between two.
"$TMP/checks" $CHIP 320 1080 1 -s $PAPER:.5 > "$TMP/paper.rgb" 2>> "$TMP/errors"
squares=$(od -An -v -tu1 "$TMP/paper.rgb" | awk '
  { for (i = 1; i <= NF; i++) block[int(n++ % 960 / 12)] += $i } # a row has 960 bytes, a block 12
  NF && n % 3840 == 0 {
    for (x in block) {
      if (row) change[row % 2] += (block[x] - above[x]) ^ 2
      above[x] = block[x]; block[x] = 0
    }
    row++
  }
  END { if (change[0]) printf "%d", 100 * change[1] / change[0] }')
compare "the paper is not made of squares" "$squares" -lt 150
again=$(cmp -l <(head -c $((56 * 960)) "$TMP/paper.rgb") <(tail -c $((56 * 960)) "$TMP/paper.rgb") | wc -l)
compare "the paper does not come again" $again -gt 20000

# ---- what random scenes showed ----
for told in WALL_PLACES WALL_STROKES WALL_NOISES GREAT_SQUARE; do
  count "what a paint is told, $told" 2 ${!told}:.35 yellow 0 0 100 100 -gt 57500
done
count "the places on a long thin thing" 2 $CABLE:.5 yellow 0 55 100 70 -gt 2200
count "the places of its strokes" 2 $SLAT:.5 yellow 0 45 100 55 -gt 3100
count "a wall whose corners are far away has a shadow" 2 $LONG_WALL:.5 blue 0 60 100 70 -gt 2500
count "a line whose first end is far away has one" 2 $LONG_WALL:.5 blue 0 70 100 80 -gt 300
differ "a shadow is no larger if the thing is one piece" "$(picture 2 $ONE_PIECE:.5)" "$(picture 2 $IN_PIECES:.5)" -lt 300
differ "casters and a sun that will move: alone and in a run" \
  "$(picture 2 $SUN_STEPS:.26)" "$(frame 2 $SUN_STEPS 3 24 "sun in steps")" -eq 0
differ "casters and a sun that has moved: alone and in a run" \
  "$(picture 2 $SUN_STEPS:.7)" "$(frame 2 $SUN_STEPS 8 24 "sun in steps")" -eq 0
count "casters throw their shadow under another sun too" 2 $SUN_STEPS:0 blue 0 60 50 100 -gt 1000
count "where they are at that moment" 2 $SUN_STEPS:0 blue 50 0 100 100 -eq 0
count "the last moment of a shot is none of the next" 2 $NEXT:0 red 0 0 100 100 -eq 0
count "a tree with a large seed" 2 $HASHED_TREE:.5 red 0 0 100 100 -gt 1000
count "a disc larger than the picture" 4 $GREAT_DISC:.5 red 0 0 100 50 -gt 28000
count "a line whose ends are far away" 4 $FAR_ENDS:.5 red 0 40 100 60 -gt 1000
"$TMP/checks" $CHIP $W $H 2 -s $(seq -f "$UNDERFOOT:%.3f" 0 .02 .98) > "$TMP/underfoot.rgb" 2>> "$TMP/errors"
compare "no cracks in a square under the camera, 50 pictures" \
  "$("$TMP/pixels" $W $((50 * H)) count green 0 0 100 100 < "$TMP/underfoot.rgb" 2>&1)" -eq 0

# ---- settings that hold for a whole film ----
setting() { film "$1" settings "-DAT=$2" "-DHAZE=$3" $STRICT "$TMP"/strict/*.o; }
setting clear 0 .most=-1 && setting near_only 0 .near=20 && setting near_later 0 .near=2000 && setting far_only 0 .far=200 &&
  setting little 0 .most=.2f && setting much 0 .most=.95f && setting distant 5000 .most=-1 ||
  { echo "engine: the build of settings.c failed" >&2; exit 2; }
differ "haze with only far" "$(picture 2 1:0 far_only)" "$(picture 2 1:0 clear)" -gt 3000
differ "haze with only near" "$(picture 2 1:0 near_only)" "$(picture 2 1:0 near_later)" -gt 200
differ "haze with only most" "$(picture 2 1:0 much)" "$(picture 2 1:0 little)" -gt 200
differ "marks 5 km from the middle" "$(picture 2 1:0 distant)" "$(picture 3 1:0 distant)" -gt 300

# ---- what was compiled for the chip is kept ----
# -check keeps it in a file beside the program, twin.chip. To show that a start compiles nothing, it
# runs where neither Metal's compiler can be reached nor what macOS itself keeps.
if [ $CHIP ]; then
  caches=$(cd "$(getconf DARWIN_USER_CACHE_DIR)" && pwd -P) store=$caches/com.apple.metal
  uncompiled() {
    sandbox-exec -p "(version 1) (allow default) (deny file-read* file-write* (subpath \"$store\"))
      (deny mach-lookup (xpc-service-name-regex #\"MTLCompiler\"))" "$@" 2>> "$TMP/uncompiled"
  }
  same() { if [ "$2" = "$3" ]; then pass; else flunk "$1: $2, expected $3"; fi; }
  mkdir "$TMP/kept" "$TMP/kept/tmp" && cp "$TMP/checks" "$TMP/kept/twin"
  twin=$TMP/kept/twin
  drawn() { "$@" "$twin" -chip $W $H 4 -s $PLAIN:.5 2>&1 | cksum; }
  check() { TMPDIR=$TMP/kept/tmp "$twin" -chip -check; }
  files() { (cd "$TMP/kept" && echo $(find . -type f | sort)); }
  right=$(drawn env)
  same "a start that draws writes nothing" "$(files)" "./twin"
  if [ "$(drawn uncompiled)" = "$right" ]; then flunk "there is a picture without compiler and file"; else pass; fi
  check
  same "a check writes one file" "$(files)" "./twin ./twin.chip"
  same "with it nothing is compiled" "$(drawn uncompiled)" "$right"
  before=$(stat -f %i "$twin.chip") good=$TMP/good.chip size=$(stat -f %z "$twin.chip")
  cp "$twin.chip" "$good"
  check
  same "a file that is good stays" "$(stat -f %i "$twin.chip")" "$before"
  for harm in empty cut noise key; do
    case $harm in
    empty) : > "$twin.chip";;
    cut) head -c $((size - 1000)) "$good" > "$twin.chip";;
    noise) dd if=/dev/urandom of="$twin.chip" bs=16 seek=$((size / 80)) count=1 conv=notrunc 2> /dev/null;; # not seen by Metal
    key) { head -c $((size - 64)) "$good"; head -c 64 /dev/zero; } > "$twin.chip";;
    esac
    same "a damaged file does no harm, $harm" "$(drawn env)" "$right"
    before=$(stat -f %i "$twin.chip")
    check
    if [ "$(stat -f %i "$twin.chip")" != "$before" ]; then pass; else flunk "the file is not made anew, $harm"; fi
    same "and the new one is good, $harm" "$(drawn uncompiled)" "$right"
  done
  rm "$twin.chip"
  for i in 1 2 3 4 5 6 7 8; do
    { check 2>&1; drawn env; } > "$TMP/at-once-$i" &
  done
  wait
  same "eight at once draw the same as one" "$(sort -u "$TMP"/at-once-?)" "$right"
  same "and leave one good file" "$(files) $(drawn uncompiled)" "./twin ./twin.chip $right"
  for i in 1 2 3 4 5 6; do # stopped while it writes
    rm -f "$twin.chip"
    TMPDIR=$TMP/kept/tmp "$twin" -chip -check & pid=$!
    perl -e '1 until glob("$ARGV[1]*/onda*") || glob("$ARGV[2]/*.chip*") || !kill 0, $ARGV[0]; kill 15, $ARGV[0]' \
      $pid "$caches/onda-chip-$pid-" "$TMP/kept"
    wait $pid 2> /dev/null
    files
  done 2> /dev/null | grep -vxE '\./twin( \./twin\.chip)?' > "$TMP/left"
  same "a check that is stopped leaves no half file" "$(cat "$TMP/left")" ""
  rm -f "$twin.chip"; echo half > "$twin.chip.part"; check
  same "what a killed one left is written over" "$(files) $(drawn uncompiled)" "./twin ./twin.chip $right"
  # The next build of a film lies in the folder beside it, and often draws with the same programs.
  mkdir "$TMP/kept2" && cp "$TMP/checks" "$TMP/kept2/twin"
  uncompiled "$TMP/kept2/twin" -chip -check
  same "a build beside it is found" "$? $(cmp "$twin.chip" "$TMP/kept2/twin.chip" && echo same)" "0 same"
  rm -r "$TMP/kept2"
  odd="$TMP/März %d" # a name that is more than ASCII, and one that a format would read
  mkdir "$odd" && cp "$TMP/checks" "$odd/odd" && "$odd/odd" -chip -check
  uncompiled "$odd/odd" -chip -check
  same "a folder may have any name" "$? $(ls "$odd" | tr '\n' ' ')" "0 odd odd.chip "
  rm "$twin.chip"; chmod a-w "$TMP/kept"
  check 2> "$TMP/closed"
  same "the film is drawn where nothing can be written" "$? $(files) $(drawn env)" "0 ./twin $right"
  same "and the check says that nothing is kept" "$(grep -c "is not kept" "$TMP/closed")" 1
  chmod u+w "$TMP/kept"

  # Metal never removes the folder in which it puts that file together. Other programs have theirs beside it, so a
  # function of this film has a name that nobody else has, and is called for real, so that the chip's code has it too.
  mark=onda_test_$$_$RANDOM$RANDOM
  CALLS=1 film marked checks -Dpaint_probe=$mark || { echo "engine: the build of the marked film failed" >&2; exit 2; }
  begin() { rm -f "$TMP/marked.chip"; "$TMP/marked" -chip "$@" > /dev/null & pid=$!; }
  left() { # PID: what this film left in the usual place, and what is there for the program with that number
    find "$caches/com.apple.gpuarchiver" -mindepth 1 -maxdepth 1 -newer "$TMP/marked" -exec grep -rlF $mark {} + 2> /dev/null |
      sed -E 's,(/gpuarchiver-[^/]*)/.*,\1,' | sort -u
    ls -d "$caches"/../?/onda-chip-$1-* 2> /dev/null
  }
  begin $W $H 2 -s $PLAIN:.5; wait $pid
  same "a start that has to compile leaves nothing outside" "$? $(left $pid)" "0 "
  begin -check; wait $pid # Metal's own store knows all now, so that Metal asks for its folder only when it writes
  same "a check leaves nothing outside" "$? $(left $pid)" "0 "
  same "though that name is in what was compiled" "$(grep -qF $mark "$TMP/marked.chip" && echo yes)" yes
  begin -check # one that is killed. It stands still first: of a program that lives nobody removes anything
  perl -e '1 until glob("$ARGV[1]*/com.apple.gpuarchiver/*") || -e $ARGV[2] || !kill 0, $ARGV[0]; kill STOP => $ARGV[0]' \
    $pid "$caches/onda-chip-$pid-" "$TMP/marked.chip"
  same "a check gives Metal a folder of its own" "$(left $pid | sed 's,.*/,,; s/-[0-9a-f]*$//')" "onda-chip-$pid"
  { kill -9 $pid; wait $pid; } 2> /dev/null
  killed=$pid
  trap 'rm -rf "$TMP" "$caches/onda-chip-$killed-"[12x] "$caches/onda-chip-$$-1"' EXIT
  mkdir "$TMP/elsewhere" && : > "$TMP/elsewhere/file"
  (cd "$caches" && mkdir onda-chip-$killed-1 onda-chip-$killed-x onda-chip-$$-1 &&
    ln -s "$TMP/elsewhere" onda-chip-$killed-1/com.apple.metal && ln -s "$TMP/elsewhere" onda-chip-$killed-2)
  begin -check; wait $pid
  same "the next one removes what killed ones left, but no link, no other name and nothing of a program that lives" \
    "$(left $pid)$(cd "$caches" && echo onda-chip-$killed-* onda-chip-$$-*)" \
    "onda-chip-$killed-2 onda-chip-$killed-x onda-chip-$$-1"
  same "and of a link in it only the link" "$(ls "$TMP/elsewhere")" file
  same "what Metal keeps for all programs is still there" "$(ls -d "$store")" "$store"
fi

# ---- millions of triangles ----
# The chip has room for a certain number, shared by the drawings on the way. C has no such limit.
if [ $CHIP ]; then
  film many many || { echo "engine: the build of many.c failed" >&2; exit 2; }
  # At 8 frames a second: the last of shot 1, two of shot 2, six of shot 3.
  "$TMP/many" -chip $W $H 2 7 9 8 > "$TMP/many.rgb" 2>> "$TMP/errors"
  "$TMP/many" -chip $W $H 2 15 22 8 >> "$TMP/many.rgb" 2>> "$TMP/errors"
  n=0
  for moment in 1:.875 2:0 2:.875 3:0 3:.125 3:.25 3:.375 3:.5 3:.625; do
    tail -c +$((n * W * H * 3 + 1)) "$TMP/many.rgb" | head -c $((W * H * 3)) > "$TMP/many-$n.rgb"
    differ "millions of triangles, $moment: alone and in a run" \
      "$(picture 2 $moment many)" "$TMP/many-$n.rgb" -eq 0
    n=$((n + 1))
  done
  count "and they are there" 2 3:.5 red 0 0 100 100 -gt 2000 many
  # The drawings of shot 3 take turns with the same memory. Only a big picture takes the chip longer
  # than the next frame takes C, so that one would write over the other if it did not wait.
  big() { "$TMP/many" -chip 7680 4320 4 "$1" "$2" 8 2>> "$TMP/errors"; }
  in_a_run=$(big 16 20 | cksum)
  alone=$(for n in 16 17 18 19; do big $n $((n + 1)); done | cksum)
  if [ "$in_a_run" = "$alone" ] && [ "${alone#* }" = $((4 * 7680 * 4320 * 3)) ]; then pass
  else flunk "big pictures of millions of triangles: $in_a_run in a run, $alone alone"; fi
fi

# ---- shots without a triangle ----
if [ $CHIP ]; then
  (CHIP_FLAGS="$CHIP_FLAGS -fno-lto -fsanitize=undefined -fno-sanitize-recover=undefined -include careful.h"
    cd "$HERE/films" && # where cc looks for careful.h
    chip_engine "$ENGINE" "$TMP/chip.checked" && dir="$TMP/nothing.film" && mkdir "$dir" &&
      cat "$HERE/films/nothing.c" > "$dir/film.c" && /bin/cp "$HERE/films/plain.h" "$dir/" &&
      chip_film "$TMP/nothing" "$ENGINE" "$TMP/chip.checked" "$dir") ||
    { echo "engine: the build of nothing.c failed" >&2; exit 2; }
  for id in 1 3 5; do count "a shot without a triangle, $id" 4 $id:.5 red 0 0 100 100 -eq 0 nothing; done
  for id in 2 4; do count "a box between two of them, $id" 4 $id:.5 red 0 0 100 100 -gt 500 nothing; done
  "$TMP/nothing" -chip $W $H 4 0 120 > "$TMP/nothing.rgb" 2>> "$TMP/errors"
  compare "five such shots in a run" "$(wc -c < "$TMP/nothing.rgb")" -eq $((120 * W * H * 3))
  compare "what C does not define" "$(grep -c "runtime error" "$TMP/errors")" -eq 0
fi

# ---- numbers that are turned while the film runs ----
# A shot that is set up anew must keep nothing of what the numbers were before. The camera is turned to a much
# longer way: what a set-up kept of a short one would leave out marks that are seen (engine/views.onda). When the
# rocks' own ways for strokes are turned to 0, they get a flag (FACES) that nothing had when the chip's programs
# were compiled.
cc -O2 -Wall -Wextra "$HERE/turned.c" -o "$TMP/ask" || exit 2
turned_film() { # NAME [SED_SCRIPT]: the take, or with one line of it changed, as $TMP/NAME.d and $TMP/NAME
  local d=$TMP/$1.d own=$REPO/language/own
  mkdir "$d" && sed "${2:-}" "$HERE/films/turned/film.onda" > "$d/film.onda" &&
    (cd "$d" && "$REPO/bin/onda-language" film --rate 24 --numbers "$own" "$d" film.onda) || return
  if [ $CHIP ]; then
    chip_text "$ENGINE" "$d" "$d/text" "$own" &&
      chip_film_file "$d/text" "$d/film.c" "$d/film.o" $CHIP_FLAGS -I "$ENGINE" -I "$own" -DONDA_CHIP=1 -w &&
      chip_link "$TMP/$1" "$TMP"/chip/*.o "$d/film.o" "$d/text.o"
  else
    cc -std=gnu11 -w $STRICT -I "$ENGINE" -I "$own" "$d/film.c" "$TMP"/strict/*.o -o "$TMP/$1" -lm
  fi
}
turned_film as_it_is && turned_film camera 's/3 \* t/14 * t/g; s/30 \* sin/90 * sin/' &&
  turned_film land 's/ 9 \* noise/ 17 * noise/' && turned_film rocks 's/(2, 4, 2)/(3, 7, 2.5)/; s/ - 80;/ - 65;/' &&
  turned_film strokes 's/nib = 30/nib = 12/' &&
  turned_film faces 's/along = ([^)]*); across = ([^)]*)/along = (0, 0, 0); across = (0, 0, 0)/' ||
  { echo "engine: the build of turned/film.onda failed" >&2; exit 2; }
TURNED="as_it_is camera as_it_is land as_it_is rocks as_it_is strokes as_it_is faces camera land"
MOMENTS="96 770"
turn() { # FROM TO: what the window says when the numbers of one film become those of the other
  paste "$TMP/$1.d/numbers.txt" "$TMP/$2.d/numbers.txt" | awk -F'\t' '
    $9 != $21 { print "number", $1, $21; shot = shot || $2 == "shot" } END { if (shot) print "shot" }'
}
last=as_it_is
for now in $TURNED; do
  cmp -s "$TMP/as_it_is.d/film.c" "$TMP/$now.d/film.c" || flunk "$now: other numbers, another film.c"
  turn $last $now
  for n in $MOMENTS; do echo "$n 4 0"; done
  last=$now
done > "$TMP/orders"
compare "numbers are turned" "$(grep -c ^number "$TMP/orders")" -gt 12
"$TMP/ask" "$TMP/as_it_is" $CHIP $W $H < "$TMP/orders" > "$TMP/turned.rgb" 2>> "$TMP/errors"
k=0
for now in $TURNED; do
  for n in $MOMENTS; do
    [ -f "$TMP/$now-$n.rgb" ] || "$TMP/$now" $CHIP $W $H 4 $n $((n + 1)) > "$TMP/$now-$n.rgb" 2>> "$TMP/errors"
    [ $now = as_it_is ] || ! cmp -s "$TMP/$now-$n.rgb" "$TMP/as_it_is-$n.rgb" || flunk "$now changes nothing, $n"
    k=$((k + 1))
    if tail -c +$(((k - 1) * W * H * 3 + 1)) "$TMP/turned.rgb" | head -c $((W * H * 3)) |
      cmp -s - "$TMP/$now-$n.rgb"; then pass
    else flunk "turned to $now ($k, frame $n): not the picture of a film that is built so"; fi
  done
done

# ---- strokes that keep their size, takes in pieces ----
film lifts lifts $STRICT "$TMP"/strict/*.o || exit 2
lifts() { # PASS ID:SHARE...: larger, so that there are enough strokes to measure
  local pass=$1; shift
  "$TMP/lifts" $CHIP 960 540 "$pass" -s "$@" 2>> "$TMP/errors"
}
width() { # NAME ID:SHARE x|y -gt|-lt LIMIT [X0 Y0 X1 Y1]
  local box="${*:6}"
  compare "$1" "$(lifts 3 "$2" | "$TMP/pixels" 960 540 width "$3" ${box:-0 0 100 100} 2>&1)" "$4" "$5"
}
alike() { # NAME ID:SHARE ID:SHARE LIMIT [X0 Y0 X1 Y1]
  lifts 4 "$2" > "$TMP/one.rgb"; lifts 4 "$3" > "$TMP/other.rgb"
  compare "$1" "$("$TMP/pixels" 960 540 differ "$TMP/one.rgb" "$TMP/other.rgb" "${@:5}" 2>&1)" -lt "$4"
}
differ_at() { "$TMP/pixels" 960 540 differ "$1" "$2" 2>&1; }
for at in 0 .25 .5 .75 .98; do # over a whole power of two; strokes are 12 pixels wide
  width "strokes keep their width, $at" 1:$at x -gt 140; width "strokes keep their width, $at" 1:$at x -lt 170
  width "strokes keep their length, $at" 1:$at y -gt 540; width "strokes keep their length, $at" 1:$at y -lt 760
  width "bent strokes keep their width, $at" 8:$at x -gt 160; width "bent strokes keep their width, $at" 8:$at x -lt 205
done
# the strokes' own directions stand upright on this face: one colour if their width is not a number
width "a turned face seen along its strokes has strokes" 9:.5 y -lt 800 35 25 65 75
width "and they are not too narrow" 9:.5 y -gt 350 35 25 65 75
alike "strokes stay on a thing that grows" 2:.02 2:.52 100 0 70 100 100
alike "the end of a piece is as in the whole take" 3:.4959 4:.995 1
alike "the start of a piece is as in the whole take" 3:.5 5:0 1
alike "a piece is as in the whole take" 3:.75 5:.5 1
alike "strokes meet after a whole turn" 6:.5 7:.5 60
alike "a flow of s and t alone draws the same strokes" 10:.5 11:.5 1500
alike "also where s stands still" 12:.5 13:.5 60
alike "spot.haze is the haze that the engine mixes in" 14:.5 15:.5 1 # leaves both pictures behind
[ -n "$CHIP" ] || compare "to the last digit" "$(cmp -l "$TMP/one.rgb" "$TMP/other.rgb" | wc -l)" -eq 0
compare "and there is some" "$(differ_at "$TMP/other.rgb" <(lifts 4 16:.5))" -gt 5000
red() { lifts 3 "$1" | "$TMP/pixels" 960 540 count red 0 0 100 100; } # 540 for one pixel of width
compare "a line close to the camera is wide" "$(red 17:.5)" -gt 20000
compare "Pen.most holds it" "$(red 18:.5)" -lt 3900; compare "at that width" "$(red 18:.5)" -gt 2600
alike "and changes nothing of one farther off" 19:.5 20:.5 1
in_steps() { lifts 2 21:.5 | "$TMP/pixels" 960 540 count red "$1" 0 "$2" 45; } # from x to x, where there is much
compare "haze goes in steps on a material that names none" "$(in_steps 0 48)" -gt 3000
compare "and without, where the film gives its own" "$(in_steps 52 100)" -lt 100
veil() { lifts "$1" "$2" | "$TMP/pixels" 960 540 count red 0 0 100 100; } # the veil has 127,000 pixels
whole=$(veil 2 23:.5) half=$(veil 2 24:.5)
compare "a veil with all its strokes hides what is behind it" "$whole" -gt 120000
compare "with half of them about half" "$half" -gt $((whole * 40 / 100)); compare "of it" "$half" -lt $((whole * 60 / 100))
alike "with none it is as if it were not there" 25:.5 22:.5 1
compare "to the last digit" "$(cmp -l "$TMP/one.rgb" "$TMP/other.rgb" | wc -l)" -eq 0
alike "of two veils the nearer is seen, whichever comes first" 26:.5 27:.5 1
compare "to the last digit too" "$(cmp -l "$TMP/one.rgb" "$TMP/other.rgb" | wc -l)" -eq 0
compare "one sees the farther through the nearer" "$(lifts 2 26:.5 | "$TMP/pixels" 960 540 count green 20 20 80 80)" -gt 20000
first=$("$TMP/lifts" $CHIP 960 540 4 -n | awk '$4 == "second" { print $1 }')
"$TMP/lifts" $CHIP 960 540 4 $((first - 2)) $((first + 1)) > "$TMP/run.rgb" 2>> "$TMP/errors"
lifts 4 5:0 > "$TMP/alone.rgb"
compare "a piece alone is as in a run" "$(differ_at "$TMP/run.rgb" "$TMP/alone.rgb")" -eq 0
# the live window: from one piece into the other, to another shot, and back, and after another pass
place=$(((960 * 540 * 3 + 16383) / 16384 * 16384))
head -c $((5 * place)) /dev/zero > "$TMP/shared"
: > "$TMP/answers"
{ # the window is there until it has its last picture; what is still being drawn then is dropped
  printf '%s\n' "$((first + 24)) 4 0" "$((first - 1)) 4 1" "10 4 2" "$((first + 24)) 4 2" "$first 3 4" \
    "$((first + 24)) 4 3"
  for i in $(seq 600); do grep -q "^$((first + 24)) 4 3" "$TMP/answers" && break; sleep .1; done
} | "$TMP/lifts" $CHIP -live 3 5 960 540 3<> "$TMP/shared" > "$TMP/answers" 2>> "$TMP/errors"
shown() { tail -c +$(($1 * place + 1)) "$TMP/shared" | head -c $((960 * 540 * 3)) > "$TMP/shown.rgb"; echo "$TMP/shown.rgb"; }
lifts 4 5:.5 > "$TMP/alone.rgb"
compare "a piece in the live window" "$(differ_at "$(shown 0)" "$TMP/alone.rgb")" -eq 0
compare "the same after another shot" "$(differ_at "$(shown 2)" "$TMP/alone.rgb")" -eq 0
compare "the same after another pass" "$(differ_at "$(shown 3)" "$TMP/alone.rgb")" -eq 0
lifts 4 4:.99 > "$TMP/alone.rgb"
compare "back into the piece before" "$(differ_at "$(shown 1)" "$TMP/alone.rgb")" -eq 0

if [ $CHIP ]; then # which other flags the film has decides what is compiled, but not what a veil is
  film veils veils -DOTHERS=0 || exit 2
  "$TMP/veils" $W $H 4 -s 1:.5 > "$TMP/veils-c.rgb" 2>> "$TMP/errors"
  differ "veils in a film without another flag are those of C" "$(picture 4 1:.5 veils)" "$TMP/veils-c.rgb" -lt 100
fi

# ---- mistakes ----
# With the release flags: -ffast-math makes it hard to notice what is not a number.
refuses() { # NAME PROGRAM ID MESSAGE
  local out
  out=$("$TMP/$2" $CHIP $W $H 4 -s "$3:.5" 2>&1 > /dev/null | tr '\n' ' ')
  [ -n "$4" ] && case $out in *"$4"*) pass; return;; esac
  flunk "$1: \"$out\", expected \"$4\""
}
film bad bad $RELEASE "$TMP"/release/*.o || exit 2
refuses "camera at its own target" bad 2 'shot 2 "same point": camera() stands exactly at'
refuses "angle 0" bad 3 'from 1 to 170 degrees'
refuses "angle 200" bad 4 'from 1 to 170 degrees'
refuses "camera nowhere" bad 5 'camera() was given something that is not a number'
refuses "no camera" bad 6 'does not call camera()'
refuses "no sun" bad 7 'f->sun has no direction'
refuses "shadow_size 0" bad 8 'f->shadow_size must be more than 0'
refuses "powder in scenery" bad 9 'powder() belongs in the scene function or in film.world'
refuses "a body with two sides" bad 10 'lathe() takes a profile of 2 or more points and 3 to 1000 sides'
refuses "a profile of one point" bad 11 'lathe() takes a profile of 2 or more points and 3 to 1000 sides'
refuses "a radius that is not a number" bad 12 'lathe() was given something that is not a number'
refuses "a direction that is not a number" bad 13 'lathe() was given something that is not a number'
refuses "a look that is not a number" bad 15 'use_look() was given something that is not a number'
refuses "layer 3" bad 19 'f->layer must be a whole number from -2 to 2, and it is 3'
refuses "layer -3 of a line" bad 20 'f->layer must be a whole number from -2 to 2, and it is -3'
"$TMP/bad" $CHIP $W $H 2 -s 14:0 14:.1 > "$TMP/bad-2-14:0.rgb" 2> "$TMP/punch"
compare "punch 1 is complained about once" "$(grep -c "f->punch must stay below 1" "$TMP/punch")" -eq 1
head -c $((W * H * 3)) "$TMP/bad-2-14:0.rgb" > "$TMP/bad-2-14:first.rgb"
count "and leaves a picture" 2 14:first green 0 0 100 100 -gt 5000 bad
"$TMP/bad" $CHIP $W $H 4 -s 17:.5 > "$TMP/corners.rgb" 2> "$TMP/corners"
same "corners that are no numbers end nothing" $? 0
compare "and are told of once" "$(grep -c "a corner of a triangle is no number" "$TMP/corners")" -eq 1
"$TMP/bad" $CHIP $W $H 4 -s 18:.5 > "$TMP/without.rgb" 2>> "$TMP/errors"
differ "and leave the picture as it is without them" "$TMP/corners.rgb" "$TMP/without.rgb" -eq 0
mistake() { # FILM_CASE NAME MESSAGE
  film "bad$1" bad "-DFILM_CASE=$1" $RELEASE "$TMP"/release/*.o || exit 2
  refuses "$2" "bad$1" 1 "$3"
}
mistake 1 "height is not a number" 'film.ground.height gave something that is not a number'
mistake 2 "kind is not an ink" 'not a row of Look.ink'
mistake 3 "kind without a Lie" 'film.ground.lie has no entry'
mistake 4 "lie without n_lies" 'needs film.ground.n_lies'
mistake 5 "a shot shorter than a frame" 'shot 20 "the last one": is shorter than one frame'
mistake 6 "ground that fades" 'the ground cannot have FADES'

# ---- memory errors and undefined behaviour, in every shot ----
if [ -z "$CHIP" ]; then
  IDS=$PLAIN
  for i in $(seq $HIDES_MADE); do IDS="$IDS $i"; done
  sanitize() { # PROGRAM PASS IDS...
    local program=$TMP/$1.safe pass=$2 i moments=; shift 2
    for i; do moments="$moments $i:.1 $i:.8"; done
    "$program" 160 90 "$pass" -s $moments 2>&1 > /dev/null
  }
  set -- $IDS
  N=$(($# / 3 + 1))
  sanitize checks 4 "${@:1:N}" > "$TMP/safe1" & sanitize checks 4 "${@:N+1:N}" > "$TMP/safe2" &
  sanitize checks 4 "${@:2*N+1}" > "$TMP/safe3" & sanitize checks 1 $IDS > "$TMP/safe4" &
  wait
  sanitize lathe 4 $(seq $L_MEASURED) > "$TMP/safe5" &
  sanitize time 2 1 2 3 > "$TMP/safe6" &
  sanitize time 1 1 | grep -E 'ERROR|error' > "$TMP/safe7" & # in pass 1 it tries the keys, and talks
  wait
  if [ -n "$(cat "$TMP"/safe?)" ]; then
    flunk "the sanitizers found something"
    cat "$TMP"/safe? | grep -E 'error|ERROR|film:' | head -5
  else pass; fi
fi

# ---- what a picture costs: triangles, those that stand still, thousands of bytes
if [ $CHIP ]; then film nothing nothing; else film nothing nothing $STRICT "$TMP"/strict/*.o; fi || flunk "nothing.c does not compile"
cost() { ONDA_COST=$TMP/cost "$TMP/nothing" $CHIP $W $H 4 -s $1:.5 > /dev/null; cut -d' ' -f1,2 "$TMP/cost"; }
for case in "1 0 0" "2 12 12" "3 0 0" "4 12 0"; do
  set -- $case; got=$(cost $1)
  if [ "$got" = "$2 $3" ]; then pass; else flunk "the triangles of shot $1: $got, expected $2 $3"; fi
done
memory=$(cut -d' ' -f3 "$TMP/cost")
if [ "$memory" -gt 20000 ] && [ "$memory" -lt 2000000 ]; then pass; else flunk "its memory: $memory thousand bytes"; fi

# ---- what is where: film ... -report ----
# places.c says itself where in the picture its things and their shadows lie.
if [ $CHIP ]; then film places places; else film places places $STRICT "$TMP"/strict/*.o; fi || flunk "places.c does not compile"
"$TMP/places" 640 360 1 12 13 24 2>&1 > /dev/null | grep '^ask ' > "$TMP/asks"
answer() { # NAME: what the program says of that place, in one line
  "$TMP/places" 640 360 4 -report 12 24 "$(sed -n "s/^ask $1 //p" "$TMP/asks")" 2> /dev/null | tr '\t\n' '  '
}
where() { # NAME PATTERN...: is all this in the answer?
  local name=$1 got pattern; got=$(answer "$1"); shift
  for pattern; do
    [[ $got == *"$pattern"* ]] || { flunk "-report, $name: no \"$pattern\" in: $got"; return; }
  done
  pass
}
where still "seen ground 1" "shadow" "thrower post 5"
where moving "seen ground 1" "shadow" "thrower mover 7"
where casters "seen ground 1" "shadow" "caster caster 9"
where line "seen ground 1" "shadow" "thrower line"
where open "seen ground 1" "tone lit sun" "place 0.0"
where post "seen post 5" "place -5.9"
where lamp "seen lamp 8" "tone lit glows"
where veil "seen veil 11" "behind post 5"
where holes "seen mover 7"
where over "sky" "over line"
where sky "sky"
# The same from a film that runs, and pictures before and after a question are what they were without it.
sed -n 's/^ask [a-z]* //p' "$TMP/asks" | tr '\n' ' ' | sed 's/ $//' > "$TMP/all"
"$TMP/places" 640 360 4 -report 12 24 $(cat "$TMP/all") 2> /dev/null | sed 1,2d > "$TMP/single"
printf '3 4 0\n12 4 0\n5 4 0\n' | "$TMP/ask" "$TMP/places" $CHIP 640 360 > "$TMP/without" 2> /dev/null
printf 'what 12 4 %s\n3 4 0\nwhat 12 4 %s\n12 4 0\n5 4 0\n' "$(cat "$TMP/all")" "$(cat "$TMP/all")" |
  "$TMP/ask" "$TMP/places" $CHIP 640 360 2> "$TMP/lived" > "$TMP/with"
grep -v '^ask ' "$TMP/lived" > "$TMP/said"
if [ -s "$TMP/single" ] && cat "$TMP/single" "$TMP/single" | cmp -s - "$TMP/said"; then pass
else flunk "a running film answers otherwise than -report"; fi
if [ -s "$TMP/with" ] && cmp -s "$TMP/with" "$TMP/without"; then pass; else flunk "a question changes the pictures"; fi
for bad in "12 4" "12 4 640,3" "12 4 3" "12 4 3,4x"; do
  printf 'what %s\n3 4 0\n' "$bad" | "$TMP/ask" "$TMP/places" $CHIP 640 360 2>&1 > /dev/null | grep -q '^error' && pass ||
    flunk "what $bad: no error is told"
done
case $(answer holes)$(answer open)$(answer sky) in *" over "* | *behind* | *thrower*) flunk "-report says too much";; *) pass;; esac
twice=$(sed -n 's/^ask veil //p' "$TMP/asks")
"$TMP/places" 640 360 4 -report 12 24 "$twice" "$twice" > "$TMP/twice" 2> /dev/null
if [ "$(grep -c 'seen.veil' "$TMP/twice")" = 2 ]; then pass; else flunk "-report: the same place twice"; fi
# Lines are left out: what was made after them in scenery still has its maker, picture after picture.
film named_places places -DNAMED $([ $CHIP ] || echo $STRICT "$TMP"/strict/*.o) || flunk "places.c does not compile with its names"
places=$(sed -n 's/^ask post //p;s/^ask moving //p' "$TMP/asks" | tr '\n' ' ')
for pick in '' 'without\tlines'; do
  printf '3 4 0\nwhat 12 4 %s\n5 4 0\nwhat 12 4 %s\n' "${places% }" "${places% }" |
    ONDA_PICK=$(printf "$pick") "$TMP/ask" "$TMP/named_places" $CHIP 640 360 2>&1 > /dev/null | tr '\t' ' ' > "$TMP/made"
  if [ "$(grep -c '^seen post 5 .* still_one ' "$TMP/made")" = 2 ] && [ "$(grep -c '^thrower mover 7 .* moving_one ' "$TMP/made")" = 2 ]; then pass
  else flunk "what, asked with \"$pick\": another maker: $(grep '^seen\|^thrower' "$TMP/made" | tr '\n' ';')"; fi
done
# Why one sees a thing or not: film ... -why
"$TMP/places" 640 360 4 -why 12 24 2> /dev/null | tr '\t' ' ' > "$TMP/why"
why() { # WORDS: a line of the answer begins with them
  if grep -q "^$1" "$TMP/why"; then pass; else flunk "-why: no line \"$1\" in: $(tr '\n' ';' < "$TMP/why")"; fi
}
why "material caster"; why "kind post   12 "; why "kind mover   12 "; why "kind veil   12 "
if [ "$(grep -c '^kind' "$TMP/why")" = 6 ]; then pass; else flunk "-why: not the 6 kinds that are there"; fi
awk '$1 == "kind" {if ($3 != $4 + $6 + $7 + $8 + $9 + $10) bad = 1; n++} END {exit bad || !n}' "$TMP/why" && pass ||
  flunk "-why: the reasons are not as many as the triangles"
# Without a thing: the bytes of a film that never made it, strokes and shadows of all others, too.
never() { # NAME PICK FLAG...
  local name=$1 pick=$2 stage; shift 2
  film never places "$@" $STRICT "$TMP"/strict/*.o 2> /dev/null || { flunk "places.c does not compile with $*"; return; }
  for stage in 1 3 4; do
    ONDA_PICK=$(printf "$pick") "$TMP/places" $CHIP 640 360 $stage 0 6 2> /dev/null > "$TMP/picked"
    "$TMP/never" $CHIP 640 360 $stage 0 6 2> /dev/null > "$TMP/unmade"
    if [ -s "$TMP/picked" ] && cmp -s "$TMP/picked" "$TMP/unmade"; then pass; else flunk "$name, pass $stage: other bytes"; fi
  done
}
never "without a thing" 'without\tmover' -DNEVER=MOVER
never "without a still thing" 'without\tpost' -DNEVER=POST
never "without what only casts a shadow" 'without\tcaster' -DNEVER=HIDDEN_ONE
never "without a veil" 'without\tveil' -DNEVER=VEIL
never "without lines" 'without\tlines' -DNO_LINES
only=$(ONDA_PICK=$(printf 'only\tpost') "$TMP/places" 640 360 4 -why 12 24 2> /dev/null |
  awk -F '\t' '$1 == "kind" && $7 > 0 {printf "%s ", $2}')
if [ "$only" = "post " ]; then pass; else flunk "only the post: one sees $only"; fi
if ONDA_PICK=$(printf 'without\tnobody') "$TMP/places" 64 36 4 0 1 2>&1 > /dev/null | grep -q 'no material "nobody"'; then pass
else flunk "an unknown name is left out in silence"; fi

# ---- Material.ragged: the strokes of a flat wall stray over the edge between two tones ----
for r in 0 .15f; do
  if [ $CHIP ]; then film ragged ragged -DRAGGED=$r; else film ragged ragged -DRAGGED=$r $STRICT "$TMP"/strict/*.o; fi || flunk "ragged.c does not compile"
  "$TMP/ragged" $CHIP 320 180 3 0 1 2> /dev/null > "$TMP/ragged-$r"
done
tone() { "$TMP/pixels" 320 180 count $2 $3 0 $4 100 < "$TMP/ragged-$1" 2>&1; } # RAGGED COLOUR X0 X1, in percent
compare "a grazed wall has one tone" "$(tone 0 blue 0 50)" -eq 0
compare "ragged: strokes in the next tone" "$(tone .15f blue 0 50)" -gt 700
compare "ragged: not all strokes" "$(tone .15f green 0 50)" -gt 700
compare "ragged: a wall in full sun stays" "$(tone .15f red 50 100)" -eq "$(tone 0 red 50 100)"
# What goes through something and what stands still: film ... -faults. In layers.c the name of each shot says it.
if [ $CHIP ]; then film layers layers; else film layers layers $STRICT "$TMP"/strict/*.o; fi || flunk "layers.c does not compile"
faults() { "$TMP/$1" 426 240 4 -faults 0 336 24 2>> "$TMP/errors"; }
faults layers > "$TMP/faults"
SHOT=0
for right in through clean clean clean still clean clean; do
  said=$(awk -F '\t' -v from=$((SHOT * 48)) '($1 == "through" || $1 == "still") && $2 >= from && $2 < from + 48 {
    printf "%s%s", (n++ ? " " : ""), $1}' "$TMP/faults")
  SHOT=$((SHOT + 1))
  if [ "${said:-clean}" = $right ]; then pass; else flunk "-faults, shot $SHOT of layers.c: ${said:-clean}, not $right"; fi
done
fault() { # NAME PATTERN
  if tr '\t' ' ' < "$TMP/faults" | grep -qE "$2"; then pass; else flunk "-faults, $1: $(tr '\t\n' ' ;' < "$TMP/faults")"; fi
}
fault "the first shot, all of it" "^through 0 47 [0-9]+ flowing .* ball "
fault "the fifth shot, all of it" "^still 192 239 [0-9]+ sheet "
fault "what was looked at" "^looked [1-9][0-9]* [1-9][0-9]*$"
if [ $CHIP ]; then film early layers -DEARLY=1; else film early layers -DEARLY=1 $STRICT "$TMP"/strict/*.o; fi || flunk "layers.c does not compile"
faults early > "$TMP/faults"; fault "an early film" "^early$"
if grep -qE '^(through|still)' "$TMP/faults"; then flunk "-faults: an early film has veils"; else pass; fi
"$TMP/layers" 426 240 4 -layers 12 24 2>> "$TMP/errors" > "$TMP/faults"
fault "one picture: its groups" "^layer .*ball"; fault "one picture: the fault of two groups" "^fault [1-9][0-9]* [1-9][0-9]*$"
# The last picture of a shot is looked at twice in a row: still the answer is words, and no picture.
"$TMP/layers" 426 240 4 -layers 47 24 2>> "$TMP/errors" > "$TMP/faults"
fault "the last picture of a shot: the fault" "^fault [1-9][0-9]* [1-9][0-9]*$"
said=$(wc -c < "$TMP/faults")
if [ $said -lt 5000 ]; then pass; else flunk "-layers, the last picture of a shot: $said bytes, so a picture is among them"; fi
# Taken apart: each picture is what ONDA_PICK gives alone.
"$TMP/layers" $CHIP 426 240 4 -apart 12 24 "" "$(printf 'only\tball')" 2>> "$TMP/errors" > "$TMP/apart"
{ "$TMP/layers" $CHIP 426 240 4 12 13 24; ONDA_PICK=$(printf 'only\tball') "$TMP/layers" $CHIP 426 240 4 12 13 24; } \
  2>> "$TMP/errors" > "$TMP/alone"
if [ -s "$TMP/alone" ] && cmp -s "$TMP/apart" "$TMP/alone"; then pass; else flunk "-apart: other pictures than ONDA_PICK"; fi

# ---- what is no number is told of ----
# The fast build, too: with -ffast-math the C compiler takes it that there is no such thing.
for flags in "$STRICT" "$RELEASE ${CASTS-}"; do
  [ -z "$CHIP" ] || [ "$flags" = "$STRICT" ] || continue
  kind=strict; [ "$flags" = "$STRICT" ] || kind=release
  if [ $CHIP ]; then film lost lost && film whole lost -DHEALTHY=1
  else film lost lost $flags "$TMP"/$kind/*.o && film whole lost -DHEALTHY $flags "$TMP"/$kind/*.o; fi || flunk "lost.c does not compile"
  "$TMP/lost" $CHIP 320 180 4 0 24 2> "$TMP/lost.txt" > "$TMP/lost.rgb"
  says() { # WORDS: just one line has them
    if [ "$(grep -c -- "$1" "$TMP/lost.txt")" = 1 ]; then pass; else flunk "$kind: not one line with \"$1\": $(cat "$TMP/lost.txt")"; fi
  }
  says '^film: shot 1 "Corners": door, id 4: a corner of a triangle is no number'
  says '^film: shot 1 "Corners": wall, id 5: a triangle has a direction'
  says '^film: shot 2 "Others": door, id 4: a corner'
  says '^film: shot 2 "Others": a line has'; says '^film: shot 2 "Others": powder has'
  if [ "$(wc -l < "$TMP/lost.txt" | tr -d ' ')" = 5 ]; then pass; else flunk "$kind: not 5 lines: $(cat "$TMP/lost.txt")"; fi
  if [ "$(wc -c < "$TMP/lost.rgb" | tr -d ' ')" = $((320 * 180 * 3 * 24)) ]; then pass; else flunk "$kind: the rest is not drawn"; fi
  if "$TMP/whole" $CHIP 320 180 4 0 24 2>&1 > /dev/null | grep -q number; then flunk "$kind: numbers are taken for none"; else pass; fi
done

[ -s "$TMP/errors" ] && { echo "The films said:"; sort -u "$TMP/errors" | head -10; }
echo "engine${CHIP:+, drawn by the chip}: $GOOD passed, $BAD failed, $((SECONDS - STARTED)) s"
[ $BAD = 0 ] && echo PASSED || { echo FAILED; exit 1; }
