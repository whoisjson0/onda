// both.c: where C meets the files in Onda that both engines use, both/*.onda. They are a program of
// their own: the bridge reads it as well (cli/bridge.c), and pulls out what the chip needs. So they
// keep nothing and make no lists. What C calls of them stands in internal.h.
#include "internal.h"
#include "both-onda.c"

_Static_assert(STRAIGHT == 0 && EASED == 1, "keys.onda has these, too");

float tween(float t, int how, const V *key, int n) {
  if (n <= 0)
    return 0;
  int i = 0; // the first key after t
  while (i < n && t >= key[i].x)
    i++;
  if (i == 0 || i == n)
    return key[i ? n - 1 : 0].y;
  int last = i > 1 ? i - 2 : 0, next = i < n - 1 ? i + 1 : i;
  return between_keys(t, how, key[last], key[i - 1], key[i], key[next], i == 1, i == n - 1);
}
