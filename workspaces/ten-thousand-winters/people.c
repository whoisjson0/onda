// people.c: small figures at the fire, in the fields and on the ways; beasts and birds. Nobody has
// a face.
#include "folk.h"
#include "fields.h"
#include "mason.h"

static const Part timber = {FOLK_WOOD, GRAIN_Y, 0, 0}, fresh = {FOLK_WOOD, GRAIN_Y, 1, 0};
enum { SKIN = 6, HAIR = 7, TANNED = 14, FUR = 15 };

// ---- one person ---------------------------------------------------------------------------------
void folk_person(Frame *f, V foot, V way, Pose p) {
  float h = 1.78f * p.size;
  int hides = p.clothes >= HIDES;
  if (p.size < .05f || !seen(f, add(foot, v3(0, .5f * h, 0)), h))
    return;
  // half a limb's width that still shows as a stroke
  float least = 1.5f * len(sub(foot, f->cam.o)) * f->cam.cy / (540 * f->cam.f);
  V side = v3(-way.z, 0, way.x),
    up = norm(add(mul(v3(0, 1, 0), cosf(p.bow)), mul(way, sinf(p.bow))));
  V hip = add(foot, v3(0, (p.sits ? .20f : .48f) * h, 0)), neck = mad(hip, up, .37f * h);
  const Part cloth = {FOLK_MAN, GRAIN_Y, hides ? HIDES + (p.clothes - HIDES) % 6 : p.clothes % 6,
                 0},
             skin = {FOLK_MAN, GRAIN_Y, hides ? TANNED : SKIN, 0}, hair = {FOLK_MAN, 0, HAIR, 0};
  const Part legs = {FOLK_MAN, GRAIN_Y,
                 hides           ? TANNED
                 : p.clothes & 1 ? 4
                                 : 7,
                 0},
             shins = {FOLK_MAN, GRAIN_Y, hides ? HIDES + 3 : legs.id, 0};
  for (int e = -1; e <= 1; e += 2) {
    float stride = p.step != 0 ? .20f * h * sinf(p.step) * e : 0,
          lift = p.step != 0 ? fmaxf(0, .10f * h * cosf(p.step) * e) : 0;
    V top = mad(hip, side, .055f * h * e),
      toe = add(mad(mad(foot, side, (p.sits ? .16f : .07f + p.apart) * h * e), way,
                    p.sits ? .30f * h : stride),
          v3(0, lift, 0));
    if (p.sits) { // knees up
      V knee = add(mad(mad(foot, side, .14f * h * e), way, .20f * h), v3(0, .26f * h, 0));
      spar(f, top, knee, fmaxf(.045f * h, least), legs);
      spar(f, knee, toe, fmaxf(.038f * h, least), shins);
    } else if (hides) { // a bare knee between the skirt and the furs bound round the shin
      spar(f, top, mix(top, toe, .58f), fmaxf(.040f * h, least), legs);
      spar(f, mix(top, toe, .52f), toe, fmaxf(.050f * h, least), shins);
    } else
      spar(f, top, toe, fmaxf(.042f * h, least), legs);
    float a = e < 0 ? p.left : p.right;
    V s0 = mad(mad(neck, up, -.035f * h), side, .10f * h * e);
    V reach = norm(
        add(add(mul(side, e * cosf(a * 1.35f) * (1 - .8f * p.ahead)), mul(up, sinf(a * 1.35f))),
            mul(way, 1.1f * p.ahead)));
    V elbow = mad(s0, reach, .19f * h), hand = mad(mad(elbow, reach, .19f * h), up, .02f * h);
    spar(f, s0, elbow, fmaxf(.036f * h, least), hides ? skin : cloth);
    spar(f, elbow, hand, fmaxf(.028f * h, least), skin);
  }
  const V tunic[6] = {{.145f * h, -.10f * h, 0}, {.115f * h, .02f * h, 0}, {.092f * h, .14f * h, 0},
      {.125f * h, .30f * h, 0}, {.070f * h, .37f * h, 0}, {0, .385f * h, 0}};
  if (hides) { // a hide held by a belt, its hem ragged; bare shoulders, or a fur laid over them
    const V robe[5] = {{.150f * h, -.12f * h, 0}, {.122f * h, .0f, 0}, {.092f * h, .08f * h, 0},
        {.118f * h, .20f * h, 0}, {.108f * h, .29f * h, 0}},
            chest[4] = {{.110f * h, .26f * h, 0}, {.112f * h, .31f * h, 0},
                {.060f * h, .375f * h, 0}, {0, .39f * h, 0}},
            belt[2] = {{.102f * h, .055f * h, 0}, {.102f * h, .095f * h, 0}};
    int wrapped = p.clothes & 1;
    lathe(f, hip, side, up, way, robe, 5, 8, cloth);
    lathe(f, hip, side, up, way, chest, 4, 8, wrapped ? (Part){FOLK_MAN, GRAIN_Y, FUR, 0} : skin);
    lathe(f, hip, side, up, way, belt, 2, 8, (Part){FOLK_MAN, GRAIN_Y, FUR, 0});
    if (!wrapped) // the strap over one shoulder
      spar(f, mad(mad(mad(hip, up, .24f * h), side, .07f * h), way, .085f * h),
          mad(mad(hip, up, .35f * h), side, .07f * h), .035f * h, cloth);
    for (int i = 0; i < 10; i++) {
      float a0 = i * .628319f, a1 = a0 + .628319f, r = .149f * h,
            low = (.17f + .07f * rnd(i, p.clothes, 938)) * h;
      V n0 = add(mul(side, cosf(a0)), mul(way, sinf(a0))),
        n1 = add(mul(side, cosf(a1)), mul(way, sinf(a1))), n = norm(add(n0, n1)),
        hem = mad(hip, up, -.115f * h);
      V A = mad(hem, n0, r), B = mad(hem, n1, r), C = mad(mad(hip, n, 1.03f * r), up, -low);
      tri(f, A, B, C, n, n, n, A, B, C, cloth);
    }
  } else
    lathe(f, hip, side, up, way, tunic, 6, 8, cloth);
  V head = mad(neck, up, .095f * h);
  lump(f, head, .078f * h, 1.12f, .05f, 1, 0, v3(0, 1, 0), 8, 6, skin);
  lump(f, add(mad(head, way, -.022f * h), mul(up, .022f * h)), .084f * h, 1.0f, .12f, 2, 0,
      v3(0, 1, 0), 8, 5, hair);
}

// ---- beasts and birds ---------------------------------------------------------------------------
void folk_beast(Frame *f, V o, V way, float size, float k, int kind, float step) {
  if (k <= 0 || !seen(f, o, size * 1.5f))
    return;
  V s = v3(-way.z, 0, way.x), up = v3(0, 1, 0);
  int woolly = kind == 0 || kind == 2;
  int coat_ = kind == 0 ? 0 : kind == 2 ? 2 : kind == 3 ? 2 : 1;
  float high = (kind == 3      ? .52f
                   : kind == 4 ? .02f
                   : woolly    ? .46f
                               : .60f) *
               size * k,
        fat = (woolly         ? .27f
                  : kind == 1 ? .23f
                              : .15f) *
              size * k;
  const Part hide = {FOLK_BEAST, GRAIN_Y, coat_, 0},
             dark = {FOLK_BEAST, GRAIN_Y, kind == 1 ? 1 : 2, 0};
  V mid = mad(o, up, high);
  const V body[6] = {{0, -.52f * size, 0}, {fat * .72f, -.44f * size, 0}, {fat, -.20f * size, 0},
      {fat * .94f, .16f * size, 0}, {fat * .74f, .40f * size, 0}, {0, .50f * size, 0}};
  lathe(f, mid, s, way, up, body, 6, 8, hide);
  V neck = mad(mad(mid, way, .40f * size), up, .06f * size),
    head = add(mad(neck, way, .22f * size), mul(up, (kind == 3   ? .14f
                                                        : woolly ? .06f
                                                                 : .08f) *
                                                        size * k));
  spar(f, neck, head, .085f * size * (woolly ? .8f : 1), dark);
  spar(f, mad(head, way, -.06f * size), add(mad(head, way, .16f * size), mul(up, -.05f * size)),
      .070f * size, dark);
  if (kind == 1)
    for (int e = -1; e <= 1; e += 2) // horns
      spar(f, mad(head, s, .05f * size * e),
          add(mad(head, s, .17f * size * e), mul(up, .13f * size)), .018f * size,
          (Part){FOLK_BEAST, GRAIN_Y, 0, 0});
  if (kind == 3)
    spar(f, mad(mid, way, -.46f * size), add(mad(mid, way, -.70f * size), mul(up, .30f * size)),
        .035f * size, dark);
  if (kind == 4)
    return;
  for (int i = 0; i < 4; i++) {
    float e = i & 1 ? 1 : -1, a = i & 2 ? .30f : -.32f,
          swing = step != 0 ? .16f * size * sinf(step + (i == 0 || i == 3 ? 0 : 3.1416f)) : 0;
    V top = add(mad(mad(mid, way, a * size), s, .11f * size * e), mul(up, -.04f * size));
    spar(f, top, add(mad(mad(o, way, a * size + swing), s, .11f * size * e), v3(0, 0, 0)),
        .042f * size, dark);
  }
}

void folk_bird(Frame *f, V o, V way, float size, float flap, int dark) {
  if (!seen(f, o, size))
    return;
  V s = v3(-way.z, 0, way.x), u = v3(0, 1, 0);
  static const V shape[6] = {{0, -.44f, 0}, {.09f, -.34f, 0}, {.17f, -.10f, 0}, {.18f, .08f, 0},
      {.11f, .24f, 0}, {0, .34f, 0}};
  const Part body = {FOLK_BEAST, GRAIN_Y, dark ? 2 : 1, 0}, tip_ = {FOLK_BEAST, 0, dark ? 2 : 0, 0};
  lathe(f, add(o, v3(0, .12f * size, 0)), mul(s, size), mul(way, size), mul(u, size), shape, 6, 7,
      body);
  if (flap > 1e8f) {
    spar(f, add(mad(o, way, .20f * size), v3(0, .16f * size, 0)),
        add(mad(o, way, .34f * size), v3(0, .36f * size, 0)), .07f * size, body);
    return;
  }
  float w = sinf(flap);
  for (int e = -1; e <= 1; e += 2) {
    V root = add(o, v3(0, .18f * size, 0)),
      mid = add(mad(root, s, .46f * size * e), v3(0, .32f * size * w, 0)),
      tip = add(mad(mad(root, s, .92f * size * e), way, -.14f * size),
          v3(0, (.56f * w - .08f) * size, 0));
    tri(f, mad(root, way, .17f * size), mid, mad(root, way, -.21f * size), u, u, u, o, o, o, body);
    tri(f, mad(root, way, .17f * size), mad(mid, way, .16f * size), mad(mid, way, -.18f * size), u,
        u, u, o, o, o, body);
    tri(f, mad(mid, way, .16f * size), tip, mad(mid, way, -.18f * size), u, u, u, o, o, o, tip_);
  }
}

// ---- at the fires: ring dance, seated figures, children, dogs, returning hunter -----------------
static V level(float a) { return v3(sinf(a), 0, cosf(a)); }

static void dance(Frame *f, float k, float x, float z) {
  float beat = now.T / BEAT, hop = fabsf(sinf(3.14159f * beat)), turn = dance_turn(now.T);
  for (int i = 0; i < DANCERS; i++) {
    float own = k * smooth(0, 1, (now.T - 28.1f - .07f * i) / .3f),
          a = turn + i * 6.28319f / DANCERS, r = 4.1f - .35f * sinf(3.14159f * beat * .5f);
    if (own <= 0)
      continue;
    V o = on_ground(x + r * sinf(a), z + r * cosf(a), .34f * hop * hop * (i & 1 ? .6f : 1));
    float both = .25f + .45f * sinf(3.14159f * beat * .5f); // hand in hand, up and down together
    V way = norm(add(mul(level(a), -1), mul(level(a + 1.5708f), .5f)));
    folk_person(f, o, way,
        (Pose){.size = own * (i % 5 == 3 ? .66f : 1.06f + .1f * rnd(i, 1, 936)),
            .left = both + .15f, .right = both + .15f, .apart = .05f + .05f * hop,
            .step = 3.14159f * beat + i, .bow = .10f * sinf(3.14159f * beat),
            .clothes = HIDES + i * 5 % 6});
  }
}

void folk_camp_people(Frame *f) {
  float T = now.T, k = life(26.2f, .3f, 35.2f, .8f);
  if (k <= 0)
    return;
  dance(f, k, 4.5f, -424);
  // x, z, heading, size: at the two small fires
  static const float sits[9][4] = {{17.4f, -404.2f, 2.2f, 1}, {21.4f, -405, 4.6f, 1},
      {20.4f, -408.2f, 5.9f, .62f}, {-17, -405, 4.9f, 1}, {-20.6f, -402.2f, 2.6f, 1},
      {-21.2f, -405.2f, 1.f, .62f},
      // at their work
      {-14.6f, -414.6f, .4f, 1}, {-3.4f, -438.6f, 5.8f, 1}, {18.2f, -416.8f, 1.9f, 1}};
  for (int i = 0; i < 9; i++) {
    float born = i < 3   ? 27
                 : i < 6 ? 29.1f
                         : 28.6f,
          up = life(born + .1f * i, .3f, 35.2f, .8f), busy = sinf(T * 5 + i * 2);
    int kneels = i > 5;
    folk_person(f, on_ground(sits[i][0], sits[i][1], 0), level(sits[i][2]),
        (Pose){.size = up * sits[i][3],
            .left = kneels ? .2f + .3f * busy : -.5f,
            .right = kneels ? .3f - .3f * busy : -.3f + .4f * smooth(.6f, 1, busy), .ahead = .8f,
            .bow = kneels ? .35f : .12f, .sits = !kneels, .clothes = HIDES + (i + 1) % 6});
  }
  for (int i = 0; i < 4; i++) { // three children after a dog, over the meadow and back
    float a = 1.05f * (T - .32f * i) + .4f * sinf(T * .9f), r = 6.5f + 1.2f * sinf(a * 2 + 1),
          up = life(27.8f, .3f, 35, .8f);
    V o = on_ground(-7 + 1.25f * r * sinf(a), -413 + r * cosf(a), 0),
      n = v3(cosf(a) * 1.25f, 0, -sinf(a));
    if (i == 0)
      folk_beast(f, add(o, v3(0, .15f * fabsf(sinf(T * 9)), 0)), norm(n), .95f, up, 3, T * 15);
    else
      folk_person(f, o, norm(n),
          (Pose){.size = up * (.50f + .07f * i),
              .left = .1f + .4f * sinf(T * 6 + i), .right = .5f, .ahead = .4f, .step = T * 13 + i,
              .bow = .22f, .clothes = HIDES + (i * 2 + 1) % 6});
  }
  // the one who takes the hand off the stone
  float off = smooth(30, 30.5f, T), back = smooth(30.3f, 31, T),
        here = life(28.2f, .3f, 35.2f, .8f);
  // on the right as the lens sees it
  V look = v3(.864f, 0, .503f), beside = v3(-look.z, 0, look.x),
    by = add(mad(STONE_AT, look, -2.1f - 1.5f * back), mul(beside, -.78f));
  folk_person(f, on_ground(by.x, by.z, 0), look,
      (Pose){.size = 1.12f * here,
          .left = lerp(-.8f, -.35f, off), .right = lerp(.12f, -.55f, off), .ahead = .6f - .2f * off,
          .step = back > 0 && back < 1 ? T * 8 : 0, .bow = .10f * (1 - off), .clothes = HIDES});
  // a child looks on and points
  folk_person(f, on_ground(-3.6f, -424.6f, 0), norm(v3(3.6f, 0, 4.6f)),
      (Pose){.size = .64f * here,
          .left = -.8f, .right = lerp(-.8f, .5f, off), .ahead = .5f, .clothes = HIDES + 5});
  // the hunter, a deer on his shoulders, a dog beside him
  float go = clamp((T - 28.6f) / 4.6f, 0, 1), up = life(28.6f, .3f, 35.2f, .8f);
  V from = v3(7, 0, -441), to = v3(-1.5f, 0, -430.5f), d = norm(sub(to, from)),
    o = mix(from, to, go);
  o = on_ground(o.x, o.z, 0);
  float step = go < 1 ? T * 7.5f : 0;
  folk_person(f, o, d,
      (Pose){.size = 1.12f * up,
          .left = .75f, .right = .75f, .step = step, .bow = .16f, .clothes = HIDES + 1});
  V load = add(o, v3(0, 1.72f * up, 0)), s = v3(-d.z, 0, d.x);
  folk_beast(f, load, s, 1.35f, up, 4, 0);
  for (int e = -1; e <= 1; e += 2) {
    spar(f, mad(load, s, .45f * e), add(mad(mad(load, s, .32f * e), d, .22f), v3(0, -.55f * up, 0)),
        .035f, (Part){FOLK_BEAST, GRAIN_Y, 1, 0});
    V head = add(mad(load, s, .86f), v3(0, .16f, 0)),
      horn = add(mad(mad(head, d, .28f * e), s, .08f), v3(0, .42f * up, 0));
    spar(f, head, horn, .022f, fresh);
    spar(f, mix(head, horn, .5f), add(mix(head, horn, .5f), v3(.16f * e, .20f * up, 0)), .018f,
        fresh);
  }
  folk_beast(f, on_ground(o.x + 1.5f * d.x + 1.1f * s.x, o.z + 1.5f * d.z + 1.1f * s.z, 0), d, .95f,
      up, 3, step * 1.4f);
}

// ---- work in the fields -------------------------------------------------------------------------
typedef struct { Parcel p; float x, z; int strip; } Strip; // one of the strips, and a place in it
enum { REAPED = 12, PLOUGHED = 4 };
static Strip reaped[REAPED], ploughed[PLOUGHED];
static int n_reaped, n_ploughed;

static int known(const Strip *list, int n, const Parcel *p) {
  for (int i = 0; i < n; i++)
    if (list[i].p.id == p->id && list[i].strip == strip_of(p))
      return 1;
  return 0;
}

// which strips before the lens of T 33 to 38 are reaped, and which are ploughed
void people_scenery(Frame *f) {
  (void)f;
  n_reaped = n_ploughed = 0;
  for (int ring = 0; ring < 26; ring++) // outwards from the middle of the picture
    for (int i = 0; i < 24; i++) {
      float a = i * .2618f + ring, x = 15 + 6.f * ring * sinf(a), z = -345 + 4.2f * ring * cosf(a);
      if (field_land(x, z) < .5f || z > -230)
        continue;
      Parcel p = parcel_here(x, z);
      if (p.edge < 5)
        continue;
      Strip s = {p, x, z, strip_of(&p)};
      if (early_strip(&p) && n_reaped < REAPED && !known(reaped, n_reaped, &p))
        reaped[n_reaped++] = s;
      if (fallow_strip(&p) && n_ploughed < PLOUGHED && !known(ploughed, n_ploughed, &p))
        ploughed[n_ploughed++] = s;
    }
}

// the place in the world; way: along the strip
static int find(const Strip *s, float along, float wide, V *o, V *way) {
  float x = s->x, z = s->z;
  Parcel q = s->p;
  V u = {0, 0, 0};
  for (int i = 0; i < 6; i++) {
    const float e = .5f;
    Parcel a = parcel_here(x + e, z), b = parcel_here(x, z + e);
    if (a.id != s->p.id || b.id != s->p.id)
      return 0;
    float ax = (a.along - q.along) / e, az = (b.along - q.along) / e, wx = (a.wide - q.wide) / e,
          wz = (b.wide - q.wide) / e, det = ax * wz - az * wx;
    if (fabsf(det) < .05f)
      return 0;
    float da = clamp(along - q.along, -22, 22), dw = clamp(wide - q.wide, -9, 9);
    u = norm(v3(wz / det, 0, -wx / det));
    x += (da * wz - dw * az) / det, z += (dw * ax - da * wx) / det;
    q = parcel_here(x, z);
    if (q.id != s->p.id)
      return 0;
  }
  if (field_land(x, z) < .5f) // the bank or the river, which cross the strip
    return 0;
  *o = on_ground(x, z, 0);
  *way = u;
  return fabsf(q.along - along) < .6f && fabsf(q.wide - wide) < .6f;
}

static void reapers(Frame *f) {
  for (int n = 0; n < n_reaped; n++) {
    const Strip *s = &reaped[n];
    float start = fmaxf(s->p.opens + 1.2f, 33.8f), end = fminf(start + s->p.length / REAPING, 40),
          T = now.T, wide = strip_wide(&s->p);
    float k = life(start - .25f, .3f, end - .2f, .4f), front = (T - start) * REAPING;
    if (k > 0)
      for (int i = 0; i < 7; i++) { // one behind the other, as mowers go
        V o, d;
        float swing = sinf(T * 9 + i * .7f);
        if (!find(s, front - 1.0f * i, (s->strip + (i + .7f) / 7.4f) * wide, &o, &d) ||
            !seen(f, o, 3))
          continue;
        folk_person(f, o, d,
            (Pose){.size = 1.5f * k,
                .left = -.5f + .2f * swing, .right = -.4f - .2f * swing, .ahead = .7f,
                .step = T * 8 + i, .bow = .42f, .clothes = i % 3 == 0   ? 0
                           : i % 3 == 1 ? 1
                                        : 3});
        V side = v3(-d.z, 0, d.x), grip = add(mad(o, d, .95f), v3(0, 1.3f * k, 0)),
          blade = add(mad(mad(o, d, 1.9f), side, 1.6f * swing), v3(0, .2f, 0));
        spar(f, grip, blade, .035f, timber);
        spar(f, blade, mad(mad(blade, side, -.9f), d, .25f), .04f,
            (Part){FOLK_BEAST, GRAIN_Y, 0, 0});
      }
    if (T < start || T > 46)
      continue;
    for (int j = 0; j < 40; j++) // sheaves stand up behind them
      for (int i = 0; i < 2; i++) {
        float along = 3 + 5.2f * j,
              up = life(start + along / REAPING + .35f, .25f, 44.6f + .02f * j, .4f);
        V o, d;
        if (along > s->p.length - 2 || along > (40 - start) * REAPING)
          break;
        if (up <= 0 || !find(s, along, (s->strip + .28f + .44f * i) * wide, &o, &d) ||
            !seen(f, o, 3))
          continue;
        drum(f, o, .98f, .30f, 1.7f * up, 7, j, (Part){FOLK_STRAW, GRAIN_Y, (j * 2 + i) & 63, 0});
        drum(f, add(o, v3(0, 1.7f * up, 0)), .30f, .78f, .7f * up, 7, j,
            (Part){FOLK_STRAW, GRAIN_Y, (j * 2 + i) & 63, 0});
      }
  }
}

static void ploughs(Frame *f) {
  for (int n = 0; n < n_ploughed; n++) {
    const Strip *s = &ploughed[n];
    float start = fmaxf(s->p.opens + .3f, 32.8f), k = life(start, .3f, 38.8f + .2f * n, .5f),
          T = now.T, wide = strip_wide(&s->p);
    int back = n & 1;
    float at_ = clamp(s->p.along + (back ? -1 : 1) * 4.2f * (T - 35.2f), 7, s->p.length - 7);
    V o, d;
    if (k <= 0 || !find(s, at_, (s->strip + .5f) * wide, &o, &d) || !seen(f, o, 9))
      continue;
    if (back)
      d = mul(d, -1);
    V side = v3(-d.z, 0, d.x);
    for (int e = -1; e <= 1; e += 2)
      folk_beast(f, mad(mad(o, d, 2.8f), side, 1.05f * e), d, 3.3f, k, 1, T * 5 + e);
    V yoke = add(mad(o, d, 3.7f), v3(0, 2.4f * k, 0)),
      share = add(mad(o, d, -1.6f), v3(0, .15f, 0));
    spar(f, mad(yoke, side, -1.3f), mad(yoke, side, 1.3f), .08f, fresh);
    spar(f, yoke, share, .07f, timber);
    spar(f, share, add(mad(o, d, -2.5f), v3(0, 1.1f * k, 0)), .06f, timber);
    folk_person(f, mad(o, d, -3), d,
        (Pose){.size = 1.4f * k,
            .left = -.3f, .right = -.3f, .ahead = .8f, .step = T * 7, .bow = .2f,
            .clothes = 2 * n});
    folk_person(f, mad(mad(o, d, 1.6f), side, 2.8f), d,
        (Pose){.size = 1.35f * k,
            .left = -.7f, .right = .5f + .2f * sinf(T * 3), .step = T * 7 + 1, .clothes = 3 + n});
    for (int i = 0; i < 6; i++) { // crows look for worms in the new furrow
      V p = mad(mad(o, d, -5.5f - 1.7f * i), side, 1.6f * (rnd(i, n, 937) - .5f)),
        w = level(i * 2.1f + floorf(T * 1.3f + i * .3f));
      p.y = ground_at(p.x, p.z) + .12f + .25f * fabsf(sinf(T * 5 + i * 2));
      if (at_ > 8 && at_ < s->p.length - 8 && now.T > start + .2f * i)
        folk_bird(f, p, w, .95f * k, 1e9f, 1);
    }
  }
}

// and the birds that settle round it, start up and come back
static void scarecrow(Frame *f, float x, float z, int id) {
  float T = now.T, k = life(33.8f + .3f * id, .35f, 41, .5f);
  V o = on_ground(x, z, 0);
  if (k <= 0 || !seen(f, o, 30))
    return;
  V a = level(1.1f + id), top = add(o, v3(0, 2.7f * k, 0)), bar = add(o, v3(0, 1.95f * k, 0));
  spar(f, o, top, .06f, timber);
  spar(f, mad(bar, a, -1.05f), mad(bar, a, 1.05f), .05f, timber);
  const V coat_[4] = {{.50f, -1.05f, 0}, {.26f, -.2f, 0}, {.30f, .02f, 0}, {.05f, .12f, 0}},
          hat[4] = {{.48f, 0, 0}, {.44f, .06f, 0}, {.20f, .10f, 0}, {0, .42f, 0}};
  V cross_ = v3(-a.z, 0, a.x), y = v3(0, 1, 0);
  lathe(f, bar, a, mul(y, k), cross_, coat_, 4, 9, (Part){FOLK_MAN, GRAIN_Y, id ? 2 : 1, 0});
  for (int e = -1; e <= 1; e += 2) { // sleeves flap
    V s0 = mad(bar, a, .2f * e), s1 = mad(bar, a, 1.0f * e),
      w = v3(0, -.42f + .1f * sinf(T * 6 + e), .12f * sinf(T * 5));
    quad(f, s0, s1, add(s1, w), add(s0, v3(0, -.3f, 0)), cross_,
        (Part){FOLK_MAN, GRAIN_X, id ? 2 : 1, 0});
  }
  lump(f, top, .20f, 1.1f, .1f, 1, 0, y, 8, 6, (Part){FOLK_STRAW, 0, 3, 0});
  lathe(f, add(top, v3(0, .10f, 0)), a, y, cross_, hat, 4, 10, (Part){FOLK_STRAW, GRAIN_X, 44, 0});
  for (int i = 0; i < 24; i++) {
    float born = 34.1f + .3f * id + .03f * i, off = 35.1f + .8f * id + .03f * i, lands = off + 2.4f,
          show = life(born, .2f, 41, .3f);
    if (show <= 0)
      continue;
    float a0 = i * 2.4f, r = 3 + 6 * rnd(i, id, 938),
          fly = smooth(off, off + .5f, T) * (1 - smooth(lands - .7f, lands + .2f, T)),
          turn = a0 + 1.9f * clamp(T - off, 0, 2.6f);
    float wide = lerp(r, 9 + 5 * rnd(i, id, 939), fly);
    V p = on_ground(x + wide * sinf(turn), z + wide * cosf(turn), 0);
    p.y += .15f + fly * (5.5f + 4 * rnd(i, id, 940) + 1.2f * sinf(T * 3 + i));
    folk_bird(f, p, level(turn + 1.5708f), 1.05f * show, fly > .02f ? T * 34 + i : 1e9f, 1);
  }
}

// a cart with hay drawn by an ox, people with loads, all towards the bridge
static void on_the_road(Frame *f) {
  float T = now.T;
  // z, from, metres a second
  static const float goes[6][3] = {{-392, 34.2f, 5}, {-352, 34.6f, 2.6f}, {-344, 34.7f, 2.5f},
      {-318, 35.2f, 2.4f}, {-404, 35.4f, 3.4f}, {-300, 35.5f, -2}};
  for (int i = 0; i < 6; i++) {
    float k = life(goes[i][1], .3f, i == 0 ? 40 : 39.4f, .4f),
          z = goes[i][0] + goes[i][2] * (T - goes[i][1]);
    if (k <= 0)
      continue;
    float bend = road_x(z);
    V o = on_ground(bend + (i ? .7f * (i % 3 - 1) : 0), z, .12f),
      d = v3(0, 0, goes[i][2] < 0 ? -1 : 1);
    o.y = fmaxf(o.y, bridge_way(z) + .07f); // on the planks of the bridge
    if (i == 0) {
      folk_cart(f, o, 0, k, 1);
      folk_beast(f, mad(o, d, 3.6f), d, 2.7f, k, 1, T * 6);
      folk_person(f, mad(mad(o, d, 3.4f), v3(1, 0, 0), 1.3f), d,
          (Pose){.size = 1.1f * k, .left = -.8f, .right = .3f, .step = T * 8, .clothes = 0});
    } else {
      folk_person(f, o, d,
          (Pose){.size = (i == 3 ? .8f : 1.35f) * k,
              .left = i & 1 ? 1 : -.8f, .right = i & 1 ? 1 : -.8f, .step = T * 7 + i,
              .clothes = i + 2});
      if (i & 1)
        lump(f, add(o, v3(0, 2.6f * k * (i == 3 ? .6f : 1), 0)), .42f * k, .6f, .3f, i, 0,
            v3(0, 1, 0), 8, 5, (Part){FOLK_STRAW, 0, 20 + i, 0});
    }
  }
}

// small figures on both banks while the lens flies up the river
static void by_the_water(Frame *f) {
  // x, z, heading, from, what
  static const float who[14][5] = {{-10, -254, 1.1f, 38.4f, 0}, {-41, -249, 3.9f, 39, 1},
      {-48, -298, .4f, 39.2f, 2}, {-52, -293, 5.3f, 39.4f, 1}, {-84, -277, .8f, 40.2f, 0},
      {-88, -192, 4.2f, 40.9f, 3}, {-104, -262, 1.3f, 40.8f, 2}, {-101, -201, 3.6f, 41.2f, 0},
      {-131, -229, 1, 41.5f, 1}, {-119, -172, 4.4f, 41.9f, 2}, {-150, -212, 1.2f, 42, 0},
      {-134, -158, 4.2f, 42.4f, 1}, {-172, -178, 1.4f, 42.6f, 3}, {-186, -160, 1.2f, 42.3f, 0}};
  float T = now.T;
  for (int i = 0; i < 14; i++) {
    const float *w = who[i];
    float k = life(w[3], .3f, 46.2f, .4f), a = w[2] + .3f * sinf(T * .8f + i);
    int what = (int)w[4]; // 0 waves, 1 hoes, 2 carries water, 3 stands
    if (k <= 0 || river_at(w[0], w[1]) < 21)
      continue;
    Pose p = {.size = (i % 6 == 3 ? .7f : 1.05f) * k, .left = -.9f, .right = -.9f, .clothes = i};
    if (what == 0)
      p.right = .8f + .25f * sinf(T * 9 + i);
    if (what == 1)
      p.left = p.right = .1f + .4f * sinf(T * 6 + i), p.ahead = .8f, p.bow = .3f;
    V o = on_ground(w[0], w[1], 0);
    folk_person(f, o, level(a), p);
    if (what == 2 && seen(f, o, 3)) { // a yoke with two pails
      float u = p.size / 1.05f; // a small one has a small yoke
      V s = level(a + 1.5708f), y = add(o, v3(0, 1.52f * u, 0));
      spar(f, mad(y, s, -.8f * u), mad(y, s, .8f * u), .035f * u, timber);
      for (int e = -1; e <= 1; e += 2) {
        V pail = add(mad(o, s, .8f * u * e), v3(0, .5f * u, 0)), end = mad(y, s, .78f * u * e);
        drum(f, pail, .15f * u, .19f * u, .34f * u, 7, 0, fresh);
        for (int side = -1; side <= 1; side += 2) // two ropes hold it
          spar(f, end, add(mad(pail, s, .18f * u * side), v3(0, .33f * u, 0)), .013f * u, timber);
      }
    }
  }
}

void people_world(Frame *f) {
  if (now.T < 32 || now.T > 47)
    return;
  ploughs(f);
  reapers(f);
  scarecrow(f, 42, -352, 0);
  scarecrow(f, -34, -338, 1);
  on_the_road(f);
  by_the_water(f);
}
