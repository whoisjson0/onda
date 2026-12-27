// valley.c: the shape of the valley, its clock, and where wood stands. valley.h says what each
// does.
#include "valley.h"
#include "fields.h"
#include "land.h"

// ---- the clock --------------------------------------------------------------------
float rise(float born, float takes) {
  float u = takes > 0 ? clamp((now.T - born) / takes, 0, 1) : now.T >= born, b = u - 1;
  return u <= 0 ? 0 : 1 + 2.5f * b * b * b + 1.5f * b * b;
}

float ease(float from, float to) { return smooth(from, to, now.T); }

float life(float born, float takes, float gone, float leaves) {
  return rise(born, takes) * (1 - ease(gone, gone + leaves));
}

// ---- the river ----------------------------------------------------------------------
enum { BENDS = 22, STEPS = 5 }; // the points of the plan, and pieces between two of them
static const float RIVER[(BENDS - 1) * STEPS + 1][3] = { // x, z, metres from the first
    {40.0f, 3600.0f, 0.0f}, {60.1f, 3439.0f, 162.2f}, {84.3f, 3277.1f, 326.0f},
     {106.5f, 3115.6f, 489.0f},
    {120.4f, 2956.1f, 649.1f}, {120.0f, 2800.0f, 805.2f}, {102.5f, 2655.6f, 950.6f},
     {72.0f, 2513.5f, 1096.0f},
    {34.3f, 2373.5f, 1241.0f}, {-4.9f, 2235.7f, 1384.3f}, {-40.0f, 2100.0f, 1524.4f},
     {-69.7f, 1976.2f, 1651.7f},
    {-100.3f, 1854.3f, 1777.4f}, {-129.9f, 1734.2f, 1901.1f}, {-157.1f, 1616.1f, 2022.3f},
     {-180.0f, 1500.0f, 2140.6f},
    {-197.2f, 1396.6f, 2245.5f}, {-211.9f, 1294.5f, 2348.6f}, {-224.0f, 1194.2f, 2449.6f},
     {-233.5f, 1095.9f, 2548.4f},
    {-240.0f, 1000.0f, 2644.5f}, {-242.8f, 916.8f, 2727.7f}, {-242.8f, 835.6f, 2808.9f},
     {-240.9f, 756.0f, 2888.6f},
    {-238.0f, 677.6f, 2967.0f}, {-235.0f, 600.0f, 3044.7f}, {-231.8f, 527.3f, 3117.4f},
     {-227.7f, 454.8f, 3190.1f},
    {-223.1f, 383.6f, 3261.4f}, {-218.7f, 314.9f, 3330.2f}, {-215.0f, 250.0f, 3395.2f},
     {-213.3f, 200.3f, 3444.9f},
    {-212.4f, 152.8f, 3492.5f}, {-211.5f, 107.0f, 3538.3f}, {-209.4f, 62.8f, 3582.5f},
     {-205.0f, 20.0f, 3625.6f},
    {-200.1f, -16.6f, 3662.5f}, {-194.7f, -52.5f, 3698.8f}, {-187.7f, -87.1f, 3734.1f},
     {-178.2f, -119.8f, 3768.1f},
    {-165.0f, -150.0f, 3801.1f}, {-148.8f, -176.8f, 3832.4f}, {-129.7f, -202.4f, 3864.4f},
     {-108.1f, -225.9f, 3896.2f},
    {-84.7f, -246.1f, 3927.2f}, {-60.0f, -262.0f, 3956.6f}, {-34.2f, -271.5f, 3984.0f},
     {-6.1f, -276.0f, 4012.5f},
    {23.2f, -278.0f, 4041.9f}, {52.3f, -280.1f, 4071.1f}, {80.0f, -285.0f, 4099.2f},
     {105.5f, -291.7f, 4125.6f},
    {131.0f, -298.7f, 4152.0f}, {155.8f, -306.8f, 4178.1f}, {179.0f, -317.0f, 4203.5f},
     {200.0f, -330.0f, 4228.1f},
    {218.8f, -346.0f, 4252.8f}, {236.2f, -364.7f, 4278.4f}, {251.7f, -385.4f, 4304.2f},
     {264.8f, -407.4f, 4329.8f},
    {275.0f, -430.0f, 4354.6f}, {282.4f, -454.3f, 4380.0f}, {287.0f, -480.3f, 4406.4f},
     {289.0f, -507.1f, 4433.3f},
    {288.3f, -533.9f, 4460.1f}, {285.0f, -560.0f, 4486.4f}, {278.3f, -586.9f, 4514.1f},
     {268.3f, -613.9f, 4542.9f},
    {255.6f, -640.5f, 4572.4f}, {241.0f, -666.1f, 4601.8f}, {225.0f, -690.0f, 4630.6f},
     {206.4f, -711.7f, 4659.2f},
    {184.9f, -731.5f, 4688.4f}, {162.2f, -750.4f, 4718.0f}, {140.0f, -769.5f, 4747.3f},
     {120.0f, -790.0f, 4775.9f},
    {102.4f, -810.7f, 4803.1f}, {85.3f, -831.8f, 4830.2f}, {69.5f, -853.5f, 4857.1f},
     {55.8f, -876.1f, 4883.5f},
    {45.0f, -900.0f, 4909.7f}, {37.1f, -925.8f, 4936.8f}, {31.9f, -952.8f, 4964.2f},
     {29.2f, -980.8f, 4992.4f},
    {28.6f, -1009.9f, 5021.5f}, {30.0f, -1040.0f, 5051.6f}, {36.8f, -1078.5f, 5090.7f},
     {49.3f, -1118.4f, 5132.4f},
    {63.8f, -1159.9f, 5176.5f}, {76.9f, -1203.7f, 5222.2f}, {85.0f, -1250.0f, 5269.2f},
     {87.7f, -1312.6f, 5331.8f},
    {85.4f, -1379.0f, 5398.3f}, {79.2f, -1449.1f, 5468.6f}, {70.3f, -1522.8f, 5542.8f},
     {60.0f, -1600.0f, 5620.8f},
    {39.8f, -1708.5f, 5731.1f}, {11.4f, -1824.3f, 5850.3f}, {-18.8f, -1945.8f, 5975.6f},
     {-44.7f, -2071.6f, 6104.0f},
    {-60.0f, -2200.0f, 6233.3f}, {-61.5f, -2352.3f, 6385.6f}, {-51.2f, -2511.3f, 6545.0f},
     {-34.1f, -2674.2f, 6708.7f},
    {-15.4f, -2838.1f, 6873.7f}, {0.0f, -3000.0f, 7036.3f},
};

typedef struct { float off, along; } Bank; // metres from its middle line, metres downstream

static float piece(int i, int j, float x, float z, float *u) { // how far off, squared
  float ax = RIVER[i][0], az = RIVER[i][1], ex = RIVER[j][0] - ax, ez = RIVER[j][1] - az;
  *u = clamp(((x - ax) * ex + (z - az) * ez) / (ex * ex + ez * ez), 0, 1);
  float dx = x - ax - ex * *u, dz = z - az - ez * *u;
  return dx * dx + dz * dz;
}

static Bank bank(float x, float z) {
  float least = 1e18f, u = 0;
  int near = 0;
  for (int k = 0; k < BENDS - 1; k++) {
    float z0 = RIVER[k * STEPS][1], z1 = RIVER[k * STEPS + STEPS][1],
          gap = fmaxf(fminf(z0, z1) - z, z - fmaxf(z0, z1));
    if (gap > 0 && gap * gap > least) // it lies too far north or south
      continue;
    float d = piece(k * STEPS, k * STEPS + STEPS, x, z, &u);
    if (d < least)
      least = d, near = k;
  }
  Bank b = {0, 0};
  int from = near > 0 ? (near - 1) * STEPS : 0,
      to = near < BENDS - 2 ? (near + 2) * STEPS : (BENDS - 1) * STEPS;
  least = 1e18f;
  for (int i = from; i < to; i++) {
    float d = piece(i, i + 1, x, z, &u);
    if (d < least)
      least = d, b.along = lerp(RIVER[i][2], RIVER[i + 1][2], u);
  }
  b.off = sqrtf(least);
  return b;
}

float river_at(float x, float z) { return bank(x, z).off; }
float river_along(float x, float z) { return bank(x, z).along; }
float water_level(float z) { return -2.2f + .0006f * z; }

V river_point(float along, float side) { // on the water, side metres to the left of its course
  int i = 0;
  while (i < (BENDS - 1) * STEPS - 1 && RIVER[i + 1][2] < along)
    i++;
  float u = clamp((along - RIVER[i][2]) / (RIVER[i + 1][2] - RIVER[i][2]), 0, 1);
  int h = i > 0 ? i - 1 : 0, k = i < (BENDS - 1) * STEPS - 1 ? i + 2 : i + 1;
  V p = v3(lerp(RIVER[i][0], RIVER[i + 1][0], u), 0, lerp(RIVER[i][1], RIVER[i + 1][1], u));
  V a = norm(v3(RIVER[i + 1][0] - RIVER[h][0], 0, RIVER[i + 1][1] - RIVER[h][1])),
    b = norm(v3(RIVER[k][0] - RIVER[i][0], 0, RIVER[k][1] - RIVER[i][1])), way = norm(mix(a, b, u));
  p = add(p, mul(v3(-way.z, 0, way.x), side));
  p.y = water_level(p.z);
  return p;
}

// ---- the shape of the land ------------------------------------------------------------
static float ridged(float x, float y, int seed) { return 1 - fabsf(2 * noise(x, y, seed) - 1); }

// 0 in the two side valleys where the sun comes up and goes down, 1 away from them
static float east_wall(float x, float z) { // by the angle from the stone
  float a = atan2f(x, z + 420) * 57.29578f;
  // spurs end one behind the other
  a += 10 * (ridged(sqrtf(x * x + (z + 420) * (z + 420)) / 640, a / 40, 229) - .7f);
  return a < 58 ? lerp(.035f, 1, smooth(52, 14, a)) : lerp(.035f, 1, smooth(66, 118, a));
}

static float west_wall(float x, float z) { // a valley from (200, -940) towards 305 degrees
  float px = x - 200, pz = z + 940, t = -.819f * px + .574f * pz,
        q = fabsf(px * .574f + pz * .819f);
  float half = 62 + .16f * fmaxf(0, t - 650);
  return smooth(half, half * 1.7f + 30, q);
}

static float sides(float x, float z) { // what rises on both sides of the valley floor
  int west = x < 0;
  float a = fabsf(x), wall = west ? west_wall(x, z) : east_wall(x, z);
  float spur = ridged(z / 560 + .3f * noise(a / 260, z / 400, 216), west ? 2.3f : 7.7f, 201);
  float edge = 530 - 180 * spur, top = west ? 1300 : 1350;
  float high = 540 + 130 * noise(z / 620, west ? 1.5f : 5.5f, 202);
  if (west) // low where the evening sun must look in
    high *= lerp(1, .29f, smooth(-1500, -900, z) * smooth(1100, 250, z));
  high *= lerp(.35f, 1, smooth(-3800, -1200, z));
  float u = clamp((a - edge) / (top - edge), 0, 1.6f), y;
  y = u < 1 ? high * (u * u * (1.9f - .9f * u) * .75f + .25f * u) : high * (1 - .35f * (u - 1));
  y *= .62f + .50f * spur + .20f * noise(x / 330, z / 330, 203);
  // brooks have cut it, straight down the slope, and the crest is no even line
  float cut = ridged(z / 175 + .5f * noise(a / 230, z / 300, 204), a / 1100, 230),
        side = smooth(.03f, .35f, u);
  y -= side * (1 - cut) * (30 + .17f * y);
  y += side * .20f * y * (ridged(z / 390 + 3.1f, a / 700, 231) - .45f) +
       smooth(200, 420, y) * 46 * (noise(x / 70, z / 70, 232) - .5f);
  // the bluff of the windmills in the west, and the banks that carry the ends of the viaduct
  float bluff = west ? (58 * smooth(366, 440, a) + 26 * smooth(440, 545, a)) *
                           smooth(-190, -300, z) * lerp(.62f, 1, smooth(-960, -800, z)) *
                           smooth(-1180, -1060, z)
                     : 46 * smooth(392, 500, a) * smooth(-1050, -900, z) * smooth(-480, -620, z);
  y = fmaxf(y, bluff);
  float open = west ? 26 * smooth(700, 1600, a) : 3 + 22 * smooth(900, 2600, a);
  open += smooth(1500, 5000, a) * (18 * noise(x / 700, z / 700, 205));
  return lerp(fminf(open, y), y, wall) * smooth(330, 430, a);
}

// A summit of four faces that meet in sharp ridges. Each face looks towards an angle (degrees from
// north, clockwise) and falls by its own steepness. Between ribs run gullies, straight down.
typedef struct {
  float x, z, high, wide, curve; // curve: above 1 steep at the top and long at the foot
  float face[4], steep[4];
  float blunt; // metres round the top that are cut off
  int ice;     // the face that is one long slope of ice; -1: none
  int seed;
} Summit;

static const Summit SUMMITS[4] = {
    {-1150, 5200, 2690, 2500, 1.46f, {118, 214, 305, 28}, {1.52f, 1.02f, .95f, 1.45f}, 0, -1, 11},
    {1010, 5520, 2430, 2600, 1.12f, {128, 208, 320, 50}, {1.12f, 1.02f, 1, 1.05f}, 420, 1, 23},
    {690, 5480, 2010, 2100, 1.10f, {150, 246, 320, 50}, {1.05f, 1.30f, 1, 1.05f}, 160, -1, 31},
    {1690, 5330, 1890, 2000, 1.05f, {118, 214, 320, 45}, {1.35f, .95f, 1, 1.05f}, 260, -1, 37},
};

// height; 0 on a rib .. 1 deep between two; the pass with the glacier
typedef struct { float y, gully; int notch; } Slope;

static Slope summit(int i, float x, float z) {
  const Summit m = SUMMITS[i];
  Slope out = {0, 0, 0};
  float dx = x - m.x, dz = z - m.z;
  if (dx * dx + dz * dz > m.wide * m.wide * 1.7f)
    return out;
  dx += 150 * (noise(z / 420, x / 900, m.seed) - .5f) +
        46 * (noise(z / 120, x / 160, m.seed + 1) - .5f);
  dz += 130 * (noise(x / 420, z / 900, m.seed + 2) - .5f);
  float fall = -1e9f, beside = 0;
  int face = 0;
  for (int k = 0; k < 4; k++) {
    float a = m.face[k] * .01745329f, sn = sinf(a), cs = cosf(a),
          d = (dx * sn + dz * cs) * m.steep[k];
    if (d > fall)
      fall = d, beside = dx * cs - dz * sn, face = k;
  }
  if (m.blunt > 0)
    fall = sqrtf(fall * fall + m.blunt * m.blunt * .5f) - m.blunt * .42f;
  // ribs and gullies: narrow above, joining to few broad ones below
  float r = fmaxf(fall, 0), low = smooth(200, 1300, r);
  float fine = ridged(beside / 118 + .25f * noise(r / 210, face, m.seed + 5), r / 1500 + face * 7,
            m.seed + 3),
        broad = ridged(beside / 330, r / 2400 + face * 5, m.seed + 4);
  float rib = lerp(fine, .35f * fine + .65f * broad, low);
  float ice = face == m.ice
                  ? smooth(620, 380, fabsf(beside - 60 + 180 * (noise(r / 330, 4, m.seed) - .5f))) *
                        smooth(1500, 1000, r)
                  : 0;
  rib = lerp(rib, .12f, .9f * ice);
  float deep = smooth(60, 420, r) * smooth(m.wide, m.wide * .55f, r);
  fall += lerp(1 - rib, .30f, ice) * lerp(70, 210, low) * deep;
  // big steps: a cliff, a ledge
  float step = fall / 340 + 2.6f * noise(beside / 420, face * 3.f, m.seed + 6) + .5f * rib,
        k = step - floorf(step);
  fall += 340 * (smooth(.18f, .62f, k) - k) * (m.blunt > 0 ? .24f : .34f) * smooth(150, 500, fall);
  out.y = m.high * powf(clamp(1 - fall / m.wide, 0, 1), m.curve);
  out.gully = 1 - rib;
  return out;
}

static Slope mountains(float x, float z) {
  Slope best = {0, 0, 0};
  if (z < 2700)
    return best;
  for (int i = 0; i < 4; i++) {
    Slope m = summit(i, x, z);
    if (m.y > best.y)
      best = m;
  }
  float saddle =
      740 * smooth(3300, 5300, z) * smooth(7600, 5700, z) * (1 - .25f * smooth(240, 0, fabsf(x)));
  if (saddle > best.y)
    best.y = saddle, best.gully = .8f, best.notch = 1;
  // lesser ranges on both sides
  float a = fabsf(x), out = smooth(3500, 6300, z) * smooth(1900, 3700, a);
  if (out > 0) {
    float crest = ridged(x / 1250 + .4f * noise(z / 700, 1, 217), z / 2100, 206),
          rib = ridged(x / 260, z / 700, 207);
    float y = out * (420 + 820 * crest * crest + 230 * rib * crest);
    if (y > best.y)
      best.y = y, best.gully = 1 - rib, best.notch = 0;
  }
  return best;
}

float gully_at(float x, float z) { return mountains(x, z).gully; }
int glacier_at(float x, float z) { return mountains(x, z).notch; }

float tree_line(float x, float z) {
  float y = 330 + 150 * noise(x / 270, z / 270, 235) + 70 * noise(x / 75, z / 75, 236);
  return z > 2700 ? y - 60 + 150 * gully_at(x, z) : y;
}

// The castle's rock: a crag polished by the ice. Cliffs of leaning columns in the south and west,
// broken by ledges and notches, and a long tail to the north-east on which the way goes up.
#define TAIL .87f // radians from north

static float tail_side(float a) { return smooth(1.0f, .15f, fabsf(a - TAIL)); }

static float columns(float a, float down) {
  return a * 16 + 1.3f * noise(a * 3 + 9, 0, 212) + .8f * down;
}

// a block beside it
static float crag(float x, float z, float px, float pz, float high, float wide) {
  float dx = x - px, dz = z - pz, out = -1e9f;
  if (dx * dx + dz * dz > 9 * wide * wide)
    return -100;
  int own = (int)px;
  for (int k = 0; k < 5; k++) { // five faces, no two alike
    float a = (k + .7f * rnd(own, k, 218)) * 1.2566f;
    out = fmaxf(out, (dx * sinf(a) + dz * cosf(a)) / (.75f + .5f * rnd(own, k, 219)));
  }
  float lean = 6.2831853f * rnd(own, 9, 218),
        top = high - .55f * (dx * sinf(lean) + dz * cosf(lean));
  top -= 9 * smooth(.2f, .5f, rnd(floori(dx / 7 + dz / 11), own, 227)); // split from above
  float foot = (wide - out) * (3.4f + 1.4f * rnd(floori(atan2f(dx, dz) * 3), own, 228));
  return fminf(top, foot);
}

float rock_outline(float x, float z) { // 0 on the top, 1 at the foot
  float top = sqrtf(x * x / (62 * 62.f) + z * z / (44 * 44.f));
  if (top <= 1)
    return 0;
  float a = atan2f(x, z), tail = tail_side(a), r = sqrtf(x * x + z * z), edge = r / top;
  // some of the level ground's rim runs out into noses, elsewhere notches come close to it
  float nose = 13 * smooth(.45f, .85f, noise(a * 2.6f + 7, 0, 219)) * (1 - tail);
  float foot = r / sqrtf(x * x / (118 * 118.f) + z * z / (93 * 93.f));
  float down = clamp((r - edge) / (foot - edge), 0, 1), turn = columns(a, down),
        pillar = floorf(turn);
  float in = fabsf(turn - pillar - .5f) * 2;
  float out = 11 * (rnd((int)pillar, 3, 213) - .5f) - 6 * smooth(.6f, 1, in) +
              16 * (noise(a * 2.2f + 5, 0, 214) - .5f);
  foot += (out - 9) * (1 - tail) + tail * 118;
  edge += nose + fmaxf(0, 3 * (rnd((int)pillar, 6, 213) - .35f)) * (1 - tail);
  return clamp((r - edge) / (foot - edge), 0, 1);
}

static float rock(float x, float z) { // far below the ground off it
  if (x < -150 || z < -125 || x > 260 || z > 240)
    return -100;
  float s = rock_outline(x, z), y = -100;
  if (s < 1) {
    // three terraces: the west one highest
    float level = ROCK_TOP + 2 * smooth(-46, -50, x) - 3.2f * smooth(45, 49, x + .3f * z);
    float a = atan2f(x, z), tail = tail_side(a);
    float n = noise(a * 1.9f + 3, 1, 215), m = noise(a * 2.7f + 8, 2, 215),
          own = rnd((int)floorf(columns(a, s)), 5, 215);
    float first = .20f + .34f * n, second = .16f + .34f * m, l1 = .02f + .05f * own,
          l2 = .20f + .22f * m + .06f * own, l3 = .46f + .16f * n - .06f * own;
    float steps = first * smooth(l1, l1 + .08f, s) + second * smooth(l2, l2 + .08f, s) +
                  (.88f - first - second) * smooth(l3, l3 + .10f, s) + .12f * smooth(.55f, 1, s);
    // the tail: a step, then a ramp
    float slow = .35f * smooth(0, .16f, s) + .65f * smooth(.10f, 1, s);
    y = level * (1 - lerp(steps, slow, tail));
    if (s > 0)
      y += (noise(x / 9, z / 9, 226) - .5f) * 5 * smooth(0, .1f, s) * smooth(1, .8f, s) *
           (1 - .6f * tail);
  }
  y = fmaxf(y, crag(x, z, -62, -45, 60, 19)); // teeth that the ice has left standing
  y = fmaxf(y, crag(x, z, -88, 9, 47, 18));
  y = fmaxf(y, crag(x, z, 17, -62, 41, 17));
  y = fmaxf(y, crag(x, z, -31, 60, 50, 17));
  y = fmaxf(y, crag(x, z, 84, -31, 33, 16));
  return y;
}

float ground_at(float x, float z) {
  float r2 = x * x + (z + 420) * (z + 420);
  float floor = 1.9f + 1.5f * (noise(x / 95, z / 95, 212) - .5f) + .0005f * fmaxf(z, 0);
  if (r2 < 46 * 46)
    floor = lerp(3, floor, smooth(9, 45, sqrtf(r2)));
  if (r2 > 6 * 6 && r2 < 240 * 240 && z < -290) // low waves that the ice and the wind have left
    floor += .55f * (noise(x / 15 + .4f * noise(z / 9, 1, 234), z / 7, 233) - .5f) *
             smooth(6, 15, sqrtf(r2)) * smooth(240, 120, sqrtf(r2)) *
             smooth(3, 9, fabsf(x) + .02f * r2);
  float y = floor;
  if (fabsf(x) > 330)
    y += sides(x, z);
  if (z > 2700)
    y = fmaxf(y, mountains(x, z).y + floor);
  if (fabsf(x) < 340 && z < 3750) {
    float off = river_at(x, z), bed = water_level(z) - 2;
    if (off < 27)
      // it comes from under the scree
      y = lerp(y, lerp(bed, y, smooth(10, 27, off)), smooth(3260, 3020, z));
  }
  return fmaxf(y, rock(x, z));
}

V ground_up(float x, float z) {
  const float e = 2;
  return norm(v3(ground_at(x - e, z) - ground_at(x + e, z), 2 * e,
                 ground_at(x, z - e) - ground_at(x, z + e)));
}

// ---- places ---------------------------------------------------------------------------
int in_old_town(float x, float z) {
  if (x < -182 || x > 262 || z > 165)
    return 0;
  float bend = x < -60 ? lerp(-150, -262, (x + 165) / 105) // the river's middle line in the south
               : x < 80 ? lerp(-262, -285, (x + 60) / 140)
               : x < 200 ? lerp(-285, -330, (x - 80) / 120) : lerp(-330, -400, (x - 200) / 62);
  if (z < fmaxf(bend + 26, -262))
    return 0;
  float cx = x - 150, cz = z - 60; // the wall goes round in the north-east
  return !(cx > 0 && cz > 0 && cx * cx + cz * cz * 1.1f > 112 * 112);
}

// ---- the wood -------------------------------------------------------------------------
// the wood of 12.5 to 86, and what is left of it
static float first_wood(float x, float z, float r, float T) {
  float grown;
  if (r < 22)
    grown = smooth(0, .8f, T - 12.5f - 2.5f * r / 22);
  else { // a ring a beat: 45 m, 79, 138, 241, 421, 737, 1290, 2257
    float ring = log2f(r / 25.7f) / log2f(1.75f), k = floorf(ring);
    grown = smooth(0, .55f, T - 15 - BEAT * (k + .45f * (ring - k)));
  }
  if (grown <= 0)
    return 0;
  if (T > 23.7f && r < 60) // the clearing round the stone
    grown *= smooth(34 * smooth(23.7f, 24.6f, T), 34 * smooth(23.7f, 24.6f, T) + 4, r);
  float y = ground_at(x, z);
  if (y > 300)
    grown *= smooth(30, -30, y - tree_line(x, z));
  if (T > 32.4f)
    grown *= fields_leave(x, z);
  if (T > 37.4f && y > 9 && x * x + z * z < 125 * 125) // the castle's rock
    grown *= 1 - smooth(37.5f, 39, T + noise(x / 20, z / 20, 223) - .5f);
  if (T > 55) { // the river lies open before the sails, and nothing stands in the camera's way
    static const float WAY[9][2] = {{277, -13}, {306, -125}, {317, -243}, {314, -358}, {300, -470},
        {278, -606}, {249, -751}, {212, -867}, {164, -932}};
    float near = 1e9f;
    for (int i = 0; i < 9; i++) {
      float dx = x - WAY[i][0], dz = z - WAY[i][1];
      near = fminf(near, dx * dx + dz * dz);
    }
    if (near < 145 * 145 || (x > 120 && x < 340 && z < -230 && z > -900))
      grown *= 1 - smooth(55, 57, T);
  }
  // the last of it goes from the floor before the chimneys and the city, and thins above
  if (T > 60) {
    float low = smooth(75, 35, y);
    grown *= 1 - low * smooth(0, 1.2f, T - 66 - 14 * noise(x / 120, z / 120, 224));
    if (noise(x / 60, z / 60, 225) < .55f * smooth(62, 86, T))
      grown *= 1 - smooth(62, 86, T);
  }
  return clamp(grown, 0, 1);
}

float wood_at(float x, float z) {
  float T = now.T;
  if (T < 12.5f || T > 117.5f || z > now.ice_front)
    return 0;
  float r = sqrtf(x * x + (z + 420) * (z + 420));
  if (T > 107) { // it comes back, first where the ground is wet, over street and meadow alike
    float y = ground_at(x, z), patch = noise(x / 46, z / 46, 222);
    float born = 107.5f + 3.2f * patch + 1.6f * smooth(0, 900, r);
    return y > 400 || patch > .74f ? 0
                                   : .72f * smooth(born, born + 1.4f, T) *
                                         (1 - smooth(114.4f, 117.4f, T)) * smooth(8, 13, r);
  }
  return first_wood(x, z, r, T);
}

// for the colour of the floor: what is left of the first wood goes in patches, 107 to 110
int wood_on_ground(float x, float z) {
  float T = now.T;
  if (wood_at(x, z) > .3f)
    return 1;
  if (T <= 107 || T > 110)
    return 0;
  return .7f * noise(x / 46, z / 46, 226) + .3f * noise(x / 12, z / 12, 227) >
             smooth(106.6f, 110, T) &&
         first_wood(x, z, sqrtf(x * x + (z + 420) * (z + 420)), 107) > .3f;
}
