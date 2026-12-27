// weather.c: what flies and falls: birds in the course of the day, the shooting star, the snow of
// the end.
#include "sky.h"
#include "steam.h"

#define TURN 6.2831853f

// -1..1, slow and soft, its own way for each bird
static float to_and_fro(float t, int k, int seed) {
  return .6f * sinf(TURN * (t * lerp(.10f, .19f, rnd(k, 1, seed)) + rnd(k, 2, seed))) +
         .4f * sinf(TURN * (t * lerp(.23f, .37f, rnd(k, 3, seed)) + rnd(k, 4, seed)));
}

// One bird: two strokes from the body to the tips of the wings, which beat.
static void bird(Frame *f, V p, V way, float span, float beat, V colour) {
  if (!seen(f, p, span))
    return;
  V side = norm(cross(v3(0, 1, 0), way));
  float up = sinf(TURN * beat), lift = (.42f * up + .16f) * span,
        reach = span * (.5f - .10f * fabsf(up));
  V back = mul(way, -.16f * span), body = mad(p, v3(0, 1, 0), -.10f * up * span);
  const Pen pen = {.min = 1.5f, .fade = .02f, .taper = 1};
  line(f, body, add(add(body, back), v3(side.x * reach, lift, side.z * reach)), span * .13f, colour,
      pen);
  line(f, body, add(add(body, back), v3(-side.x * reach, lift, -side.z * reach)), span * .13f,
      colour, pen);
}

static V paled(const Frame *f, V p, V c) { // lines take no haze by themselves
  float far = smooth(f->fog.near, f->fog.far, len(sub(p, f->cam.o))) * f->fog.most;
  return mix(c, f->haze, far);
}

// 9.1: they lift out of the crowns ahead, one after the other, draw together and leave over the
// wood towards the sun.
static void morning_flock(Frame *f) {
  float t = now.T - 19.6f;
  if (t < 0 || t > 11)
    return;
  const V from = v3(60, 16, -205), way = norm(v3(.42f, .10f, 1));
  for (int k = 0; k < 46; k++) {
    float own = t - 1.7f * rnd(k, 0, 510);
    if (own <= 0)
      continue;
    float gather = smooth(.5f, 4, own), run = 16 * own + 2.2f * own * own;
    V side = v3(way.z, 0, -way.x),
      start = v3(150 * (rnd(k, 5, 510) - .5f), 0, 70 * (rnd(k, 6, 510) - .5f));
    V place = v3((26 + 3 * own) * (rnd(k, 7, 510) - .5f) * 2, 12 * (rnd(k, 8, 510) - .5f),
        -34 * rnd(k, 9, 510));
    V p = add(from,
        mix(start, add(add(mul(side, place.x), v3(0, place.y, 0)), mul(way, place.z)), gather));
    p = add(p, mul(way, run * lerp(.55f, 1, gather)));
    p.y += 30 * smooth(0, 3.4f, own) + 4 * to_and_fro(own, k, 511);
    V c = paled(f, p, k % 5 == 0 ? v3(.98f, .92f, .74f) : v3(.22f, .20f, .40f));
    bird(f, p, way, 2.1f * smooth(0, .4f, own),
        own * lerp(2.6f, 3.3f, rnd(k, 3, 510)) + rnd(k, 4, 510), c);
  }
}

// 10.2: cranes. They rise out of the wood ahead at the left, the leader first, cross close before
// us and turn away to the mountains in a long wavering line. While they are with us their way is
// measured from the camera.
enum { CRANES = 45 };

// -.5 .. .5, evenly shared out: two that follow each other are never at one place
static float shared(int k, float step) {
  float a = (k + 1) * step;
  return a - floorf(a) - .5f;
}
static const float CRANE_SPAN = 3.4f;

static V crane_at(int k, float T) {
  // time since it rose; right of us, above us, ahead of us
  static const float way[9][4] = {{0, -46, -30, 84}, {.8f, -33, -11, 46}, {1.35f, -9, -1.8f, 16},
      {1.75f, 7, 1.5f, 13.5f}, {2.2f, 23, 7, 28}, {2.9f, 27, 17, 84}, {3.9f, -4, 34, 185},
      {5.2f, -74, 66, 350}, {6.8f, -190, 116, 620}};
  float own = T - 22.35f - .047f * k - .03f * rnd(k, 0, 570), loose = 1 + .9f * smooth(2, 5, own);
  int i = 0;
  while (i < 7 && own > way[i + 1][0])
    i++;
  // a smooth curve through the places
  float at[3], span = way[i + 1][0] - way[i][0], u = (own - way[i][0]) / span;
  for (int c = 0; c < 3; c++) {
    int h = i > 0 ? i - 1 : 0, j = i < 7 ? i + 2 : 8;
    float a = way[i][c + 1], b = way[i + 1][c + 1];
    float ma = (b - way[h][c + 1]) / (way[i + 1][0] - way[h][0]) * span,
          mb = (way[j][c + 1] - a) / (way[j][0] - way[i][0]) * span;
    at[c] = a + u * (ma + u * (3 * (b - a) - 2 * ma - mb + u * (2 * (a - b) + ma + mb)));
  }
  at[0] += loose * (5 * shared(k, .618034f) + 1.3f * to_and_fro(own, k, 571));
  at[1] += loose * (10.5f * (shared(k, .754878f) + .1f) + 1.2f * to_and_fro(own, k, 572) +
                       .8f * sinf(.21f * k + 1.3f * own));
  at[2] += loose * (15 * rnd(k, 3, 570) * rnd(k, 4, 570) - 1.5f + 1.2f * to_and_fro(own, k, 573));
  if (k == 9) { // one comes very near, and takes its time
    float near = smooth(.85f, 1.3f, own) * smooth(2.6f, 2.05f, own);
    at[0] *= lerp(1, .38f, near);
    at[1] = lerp(at[1], .7f, near);
    at[2] = lerp(at[2], 5.2f, near);
  }
  const V ahead = v3(.7193f, 0, .6947f), right = v3(.6947f, 0, -.7193f);
  V free = add(eye_at(T), add(add(mul(right, at[0]), mul(ahead, at[2])), v3(0, at[1], 0)));
  V rests = v3(-143 + 76 * shared(k, .569840f), 0, -459 + 60 * shared(k, .324718f));
  rests.y = ground_at(rests.x, rests.z) + 10 + 14 * shared(k, .754878f) + 9 * fmaxf(own, 0);
  return mix(rests, free, smooth(0, 1.15f, own));
}

// a little larger than life; coat() lays them on the wood
static void crane_shadows(const Frame *f) {
  Air *a = &sky_air;
  a->n_cranes = 0;
  if (now.T < 22.3f || now.T > 30)
    return;
  V west = norm(v3(-a->light.x, 0, -a->light.z));
  a->crane_low = v3(1e6f, 0, 1e6f);
  a->crane_high = v3(-1e6f, 0, -1e6f);
  for (int k = 0; k < SKY_CRANES; k++) {
    float own = now.T - 22.35f - .047f * k - .03f * rnd(k, 0, 570);
    if (own < .15f || own > 5.5f)
      continue;
    V p = crane_at(k, now.T), w = sub(crane_at(k, now.T + .05f), p);
    V at = mad(p, west, .8f * fmaxf(p.y - ground_at(p.x, p.z) - 15, 0));
    at.y = atan2f(w.x, w.z);
    if (len(sub(v3(at.x, f->cam.o.y, at.z), f->cam.o)) > 260)
      continue;
    a->crane[a->n_cranes++] = at;
    a->crane_low = v3(fminf(a->crane_low.x, at.x - 5), 0, fminf(a->crane_low.z, at.z - 5));
    a->crane_high = v3(fmaxf(a->crane_high.x, at.x + 5), 0, fmaxf(a->crane_high.z, at.z + 5));
  }
}

// two tones: it shows us its upper or its lower side
static void crane_sheet(Frame *f, V a, V b, V c, V d, Part part) {
  V n = norm(cross(sub(c, a), sub(d, b)));
  if (dot(n, sub(f->cam.o, a)) < 0)
    n = mul(n, -1);
  tri(f, a, b, c, n, n, n, v3(0, 0, 0), v3(0, 0, 0), v3(0, 0, 0), part);
  tri(f, a, c, d, n, n, n, v3(0, 0, 0), v3(0, 0, 0), v3(0, 0, 0), part);
}

enum { WHITE, BLACK, RED }; // the parts of a crane, by colour

static void crane(Frame *f, int k) {
  float own = now.T - 22.35f - .047f * k - .03f * rnd(k, 0, 570);
  if (own <= 0 || own > 6.7f)
    return;
  V o = crane_at(k, now.T), w = sub(crane_at(k, now.T + .05f), crane_at(k, now.T - .05f)),
    eye = f->cam.o;
  V later = sub(crane_at(k, now.T + .15f), crane_at(k, now.T + .05f));
  V F = norm(v3(w.x, .55f * w.y, w.z)), side = norm(cross(v3(0, 1, 0), F));
  float lean = clamp(1.6f * dot(norm(later), side), -.55f, .55f),
        beat = 1.75f * own * lerp(.92f, 1.08f, rnd(k, 7, 570)) + rnd(k, 8, 570);
  V U = norm(cross(F, side)), S = norm(add(side, mul(U, -lean)));
  U = norm(cross(F, S));
  float far = len(sub(o, eye)), b = CRANE_SPAN;
  if (far > 150) {
    bird(f, o, F, b, beat, paled(f, o, k % 3 ? v3(.97f, .95f, .93f) : v3(.36f, .34f, .56f)));
    return;
  }
  if (!seen(f, o, b) && !(f->shadows && far < 120))
    return;
#define AT(ahead, out, up) add(o, add(add(mul(F, (ahead) * b), mul(S, (out) * b)), \
    mul(U, (up) * b)))
  // the body answers the wings
  float down = sinf(TURN * beat), late = sinf(TURN * beat - 1.0f), heave = -.022f * down;
  const Part white = {SKY_CRANE, GRAIN_X, 4 * k + WHITE, 0},
             black = {SKY_CRANE, GRAIN_X, 4 * k + BLACK, 0},
             red = {SKY_CRANE, GRAIN_X, 4 * k + RED, 0};
  // body, neck and head: rings along the way it flies; ahead, half its thickness, height
  static const float ring[8][3] = {{-.20f, .006f, .012f}, {-.12f, .036f, .004f},
      {-.01f, .055f, -.004f}, {.09f, .042f, .004f}, {.16f, .017f, .016f}, {.29f, .012f, .010f},
      {.335f, .018f, .014f}, {.365f, .008f, .010f}};
  V last[5];
  for (int i = 0; i < 8; i++) {
    V now_[5];
    for (int j = 0; j < 5; j++) {
      float a = TURN * (j + .5f) / 5;
      now_[j] = AT(ring[i][0], ring[i][1] * sinf(a),
          ring[i][2] + heave * (i > 1 && i < 6) + ring[i][1] * cosf(a));
    }
    for (int j = 0; i && j < 5; j++) {
      int j2 = (j + 1) % 5;
      V n = norm(sub(mul(add(add(last[j], last[j2]), add(now_[j], now_[j2])), .25f),
          AT(.5f * (ring[i][0] + ring[i - 1][0]), 0, .5f * (ring[i][2] + ring[i - 1][2]) + heave)));
      const Part part = i == 5 ? black : i == 6 ? white : i == 7 ? red : white;
      tri(f, last[j], last[j2], now_[j2], n, n, n, v3(0, 0, 0), v3(0, 0, 0), v3(0, 0, 0), part);
      tri(f, last[j], now_[j2], now_[j], n, n, n, v3(0, 0, 0), v3(0, 0, 0), v3(0, 0, 0), part);
    }
    for (int j = 0; j < 5; j++)
      last[j] = now_[j];
  }
  // the bill
  crane_sheet(f, AT(.36f, -.006f, .012f), AT(.36f, .006f, .012f), AT(.425f, .001f, .004f),
      AT(.425f, -.001f, .004f), black);
  for (int e = -1; e <= 1; e += 2) {
    float foot = .012f * sinf(TURN * beat + 2 + e); // the legs trail
    crane_sheet(f, AT(-.15f, .012f * e - .005f, 0), AT(-.15f, .012f * e + .005f, 0),
        AT(-.40f, .010f * e + .004f, -.02f + foot), AT(-.40f, .010f * e - .004f, -.02f + foot),
        black);
    // the wing: arm and hand, the hand comes after; its feathers dark
    float arm = .12f + .52f * down, hand = arm + .10f + .62f * late, fold = .90f + .10f * down;
    float x1 = .030f, y1 = .022f + heave, x2 = x1 + .215f * cosf(arm), y2 = y1 + .215f * sinf(arm);
    float x3 = x2 + .26f * fold * cosf(hand), y3 = y2 + .26f * fold * sinf(hand),
          mx = lerp(x2, x3, .45f), my = lerp(y2, y3, .45f);
    V root = AT(.085f, x1 * e, y1), rump = AT(-.085f, x1 * e, y1 - .006f),
      bow = AT(.115f, x2 * e, y2), rear = AT(-.075f, x2 * e, y2 - .01f);
    V wrist = AT(.085f, mx * e, my), inner = AT(-.045f, mx * e, my - .006f);
    crane_sheet(f, root, bow, rear, rump, white);
    crane_sheet(f, bow, wrist, inner, rear, white);
    crane_sheet(
        f, rump, rear, AT(-.115f, x2 * e, y2 - .014f), AT(-.120f, x1 * e, y1 - .012f), black);
    crane_sheet(
        f, rear, inner, AT(-.090f, mx * e, my - .01f), AT(-.115f, x2 * e, y2 - .014f), black);
    for (int i = 0; i < 4; i++) { // the fingers
      float g = i / 4.f, h = (i + .80f) / 4, sweep = .045f - .125f * g, long_ = 1 - .16f * g;
      crane_sheet(f, mix(wrist, inner, g), mix(wrist, inner, h),
          AT(sweep - .022f, lerp(mx, x3, long_) * e, lerp(my, y3, long_)),
          AT(sweep, lerp(mx, x3, long_ + .02f) * e, lerp(my, y3, long_ + .02f)), black);
    }
  }
#undef AT
}

V sky_paint_crane(const Frame *f, Spot *s) {
  int part = s->id & 3;
  // snow white above, lilac below; the sun behind them warms the edge of a wing here and there
  if (part == WHITE) {
    V own = s->tone == 0     ? v3(1, .98f, .88f)
            : s->n.y > .12f  ? v3(.97f, .96f, 1)
            : s->n.y > -.35f ? v3(.86f, .84f, .98f)
                             : v3(.73f, .72f, .95f);
    return mix(coat(f, s, v3(1, .97f, .93f)), own, .88f);
  }
  return part == RED    ? mix(coat(f, s, v3(.95f, .22f, .20f)), v3(.92f, .20f, .20f), .6f)
         : s->tone == 0 ? v3(.30f, .27f, .47f)
         : s->tone == 1 ? v3(.21f, .19f, .40f)
                        : v3(.15f, .14f, .33f);
}

// 24.1: with the first bell they burst out of the tower, wheel round the spire and thin out over
// the town.
static void bell_cloud(Frame *f) {
  float t = now.T - 57.5f;
  if (t < 0 || t > 6.2f)
    return;
  for (int k = 0; k < 320; k++) {
    float own = t - .40f * rnd(k, 0, 520) * rnd(k, 1, 520), leaves = 3.4f + 2.6f * rnd(k, 2, 520);
    if (own <= 0 || own > leaves)
      continue;
    float turn = rnd(k, 3, 520) < .82f ? 1 : -1;
    float r =
        (6 + 56 * rnd(k, 4, 520) * (1 - expf(-1.9f * own))) * (1 + .22f * to_and_fro(own, k, 521)) +
        5 * own * own * rnd(k, 5, 520);
    float a = TURN * rnd(k, 6, 520) + turn * own * lerp(1.0f, 1.9f, rnd(k, 7, 520));
    float y = 66 + 46 * powf(rnd(k, 8, 520), .8f) * (1 - expf(-1.8f * own)) +
              9 * to_and_fro(own, k, 522) + 3 * own;
    V p = add(MINSTER_AT, v3(r * cosf(a), y, r * sinf(a))),
      way = v3(-sinf(a) * turn, .12f, cosf(a) * turn);
    float size = 2.7f * smooth(0, .15f, own) * smooth(leaves, leaves - .5f, own);
    bird(f, p, way, size, own * lerp(3, 4.4f, rnd(k, 9, 520)) + rnd(k, 10, 520),
        paled(f, p, k % 6 == 0 ? v3(1, .90f, .62f) : v3(.24f, .11f, .34f)));
  }
}

// They settle on the viaduct's parapet, each when the arch below it stands, and feel the train
// before we see it: first three, then all, away over the river.
static void parapet_birds(Frame *f) {
  if (now.T < 70.6f || now.T > 79.5f)
    return;
  const V dark = v3(.17f, .05f, .18f);
  for (int k = 0; k < 30; k++) {
    float x = 122 - 2.9f * k - 2.6f * rnd(k, 0, 575),
          up = k % 10 == 4 ? 72.55f + .012f * k : 73.05f + .55f * rnd(k, 1, 575) + .006f * k;
    float own = now.T - up, size = 2.9f * smooth(5.6f, 4.6f, own);
    // the arches come from the east, 20 m and a sixth of a beat apart (viaduct.c)
    float lands = at(29, 1) + BEAT / 6 * floorf((410 - x) / 20) + .40f + .08f * rnd(k, 6, 575);
    float here = now.T - lands, comes = clamp(here / 1.15f + 1, 0, 1);
    size *= smooth(0, .5f, comes);
    V sits = steam_deck(x, DECK_Y + 1.25f, -HALF_WIDE);
    if (size <= .01f)
      continue;
    if (here < 0) { // down in a bow, the wings slower at the end
      float left = (1 - comes) * (1 - comes), side = rnd(k, 7, 575) - .5f;
      V from = v3(9 + 26 * side, 11 + 8 * rnd(k, 8, 575), -17 + 12 * side);
      V p = add(sits, v3(from.x * (1 - comes), from.y * left + .3f, from.z * (1 - comes)));
      bird(f, p, norm(v3(-from.x, -.3f * from.y, -from.z)), size,
           here * 4.4f + rnd(k, 4, 575), paled(f, p, dark));
      continue;
    }
    if (here < .24f) // one small hop
      sits.y += .45f * sinf(.5f * TURN * here / .24f);
    if (own <= 0) { // a small upright body
      line(f, sits, add(sits, v3(.12f * size, .34f * size, 0)), .24f * size, paled(f, sits, dark),
          (Pen){.min = 1.5f, .taper = 1});
      continue;
    }
    float a = -1.45f + .70f * (rnd(k, 2, 575) - .5f), far = 8.5f * own * smooth(-.5f, .8f, own);
    float wave = to_and_fro(own, k, 576),
          rises = .9f * smooth(0, .35f, own) + (4.2f + 4.6f * rnd(k, 3, 575)) * own;
    V p = add(sits, v3(sinf(a) * far + 2.2f * wave * own * .5f,
                        rises + 1.1f * wave * smooth(0, 1, own), cosf(a) * far));
    bird(f, p, norm(v3(sinf(a), .2f, cosf(a))), size,
        own * lerp(4.6f, 3.2f, smooth(0, 2, own)) + rnd(k, 4, 575), paled(f, p, dark));
  }
}

// A handful that circle over one place: swallows, gulls, bats.
static void circling(Frame *f, V at, int count, float wide, float high, float speed, float span,
    float beats, V colour, float from, float to, int seed) {
  float grown = smooth(from, from + .8f, now.T) * smooth(to, to - .8f, now.T);
  if (grown <= 0)
    return;
  for (int k = 0; k < count; k++) {
    float r = wide * lerp(.35f, 1, rnd(k, 1, seed)), turn = rnd(k, 2, seed) < .5f ? 1 : -1;
    float a = TURN * rnd(k, 3, seed) + turn * (now.T - 60) * speed / r,
          wave = to_and_fro(now.T, k, seed + 1);
    V p = add(at, v3((r + wide * .25f * wave) * cosf(a),
                      high * (rnd(k, 4, seed) - .5f + .35f * wave), r * .7f * sinf(a)));
    // wings still now and then
    float glide = smooth(-.2f, .5f, to_and_fro(now.T * 1.7f, k, seed + 2));
    bird(f, p, norm(v3(-sinf(a) * turn, .1f * wave, .7f * cosf(a) * turn)), span * grown,
         glide > .5f ? .06f : now.T * beats + rnd(k, 5, seed), paled(f, p, colour));
  }
}

// ---- snow ---------------------------------------------------------------------------------------
// The far snowfall of the end; the flakes close to the lens belong to the ice.
static float wrap(float x, float size) { return x - size * floorf(x / size + .5f); }

static void snowfall(Frame *f) {
  float much = smooth(112.3f, 115.4f, now.T) * smooth(119.6f, 117.2f, now.T);
  if (much <= 0)
    return;
  // before the words
  float calm = smooth(SKY_WORDS - 2, SKY_WORDS - .5f, now.run) * smooth(-1.6f, -3.2f, now.run);
  const float W = 170, H = 90;
  V o = f->cam.o, c = mix(f->haze, v3(.97f, .98f, 1), .75f);
  for (int k = 0; k < 1100; k++) {
    if (rnd(k, 0, 530) > much)
      continue;
    float t = now.run + SHOWN_SECONDS - 116, sway = to_and_fro(t + 116, k, 531);
    V p = v3(rnd(k, 1, 530) * W + 120 * now_blown(1) * (5 + 3 * rnd(k, 2, 530)) + 1.5f * sway,
             rnd(k, 3, 530) * H - t * (6 + 4 * rnd(k, 4, 530)),
             rnd(k, 5, 530) * W - 1.5f * t);
    V q = v3(o.x + wrap(p.x - o.x, W), o.y + wrap(p.y - o.y, H),
        o.z + W * .5f + wrap(p.z - o.z - W * .5f, W));
    if (to_camera(f, q).z < 12)
      continue;
    float left = clamp((1 - .5f * calm - rnd(k, 8, 530)) / .1f + 1, 0, 1) * (1 - .3f * calm);
    if (left > 0)
      draw_disc(f, q, left * (.07f + .07f * rnd(k, 6, 530)), c, left * (1.1f + 1.1f * rnd(k, 7,
          530)));
  }
}

// ---- one shooting star --------------------------------------------------------------------------
static void shooting_star(Frame *f) {
  float t = (now.T - 104.88f) / .42f;
  if (t < 0 || t > 1.35f)
    return;
  const float far = 16000;
  // from upper middle to the right, over the ridge
  V a = norm(v3(.12f, .43f, 1)), b = norm(v3(.62f, .27f, 1));
  float head = fminf(t, 1), tail = clamp((t - .30f) / 1.05f, 0, 1);
  V p = mad(f->cam.o, norm(mix(a, b, tail)), far), q = mad(f->cam.o, norm(mix(a, b, head)), far);
  if (head > tail)
    draw_line(f, p, q, far * .0050f, v3(.74f, .86f, 1), (Pen){.min = 1, .fade = .35f, .taper = 1});
  if (t < 1) {
    draw_line(
        f, mix(p, q, .55f), q, far * .0062f, v3(1, .98f, .92f), (Pen){.min = 2.4f, .taper = 1});
    draw_star(f, q, .55f * (1 - t * .6f), v3(1, 1, 1), v3(.70f, .84f, 1));
  }
}

void sky_weather(Frame *f) {
  morning_flock(f);
  crane_shadows(f);
  for (int k = 0; k < CRANES && now.T > 22.3f && now.T < 32; k++)
    crane(f, k);
  bell_cloud(f);
  parapet_birds(f);
  const V dark = v3(.24f, .18f, .38f), white = v3(.98f, .96f, .94f);
  // swallows over the village
  circling(f, v3(-150, 95, 60), 14, 90, 40, 26, 1.1f, 3.1f, dark, 36, 47, 540);
  // ... and round the building site
  circling(f, v3(60, 60, -150), 16, 95, 34, 28, 1.1f, 3.3f, dark, 48, 56.8f, 545);
  // gulls on the river
  circling(f, v3(225, 24, -400), 12, 60, 18, 13, 1.7f, 1.3f, white, 59, 69, 550);
  // bats at the viaduct
  circling(f, v3(10, 34, -850), 13, 55, 22, 21, 1.0f, 4.6f, v3(.12f, .07f, .20f), 77.5f, 85, 555);
}

void sky_falling(Frame *f) {
  snowfall(f);
  shooting_star(f);
}
