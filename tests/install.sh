#!/bin/bash
# Tests install.sh: what it fetches, builds, links and never touches. One group with the real Onda, the others
# with a small stand-in for it and for apt-get, so nothing is installed on this machine and no network is needed.
#
#   tests/install.sh
#
# Needs git, make, cc and ffmpeg. Works in a temporary folder under build/.
# Exit status: 0 all tests passed, 1 some failed, 2 the tests could not run.
set -u
unset CDPATH ONDA_HOME ONDA_REPO
HERE=$(cd "$(dirname "$0")" && pwd) || exit 2
REPO=$(dirname "$HERE")
for i in git make cc ffmpeg ffprobe; do command -v $i > /dev/null || { echo "install: needs $i" >&2; exit 2; }; done
mkdir -p "$REPO/build"
TMP=$(mktemp -d "$REPO/build/install's test.XXXXXX") && TMP=$(cd "$TMP" && pwd -P) || exit 2
REAL=
trap '[ -z "$REAL" ] || kill "$REAL" 2> /dev/null; rm -rf "$TMP"' EXIT
trap 'exit 1' TERM INT
export HOME=$TMP/home GIT_CONFIG_GLOBAL=/dev/null GIT_CONFIG_NOSYSTEM=1
export GIT_AUTHOR_NAME=t GIT_AUTHOR_EMAIL=t@t GIT_COMMITTER_NAME=t GIT_COMMITTER_EMAIL=t@t
mkdir -p "$HOME"
STARTED=$SECONDS GOOD=0 BAD=0
check() { # WHAT COMMAND...
  local what=$1; shift
  if "$@" > /dev/null 2>&1; then GOOD=$((GOOD + 1)); return; fi
  BAD=$((BAD + 1)); echo "FAILED: $what"; sed 's/^/    out: /' "$TMP/out" | tail -15
}
no() { ! "$@"; }
said() { grep -qF -- "$1" "$TMP/out"; }
ends() { [ "$STATUS" = "$1" ]; }
# through a pipe, as curl hands it over: with no file of its own
piped() { (cd "$TMP" && bash -s -- --bin "$TMP/links" "$@" < "$REPO/install.sh") > "$TMP/out" 2>&1; STATUS=$?; }

# ---- the real Onda, as it is in this folder, from the first line to the picture; beside the rest
SOURCE=$TMP/source
mkdir -p "$SOURCE" && (cd "$REPO" && git ls-files -z --cached --others --exclude-standard engine cli language \
  library templates guide tests/strict.flags Makefile install.sh |
  while IFS= read -r -d '' f; do [ ! -e "$f" ] || printf '%s\0' "$f"; done |
  xargs -0 tar -cf -) | tar -xf - -C "$SOURCE" || exit 2
git -C "$SOURCE" init -q && git -C "$SOURCE" symbolic-ref HEAD refs/heads/main &&
  git -C "$SOURCE" add -A && git -C "$SOURCE" commit -qm real || exit 2
(cd "$TMP" && ONDA_REPO=file://$SOURCE exec bash -s -- --dir "$TMP/real" --bin "$TMP/real links" \
  < "$REPO/install.sh" > "$TMP/real.out" 2>&1) &
REAL=$!

# ---- the stand-in: its onda writes a file where a picture is asked for
SMALL=$TMP/small
mkdir -p "$SMALL/engine" "$SMALL/cli" && cp "$REPO/install.sh" "$SMALL/"
touch "$SMALL/engine/onda.h" "$SMALL/cli/onda.c"
echo /bin/ > "$SMALL/.gitignore"
cat > "$SMALL/onda.sh" << 'O'
#!/bin/sh
case $1 in
  new) mkdir proof;;
  still) mkdir -p out && echo picture > out/still-0001.00.png;;
  version) echo one;;
esac
O
printf 'bin/onda: onda.sh\n\tmkdir -p bin && cp onda.sh bin/onda && chmod +x bin/onda\n' > "$SMALL/Makefile"
git -C "$SMALL" init -q && git -C "$SMALL" symbolic-ref HEAD refs/heads/main &&
  git -C "$SMALL" add -A && git -C "$SMALL" commit -qm one && git -C "$SMALL" tag v1 || exit 2
export ONDA_REPO=file://$SMALL
newer() { # WORD: the next version of the stand-in says it
  sed "s/version) echo .*;;/version) echo $1;;/" "$SMALL/onda.sh" > "$TMP/new.sh" && cat "$TMP/new.sh" > "$SMALL/onda.sh"
  git -C "$SMALL" commit -qam "$1"
}
version() { [ "$("$TMP/links/onda" version)" = "$1" ]; }

# ---- the first time, again, and up to date
piped; check "the first time ends well" ends 0
check "Onda lies in ~/.onda" test -x "$HOME/.onda/bin/onda"
check "the link leads there" version one
check "says that the folder is not on the PATH" said "is not on the PATH yet"
piped; check "a second time ends well" ends 0
newer two
piped; check "an update ends well" ends 0
check "the update is built" version two
piped --ref v1; check "--ref takes a tag" version one
piped --ref "$(git -C "$SMALL" rev-parse HEAD)"; check "--ref takes a commit" version two
check "no parts stay behind" no ls -d "$HOME"/.onda.*
mv "$SMALL" "$SMALL.away"
piped; check "without a network it goes on with what is there" ends 0
check "and says so" said "going on with what is there"
piped --ref v1; check "but not if --ref asked for something" ends 1
piped --dir "$TMP/none"; check "nothing to fetch: it fails" ends 1
check "and leaves no folder" no ls -d "$TMP"/none*
mv "$SMALL.away" "$SMALL"

# ---- what belongs to somebody
echo "# mine" >> "$HOME/.onda/onda.sh"
newer three
piped; check "a changed copy is built" ends 0
check "as it is" grep -q "# mine" "$HOME/.onda/onda.sh"
check "without the update" version two
piped --ref main; check "a changed copy and --ref: it stops" ends 1
git -C "$HOME/.onda" commit -qam mine
piped; check "a copy with a commit of its own stays" grep -q "# mine" "$HOME/.onda/onda.sh"
git clone -q "$SMALL" "$TMP/clone" && git -C "$TMP/clone" checkout -q -b work v1
piped --dir clone; check "a checkout on a branch stays there" \
  test "$(git -C "$TMP/clone" symbolic-ref --short HEAD)" = work
check "a --dir without / is seen from here" version one
mkdir "$TMP/other" && echo x > "$TMP/other/file"
piped --dir "$TMP/other"; check "a folder with something else: it stops" ends 1
check "and what lies there stays" test "$(ls -A "$TMP/other")" = file
mkdir "$TMP/hand" && echo mine > "$TMP/hand/onda"
"$TMP/clone/install.sh" --bin "$TMP/hand" > "$TMP/out" 2>&1; STATUS=$?
check "another program called onda: it stops" ends 1
check "and the program stays" grep -q mine "$TMP/hand/onda"
"$TMP/clone/install.sh" --bin "$TMP/links" > "$TMP/out" 2>&1; STATUS=$?
check "from a checkout it builds that one" said "building $TMP/clone as it is"
"$TMP/clone/install.sh" --ref v1 > "$TMP/out" 2>&1; STATUS=$?
check "--ref for that one is wrong use" ends 2
piped --nonsense; check "an unknown option is wrong use" ends 2
piped --dir; check "an option without its value, too" ends 2
piped --help; check "--help ends well" ends 0

# ---- packages: a PATH without ffmpeg, and an apt-get that puts it there
mkdir "$TMP/tools" "$TMP/some"
for i in bash sh env git make cc cat grep sed tr sort tail head mktemp mkdir rmdir rm mv cp ln ls chmod dirname readlink uname touch; do
  ln -s "$(command -v $i)" "$TMP/tools/$i"
done
ln -s "$(command -v ffmpeg)" "$TMP/some/ffmpeg"; ln -s "$(command -v ffprobe)" "$TMP/some/ffprobe"
printf '#!/bin/sh\necho Linux\n' > "$TMP/uname"; rm "$TMP/tools/uname"; mv "$TMP/uname" "$TMP/tools/uname"
printf '#!/bin/sh\necho ${USER_ID:-0}\n' > "$TMP/tools/id"
cat > "$TMP/tools/apt-get" << 'A'
#!/bin/sh
echo "$*" >> "$TMP/apt"
case "$*" in
  *update*) touch "$TMP/lists"; echo "E: one source is broken"; exit 100;;
  *install*) [ -e "$TMP/lists" ] || { echo "E: Unable to locate package"; exit 100; }
    [ -z "${NO_FFMPEG:-}" ] || exit 0
    ln -sf "$TMP/some/ffmpeg" "$TMP/some/ffprobe" "$TMP/tools/";;
esac
A
chmod +x "$TMP/tools/"{uname,id,apt-get}
export TMP
bare() { rm -f "$TMP/tools/ffmpeg" "$TMP/tools/ffprobe" "$TMP/lists" "$TMP/apt"; PATH=$TMP/tools piped --dir "$TMP/bare" "$@"; }
bare --no-deps; check "--no-deps stops" ends 1
check "says what is missing" said "missing: ffmpeg ffprobe"
check "and installs nothing" no test -e "$TMP/apt"
USER_ID=1000 bare; check "not root and no sudo: it stops" ends 1
check "with the command to run" said "apt-get install ffmpeg"
NO_FFMPEG=1 bare; check "packages that bring nothing: it fails" ends 1
bare; check "it fetches the lists if they are missing, one source broken or not" ends 0
check "and asks for ffmpeg alone" grep -q 'recommends ffmpeg$' "$TMP/apt"

# ---- the real one
wait $REAL; STATUS=$?; REAL=
cp "$TMP/real.out" "$TMP/out"
check "the real Onda: installed, and has drawn a picture" ends 0
check "its command runs by the link" "$TMP/real links/onda" guide work

echo "install: $GOOD checks passed, $BAD failed, $((SECONDS - STARTED)) s"
[ $BAD = 0 ] && echo PASSED || { echo FAILED; exit 1; }
