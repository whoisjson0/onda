#!/bin/bash
# Installs Onda: gets what it needs, builds it, puts "onda" on the PATH and draws one picture as a proof.
#
#   curl -fsSL https://raw.githubusercontent.com/whoisjson0/onda/main/install.sh | bash
#   curl -fsSL .../install.sh | bash -s -- --dir DIR     with options; --help shows them
#   ./install.sh                                         from a checkout: builds that one
#
# For the setup script of a cloud environment, a Dockerfile, or by hand; where nobody can answer it asks nothing.
# Run it again to bring Onda up to date. A checkout that somebody works in is built as it is, never changed.
# Packages come from apt-get (Debian, Ubuntu) or Homebrew (Mac).
# Exit status: 0 Onda works; 1 it does not, and the last lines say why; 2 wrong use.
set -u

say() { echo "onda: $*"; }
fail() { echo "onda: $*" >&2; exit 1; }
wrong() { echo "onda: $*. --help shows what there is" >&2; exit 2; }
have() { command -v "$1" > /dev/null 2>&1; }
quiet() { # WHAT COMMAND...: its output is shown only if it fails
  local what=$1; shift
  "$@" > "$WORK/log" 2>&1 < /dev/null && return
  tail -40 "$WORK/log" >&2
  fail "$what failed; above is the end of what it said"
}
is_onda() { [ -f "$1/engine/onda.h" ] && [ -f "$1/cli/onda.c" ] && [ -f "$1/Makefile" ]; }

usage() {
  cat << 'U'
install.sh [--dir DIR] [--bin DIR] [--ref REF] [--no-deps]
  --dir DIR    where Onda lies or shall lie; ~/.onda as usual, or the checkout that holds install.sh
  --bin DIR    where the link "onda" goes; as usual /usr/local/bin, or ~/.local/bin if that is not writable
  --ref REF    a branch, a tag or a full commit instead of main; only for a copy that install.sh fetched
  --no-deps    install no packages: say what is missing, and stop
ONDA_REPO=URL fetches from a fork.
U
}

# ---- packages
missing() { # sets NEED: the programs that are not there
  NEED=
  local i
  for i in cc make ffmpeg ffprobe $1; do have "$i" || NEED="$NEED $i"; done
  # a compiler without the headers of the C library is there, but of no use
  if have cc && ! echo '#include <math.h>' | cc -E - > /dev/null 2>&1; then NEED="$NEED C-headers"; fi
  NEED=${NEED# }
}
as_root() {
  if [ "$(id -u)" = 0 ]; then "$@"; else sudo "$@"; fi
}
apt_packages() {
  local i names=
  for i in $NEED; do
    case $i in
      cc | C-headers) names="$names gcc libc6-dev";;
      ffmpeg | ffprobe) names="$names ffmpeg";;
      git) names="$names git ca-certificates";;
      *) names="$names $i";;
    esac
  done
  printf '%s\n' $names | sort -u | tr '\n' ' '
}
apt() { as_root env DEBIAN_FRONTEND=noninteractive apt-get -o DPkg::Lock::Timeout=120 "$@"; }
get_packages() { # MORE: programs that are needed, too
  missing "$1"
  [ -n "$NEED" ] || return 0
  [ "$DEPS" = 1 ] || fail "missing: $NEED. Install them, or leave out --no-deps"
  if [ "$(uname)" = Darwin ]; then
    case " $NEED " in *" cc "* | *" make "* | *" git "* | *" C-headers "*)
      fail "missing: Apple's command line tools. Run xcode-select --install, then this again";; esac
    have brew || fail "missing: $NEED. Install Homebrew (https://brew.sh), then run this again"
    say "installing ffmpeg"
    quiet "brew install ffmpeg" brew install ffmpeg
  elif have apt-get; then
    local names; names=$(apt_packages)
    # sudo may ask for a password only where somebody can answer
    if [ "$(id -u)" != 0 ]; then
      have sudo && { sudo -n true 2> /dev/null || [ -t 2 ]; } ||
        fail "missing: $NEED. Only root can install them: apt-get install $names"
    fi
    say "installing $names"
    # The lists that are there may do. They are fetched if not; one broken source among them is no reason to stop.
    if ! apt install -y --no-install-recommends $names > "$WORK/log" 2>&1 < /dev/null; then
      apt update > "$WORK/update" 2>&1 < /dev/null || { say "apt-get update had errors:"; grep '^[EW]:' "$WORK/update" | head -5; } >&2
      quiet "apt-get install" apt install -y --no-install-recommends $names
    fi
  else
    fail "missing: $NEED. This script knows only apt-get and Homebrew; install them by hand, then run it again"
  fi
  missing "$1"
  [ -z "$NEED" ] || fail "still missing after the install: $NEED"
}

# ---- the source
fetch() { # DIR: puts $REF there, and notes in refs/onda/installed what it was
  git -C "$1" fetch -q --depth 1 "$REPO" "$REF" &&
    git -C "$1" -c advice.detachedHead=false checkout -q --detach FETCH_HEAD &&
    git -C "$1" update-ref refs/onda/installed HEAD
}
untouched() { # DIR: fetched by this script, and nobody has changed or committed anything since
  local was now changes
  was=$(git -C "$1" rev-parse -q --verify refs/onda/installed 2> /dev/null) &&
    now=$(git -C "$1" rev-parse -q --verify HEAD) && [ "$was" = "$now" ] &&
    ! git -C "$1" symbolic-ref -q HEAD > /dev/null &&
    changes=$(git -C "$1" status --porcelain) && [ -z "$changes" ]
}
get_source() {
  if is_onda "$DIR"; then
    if [ "$OWN" = 1 ]; then
      say "building $DIR as it is"
    elif untouched "$DIR"; then
      say "bringing $DIR up to date"
      if ! fetch "$DIR" > "$WORK/log" 2>&1; then
        cat "$WORK/log" >&2
        [ -z "$ASKED_REF" ] || fail "cannot fetch $REF from $REPO"
        say "cannot fetch from $REPO; going on with what is there" >&2
      fi
    else
      [ -z "$ASKED_REF" ] || fail "$DIR has changes, or was not fetched by this script: --ref would lose them"
      say "$DIR has changes, or was not fetched by this script: building it as it is"
    fi
    return
  fi
  [ ! -e "$DIR" ] || { [ -d "$DIR" ] && [ -z "$(ls -A "$DIR")" ]; } ||
    fail "$DIR is there and is not Onda. Take another folder with --dir"
  say "fetching $REF from $REPO into $DIR"
  mkdir -p "$(dirname "$DIR")" || fail "cannot make $(dirname "$DIR")"
  # beside it first, so that a broken download never looks like Onda
  PART=$(mktemp -d "$DIR.XXXXXX") && chmod 755 "$PART" || fail "cannot write beside $DIR"
  quiet "git init" git init -q "$PART"
  quiet "fetching $REF from $REPO" fetch "$PART"
  is_onda "$PART" || fail "$REF of $REPO is not Onda"
  [ ! -d "$DIR" ] || rmdir "$DIR" || fail "cannot replace $DIR"
  mv "$PART" "$DIR" || fail "cannot make $DIR"
  PART=
}

# ---- the command
put_link() {
  local link to
  if [ -z "$BIN" ]; then
    BIN=/usr/local/bin
    { [ -d "$BIN" ] && [ -w "$BIN" ]; } || BIN=$HOME/.local/bin
  fi
  mkdir -p "$BIN" && BIN=$(cd "$BIN" && pwd) || fail "cannot make $BIN"
  link=$BIN/onda
  [ "$link" != "$DIR/bin/onda" ] || return 0
  if [ -L "$link" ]; then
    to=$(readlink "$link")
    case $to in
      "$DIR/bin/onda") return;;
      */bin/onda) say "$link showed to $to until now";;
      *) fail "$link is there and leads to $to, not to Onda. Take another folder with --bin";;
    esac
  elif [ -e "$link" ]; then
    fail "$link is there and is not a link to Onda. Take another folder with --bin"
  fi
  ln -sfn "$DIR/bin/onda" "$link" || fail "cannot make the link $link"
}
prove() { # one small still of the film that every new workspace holds: it needs cc, the engine and ffmpeg
  ffmpeg -hide_banner -encoders 2> /dev/null | grep -q libx264 ||
    fail "this ffmpeg cannot write videos for Onda: it has no libx264. Install one that has"
  cd "$WORK" || fail "cannot use $WORK"
  quiet "onda new workspace" "$BIN/onda" new workspace -n proof
  cd proof || fail "onda new workspace made no folder"
  quiet "drawing a picture" "$BIN/onda" still 1 --size 480p
  [ -s out/still-0001.00.png ] || fail "onda still made no picture"
  cd /
}

main() {
  DIR= BIN= REF= DEPS=1 OWN=0 PART= ASKED_REF=
  REPO=${ONDA_REPO:-https://github.com/whoisjson0/onda}
  while [ $# -gt 0 ]; do
    case $1 in
      --dir | --bin | --ref)
        [ -n "${2:-}" ] || wrong "$1 needs a value"
        case $2 in -*) wrong "$1 needs a value, not $2";; esac
        case $1 in --dir) DIR=$2;; --bin) BIN=$2;; --ref) ASKED_REF=$2;; esac
        shift 2;;
      --no-deps) DEPS=0; shift;;
      --help | -h) usage; exit 0;;
      *) wrong "there is no $1";;
    esac
  done
  REF=${ASKED_REF:-main}
  unset CDPATH ONDA_HOME
  WORK=$(mktemp -d) || exit 1
  trap 'rm -rf "$WORK" ${PART:+"$PART"}' EXIT
  trap 'exit 1' INT TERM HUP

  # through a pipe there is no file of this script, so no checkout round it
  local here=
  [ ! -f "${BASH_SOURCE[0]:-}" ] || here=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
  if [ -z "$DIR" ] && [ -n "$here" ] && is_onda "$here"; then
    [ -z "$ASKED_REF" ] || wrong "--ref needs --dir: the checkout $here stays as it is"
    DIR=$here OWN=1
  fi
  [ -n "$DIR" ] || DIR=${HOME:?}/.onda
  case $DIR in /*) ;; *) DIR=$PWD/$DIR;; esac
  DIR=${DIR%/}

  if [ $OWN = 1 ]; then get_packages ""; else get_packages git; fi
  get_source
  say "building (about half a minute the first time)"
  quiet "make" make -C "$DIR"
  put_link
  say "drawing a picture as a proof"
  prove

  say "ready: $BIN/onda"
  case ":$PATH:" in *":$BIN:"*) ;; *) say "$BIN is not on the PATH yet: export PATH=\"$BIN:\$PATH\"";; esac
  say "a new film:  onda new workspace -n NAME, then read its CLAUDE.md, and onda guide work"
  say "all of Onda: $DIR/CLAUDE.md"
}
main "$@"; exit
