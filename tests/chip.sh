# chip.sh: builds one program that holds both engines out of a film's folder, with the flags onda
# builds with, so that "film" and "film -chip" differ only in how they draw. Read with "." by look.sh
# and engine.sh, which set REPO and TMP first.
. "$(dirname "${BASH_SOURCE[0]}")/onda.sh"
CHIP_FLAGS="-std=gnu11 -O3 -mcpu=native -ffast-math -flto -Wall -fno-common -DONDA_METAL $CASTS"

chip_tool() { # makes $TMP/pull, which writes a film's text for the chip
  cc -std=gnu11 -O2 "$REPO/tests/bridge/pull.c" $(ls "$REPO"/cli/*.c | grep -v /onda.c) -o "$TMP/pull"
}

chip_compile() { # ENGINE_FOLDER SOURCE OBJECT
  local objc=
  case $2 in *.m) objc=-fobjc-arc;; esac
  cc $CHIP_FLAGS $objc -I "$1" ${ENGINE_FLAGS[@]+"${ENGINE_FLAGS[@]}"} -c "$2" -o "$3"
}

chip_engine() { # ENGINE_FOLDER OBJECT_FOLDER: the part that is the same for every film
  local file pid pids=
  engine_from_onda "$1" "$2" "$REPO/bin/onda-language" || return
  mkdir -p "$2"
  for file in "$1"/*.c "$1"/*.m; do
    chip_compile "$1" "$file" "$2/$(basename "$file").o" & pids="$pids $!"
  done
  for pid in $pids; do wait $pid || return; done
}

# A film in Onda becomes OUT_FOLDER/film.c. At 24 frames a second, as the engine draws single moments.
chip_from_onda() { # FILM_FOLDER OUT_FOLDER
  local compiler=$REPO/bin/onda-language
  [ -x "$compiler" ] || { echo "there is no $compiler. Run make"; return 1; }
  mkdir -p "$2" && (cd "$1" && "$compiler" film --rate 24 "$REPO/language/own" "$2" *.onda) || return
  ! grep '^// no chip: ' "$2/film.c"
}

# OWN: language/own, if the film was in Onda.
chip_text() { # ENGINE_FOLDER FILM_FOLDER OUT [OWN]: OUT.metal, OUT.c and OUT.o
  (cd "$2" && FILM_OWN=${4:-} "$TMP/pull" "$1" "$3.metal" "$3.c" *.c) > "$3.why" || { cat "$3.why"; return 1; }
  cc $CHIP_FLAGS -fno-lto -I "$1" -c "$3.c" -o "$3.o"
}

# One .c file of a film, in the form that chip_text gave to it: as cli/build.c does it.
chip_film_file() { # TEXT FILE OBJECT FLAG...
  local made=$1.metal.d/$(basename "$2") file=$2 object=$3 near
  near=$(dirname "$2"); shift 3
  [ -f "$made" ] && file=$made
  cc "$@" -iquote "$near" -c "$file" -o "$object"
}

chip_film() { # OUT ENGINE_FOLDER OBJECT_FOLDER FILM_FOLDER
  local file n=0 folder=$4 own=
  mkdir -p "$1.d" || return
  if ls "$4"/*.onda > /dev/null 2>&1; then
    folder=$1.d/from-onda own=$REPO/language/own
    chip_from_onda "$4" "$folder" || return
  fi
  chip_text "$2" "$folder" "$1.d/text" "$own" || return
  for file in "$folder"/*.c; do
    n=$((n + 1))
    chip_film_file "$1.d/text" "$file" "$1.d/film$n.o" $CHIP_FLAGS -I "$2" \
      ${own:+-I "$own" -DONDA_CHIP=1 -w} || return
  done
  chip_link "$1" "$3"/*.o "$1.d"/film*.o "$1.d/text.o"
}

chip_link() { # OUT OBJECT...
  local out=$1; shift
  cc $CHIP_FLAGS "$@" -o "$out" -lm -framework Foundation -framework Metal
}

# Prints why this machine cannot draw with a chip; nothing if it can, or if something else is wrong.
chip_missing() { # PROGRAM
  [ "$(uname)" = Darwin ] || { echo "there is no Metal here"; return; }
  [ $# = 0 ] || "$1" -chip -check 2>&1 |
    sed -nE 's/^film: (.*(no graphics chip|must be an Apple M1|needs macOS 15).*)/\1/p'
}
