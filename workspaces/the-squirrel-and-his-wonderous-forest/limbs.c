// limbs.c: rounded shapes: a tapered rod, an ellipsoid, and whatever a lathe can turn.
#include "limbs.h"

enum { MAX_AROUND = 48, MAX_DOWN = 32 };

typedef struct { // a ring of corners, or a pole when all of them are at one place
  V p[MAX_AROUND + 1], n[MAX_AROUND + 1], l[MAX_AROUND + 1];
} Ring;

static void band(Frame *f, const Ring *a, const Ring *b, int around, int pole, Part p) {
  for (int i = 0; i < around; i++) {
    int k = i + 1;
    if (pole <= 0) // not above the lower pole
      tri(f, a->p[i], b->p[i], b->p[k], a->n[i], b->n[i], b->n[k], a->l[i], b->l[i], b->l[k], p);
    if (pole >= 0) // not below the upper one
      tri(f, a->p[i], b->p[k], a->p[k], a->n[i], b->n[k], a->n[k], a->l[i], b->l[k], a->l[k], p);
  }
}

V across_from(V d) { // Rodrigues' formula for the turn y -> d, applied to x
  if (d.y < -.9999f)
    return v3(-1, 0, 0);
  float k = 1 / (1 + d.y);
  return v3(1 - d.x * d.x * k, -d.x, -d.x * d.z * k);
}

void limb(Frame *f, V a, V b, float ra, float rb, int around, Part p) {
  V way = sub(b, a);
  float l = len(way);
  V d = l > 1e-6f ? mul(way, 1 / l) : v3(0, 1, 0), x = across_from(d), z = cross(x, d);
  // where the ends change into the straight part: the normal leans by this angle
  float lean = l > 1e-6f ? asinf(clamp((ra - rb) / l, -1, 1)) : 0;
  around = clamp(around, 3, MAX_AROUND);
  int cap = clamp(around / 3, 2, MAX_DOWN / 2 - 1), rings = 2 * cap + 2;
  Ring ring[2];
  for (int j = 0; j < rings; j++) {
    int end = j > cap; // 0: round the end at a, 1: round the end at b
    float low = end ? lean : -1.5708f, high = end ? 1.5708f : lean;
    float w = lerp(low, high, (float)(end ? j - cap - 1 : j) / cap);
    float r = end ? rb : ra, out = cosf(w), up = sinf(w);
    if (j == 0 || j == rings - 1)
      out = 0;
    Ring *to = &ring[j & 1];
    for (int i = 0; i <= around; i++) {
      float q = (i % around) * 6.2832f / around, c = cosf(q), s = sinf(q);
      V n = v3(out * c, up, out * s); // in the rod's own directions
      to->n[i] = add(mul(x, n.x), add(mul(d, n.y), mul(z, n.z)));
      to->p[i] = mad(end ? b : a, to->n[i], r);
      to->l[i] = add(v3(0, end * l, 0), mul(n, r));
    }
    if (j)
      band(f, &ring[~j & 1], to, around, j == 1 ? -1 : j == rings - 1 ? 1 : 0, p);
  }
}

void egg(Frame *f, V centre, V x, V y, V z, int around, int down, Part p) {
  // normals need the directions across each pair of axes, also when the axes are not square
  V nx = cross(y, z), ny = cross(z, x), nz = cross(x, y);
  if (dot(nx, x) < 0) {
    nx = mul(nx, -1);
    ny = mul(ny, -1);
    nz = mul(nz, -1);
  }
  V size = v3(len(x), len(y), len(z));
  around = clamp(around, 3, MAX_AROUND);
  down = clamp(down, 2, MAX_DOWN);
  Ring ring[2];
  for (int j = 0; j <= down; j++) {
    float w = j * 3.14159f / down, out = j % down ? sinf(w) : 0, up = cosf(w);
    Ring *to = &ring[j & 1];
    for (int i = 0; i <= around; i++) {
      float q = (i % around) * 6.2832f / around;
      V u = v3(out * cosf(q), up, out * sinf(q));
      to->p[i] = add(centre, add(mul(x, u.x), add(mul(y, u.y), mul(z, u.z))));
      to->n[i] = norm(add(mul(nx, u.x), add(mul(ny, u.y), mul(nz, u.z))));
      to->l[i] = mulv(u, size);
    }
    if (j)
      band(f, &ring[~j & 1], to, around, j == 1 ? -1 : j == down ? 1 : 0, p);
  }
}

void turned(Frame *f, V at, V x, V y, V z, const V *profile, int n, int around, Part p) {
  float size = len(y);
  around = clamp(around, 3, MAX_AROUND);
  Ring ring[2];
  for (int j = 0; j < n; j++) {
    V me = profile[j], low = j ? profile[j - 1] : me, high = j < n - 1 ? profile[j + 1] : me;
    float dr = high.x - low.x, dy = high.y - low.y, l = hypotf(dr, dy) + 1e-9f;
    Ring *to = &ring[j & 1];
    for (int i = 0; i <= around; i++) {
      float q = (i % around) * 6.2832f / around, c = cosf(q), s = sinf(q);
      V out = add(mul(x, c), mul(z, s));
      to->p[i] = add(at, add(mul(out, me.x), add(mul(y, me.y), mul(x, me.z))));
      to->n[i] = norm(sub(mul(out, dy / l), mul(y, dr / l)));
      to->l[i] = mul(v3(me.x * c, me.y, me.x * s), size);
    }
    if (j)
      band(f, &ring[~j & 1], to, around, 0, p);
  }
}
