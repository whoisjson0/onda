#!/bin/bash
# Draws films made up out of numbers (tests/films/wild.c) with this engine and with that of another Onda, and
# compares pictures, sound, words and exit status. Finds what nobody thought of; for after a change that must
# not change any picture.
#
#   tests/wild.sh BASE [COUNT] [FIRST]     BASE: a folder with another Onda, built. 200 films, from number 1
#
# Both are built with the strict flags. This engine is built with the release flags as well: there it must end
# as it does with the strict ones, for -ffast-math can lead astray what is not a number.
# Where they differ, BASE is asked once more with the sanitizer: C does not say what becomes of a float too
# large for an int, or of none. Such films are named apart and do not fail. A real fault can hide behind that:
# if a change brings new ones, look at them. The same number gives another film with another compiler.
# ONDA_TEST_JOBS: films at a time [4].
# Exit status: 0 no difference but those; 1 some differ; 2 could not run.
set -u
HERE=$(cd "$(dirname "$0")" && pwd) || exit 2
REPO=$(dirname "$HERE")
usage() { sed -n '6s/^# *//p' "$0" >&2; exit 2; }
[ $# -ge 1 ] && [ $# -le 3 ] || usage
BASE=$(cd "$1" 2> /dev/null && pwd) && [ -f "$BASE/engine/onda.h" ] ||
  { echo "wild: there is no Onda in $1" >&2; exit 2; }
COUNT=${2:-200} FIRST=${3:-1} JOBS=${ONDA_TEST_JOBS:-4}
case $COUNT$FIRST$JOBS in *[!0-9]*) usage;; esac
mkdir -p "$REPO/build"
TMP=$(mktemp -d "$REPO/build/wild.XXXXXX") || exit 2
trap 'rm -rf "$TMP"' EXIT
STARTED=$SECONDS

STRICT=$(cat "$HERE/strict.flags")
case $(uname -m) in arm64 | aarch64) CPU=-mcpu=native ;; *) CPU=-march=native ;; esac
RELEASE="-O3 $CPU -ffast-math -flto -fno-common"
OPEN="$STRICT -fsanitize=float-cast-overflow"
build() ( # NAME ONDA_FOLDER FLAGS...
  name=$1 onda=$2 ENGINE_FLAGS=(); shift 2
  if ls "$onda"/engine/*.onda > /dev/null 2>&1; then
    . "$onda/tests/onda.sh"
    engine_from_onda "$onda/engine" "$TMP/made-$name" "$onda/bin/onda-language" || exit
  fi
  cc -std=gnu11 -w "$@" ${ENGINE_FLAGS[@]+"${ENGINE_FLAGS[@]}"} -I "$onda/engine" "$HERE/films/wild.c" \
    "$onda"/engine/*.c -o "$TMP/$name" -lm
)
build base "$BASE" $STRICT & one=$!
build this "$REPO" $STRICT & two=$!
build open "$BASE" $OPEN & three=$!
build release "$REPO" $RELEASE & four=$!
for job in $one $two $three $four; do wait $job || { echo "wild: the build failed" >&2; exit 2; }; done

draw() { # PROGRAM INTO: some pictures of film SEED, and its sound
  local n from
  n=$("$TMP/$1" $SIZE "$PASS" -n 2> /dev/null | tail -1 | cut -f 2)
  from=$((${n:-1} / 3))
  {
    "$TMP/$1" $SIZE "$PASS" $from $((from + 2 < ${n:-1} ? from + 2 : ${n:-1})); echo "status $?" >&2
    "$TMP/$1" $SIZE "$PASS" $((${n:-1} - 1)) "${n:-1}"; echo "status $?" >&2
    if [ $((SEED % 4)) = 0 ]; then "$TMP/$1" -sound; echo "status $?" >&2; fi
  } > "$2.out" 2> "$2.err"
}
film() { # NUMBER: a line for each thing that is wrong
  local at=$TMP/$1 sizes=("160 90" "96 160" "320 180" "16 16" "240 134")
  export SEED=$1 WILD=$(($1 % 3 + 1))
  SIZE=${sizes[$1 % 5]} PASS=$(($1 % 7 ? 4 : $1 % 3 + 1))
  draw base "$at.base"; draw this "$at.this"; draw release "$at.release"
  if ! cmp -s "$at.base.out" "$at.this.out" || ! cmp -s "$at.base.err" "$at.this.err"; then
    draw open "$at.open"
    if grep -q 'outside the range of representable values' "$at.open.err"; then echo "open $1"
    else
      echo "FAILED: film $1 (SEED=$SEED WILD=$WILD, $SIZE, pass $PASS):" \
        "$(cmp -l "$at.base.out" "$at.this.out" 2> /dev/null | wc -l | tr -d ' ') of" \
        "$(wc -c < "$at.base.out" | tr -d ' ') bytes differ." \
        "$(diff "$at.base.err" "$at.this.err" | head -4 | tr '\n' ' ')"
    fi
  fi
  [ "$(grep '^status' "$at.this.err")" = "$(grep '^status' "$at.release.err")" ] ||
    echo "FAILED: film $1 (SEED=$SEED WILD=$WILD, $SIZE, pass $PASS) ends otherwise with the release flags:" \
      "$(head -c 300 "$at.release.err" | tr '\n' ' ')"
  rm -f "$at".*
}
worker() { local i; for ((i = FIRST + $1; i < FIRST + COUNT; i += JOBS)); do film $i; done 2> /dev/null; }
for ((k = 0; k < JOBS; k++)); do worker $k > "$TMP/said.$k" & done
wait
cat "$TMP"/said.* > "$TMP/said"
grep '^FAILED' "$TMP/said" | sort -t ' ' -k 3n
BAD=$(grep '^FAILED' "$TMP/said" | awk '{ print $3 }' | sort -u | wc -l | tr -d ' ')
APART=$(awk '/^open/ { print $2 }' "$TMP/said" | sort -n | tr '\n' ' ')
[ -z "$APART" ] || echo "Other pictures, where C leaves open what becomes of a number: films $APART"
echo "wild: $COUNT films, $BAD failed, $(wc -w <<< "$APART" | tr -d ' ') apart, $((SECONDS - STARTED)) s"
[ "$BAD" = 0 ] && echo PASSED || { echo FAILED; exit 1; }
