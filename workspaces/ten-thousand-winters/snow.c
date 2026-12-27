#include "sky.h"
// snow.c: the field of snow the stone stands in, its ripples, the drift in the stone's lee, and
// what the wind carries.
// The wind blows from the west, to +x.
#include "ice.h"
#include "land.h"

static float hill(float x, float w) { return expf(-x * x / (w * w)); }

static float ripples(float x, float z) { // long low waves, steep on the side away from the wind
  float bend = 2.2f * noise(x / 5 + 40, z / 7 + 40, 440), w = x * .35f + z * .95f + bend;
  float a = noise(x * .16f + 20, w * .85f + 20, 441), b = noise(x * .55f + 60, w * 2.3f + 60, 442);
  a = 1 - fabsf(2 * a - 1);
  return .17f * a * a + .045f * b;
}

// Metres from the foot of the stone, about; less than 0 under it
static float foot_far(float dx, float dz) {
  float r = sqrtf(dx * dx / (1.52f * 1.52f) + dz * dz / (1.12f * 1.12f));
  return (r - 1) * 1.25f;
}

static float lying(float x, float z) { // metres of snow on the ground round the stone at T 0
  float dx = x - STONE_AT.x, dz = z - STONE_AT.z, r = sqrtf(dx * dx + dz * dz);
  float y = .20f + ripples(x, z) * smooth(.8f, 3, r + .5f);
  // the drift: from the stone's right shoulder a ridge runs out with the wind and turns towards us
  float along = dx - 1.55f, ridge = -.10f - .075f * along * along, off = dz - ridge;
  if (along > -1.2f)
    y += .98f * smooth(-1.2f, .5f, along) * expf(-fmaxf(along, 0) / 2.7f) * hill(off, off < 0
        ? .95f : .55f);
  y += .34f * hill(dx + 2.0f, .9f) * hill(dz + .1f, 1.3f); // a little on the windward side
  // the wind has swept a hollow before the face
  y -= .15f * hill(dx + .1f, 1.6f) * hill(dz + 1.75f, .45f);
  // against the stone itself it is blown up, uneven, highest where the wind comes from
  float e = foot_far(dx, dz), a = atan2f(dz, dx);
  float up = .24f + .20f * noise(a * 1.7f + 20, 1.5f, 449) + .34f * smooth(.2f, -1.4f, dx);
  up *= 1 - .8f * smooth(1.0f, 1.6f, dx);
  up *= 1 - .75f * hill(dx - .55f, .95f) * smooth(0, -.8f, dz); // the names stay free
  y += up * smooth(.85f, 0, e) * smooth(.85f, 0, e);
  return y;
}

// ---- the field -----------------------------------------------------------------------------
enum { N = 150 };
#define REACH 340.f

static V flat[N + 1][N + 1]; // x, depth of the snow, z
static V p[N + 1][N + 1];    // the field as it lies now

static void field(Frame *f) {
  float much = now.T < 60 ? 1 - smooth(10, 11.9f, now.T) : now.snow, heap = now.T < 60 ? 1
      : smooth(117.2f, 118.4f, now.T);
  if (much < .02f || !seen(f, STONE_AT, REACH * 1.4f))
    return;
  static float ground[N + 1][N + 1], luck[N + 1][N + 1], heaped[N + 1][N + 1];
  static int known;
  static V n[N + 1][N + 1];
  if (!known)
    for (int j = 0; j <= N; j++)
      for (int i = 0; i <= N; i++) { // finest where the stone and the first camera are
        float u = 2.f * i / N - 1, v = 2.f * j / N - 1;
        float x = STONE_AT.x + 8 * u + (REACH - 8) * u * u * u * u * u,
            z = STONE_AT.z - 1.5f + 8 * v + (REACH - 8) * v * v * v * v * v;
        // metres before the ice
        float r = sqrtf(x * x + (z - STONE_AT.z) * (z - STONE_AT.z)),
            foot = -110 + ice_bow(x) - z;
        float y = lying(x, z) * (1 - smooth(12, 34, r)) + smooth(12, 34,
            r) * (.25f + 1.5f * noise(x / 46 + 20, z / 21 + x / 90 + 20, 445));
        // against the ice
        heaped[j][i] = (2 + 9 * noise(x / 27 + 40, 4.5f, 446)) * smooth(46, 4, foot);
        y -= 3 * smooth(REACH * .9f, REACH, fabsf(x)); // its rim goes under the ground
        flat[j][i] = v3(x, y + .03f, z);
        ground[j][i] = fmaxf(ground_at(x, z), water_level(z));
        luck[j][i] = noise(x / 3.1f + 70, z / 2.3f + 170, 443) * .5f + .5f * noise(x / 14 + 70,
            z / 9 + 70, 444);
      }
  known = 1;
  for (int j = 0; j <= N; j++)
    for (int i = 0; i <= N; i++) {
      p[j][i] = flat[j][i];
      float melt = 1 - much; // it goes in patches
      p[j][i].y = ground[j][i] + flat[j][i].y + heaped[j][i] * heap * much - melt *
          (flat[j][i].y + .45f) * (.75f + 1.9f * luck[j][i]);
    }
  for (int j = 0; j <= N; j++)
    for (int i = 0; i <= N; i++)
      n[j][i] = norm(cross(sub(p[j < N ? j + 1 : j][i], p[j ? j - 1 : j][i]),
          sub(p[j][i < N ? i + 1 : i], p[j][i ? i - 1 : i])));
  const Part part = {ICE_SNOW, 0, 3, 0};
  for (int j = 0; j < N; j++)
    for (int i = 0; i < N; i++) {
      V m = mul(add(p[j][i], p[j + 1][i + 1]), .5f);
      if (!seen(f, m, len(sub(p[j][i], p[j + 1][i + 1]))))
        continue;
      tri(f, p[j][i], p[j][i + 1], p[j + 1][i + 1], n[j][i], n[j][i + 1], n[j + 1][i + 1],
          p[j][i], p[j][i + 1], p[j + 1][i + 1], part);
      tri(f, p[j][i], p[j + 1][i + 1], p[j + 1][i], n[j][i], n[j + 1][i + 1], n[j + 1][i],
          p[j][i], p[j + 1][i + 1], p[j + 1][i], part);
    }
}

float ice_snow_at(float x, float z) { // height of the snow's surface in this picture
  int i = 0, j = 0;
  for (int step = 128; step; step /= 2) {
    if (i + step < N && flat[0][i + step].x <= x)
      i += step;
    if (j + step < N && flat[j + step][0].z <= z)
      j += step;
  }
  V a = p[j][i], b = p[j][i + 1], c = p[j + 1][i + 1], d = p[j + 1][i];
  float u = clamp((x - a.x) / (b.x - a.x), 0, 1), v = clamp((z - a.z) / (d.z - a.z), 0, 1);
  return u > v ? a.y + u * (b.y - a.y) + v * (c.y - b.y) : a.y + v * (d.y - a.y) + u * (c.y - d.y);
}

V ice_paint_snow(const Frame *f, Spot *s) {
  const V white = v3(.96f, .97f, 1);
  float x = s->p.x, z = s->p.z, dx = x - STONE_AT.x, dz = z - STONE_AT.z,
      r = sqrtf(dx * dx + dz * dz);
  float river = r > 60 ? river_at(x, z) : 99;
  // the frozen river
  V c = river < 14 + 4 * s->jn ? noise(x / 16 + 40, z / 5 + 140, 447) > .55f ? v3(.80f, .93f, 1)
      : v3(.52f, .80f, .96f) : white;
  if (!ice_dawn(s))
    return now.T > 100 ? last_snow(f, s, c, 1) : coat(f, s, c);
  float light = .62f + (ice_sky(s->n) - ice_sky(v3(0, 1, 0))) * lerp(1.9f, 1.2f,
      smooth(16, 60, r)) + .08f * s->jn;
  if (r > 10) // far off the wind has drawn long bands
    light += .42f * (noise(x / 52 + z / 60 + 60, z / 8.5f + x / 70 + 160, 448) - .5f) * smooth(10,
        40, r);
  // the stone keeps the sky from what lies at its left foot
  light -= .40f * hill(dx + .7f, 1.5f) * hill(dz + 1.2f, .75f) + .3f * hill(dx + 2.2f,
      1.2f) * hill(dz + .3f, 1.4f);
  // its shadow begins at its foot, and in the crease between snow and stone it is darkest
  if (r < 6) {
    float e = foot_far(dx, dz) + .05f * s->jn;
    light -= .34f * smooth(.95f, .1f, e) * smooth(.3f, -.9f, dx);
    light -= .30f * smooth(.20f + .12f * noise(dx * 2 + 30, dz * 2 + 30, 450), .02f, e);
  }
  if (river < 14 + 4 * s->jn)
    return sky_breath(s, mulv(c, v3(.62f, .84f, .98f)));
  c = ice_snow_light(f, light > .80f ? .92f : light > .54f ? .70f : light > .36f ? .50f : .30f);
  return now.T > 100 && now.T < 116.8f ? mix(last_snow(f, s, v3(.96f, .97f, 1), 1),
      sky_breath(s, c),
      smooth(115.6f, 116.8f, now.T)) : sky_breath(s, c);
}

// ---- meltwater: winding streams from the foot of the ice, 5.1 to 5.4 ----------------------------
// less than 0 in one
static float pond(float x, float z) { return 1.5f * (noise(x / 27 + 90, z / 15 + 90, 464) - .20f);
    }

static float way_at(float z) { return 34 * smooth(-400, -130, z) + 9 * sinf(z / 23); }
static float dry(float x, float z) { // 0 in the middle of a stream
  float w = x + 26 * sinf(z / 47 + 1) + 40 * (noise(x / 70 + 30, z / 60 + 30, 460) - .5f);
  float a = fabsf(2 * noise(w / 44 + 30, z / 190 + 30, 461) - 1),
      b = fabsf(2 * noise(w / 21 + 60, z / 120 + 60, 462) - 1);
  float dx = x - STONE_AT.x, dz = z - STONE_AT.z, r = sqrtf(dx * dx + dz * dz);
  // the nearest stream comes straight at the stone, parts before its rise and goes round on both
  // sides
  float way = 34 * smooth(-400, -130, z) + 9 * sinf(z / 23),
      c = fabsf(x - way) / 34 + smooth(-402, -410, z);
  float round_ = fabsf(r - 14.5f - 2 * sinf(x)) / 22 + (dz < -11) * 9,
      tail = fabsf(x - 12 - .10f * (STONE_AT.z - 9 - z)) / 24 + 1 - smooth(-414, -432, z);
  // before the camera's feet it stays dry on the left
  float near = .5f * smooth(-406, -418, z) * (1 - smooth(5, 10, x));
  return fminf(fminf(fminf(a, b + .10f), fminf(c, fminf(round_, tail))) + .4f * smooth(12, 9, r),
      pond(x, z) + .19f + .3f * smooth(20, 12, r)) + near;
}

static void meltwater(Frame *f) { // it rises with the strides of the ice and sinks into the moss
  enum { WIDE = 200, LONG = 190 };
  const float cell = 2.1f, first = -76;
  float T = now.T;
  if (T < 10 || T > 14.6f)
    return;
  static float over[LONG + 1][WIDE + 1], ground[LONG + 1][WIDE + 1];
  static int known;
  if (!known)
    for (int j = 0; j <= LONG; j++)
      for (int i = 0; i <= WIDE; i++) {
        float x = (i - WIDE / 2) * cell, z = first - j * cell;
        over[j][i] = dry(x, z);
        ground[j][i] = ground_at(x, z);
      }
  known = 1;
  static V p[LONG + 1][WIDE + 1];
  for (int j = 0; j <= LONG; j++)
    for (int i = 0; i <= WIDE; i++) {
      float z = first - j * cell, reach = -90 - 400 * smooth(10.1f, 11.7f, T); // it runs towards us
      float full = .19f * smooth(0, 50, z - reach) * (1 - smooth(12.8f, 14.5f, T));
      p[j][i] = v3((i - WIDE / 2) * cell, ground[j][i] + fminf(.12f,
          (full - over[j][i]) * 3) - (full <= 0) * 2, z);
    }
  const V up = v3(0, 1, 0);
  for (int j = 0; j < LONG; j++)
    for (int i = 0; i < WIDE; i++) {
      V a = p[j][i], b = p[j][i + 1], c = p[j + 1][i + 1], d = p[j + 1][i];
      if (fmaxf(fmaxf(a.y - ground[j][i], b.y - ground[j][i + 1]),
          fmaxf(c.y - ground[j + 1][i + 1], d.y - ground[j + 1][i])) < 0 || !seen(f, a, 6))
        continue;
      quad(f, a, b, c, d, up, (Part){ICE_WATER, GRAIN_X, 5, 0});
    }
}

V ice_paint_water(const Frame *f, Spot *s) {
  (void)f;
  return melt_water(s);
}

// ---- what the wind carries ----------------------------------------------------------------------
// It fills a room that goes with the camera; each thing crosses it a whole number of times in the
// film: T 120 is T 0
static float wrap(float x, float size) { return x - size * floorf(x / size + .5f); }

// Snow that runs along the ground: groups of three to five short wisps, thick in the middle,
// gone at both ends, a little lighter than what they run over
static void wisps(Frame *f, V white) {
  const float WIDE = 44, DEEP = 30, lull = now_lull();
  float much = now.T < 60 ? 1 - smooth(6, 9, now.T) : smooth(115.4f, 117, now.T);
  if (much <= 0 || !seen(f, STONE_AT, REACH * 1.4f)) // then the field is not worked out
    return;
  // those that come while T lingers grow out of nothing
  const float there_before = smooth(115.4f, 117, 116),
      more = (much - there_before) / (1 - there_before);
  for (int g = 0; g < 110; g++) {
    if (rnd(g, 9, 450) > much)
      continue;
    float turns = 20 + floorf(8 * rnd(g, 1, 451));
    float gx = f->cam.o.x + wrap((rnd(g, 3, 450) + now_blown(turns)) * WIDE - f->cam.o.x, WIDE);
    float gz = f->cam.o.z + 2.2f + DEEP * .5f + wrap(rnd(g, 2, 451) * DEEP - f->cam.o.z, DEEP);
    float rim = smooth(1, .75f, fabsf(gx - f->cam.o.x) / (WIDE * .5f));
    // in the lull half of them thin out, the others grow long and faint
    rim *= clamp((1 - .5f * lull - rnd(g, 10, 450)) / .2f + 1, 0, 1) * (1 - .4f * lull);
    float late = (rnd(g, 9, 450) - there_before) / (1 - there_before);
    if (now.T > 116 && late > 0)
      rim *= clamp((1.1f * more - late) / .1f, 0, 1);
    int many = 3 + (int)(2.99f * rnd(g, 4, 451));
    for (int i = 0; i < many; i++) {
      int id = g * 8 + i;
      float dx = gx + 1.5f * (rnd(id, 1, 453) - .5f) - STONE_AT.x, dz = gz +
          .34f * (i - .5f * many) + .22f * (rnd(id, 2, 453) - .5f) - STONE_AT.z;
      // it goes round the stone as if that pushed the ground apart, and none crosses its middle
      float r = sqrtf(dx * dx / (1.52f * 1.52f) + dz * dz / (1.12f * 1.12f)) + .01f;
      float wider = sqrtf(r * r + 2.1f * 2.1f) / r, there = rim * smooth(.25f, .8f, r);
      float x = STONE_AT.x + dx * wider, z = STONE_AT.z + dz * wider;
      float long_ = (.50f + .75f * rnd(id, 3, 453)) * (1 + .6f * lull),
            bend = .07f + .10f * rnd(id, 4, 453),
            at_ = 6.2832f * (rnd(id, 5, 453) + now_blown(30));
      V q[5];
      for (int k = 0; k < 5; k++) {
        float v = k / 4.f - .5f, qx = x + long_ * v, qz = z + bend * sinf(at_ + 3 * v);
        q[k] = v3(qx, ice_snow_at(qx, qz) + .07f, qz);
      }
      if (there < .02f || to_camera(f, q[0]).z < 3.5f || to_camera(f, q[4]).z < 3.5f)
        continue;
      for (int k = 0; k < 3; k++) // three pointed strokes, one over the other's end
        draw_line(f, q[k], q[k + 2], k == 1 ? .058f : .040f, white,
            (Pen){.min = .8f, .fade = 1 - (k == 1 ? .62f : .48f) * there, .taper = 1});
    }
  }
}

void ice_snow_over(Frame *f) {
  float much = now.T < 60 ? 1 - smooth(6, 9, now.T) : smooth(113, 116.5f, now.T);
  if (much <= 0)
    return;
  const V white = ice_snow_light(f, 1);
  wisps(f, white);
  // calm before the words in the sky
  float calm = smooth(SKY_WORDS - 2, SKY_WORDS - .5f, now.run) * smooth(-1.6f, -3.2f, now.run);
  calm *= now.run < 0;
  for (int i = 0; i < 150; i++) { // flakes
    if (rnd(i, 9, 452) > much)
      continue;
    const float W = 22, H = 10;
    float turns = 9 + floorf(8 * rnd(i, 1, 452)), falls = 7 + floorf(6 * rnd(i, 2, 452));
    V p = v3((rnd(i, 3, 452) + now_blown(turns)) * W + .3f * sinf(6.2832f * (rnd(i, 4, 452)
        + now_crossed(31))),
        (rnd(i, 5, 452) - now_crossed(falls)) * H, rnd(i, 6, 452) * W);
    p.x = f->cam.o.x + wrap(p.x - f->cam.o.x, W);
    p.y = f->cam.o.y + wrap(p.y - f->cam.o.y, H);
    p.z = f->cam.o.z + 1.6f + W * .5f + wrap(p.z - f->cam.o.z, W);
    float z = to_camera(f, p).z, left = clamp((1 - .55f * calm - rnd(i, 10, 452)) / .1f + 1, 0, 1)
        * clamp(z - 1.6f - 3 * calm + 1 - calm, 0, 1); // the others grow small, none goes out
    if (calm <= 0)
      left = 1;
    if (z > 1.6f && left > 0 && p.y > ground_at(p.x, p.z) + .3f)
      draw_disc(f, p, left * (.010f + .013f * rnd(i, 8, 452)), white, 1.1f * left);
  }
}

static void floes(Frame *f) { // the last of the ice drifts by in the streams, low and wet
  float T = now.T;
  if (T < 10.6f || T > 13.6f)
    return;
  for (int i = 0; i < 90; i++) {
    float start = 10.5f + 1.4f * rnd(i, 1, 465), t = T - start, big = rnd(i, 2, 465);
    float z = -150 - 150 * rnd(i, 3, 465) - (13 + 5 * rnd(i, 4, 465)) * t, x = 0;
    int in = 0;
    for (int k = 0; k < 6 && !in; k++) { // one of the streams that pass there
      x = i % 3 ? 300 * (rnd(i, 10 + k, 465) - .5f) : way_at(z) + 14 * (rnd(i, 10 + k, 465) - .5f);
      in = dry(x, z) < .09f;
    }
    float r = (.7f + 2.6f * big * big) * smooth(0, .3f,
        t) * (1 - smooth(1.0f, 1.9f + .5f * big, t));
    V p = v3(x, ground_at(x, z) + .10f + .03f * sinf(5 * T + i), z);
    if (in && r > .1f && seen(f, p, r * 2))
      lump(f, p, r, .22f, .35f, i, .5f * t * (rnd(i, 5, 465) - .5f) + i, v3(0, 1, 0), 8, 4,
          (Part){ICE_FLOE, 0, i & 63, 0});
  }
}
V ice_paint_floe(const Frame *f, Spot *s) { // wet: its top mirrors the bright sky, its rim is ice
  if (s->n.y > .55f)
    return s->jn > .15f ? v3(1, .97f, .88f) : v3(.84f, .95f, 1);
  return coat(f, s, s->n.x > .1f ? v3(.62f, .90f, 1) : v3(.34f, .70f, .92f));
}

void ice_snow_world(Frame *f) {
  field(f);
  meltwater(f);
  floes(f);
}
