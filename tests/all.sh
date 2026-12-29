#!/bin/bash
# Runs the test suites, independent ones side by side. "make test" builds, then calls this.
#
#   tests/all.sh              compare, engine, engine-chip, bridge, look, cli, build, video, language,
#                             library, picture, what, layers, install, play
#   tests/all.sh NAME...      only these
#   tests/all.sh --real       with cli-real (tests/cli.sh --real) as well
#
# ONDA_TEST_JOBS is how much runs at a time, 3 by default; 1 runs one suite after another. Each
# suite's output is in build/tests/NAME.log. It builds nothing: the suites need what "make" and
# "make strict" leave.
# Exit status: 0 every suite ended with 0; 1 one did not; 2 wrong use; 130, 143 or 129 stopped.
set -u
ROOT=$(cd "$(dirname "$0")/.." && pwd) || exit 2
LOGS=$ROOT/build/tests
ALL="compare engine engine-chip bridge look cli build video language library picture what layers install play" # in this order
# side by side: the longest first, and last those that run alone
FIRST="bridge cli video compare engine engine-chip look language library picture what layers install cli-real build play"
usage() { sed -n '4,7s/^# *//p' "$0" >&2; echo "NAME: $ALL cli-real" >&2; exit 2; }

JOBS=${ONDA_TEST_JOBS:-3}
case $JOBS in '' | *[!0-9]* | 0*) echo "tests: ONDA_TEST_JOBS is a number from 1 on" >&2; exit 2;; esac
REAL= NAMED=
for arg; do
  case $arg in
    --real) REAL=cli-real;;
    compare | engine | engine-chip | bridge | look | cli | build | video | language | library | picture | what | \
      layers | install | play | cli-real) NAMED="$NAMED $arg";;
    *) usage;;
  esac
done
WANTED=" ${NAMED:-$ALL} $REAL "
ORDER=$FIRST
[ "$JOBS" -gt 1 ] || ORDER="$ALL cli-real"
NAMES=()
for name in $ORDER; do
  case $WANTED in *" $name "*) ;; *) continue;; esac
  NAMES+=("$name")
done
N=${#NAMES[@]}

command_of() { # NAME: sets RUN. Through bash, so that a script without its x bit still runs.
  case $1 in
    compare) RUN=(/bin/bash tests/compare.sh "$ROOT/build/strict/film");;
    engine-chip) RUN=(/bin/bash tests/engine.sh --chip);;
    cli-real) RUN=(/bin/bash tests/cli.sh --real);;
    *) RUN=(/bin/bash "tests/$1.sh");;
  esac
}
# What runs beside what. tests/cli.sh gives up after 600 s, so it counts for two: less runs beside
# it. tests/video.sh, tests/language.sh, which runs three groups side by side, and tests/library.sh take
# much processor time and count for two as well. The two runs of cli.sh look for their programs by name,
# so they never run together. Some checks of tests/play.sh and tests/build.sh allow a picture or a
# compiler only seconds, so these two run alone.
weight() {
  local w=1
  case $1 in cli | cli-real | video | language | library) w=2;; build | play) w=$JOBS;; esac
  [ $w -le "$JOBS" ] || w=$JOBS
  echo $w
}

# ---- stopping ----
family() { # PID...: these, what they have started, and everything in the process groups of those
  ps -A -o pid= -o ppid= -o pgid= | awk -v roots="$*" -v self=$$ '
    { pid[NR] = $1; up[$1] = $2; group[$1] = $3 }
    END {
      n = split(roots, r, " ")
      for (i = 1; i <= n; i++) { want[r[i]] = 1; led[r[i]] = 1 }
      do {
        more = 0
        for (i = 1; i <= NR; i++) {
          p = pid[i]
          if (p in want || p == self || !(up[p] in want || group[p] in led)) continue
          want[p] = 1; more = 1
          if (group[p] != group[self]) led[group[p]] = 1
        }
      } while (more)
      for (i = 1; i <= NR; i++) if (pid[i] in want) print pid[i]
    }'
}
end_all() { # PID...: TERM, and KILL for what is still there after 10 s
  local pids pid left i
  pids=$(family "$@")
  [ -n "$pids" ] || return 0
  kill -TERM $pids 2> /dev/null
  kill -CONT $pids 2> /dev/null
  for ((i = 0; i < 100; i++)); do
    left=
    for pid in $pids; do ! kill -0 $pid 2> /dev/null || left="$left $pid"; done
    [ -n "$left" ] || return 0
    sleep .1
  done
  # not TERM again for what appeared meanwhile: it may be a suite removing its temporary folder
  kill -KILL $(family $left) 2> /dev/null
}
STATE=() PIDS=() BEGAN=()
stopped() { # STATUS
  trap '' INT TERM HUP
  local i roots= names=
  for ((i = 0; i < N; i++)); do
    [ "${STATE[i]}" != running ] || { roots="$roots ${PIDS[i]}"; names="$names ${NAMES[i]}"; }
  done
  echo "tests: stopped; ending:${names:- nothing}" >&2
  [ -z "$roots" ] || end_all $roots 2> /dev/null
  wait 2> /dev/null
  exit "$1"
}

# ---- running ----
cd "$ROOT" && mkdir -p "$LOGS" || exit 2
for ((i = 0; i < N; i++)); do STATE[i]=waiting; rm -f "$LOGS/${NAMES[i]}.log"; done
trap 'stopped 130' INT
trap 'stopped 143' TERM
trap 'stopped 129' HUP

start() { # INDEX
  command_of "${NAMES[$1]}"
  # A process group of its own for each suite, so that it can be ended with all it has started.
  # The shell around it puts bash's word of a killed suite into the log.
  set -m
  ( "${RUN[@]}"; exit $? ) < /dev/null > "$LOGS/${NAMES[$1]}.log" 2>&1 &
  PIDS[$1]=$!
  set +m
  BEGAN[$1]=$SECONDS
  STATE[$1]=running
}
GOOD=0 BAD=0 SKIPPED=0 FAILED=
ended() { # INDEX STATUS
  local name=${NAMES[$1]} log line word
  log=$LOGS/$name.log
  # what a suite that was killed has left behind
  ! kill -0 -- "-${PIDS[$1]}" 2> /dev/null || end_all "${PIDS[$1]}"
  line=$(grep -v -e '^[[:space:]]*$' -e '^tests/all\.sh: line ' -e '^PASSED$' -e '^FAILED$' "$log" 2> /dev/null | tail -1)
  if [ "$2" != 0 ]; then
    BAD=$((BAD + 1)) FAILED="$FAILED $name"
    word="FAILED"
    if [ "$2" -gt 128 ]; then line="ended by signal $(($2 - 128)); $line"; else line="status $2; $line"; fi
  elif grep -qE '^(engine|bridge|look|play|build|video|language|library): skipped, ' "$log"; then
    SKIPPED=$((SKIPPED + 1))
    word=skipped
  else
    GOOD=$((GOOD + 1))
    word=passed
    ! grep -qE '^skipped: |: the rest skipped' "$log" || word="passed, parts skipped"
  fi
  printf '%-11s %s, %d s: %.130s\n' "$name" "$word" $((SECONDS - BEGAN[$1])) "$line"
}

suites=suites; [ $N != 1 ] || suites=suite
echo "tests: $N $suites, $JOBS at a time, logs in $LOGS/"
left=$N
while [ $left -gt 0 ]; do
  used=0 cli=0
  for ((i = 0; i < N; i++)); do
    [ "${STATE[i]}" = running ] || continue
    if kill -0 "${PIDS[i]}" 2> /dev/null; then
      used=$((used + $(weight "${NAMES[i]}")))
      case ${NAMES[i]} in cli | cli-real) cli=1;; esac
    else
      wait "${PIDS[i]}" 2> /dev/null
      status=$?
      STATE[i]=done
      left=$((left - 1))
      ended $i $status
    fi
  done
  for ((i = 0; i < N; i++)); do
    [ "${STATE[i]}" = waiting ] || continue
    w=$(weight "${NAMES[i]}")
    [ $((used + w)) -le "$JOBS" ] || continue
    case ${NAMES[i]} in cli | cli-real) [ $cli = 0 ] || continue; cli=1;; esac
    start $i
    used=$((used + w))
  done
  [ $left = 0 ] || sleep 1
done

for name in $FAILED; do
  echo
  echo "==== $name: the last 40 lines of $LOGS/$name.log"
  tail -40 "$LOGS/$name.log"
done
[ $BAD = 0 ] || echo
echo "tests: $GOOD passed, $BAD failed${FAILED:+ ($(echo $FAILED))}, $SKIPPED skipped, $SECONDS s; logs: $LOGS/NAME.log"
[ $BAD = 0 ] && echo PASSED || { echo FAILED; exit 1; }
