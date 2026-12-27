#!/bin/sh
# Draws the pictures of README.md again: ./pictures.sh [NAME...]
#   ./pictures.sh                   all of them
#   ./pictures.sh sea-train beam    only these; a library by its own name
# They come from this film, from ../to-the-sea and from the examples in ../../library, and go to docs/media/page
# (TO=FOLDER: elsewhere). Needs onda and ffmpeg. The river film has 5 million triangles and takes the longest to start.
set -e
cd "$(dirname "$0")"
here=$PWD; root=$(cd ../.. && pwd)
to=${TO:-$root/docs/media/page}; mkdir -p "$to"; to=$(cd "$to" && pwd)
onda=${ONDA:-$root/bin/onda}
asked=" $* "
wanted() { [ "$asked" = "  " ] || case "$asked" in *" $1 "*) ;; *) return 1 ;; esac; }
picture() { # name, moment, size, pass, quality of the JPG (2 best): of the film in this folder
  made=$("$onda" still "$2" --size "$3" --pass "$4" | sed -n 's/^done: \(.*\.png\) (.*/\1/p')
  ffmpeg -v error -y -i "$made" -q:v "$5" "$to/$1.jpg" < /dev/null
  echo "$to/$1.jpg"
}
copy_of() { # folder: its film, without what was built there, into .onda/NAME here, and goes there
  work=$here/.onda/$(basename "$1"); rm -rf "$work"; mkdir -p "$work"
  for one in "$1"/*; do case ${one##*/} in out) ;; *) cp -R "$one" "$work/" ;; esac; done
  cd "$work"
}

# this film
while read -r name at size pass quality; do
  if wanted "$name"; then picture "$name" "$at" "$size" "$pass" "$quality"; fi
done << 'END'
pass-1 5 1200x674 1 4
pass-2 9 1200x674 2 4
pass-3 13 1200x674 3 4
pass-4 17 1200x674 4 4
films 21 1600x800 4 4
start 25 1600x800 4 4
speed 38 1600x800 4 4
read-on 42 1600x800 4 4
END
if wanted language; then
  made=$("$onda" render 8 --size 960x540 --quality high | sed -n 's/^done: \(.*\.mp4\) (.*/\1/p')
  sh still_paper.sh "$made" "$to/language.gif"; echo "$to/language.gif"
fi

# the river film; "river" is its title with another word, written by river.patch
if wanted river; then
  (copy_of ../to-the-sea; patch -s -p1 < "$here/river.patch"; picture river 1:07 1600x900 4 4)
fi
while read -r name at size; do
  if wanted "$name"; then [ -d .onda/sea ] || { (copy_of ../to-the-sea); rm -rf .onda/sea; mv .onda/to-the-sea .onda/sea; }
    (cd .onda/sea; picture "$name" "$at" "$size" 4 4); fi
done << 'END'
sea-train 3:17.4 1600x900
sea-leaf 0:00.5 800x450
sea-title 1:07 800x450
sea-mill 1:45.5 800x450
sea-gorge 2:57.7 800x450
sea-starlings 3:47.2 800x450
sea-night 5:03.4 800x450
END
rm -rf .onda/sea .onda/to-the-sea

# the hut of a new film, with the first code of "onda guide lightning" at its end
if wanted storm; then
  (copy_of "$root/templates/onda"; sed 's/@TITLE@/the storm/; s/@DRAW@/metal/' "$root/templates/onda.conf" > onda.conf
    sed -i.bak 's/@TITLE@/the storm/' film.onda; "$onda" add lightning > /dev/null
    awk '/^```onda/ { on = 1; next } /^```/ && on { exit } on' library/lightning/GUIDE.md >> film.onda
    picture storm 0:10.02 1600x800 4 4); rm -rf .onda/onda
fi

# the example of each library
while read -r name at; do
  if wanted "$name"; then
    (copy_of "$root/library/$name/example"; "$onda" add "$name" > /dev/null; picture "lib-$name" "$at" 640x360 4 4)
    rm -rf ".onda/example"; fi
done << 'END'
beam 3
bodies 3.5
cliff 3
cloth 1.5
cumulus 4
field 5.2
letters 1.2
lightning 1.12
mist 3
overcast 4
rain 4
sea 4
smoke 3
spray 2.5
trees 4
walls 3
wind 5
END
