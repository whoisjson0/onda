#!/bin/bash
# renew.sh: the compiler translates itself, and what comes out becomes the new seed. `make language`
# runs it after a change in language/.
#
# bin/onda-language translates language/compiler/, the program made of that does it again, and so on
# until two in a row write the same bytes: twice, or three times if a change is about the C that is
# written. Only if that compiler passes tests/language.sh does it replace language/seed/. The seed
# has all that it needs in its folder, so that it can still be built when the sources have moved on.
# Exit status: 0 there is a new seed, or it is as it was; 1 the new compiler is not good; 2 it could
# not run.
set -u
cd "$(dirname "$0")/.." || exit 2
OUT=build/language SEED=language/seed
[ -x bin/onda-language ] || { echo "renew: there is no bin/onda-language. Run make" >&2; exit 2; }
mkdir -p $OUT || exit 2
translate() { # PROGRAM NUMBER. It needs a second; one that is not done in two minutes never will be
  perl -e 'alarm shift; exec @ARGV' 120 "$1" system language/own $OUT/$2.c language/compiler/*.onda
  case $? in 0) ;; 142) echo "renew: $1 does not come to its end" >&2; false;; *) false;; esac
}

translate bin/onda-language 1 || exit 1
for n in 1 2 3; do
  ${CC:-cc} -std=gnu11 $(cat tests/strict.flags) -O1 -w -I language/own -include $OUT/$n.c \
    language/compiler/glue.c -o $OUT/$n -lm ||
    { echo "renew: cc refuses the C that it wrote, $OUT/$n.c" >&2; exit 1; }
  translate $OUT/$n $((n + 1)) ||
    { echo "renew: the compiler made of $OUT/$n.c does not take its own sources" >&2; exit 1; }
  cmp -s $OUT/$n.c $OUT/$((n + 1)).c && break
  [ $n != 3 ] ||
    { echo "renew: it writes something else each time: $OUT/3.c and $OUT/4.c" >&2; exit 1; }
done
echo "renew: the compiler translates itself, and the result does so to the same bytes"
if cmp -s $OUT/$n.c $SEED/onda-language.c && cmp -s language/own/onda-run.h $SEED/onda-run.h &&
  cmp -s language/compiler/glue.c $SEED/glue.c; then
  echo "renew: that is the seed as it was"
  exit 0
fi
ONDA_COMPILER=$OUT/$n tests/language.sh ||
  { echo "renew: the seed stays as it was. The new compiler is $OUT/$n" >&2; exit 1; }
cp -f $OUT/$n.c $SEED/onda-language.c &&
  cp -f language/own/onda-run.h language/compiler/glue.c $SEED/ || exit 2
echo "renew: $SEED/ is new"
