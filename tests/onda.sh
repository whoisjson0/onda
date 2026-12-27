# onda.sh: an engine of which some files are written in Onda, for tests that compile it themselves, and the
# films there are. Read with "." by chip.sh, engine.sh, language.sh and speed.sh.
CASTS=                       # what onda adds to its flags for the C that is made from Onda (cli/build.c)
[ "$(uname -sm)" != "Darwin arm64" ] || CASTS="-fno-strict-float-cast-overflow -DONDA_CASTS_HOLD"

engine_from_onda() { # ENGINE_FOLDER OUT_FOLDER COMPILER: sets ENGINE_FLAGS, wanted by all its .c files
  ENGINE_FLAGS=()
  ls "$1"/*.onda > /dev/null 2>&1 || return 0
  local own
  own=$(cd "$(dirname "${BASH_SOURCE[0]}")/../language/own" && pwd) && mkdir -p "$2" &&
    "$3" system "$own" "$2/engine-onda.c" "$1"/*.onda || return
  export OWN=$own MADE=        # for tests/bridge/pull.c
  if ls "$1"/both/*.onda > /dev/null 2>&1; then
    MADE=$2 && "$3" system "$own" "$2/both-onda.c" "$1"/both/*.onda || return
  fi
  ENGINE_FLAGS=(-DONDA_ENGINE -I "$1" -isystem "$2" -isystem "$own")
}

# The folders under workspaces/ that hold a film, one a line, with a / at the end. In a git checkout only those
# that git knows: a film that is just being written must not make a test fail. What lies deeper, such as the example of a
# library in a film's library/, is no film of the repository.
films_of() { # REPO
  local file top
  top=$(git -C "$1" rev-parse --show-toplevel 2> /dev/null)
  if [ -n "$top" ] && [ "$(cd "$top" && pwd -P)" = "$(cd "$1" && pwd -P)" ]; then
    git -C "$1" ls-files -z workspaces | tr '\0' '\n' | grep '^workspaces/[^/]*/onda\.conf$'
  else
    (cd "$1" && find workspaces -maxdepth 2 -name onda.conf | sort)
  fi | while read -r file; do
    set -- "$1" "$1/${file%onda.conf}"
    ls "$2" 2> /dev/null | grep -qE '\.(c|onda)$' && echo "$2"
  done
}
