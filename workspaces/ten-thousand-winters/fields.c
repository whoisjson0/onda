// fields.c: the plan of the fields, the felling of the wood, and a year of colours that runs over
// them again and again. Everything here is also called by paints on the graphics chip: plain
// floats, no film variable is written.
#include "fields.h"

// ---- the plan: bent rows of parcels, some of them halved ----------------------------------------
#define ROW 126.f
#define COLUMN 152.f
#define TILT_C .951f // the whole cloth lies turned by 18 degrees
#define TILT_S .309f

static float felled_at(float x, float z, int id) { // a wave out from the stone, on half beats
  float dx = x - 10, dz = z + 372, r = sqrtf(dx * dx + dz * dz), t;
  t = r < 230   ? 2.1f * (r / 230) * (r / 230)
      : r < 900 ? 2.1f + 1.6f * powf((r - 230) / 670, .85f)
                : 3.7f + 1.2f * clamp((r - 900) / 1700, 0, 1);
  if (r > 160)
    t += .8f * (rnd(id, 3, 950) - .5f);
  return 32.5f + .5f * BEAT * floorf(fmaxf(t, 0) / (.5f * BEAT) + .3f);
}

// The clock of the plough: .4 s behind the falling trees, so that nobody ploughs under standing
// ones; from 34.3 on the film's own
static float plough_time(float T) { return T - .4f * smooth(34.3f, 33.5f, T); }

Parcel parcel_here(float x, float z) {
  float p = TILT_C * x + TILT_S * z + 105 * (noise(x / 310, z / 310, 951) - .5f),
        q = -TILT_S * x + TILT_C * z + 95 * (noise(x / 290 + 7, z / 290, 952) - .5f);
  int b = floori(q / ROW);
  float shift = COLUMN * rnd(b, 1, 953);
  int a = floori((p + shift) / COLUMN), half = 0;
  // the place in its cell, the cell's size
  float px = p + shift - a * COLUMN, qz = q - b * ROW, w = COLUMN, h = ROW;
  float luck = rnd(a, b, 954), cut = .38f + .24f * rnd(a, b, 955);
  if (luck < .45f) { // halved from left to right
    float m = COLUMN * cut;
    half = px > m;
    px = half ? px - m : px, w = half ? w - m : m;
  } else if (luck < .85f) {
    float m = ROW * cut;
    half = qz > m;
    qz = half ? qz - m : qz, h = half ? h - m : m;
  }
  Parcel P;
  P.id = (int)(hash(a, b, 956 + half) & 32767);
  P.edge = px, P.side = 0;
  if (w - px < P.edge) P.edge = w - px, P.side = 1;
  if (qz < P.edge) P.edge = qz, P.side = 2;
  if (h - qz < P.edge) P.edge = h - qz, P.side = 3;
  int upright = h > w * (.8f + .5f * rnd(P.id, 1, 950)); // the strips mostly run the long way
  float slant = .34f * (rnd(P.id, 2, 950) - .5f);
  P.along = upright ? qz : px, P.length = upright ? h : w;
  P.wide =
      (upright ? px : qz) + slant * (P.along - .5f * P.length) + 2.5f * sinf(P.along / 33 + P.id);
  // its middle in the world, without the bends: the same for all its places
  float mp = (a + .5f) * COLUMN - shift, mq = (b + .5f) * ROW;
  float mx = TILT_C * mp - TILT_S * mq, mz = TILT_S * mp + TILT_C * mq, dx, dz;
  dz = mz + 330, dx = mx - 20;
  P.late = .0036f * fminf(sqrtf(dx * dx + dz * dz), 900);
  dx = mx, dz = mz + 420;
  P.opens =
      rnd(P.id, 4, 950) < .05f && dx * dx + dz * dz > 260 * 260 ? 1e6f : felled_at(mx, mz, P.id);
  return P;
}

static float green_land(float x, float z, float off) { // off: metres from the river's middle line
  float dx = (x - 18) / 78, dz = (z + 172) / 58, r = dx * dx + dz * dz;
  if (z > -104 || off < 22)
    return 0;
  return clamp(3.2f * (1 - r + .30f * (noise(x / 23, z / 23, 957) - .5f)), 0, 1);
}
// from 35 on it opens like a parcel: from its middle outwards, ragged at the edge
float village_land(float x, float z) {
  float open = (now.T - 35) / .55f, dx = (x - 18) / 78, dz = (z + 172) / 58;
  if (open < 1 && sqrtf(dx * dx + dz * dz) + .34f * (noise(x / 9, z / 6, 947) - .5f) +
                          .16f * (noise(x / 2.6f, z / 2.2f, 948) - .5f) >
                      1.45f * open - .12f)
    return 0;
  return green_land(x, z, river_at(x, z));
}

// the houses of the town come in the same wave, a moment later
float village_goes(float x, float z) {
  float dx = x - 20, dz = z + 160, d = sqrtf(dx * dx + dz * dz);
  return at(19, 1) - .45f + .5f * BEAT * fmaxf(floorf(d * .092f), 1);
}

static float land_for(float x, float z, float y, float off) { // y: height of the ground
  if (z > 2500 || z < -2600 || fabsf(x) > 900)
    return 0;
  float foot = sqrtf(x * x / (142 * 142.f) + z * z / (116 * 116.f)),
        ring = sqrtf(x * x + (z + 420) * (z + 420));
  float a =
      smooth(1, 1.06f, foot + .10f * (noise(x / 25, z / 25, 958) - .5f)) * smooth(27, 33, ring);
  a *= smooth(23, 31, off + 5 * (noise(x / 31, z / 31, 959) - .5f));
  if (green_land(x, z, off) > 0)
    return 0;
  if (fabsf(x) > 330)
    a *= smooth(74, 50, y + 46 * (noise(x / 140, z / 140, 960) - .5f));
  return a;
}
float field_land(float x, float z) { return land_for(x, z, ground_at(x, z), river_at(x, z)); }

float fields_leave(float x, float z) {
  float T = plough_time(now.T);
  if (T < 32.5f || z > 2600 || z < -2700)
    return 1;
  float off = river_at(x, z), y = fabsf(x) > 330 ? ground_at(x, z) : 0;
  Parcel p = parcel_here(x, z);
  int a = floori(x / 9), b = floori(z / 9);
  float leave, gone, dx = x, dz = z + 420;
  if (x * x / (64 * 64.f) + z * z / (46 * 46.f) < 1)
    return 1; // on top of the rock; valley.c clears that
  if (green_land(x, z, off) > 0) { // the green and its fruit trees
    gone = 35 + .5f * BEAT * floorf(3 * rnd(a, b, 961));
    leave = rnd(a, b, 962) > .90f && fabsf(x - 20) + fabsf(z + 160) > 34 && fabsf(x) > 9 ? .34f : 0;
  } else if (land_for(x, z, y, off) < .5f) {
    if (fabsf(x) > 330 && off > 40)
      return 1; // the slopes keep their wood
    if (dx * dx + dz * dz < 40 * 40)
      gone = 1e6f, leave = 1;
    else { // banks and the foot of the rock: groups of trees stay by the water
      gone = fminf(p.opens, 39.5f);
      leave = noise(x / 26, z / 26, 963) > .60f ? .8f : 0;
      if (in_old_town(x, z) || fabsf(x) < 14)
        leave = off < 30 && leave > 0 ? .55f : 0;
    }
  } else {
    gone = p.opens;
    leave = p.edge < 3.4f && rnd(p.id, p.side, 964) < .27f ? .56f
            : rnd(a, b, 965) > .994f                       ? .8f
                                                           : 0;
  }
  // the lens flies low from the clearing to the bridge and up the river: nothing stands in its way
  // or before the houses
  if (x > -60 && x < 130 && z > -440 && z < -285)
    leave *= rnd(a, b, 969) > .8f && x < 0 ? 1.f : 0.f;
  if (x > -235 && x < 70 && z > -330 && z < -110 && off < 72)
    leave *= rnd(a, b, 969) > .90f && off > 34 ? .6f : 0.f;
  if (in_old_town(x, z)) // nothing is left when the town's houses rise
    leave *= smooth(village_goes(x, z) + .2f, village_goes(x, z) - .4f, T);
  return 1 - smooth(gone, gone + .45f, T) * (1 - leave);
}

// ---- what grows ---------------------------------------------------------------------------------
enum { CORN, MEADOW, FLAX, POPPY };
static float width_of(int id) { return 12.5f + 8.5f * rnd(id, 5, 950); }
static float luck_of(int id) { return rnd(id, 6, 950); }

static float ripe_at(const Parcel *p, int strip) { // the gold runs along the strips
  if (rnd(p->id, strip, 989) < .40f) // winter corn: gold as soon as it stands
    return p->opens + .85f + .4f * p->along / p->length;
  float t = 34.7f + 2.4f * luck_of(p->id) + p->late + .5f * p->along / p->length;
  if (rnd(p->id, strip, 966) > .70f)
    t += 3.4f; // barley and beans are later
  return fmaxf(t, p->opens + 1.1f);
}
float harvest_at(const Parcel *p) {
  return 45.2f + 5.6f * rnd(p->id, 7, 950) + .8f * p->along / p->length;
}

float strip_wide(const Parcel *p) { return width_of(p->id); }
int strip_of(const Parcel *p) { return floori(p->wide / width_of(p->id)); }
int fallow_strip(const Parcel *p) {
  float own = rnd(p->id, strip_of(p), 967);
  return own > .76f && own < .84f;
}
int early_strip(const Parcel *p) {
  int strip = strip_of(p);
  return rnd(p->id, strip, 989) < .40f && rnd(p->id, strip, 967) < .76f && p->late < .85f &&
         p->opens < 36;
}
float cut_time(const Parcel *p) {
  if (early_strip(p)) {
    float t = fmaxf(p->opens + 1.2f, 33.8f) + p->along / REAPING;
    if (t < 40)
      return t;
  }
  return harvest_at(p);
}

// px: 1/1080 of the picture's height for a metre; 0: a stalk
static V crop(const Spot *s, const Parcel *p, float px) {
  float T = plough_time(now.T) + .30f * s->jn, w = width_of(p->id), luck = luck_of(p->id),
        since = T - p->opens;
  int strip = floori(p->wide / w), odd = strip & 1;
  float in = p->wide - strip * w, own = rnd(p->id, strip, 967), kind = rnd(p->id, 8, 950);
  int what = kind > .90f && p->late > 1.3f ? MEADOW : own > .93f ? FLAX : own > .86f ? POPPY : CORN;
  // rows a man could count, only as long as they are wider than two strokes
  float each = 2.5f, row = p->wide / each,
        rows = smooth(4.5f, 10, each * px) * (row - floorf(row) < .42f ? 1.f : 0.f);
  V earth = mul(odd ? v3(.62f, .42f, .31f) : v3(.50f, .33f, .29f), .95f + .12f * own);
  V young = odd ? v3(.66f, .82f, .32f) : v3(.54f, .74f, .30f);
  V green = odd ? v3(.54f, .79f, .27f) : v3(.24f, .52f, .28f);
  V gold = odd ? v3(1.f, .85f, .31f) : v3(.89f, .58f, .17f);
  if (own > .60f)
    gold = odd ? v3(1.f, .91f, .50f) : v3(.85f, .53f, .20f);
  V stubble = odd ? v3(.93f, .80f, .50f) : v3(.84f, .68f, .40f);
  earth = mul(earth, 1 - .20f * rows);
  // the wind goes over what stands high: broad slow waves of lighter ears
  float gust = noise(s->p.x / 46 - T * .85f, s->p.z / 17 + T * .22f, 968);
  float wave = gust > .60f ? 1.10f : gust < .34f ? .93f : 1;
  if (what == MEADOW) {
    V m = odd ? v3(.56f, .77f, .33f) : v3(.49f, .71f, .31f);
    return mix(earth, s->jn > .40f ? v3(.70f, .82f, .40f) : m, smooth(.3f, .8f, since));
  }
  if (own > .76f && own < .84f && T < 38.5f + 2 * luck)
    return earth; // it lies fallow for a while
  float ripe = ripe_at(p, strip), cut = cut_time(p);
  V c = mix(earth, mix(young, earth, .45f * rows), smooth(.40f, .60f, since));
  c = mix(c, mul(green, wave), smooth(.75f, 1.1f, since));
  if (what == FLAX) { // blue for a while, then straw like the rest
    c = mix(c, odd ? v3(.52f, .62f, .92f) : v3(.60f, .72f, .96f),
        smooth(1.0f, 1.3f, since) * (s->jn > -.3f ? 1.f : 0.f));
    ripe += 3;
  }
  if (what == POPPY && T < 46) {
    c = mix(c,
        s->jn > .28f ? v3(.98f, .56f, .26f)
        : odd        ? v3(.90f, .30f, .20f)
                     : v3(.96f, .40f, .24f),
        smooth(1.1f, 1.4f, since) * (s->jn > -.24f ? 1.f : 0.f));
    ripe += 5;
  }
  gold = mul(gold, wave);
  c = mix(c, gold, smooth(ripe, ripe + .5f, T));
  c = mix(c, stubble, smooth(cut, cut + .1f, T));
  if (cut > 40)
    c = mix(c, kind < .5f ? earth : young, smooth(cut + 1.9f, cut + 2.5f, T));
  // and once more under the late sun
  float again = 53.5f + 3.5f * luck + .5f * p->along / p->length;
  c = mix(c, mul(green, wave), smooth(again, again + .7f, T));
  c = mix(c, gold, smooth(again + 4.2f, again + 4.9f, T) * (own > .30f ? 1.f : 0.f));
  c = mix(c, stubble, smooth(72 + 4 * luck, 72.5f + 4 * luck, T));
  c = mix(c, earth, smooth(77 + 4 * luck, 78 + 4 * luck, T));
  float seam = px > 0 ? clamp(1.3f / px, .50f, 1.7f) : .5f;
  if (in < seam || w - in < seam) // the furrow between two neighbours
    c = mix(c, v3(.42f, .46f, .26f), px > 0 ? .80f * smooth(.5f, 1.2f, px) : 0);
  return c;
}

V fields_crop(const Spot *s) { // of a stalk that stands there
  Parcel p = parcel_here(s->p.x, s->p.z);
  return crop(s, &p, 0);
}

float fields_height(const Parcel *p) { // 0..1, how high the corn stands
  float T = plough_time(now.T), since = T - p->opens, cut = cut_time(p);
  float own = rnd(p->id, floori(p->wide / width_of(p->id)), 967);
  if (own > .76f && own < .84f && now.T < 38.5f + 2 * luck_of(p->id))
    return 0;
  if (rnd(p->id, 8, 950) > .90f && p->late > 1.3f)
    return .3f * smooth(.5f, 1, since);
  return smooth(.45f, 1.2f, since) * (1 - smooth(cut, cut + .15f, T));
}

V fields_floor(const Frame *f, const Spot *s, V c) {
  float T = plough_time(now.T), x = s->p.x, z = s->p.z;
  if (T < 32.5f || T > 88 || s->p.y > 100 || s->n.y < .7f ||
      land_for(x, z, s->p.y, river_at(x, z)) < .5f)
    return c;
  Parcel p = parcel_here(x, z);
  float since = T - p.opens, gone = 84 + 3.4f * rnd(p.id, 9, 950);
  if (since <= 0 || T > gone)
    return c;
  float px = f->cam.f / s->dist * 540 / f->cam.cy; // 1/1080 of the picture's height for a metre
  float edge = p.edge + 1.1f * s->jn, line = rnd(p.id, p.side, 964);
  // the plough begins in the middle and is at the edge after .45 s
  float bare = 66 * (1 - clamp(since / .45f, 0, 1));
  if (edge < bare - 5)
    return c;
  if (edge < 2.1f && since > .5f + .2f * s->jn) // hedge, path or a balk of grass
    return line < .27f                    ? v3(.34f, .52f, .27f)
           : line > .74f && fabsf(x) > 40 ? v3(.90f, .78f, .56f)
                                          : v3(.64f, .76f, .36f);
  if (edge < bare)
    return s->jn > .1f ? v3(.66f, .70f, .36f) : v3(.56f, .62f, .34f);
  return crop(s, &p, px);
}
