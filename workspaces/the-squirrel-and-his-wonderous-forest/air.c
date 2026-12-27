// air.c: what drifts, falls and flies: leaves, snow, birds, mist.
#include "story.h"

// ---- leaves ---------------------------------------------------------------------
static void tumbling_leaf(Frame *f, V p, float size, float t, int seed) {
  float a = t * (1.6f + 1.8f * rnd(seed, 1, 700)) + seed,
        b = t * (1.1f + rnd(seed, 2, 700)) + 2 * seed;
  V d = norm(v3(cosf(a) * cosf(b), .45f * sinf(b), sinf(a) * cosf(b)));
  V up = cross(norm(cross(d, v3(.3f, 1, .2f))), d);
  flat_leaf(f, mad(p, d, -size * .5f), d, up, size, up,
            stroke_size(f, p) < .03f ? LEAF_OAK : LEAF_FAR, (Part){LOOSE_LEAF, 0, seed, 0});
}

// Leaves let go one after another somewhere in a box and drift down with the wind.
void falling_leaves(Frame *f, V middle, V half, V wind, int count, float size, int seed) {
  for (int i = 0; i < count; i++) {
    float t = f->t + 40 * rnd(i, 3, seed), way = 2 * half.y / -wind.y;
    int round = floori(t / way);
    float k = t - round * way; // seconds since it let go
    V p = v3(middle.x + half.x * (2 * rnd(i, round * 3 + 4, seed) - 1), middle.y + half.y,
             middle.z + half.z * (2 * rnd(i, round * 3 + 5, seed) - 1));
    p = add(p, mul(wind, k));
    p.x += 1.6f * size * sinf(k * 1.3f + i);
    p.y += .5f * size * sinf(k * 2.6f + i);
    if (p.y > height(p.x, p.z) + .2f && seen(f, p, size))
      tumbling_leaf(f, p, size, k, seed + i);
  }
}

// ---- birds ----------------------------------------------------------------------
// size: metres from its body to the tip of a wing. bank: leans to its left. beat: where its wings
// are, in radians. From above it is white like bare paper, from below violet.
static void bird(Frame *f, V p, V way, float bank, float size, float beat, int seed) {
  if (!seen(f, p, size))
    return;
  V d = norm(way), level = norm(cross(v3(0, 1, 0), d)), lift = cross(d, level); // level: its right
  V side = add(mul(level, cosf(bank)), mul(lift, sinf(bank))), up = cross(d, side);
  V to_us = sub(f->cam.o, p);
  Part part[2] = {{BIRD, 0, seed * 2, 0}, {BIRD, 0, seed * 2 + 1, 0}}; // below, above
  Part body = part[dot(up, to_us) > 0];
  egg(f, p, mul(side, size * .12f), mul(up, size * .11f), mul(d, size * .32f), 7, 5, body);
  egg(f, mad(p, d, size * .33f), mul(side, size * .08f), mul(up, size * .08f), mul(d, size * .11f),
      6, 4, body);
  V rump = mad(p, d, -size * .22f), end = mad(rump, d, -size * .34f);
  tri(f, rump, mad(end, side, size * .15f), mad(end, side, -size * .15f), up, up, up, v3(0, 0, 0),
      v3(.15f, -.34f, 0), v3(-.15f, -.34f, 0), body);
  float flap = .70f * sinf(beat), bent = flap + .70f * sinf(beat - 1.1f);
  // half a wing: out along it in two parts, ahead. It is broad at the elbow and ends in a point
  static const float plan[5][3] = {
      {0, 0, .20f}, {0, 0, -.20f}, {.44f, 0, .27f}, {.44f, 0, -.14f}, {.44f, .60f, -.10f}};
  static const int panel[3][3] = {{0, 2, 3}, {0, 3, 1}, {2, 4, 3}};
  for (int s = -1; s <= 1; s += 2) {
    V in = add(mul(side, s * cosf(flap)), mul(up, sinf(flap)));
    V out = add(mul(side, s * cosf(bent)), mul(up, sinf(bent)));
    V q[5], on[5];
    for (int i = 0; i < 5; i++) {
      const float *w = plan[i];
      q[i] = add(p, mul(add(add(mul(in, w[0]), mul(out, w[1])), mul(d, w[2])), size));
      on[i] = v3(s * (w[0] + w[1]) * size, w[2] * size, 0);
    }
    for (int i = 0; i < 3; i++) {
      const int *k = panel[i];
      V n = norm(cross(sub(q[k[1]], q[k[0]]), sub(q[k[2]], q[k[0]])));
      if (dot(n, up) < 0)
        n = mul(n, -1);
      tri(f, q[k[0]], q[k[1]], q[k[2]], n, n, n, on[k[0]], on[k[1]], on[k[2]],
          part[dot(n, to_us) > 0]);
    }
  }
}

// Something has fallen into the crown at `from`: they burst out of it one after another, climb, and
// wheel away to the left. way: the first one's. t: seconds since the first.
void startled_birds(Frame *f, V from, V way, float t, int count, float size) {
  for (int i = 0; i < count; i++) {
    float k = t - .13f * i - .1f * rnd(i, 1, 732); // seconds since this one took off
    if (k <= 0)
      continue;
    float speed = 8 + 2.5f * rnd(i, 3, 732), r = speed / (.20f + .07f * rnd(i, 4, 732));
    float a = atan2f(way.x, way.z) + .9f * (rnd(i, 2, 732) - .5f);
    float b = a - speed * (k - .4f * (1 - expf(-2.5f * k))) / r; // an arc that began at angle a
    V p = add(from, v3(r * (cosf(b) - cosf(a)), 0, r * (sinf(a) - sinf(b))));
    p = add(p, v3(9 * (rnd(i, 5, 732) - .5f), 0, 9 * (rnd(i, 6, 732) - .5f)));
    p.y += (6.5f + 5 * rnd(i, 7, 732)) * (1 - expf(-k / 1.1f)) + .4f * sinf(k * 2 + i);
    float beat = 6 * rnd(i, 7, 732) + 15 * k - 1.6f * k * fminf(k, 3);
    V d = v3(sinf(b), 1.0f * expf(-k / .9f), cosf(b));
    bird(f, p, d, .55f * smooth(.2f, 1.6f, k), size * (.85f + .3f * rnd(i, 8, 732)), beat, i);
  }
}

// ---- mist -----------------------------------------------------------------------
// Long flat banks between the crowns. x: metres to the right of the last picture's middle, z: into
// it, both from the oak; long, deep: half sizes. A bank drowns the trees in it, those at its edge
// stand out of it.
static const struct {
  float x, z, wide, deep;
} bank[] = {{-360, 610, 260, 60},    {240, 860, 300, 66},    {-560, 960, 360, 84},
            {620, 1210, 360, 84},    {-150, 1330, 520, 104}, {-1010, 1650, 500, 130},
            {860, 1820, 600, 130},   {-300, 2150, 820, 170}, {1300, 2650, 800, 190},
            {-1300, 2750, 950, 210}, {250, 3250, 1200, 230}};
#define MIST_FACES .17f // the way the last picture looks: the banks lie across it

static V in_bank(int i, float u, float v) { // u along it, v across, each -1 to 1
  V ahead = v3(sinf(MIST_FACES), 0, cosf(MIST_FACES)), right = v3(ahead.z, 0, -ahead.x);
  float narrow = sqrtf(fmaxf(0, 1 - u * u)) * (.55f + .9f * noise(u * 3.1f, i * 5.3f, 739));
  float bent = .9f * (noise(u * 1.7f, i * 3.7f, 740) - .5f);
  V p = add(mul(right, bank[i].x + u * bank[i].wide),
            mul(ahead, bank[i].z + (v * narrow + bent) * bank[i].deep));
  float ground = 0;
  for (int k = 0; k < 6; k++)
    ground += height(p.x + 150 * cosf(k * 1.0472f), p.z + 150 * sinf(k * 1.0472f)) / 6;
  float edge = fmaxf(fabsf(v), fabsf(u));
  p.y = ground + 56 - 34 * edge * edge * edge * edge;
  return p;
}

void mist(Frame *f) {
  enum { LONG = 72, ACROSS = 8 };
  static V p[COUNT(bank)][ACROSS + 1][LONG + 1];
  V up = v3(0, 1, 0);
  for (int b = 0; b < COUNT(bank); b++) {
    for (int j = 0; j <= ACROSS; j++)
      for (int i = 0; i <= LONG; i++)
        p[b][j][i] = in_bank(b, 2.f * i / LONG - 1, 2.f * j / ACROSS - 1);
    for (int j = 0; j < ACROSS; j++)
      for (int i = 0; i < LONG; i++) {
        V a = p[b][j][i], c = p[b][j + 1][i + 1], q = p[b][j][i + 1], d = p[b][j + 1][i];
        tri(f, a, q, c, up, up, up, a, q, c, (Part){MIST, 0, b, 0});
        tri(f, a, c, d, up, up, up, a, c, d, (Part){MIST, 0, b, 0});
      }
  }
}

// ---- snow -----------------------------------------------------------------------
// Flakes fill a box that repeats, so there are as many wherever the camera goes. None comes so
// close to the lens that it becomes a ball.
void falling_snow(Frame *f, float reach, int count, V wind, V colour) {
  V o = mad(f->cam.o, f->cam.F, reach);
  for (int i = 0; i < count; i++) {
    float w = 2 * reach, sway = .8f * sinf(f->t * (.7f + rnd(i, 4, 710)) + i);
    V p = v3(w * rnd(i, 1, 710) + wind.x * f->t + sway, w * rnd(i, 2, 710) + wind.y * f->t,
             w * rnd(i, 3, 710) + wind.z * f->t);
    p.x = o.x - reach + (p.x - o.x) - w * floori((p.x - o.x) / w);
    p.y = o.y - reach + (p.y - o.y) - w * floori((p.y - o.y) / w);
    p.z = o.z - reach + (p.z - o.z) - w * floori((p.z - o.z) / w);
    float r = .06f + .07f * rnd(i, 5, 710);
    if (now.glow > 0) { // the view into his hole stays free
      V to = sub(oak_hole(), f->cam.o), q = sub(p, f->cam.o);
      float along = dot(q, to) / dot(to, to);
      r *= along > 0 && along < 1 ? smooth(2, 3.4f, len(sub(q, mul(to, along)))) : 1;
    }
    if (len(sub(p, f->cam.o)) > 7 && r > .02f)
      draw_disc(f, p, r, colour, .9f);
  }
}
