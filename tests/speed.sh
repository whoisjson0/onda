#!/bin/bash
# Is a changed engine faster? Draws the same frames with two engine folders in turn.
#
#   tests/speed.sh [-n RUNS] [-f FILM_FOLDER] OLD_ENGINE NEW_ENGINE [FIRST:END...]
#
# By default 3 runs of the train film's four ranges in docs/ENGINE.md, section 8. Each number is the
# least of the runs: thousand millions of CPU cycles, set-up included (Mac: /usr/bin/time -l; Linux:
# the kernel's counters), or seconds of user time where cycles are not to be had. Instructions hardly
# depend on what else the machine does; under 3% of cycles is noise. CC names another compiler.
# Exit status: 0 measured, 2 it could not.
set -u
HERE=$(cd "$(dirname "$0")" && pwd) || exit 2
stop() { echo "speed: $*" >&2; exit 2; }
usage() { sed -n '4s/^# *//p' "$0" >&2; exit 2; }
RUNS=3 FILM=$HERE/../workspaces/sierra-night-train
while getopts n:f: o; do
  case $o in n) RUNS=$OPTARG;; f) FILM=$OPTARG;; *) usage;; esac
done
shift $((OPTIND - 1))
[ $# -ge 2 ] || usage
case $RUNS in '' | 0 | *[!0-9]*) usage;; esac
OLD=$1 NEW=$2; shift 2
[ $# -gt 0 ] || set -- 480:484 1300:1308 2300:2304 2600:2604
for folder in "$OLD" "$NEW"; do [ -f "$folder/onda.h" ] || stop "there is no engine in $folder"; done
ls "$FILM"/*.c > /dev/null 2>&1 || stop "there is no film in $FILM"
TMP=$(mktemp -d) || exit 2
trap 'rm -rf "$TMP"' EXIT
CC=${CC:-cc}

FLAGS="-std=gnu11 -O3 -ffast-math -fno-common" # what onda builds with
case $(uname -m) in arm64 | aarch64) FLAGS="$FLAGS -mcpu=native";; *) FLAGS="$FLAGS -march=native";; esac
if [ "$(uname)" = Darwin ]; then FLAGS="$FLAGS -flto"; else FLAGS="$FLAGS -flto=auto"; fi
. "$HERE/onda.sh"
build() { # ENGINE_FOLDER NAME
  engine_from_onda "$1" "$TMP/$2.onda" "$HERE/../bin/onda-language" &&
    $CC $FLAGS $CASTS -I "$1" ${ENGINE_FLAGS[@]+"${ENGINE_FLAGS[@]}"} "$FILM"/*.c "$1"/*.c -o "$TMP/$2" -lm ||
    stop "the $2 engine does not build"
}
build "$OLD" old
build "$NEW" new

UNIT=cycles
if [ "$(uname)" = Linux ]; then
  cat > "$TMP/count.c" << 'C'
// count OUT PROGRAM ARGS...: writes the cycles and instructions PROGRAM takes outside the kernel
#include <linux/perf_event.h>
#include <stdio.h>
#include <string.h>
#include <sys/syscall.h>
#include <sys/wait.h>
#include <unistd.h>
static int counter(int pid, int what) {
  struct perf_event_attr a;
  memset(&a, 0, sizeof a);
  a.size = sizeof a;
  a.type = PERF_TYPE_HARDWARE;
  a.config = what;
  a.disabled = a.enable_on_exec = a.inherit = a.exclude_kernel = a.exclude_hv = 1;
  return syscall(SYS_perf_event_open, &a, pid, -1, -1, 0);
}
int main(int argc, char **argv) {
  int go[2], status;
  char c = 0;
  long long cycles, instructions;
  if (argc < 3 || pipe(go))
    return 2;
  int pid = fork();
  if (pid == 0) {
    close(go[1]);
    if (read(go[0], &c, 1) == 1)
      execv(argv[2], argv + 2);
    _exit(127);
  }
  int a = counter(pid, PERF_COUNT_HW_CPU_CYCLES), b = counter(pid, PERF_COUNT_HW_INSTRUCTIONS);
  int allowed = a >= 0 && b >= 0;
  if (allowed && write(go[1], &c, 1) != 1)
    return 2;
  close(go[1]);
  waitpid(pid, &status, 0);
  if (!allowed || read(a, &cycles, 8) != 8 || read(b, &instructions, 8) != 8 || !cycles)
    return 3;
  FILE *out = fopen(argv[1], "w");
  if (!out)
    return 2;
  fprintf(out, "%lld %lld\n", cycles, instructions);
  return fclose(out) || status ? 1 : 0;
}
C
  $CC -O1 -D_GNU_SOURCE "$TMP/count.c" -o "$TMP/count" 2> /dev/null &&
    "$TMP/count" "$TMP/said" /bin/true || UNIT=seconds
fi

run() { # PROGRAM FIRST END: "cycles instructions", or "seconds 0"
  if [ "$(uname)" = Darwin ]; then
    /usr/bin/time -l "$1" 1706 960 4 "$2" "$3" 2> "$TMP/said" > /dev/null || return 1
    awk '/cycles elapsed/ {c = $1} /instructions retired/ {i = $1} END {if (!c) exit 1; print c, i}' "$TMP/said"
  elif [ $UNIT = cycles ]; then
    "$TMP/count" "$TMP/said" "$1" 1706 960 4 "$2" "$3" > /dev/null && cat "$TMP/said"
  else
    (TIMEFORMAT=%U; time "$1" 1706 960 4 "$2" "$3" > /dev/null) 2> "$TMP/said" &&
      awk 'NF == 1 && $1 > 0 {s = $1} END {if (!s) exit 1; print s, 0}' "$TMP/said"
  fi
}

echo "least of $RUNS runs, 1706x960 in pass 4, $($CC --version | head -1); load $(uptime | sed 's/.*load average[s]*: *//')"
if [ $UNIT = cycles ]; then echo "frames          cycles old     new  change   instructions old     new  change"
else echo "frames       user time old     new  change"; fi
for range; do
  case $range in *[!0-9:]* | *:*:* | :* | *:) stop "a range is written FIRST:END, not $range";; *:*) ;; *) stop "a range is written FIRST:END, not $range";; esac
  : > "$TMP/old.n"; : > "$TMP/new.n"
  for ((i = 0; i < RUNS; i++)); do
    for which in old new; do
      run "$TMP/$which" "${range%:*}" "${range#*:}" >> "$TMP/$which.n" ||
        stop "the $which engine did not draw frames $range: $(tail -n 1 "$TMP/said")"
    done
  done
  for which in old new; do
    awk 'NR == 1 || $1 < a {a = $1} NR == 1 || $2 < b {b = $2} END {print a, b}' "$TMP/$which.n"
  done | awk -v range="$range" -v unit=$UNIT '
    NR == 1 {a = $1; b = $2}
    NR == 2 && unit == "cycles" {printf "%-12s %13.2f %7.2f %+6.1f%% %18.2f %7.2f %+6.1f%%\n", range,
      a / 1e9, $1 / 1e9, ($1 / a - 1) * 100, b / 1e9, $2 / 1e9, ($2 / b - 1) * 100}
    NR == 2 && unit != "cycles" {printf "%-12s %13.2f %7.2f %+6.1f%%\n", range, a, $1, ($1 / a - 1) * 100}'
done
