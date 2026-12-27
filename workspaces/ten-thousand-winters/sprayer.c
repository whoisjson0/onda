// sprayer.c: hooded figure with a can; from 93.6 to 95.3 they spray a wave on the stone under an
// umbrella, step back, and leave (the wave itself is in marks.c).
#include "build.h"
#include "stone.h"

enum { COAT, LEGS, HOOD, CAN, SILK, SILK2 };

V stone_paint_man(const Frame *f, Spot *s) {
  static const V cloth[6] = {{.20f, .24f, .42f}, {.15f, .14f, .22f}, {.28f, .33f, .54f},
      {.92f, .92f, .95f}, {1, .24f, .56f}, {.98f, .78f, .34f}};
  V c = cloth[s->id % 6];
  if (s->id % 6 == COAT || s->id % 6 == HOOD) { // folds of wet cloth
    float fold = noise(s->local.x * 9 + 20, s->local.y * 3.2f + 20, 541) + .12f * s->jn;
    c = fold > .66f ? mix(c, v3(.62f, .70f, .95f), .34f) : fold < .34f ? mul(c, .62f) : c;
  }
  return stone_lamps(s->p, s->n, s->jn, c, coat(f, s, c));
}

// {T, x, z} from the stone's middle: in through the opening of the railing, and out again
static const float WAY[][3] = {{91.2f, 2.6f, -8.0f}, {92.4f, 1.9f, -4.6f}, {93.3f, 1.1f, -2.15f},
    {95.5f, 1.1f, -2.15f}, {95.85f, 1.55f, -2.75f}, {96.3f, 1.9f, -3.6f}, {97.2f, 2.3f, -5.3f},
    {98.4f, 5.0f, -7.0f}};

static V stands(float T) { // where the feet are, from the stone's middle; soft at the corners
  V sum = v3(0, 0, 0);
  for (int k = -2; k <= 2; k++) {
    float t = clamp(T + .09f * k, WAY[0][0], WAY[COUNT(WAY) - 1][0] - .001f), sx, sy;
    int i = 0;
    while (t >= WAY[i + 1][0])
      i++;
    float u = (t - WAY[i][0]) / (WAY[i + 1][0] - WAY[i][0]), x = lerp(WAY[i][1], WAY[i + 1][1], u);
    // while writing, an arm's length to the right of the letter
    for (int j = -2; j <= 2; j++) {
      stone_spray_at(T + .16f * j + .05f * k, &sx, &sy);
      x += .2f * (sx + .58f - 1.1f) * smooth(92.9f, 93.4f, t) * smooth(95.95f, 95.5f, t);
    }
    sum = add(sum, v3(.2f * x, 0, .2f * lerp(WAY[i][2], WAY[i + 1][2], u)));
  }
  return sum;
}

void stone_sprayer(Frame *f) {
  float T = now.T;
  if (T < WAY[0][0] || T > WAY[COUNT(WAY) - 1][0])
    return;
  V at_ = stands(T), foot = add(STONE_AT, at_), go = sub(stands(T + .1f), stands(T - .1f));
  float fast = len(go) / .2f, writes = smooth(93.25f, 93.55f, T) * smooth(95.75f, 95.52f, T);
  foot.y = ground_at(foot.x, foot.z) + (len(at_) < 5.6f ? .28f : .10f);
  if (!seen(f, foot, 3))
    return;
  // looks at the stone while near it, else where it walks
  float to_stone = smooth(93.0f, 93.3f, T) * smooth(96.5f, 96.1f, T);
  V way = norm(add(mul(v3(-.35f, 0, 1), to_stone + .01f), mul(go, (1 - to_stone) * 4)));
  V side = v3(way.z, 0, -way.x), up = v3(0, 1, 0); // side: to the right
  float phase = 0;
  for (int i = 0; i < 30; i++) // the walked way so far turns the legs
    phase += len(sub(stands(T - i * .1f), stands(T - i * .1f - .1f))) * 4.2f;
  float swing = .30f * clamp(fast / 1.5f, 0, 1) * sinf(phase);
  const Part coat_ = {STONE_MAN, GRAIN_Y, COAT, 0}, legs = {STONE_MAN, GRAIN_Y, LEGS, 0},
      hood = {STONE_MAN, GRAIN_Y, HOOD, 0}, can = {STONE_MAN, GRAIN_X, CAN, 0};
  V hip = mad(foot, up, .86f), neck = mad(foot, up, 1.50f);
  for (int e = -1; e <= 1; e += 2)
    beam(f, mad(hip, side, .09f * e), mad(mad(foot, side, .11f * e), way, swing * e), .15f, legs);
  const V body[6] = {{.20f, -.14f, 0}, {.23f, 0, 0}, {.21f, .25f, 0}, {.24f, .52f, 0},
      {.13f, .66f, 0}, {0, .70f, 0}};
  lathe(f, hip, side, up, way, body, 6, 9, coat_);
  for (int e = -1; e <= 1; e += 2) // boots
    box(f, add(mad(mad(foot, side, .11f * e), way, swing * e + .05f), v3(0, .06f, 0)),
        mul(side, .07f), v3(0, .07f, 0), mul(way, .15f), hood);
  // a bag with more cans, its strap over the shoulder
  V bag = add(mad(mad(foot, side, .27f), way, -.06f), v3(0, .92f, 0));
  box(f, bag, mul(side, .07f), v3(0, .15f, 0), mul(way, .19f),
      (Part){STONE_MAN, GRAIN_X, SILK2, 0});
  beam(f, add(bag, v3(0, .12f, 0)), add(mad(neck, side, -.12f), mul(way, -.19f)), .04f, legs);
  // the hood: wide, with a point behind
  const V cap[5] = {{.12f, 0, 0}, {.165f, .09f, 0}, {.16f, .20f, 0}, {.09f, .31f, 0}, {0, .35f, 0}};
  lathe(f, mad(neck, up, -.04f), side, norm(mad(up, way, .16f)), norm(mad(way, up, -.16f)), cap, 5,
      9, hood);
  // the right arm holds the umbrella, the left one writes
  V right = mad(mad(neck, side, .22f), up, -.10f), left = mad(mad(neck, side, -.22f), up, -.10f);
  V fist = add(mad(right, way, .20f), add(mul(side, .10f), v3(0, -.12f, 0)));
  V elbow = add(mix(right, fist, .5f), v3(0, -.16f, 0));
  beam(f, right, elbow, .115f, coat_), beam(f, elbow, fist, .10f, coat_);
  float sx, sy;
  stone_spray_at(T, &sx, &sy);
  V rest = add(mad(left, way, swing), v3(0, -.58f, 0));
  V nozzle = add(STONE_AT, v3(sx + .10f, sy, -1.55f)), reach = sub(nozzle, left);
  if (len(reach) > .74f)
    nozzle = mad(left, norm(reach), .74f);
  V hand = mix(rest, nozzle, writes);
  beam(f, left, hand, .10f, coat_);
  beam(f, mad(hand, up, -.05f), mad(hand, up, .14f), .075f, can);
  { // the umbrella, held a little to the right
    V stick = add(mad(fist, up, .95f), mul(side, .10f));
    beam(f, fist, stick, .03f, legs);
    const float r = .82f;
    for (int i = 0; i < 8; i++) { // eight pieces of silk, by turns pink and gold
      float a = i * .785398f, b = a + .785398f;
      V top = mad(stick, up, .06f), A = add(stick, v3(r * cosf(a), -.30f, r * sinf(a))),
        B = add(stick, v3(r * cosf(b), -.30f, r * sinf(b)));
      V mid = add(mul(add(A, B), .27f), mul(top, .46f)), n = norm(cross(sub(B, A), sub(top, A)));
      mid.y += .10f;
      n = n.y < 0 ? mul(n, -1) : n;
      const Part silk = {STONE_MAN, GRAIN_Y, i & 1 ? SILK2 : SILK, 0};
      tri(f, A, B, mid, n, n, n, A, B, mid, silk);
      tri(f, A, mid, top, n, n, n, A, mid, top, silk);
      tri(f, mid, B, top, n, n, n, mid, B, top, silk);
      for (int k = 0; k < 3; k++) { // the rain runs off every point of it
        float fall = T * 2.1f + rnd(i, k, 540), at_ = fall - floorf(fall), low = 2.1f * at_ * at_;
        V drop = add(A, v3(.10f * cosf(a) * at_, -low, .10f * sinf(a) * at_));
        if (drop.y > foot.y)
          line(f, drop, mad(drop, up, .05f + .16f * at_), .016f, v3(.98f, .86f, .72f),
              (Pen){.min = .8f, .fade = .5f});
      }
    }
  }
}
