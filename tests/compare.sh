#!/bin/bash
# Proves that a build of the film draws the same bytes as the reference.
#
#   tests/compare.sh [PROGRAM]              the moments in tests/moments.txt
#   tests/compare.sh --full SHOT [PROGRAM]  every frame of one shot, 1 to 25 as in SHOTS.txt
#   tests/compare.sh --self                 the reference against itself
#
# PROGRAM defaults to build/strict/film. Build it with the flags in tests/strict.flags,
# or rounding alone will make frames differ.
# Exit status: 0 only if every frame matched, 1 if some differ, 2 if the test could not run.
set -u
unset BLOG # film writes no frames when it is set
ROOT=$(cd "$(dirname "$0")/.." && pwd) || exit 2
REF_SRC=$ROOT/reference/sierra-night-train/film.c
REF_SHA=bbd61b624def6687badf30740dffa14f1b152c171e6701567117e7ac52c3210d
# shot ids in film order; the program does not print them
IDS="0 1 2 3 4 5 6 20 21 22 23 7 8 9 10 11 12 13 14 15 16 17 18 19 25"
OUT=$ROOT/build/compare
stop() { echo "compare: $*" >&2; exit 2; }
SHA256=$(command -v sha256sum || echo "shasum -a 256")
usage() { sed -n '4,6s/^# *//p' "$0" >&2; exit 2; }

MODE=moments SHOT=
case "${1:-}" in
  --self) MODE=self; shift; [ $# -eq 0 ] || usage;;
  --full) MODE=full; SHOT=${2:-}; [ $# -ge 2 ] || usage; shift 2;;
  -*) usage;;
esac
[ $# -le 1 ] || usage

[ "$($SHA256 < "$REF_SRC" | cut -d' ' -f1)" = "$REF_SHA" ] ||
  stop "$REF_SRC is missing or is not the original reference"
mkdir -p "$OUT" || exit 2
RUN=$(mktemp -d "$OUT/run.XXXXXX") || exit 2
trap 'rm -rf "$RUN"' EXIT

# Built when the source, the flags or the compiler change.
FLAGS=$(cat "$ROOT/tests/strict.flags") && [ -n "$FLAGS" ] || stop "no tests/strict.flags"
KEY=$( { echo "$REF_SHA $FLAGS"; cc --version; cat "$ROOT/tests/framecmp.c"; } | $SHA256 | cut -c1-16)
BIN=$OUT/$KEY
if [ ! -d "$BIN" ]; then
  echo "building the reference"
  mkdir "$RUN/bin" &&
    cc $FLAGS -w "$REF_SRC" -o "$RUN/bin/reference" -lm &&
    cc -O2 -Wall -Wextra "$ROOT/tests/framecmp.c" -o "$RUN/bin/framecmp" || stop "build failed"
  mv "$RUN/bin" "$BIN" 2>/dev/null || [ -x "$BIN/framecmp" ] || stop "cannot write $BIN"
fi
REF=$BIN/reference

if [ $MODE = self ]; then PROG=$REF; else PROG=${1:-$ROOT/build/strict/film}; fi
if [ ! -f "$PROG" ] || [ ! -x "$PROG" ]; then
  if [ $# -eq 0 ]; then
    stop "there is no engine film at $PROG yet. Nothing was compared. Build it, or give the path of a program."
  fi
  stop "$PROG is not a program. Nothing was compared."
fi
PROG=$(cd "$(dirname "$PROG")" && pwd)/$(basename "$PROG")

"$REF" 320 180 4 -n > "$RUN/ref.n" || stop "the reference cannot list its shots"
"$PROG" 320 180 4 -n > "$RUN/prog.n" 2>/dev/null
if ! cmp -s "$RUN/ref.n" "$RUN/prog.n"; then
  echo "DIFF the shot lists are not the same (reference <, tested >)"
  diff "$RUN/ref.n" "$RUN/prog.n"
  exit 1
fi
# A film in Onda has no ids: it numbers its shots from 1, so it knows no shot 0.
"$PROG" 32 18 1 -s 0:0 > /dev/null 2>&1 || export BY_PLACE=1
paste <(tr ' ' '\n' <<< "$IDS") "$RUN/ref.n" > "$RUN/shots"

if [ $MODE = full ]; then
  case $SHOT in '' | *[!0-9]*) stop "give a shot number, 1 to 25";; esac
  awk -F'\t' -v s="$SHOT" 'NR == s + 0 { # three parts, one per pair of processes
      n = $3 - $2; for (i = 0; i < 3; i++)
        print "854x480 4 r", $2 + int(n * i / 3), $2 + int(n * (i + 1) / 3) }' "$RUN/shots" > "$RUN/jobs"
  [ -s "$RUN/jobs" ] || stop "there is no shot $SHOT, only 1 to 25"
else
  sed 's/#.*//' "$ROOT/tests/moments.txt" | awk 'NF' > "$RUN/jobs"
  for id in $IDS; do
    grep -q " 4 s $id " "$RUN/jobs" || stop "tests/moments.txt has no finished frame of shot id $id"
  done
fi
DUE=$(awk '{n += $3 == "s" ? NF - 4 : $5 - $4} END {print n + 0}' "$RUN/jobs")

job() {
  local n=$1 size=$2 pass=$3 kind=$4; shift 4
  [ "$kind" = s ] && set -- -s "$@"
  "$BIN/framecmp" "$REF" "$PROG" "$RUN/shots" "$RUN/$n.err" "${size%x*}" "${size#*x}" "$pass" "$@" > "$RUN/$n.out"
  local st=$?
  if [ $st -ne 0 ] && [ $st -ne 1 ]; then
    echo "      in: $size pass $pass $*" >> "$RUN/$n.out"
    tail -n 3 "$RUN/$n.err" 2>/dev/null | sed 's/^/      /' >> "$RUN/$n.out"
  fi
}
export -f job
export BIN REF PROG RUN
SECONDS=0
# Each job runs two programs, so this is six at a time.
awk '{print NR, $0}' "$RUN/jobs" | xargs -P 3 -L 1 bash -c 'job "$@"' _

for ((i = 1; i <= $(wc -l < "$RUN/jobs"); i++)); do cat "$RUN/$i.out"; done > "$RUN/all"
grep -v '^DONE' "$RUN/all"
SEEN=$(awk '/^DONE/ {n += $2} END {print n + 0}' "$RUN/all")
BAD=$(grep -c "^DIFF" "$RUN/all")
echo "$SEEN of $DUE frames compared, $BAD differ, ${SECONDS} s: $PROG"
if [ $MODE = moments ] && [ "$BAD" -gt $((DUE / 2)) ]; then
  echo "Most frames differ. Was the program built with the flags in tests/strict.flags?"
fi
if [ "$SEEN" -ne "$DUE" ] || [ "$DUE" -eq 0 ]; then echo "FAILED: the test did not finish"; exit 2; fi
if [ "$BAD" -ne 0 ]; then echo "FAILED"; exit 1; fi
echo "PASSED"
