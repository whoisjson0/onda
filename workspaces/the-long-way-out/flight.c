// flight.c: the flight as numbers, see flight.h. The rocket's way, the sun, the turns of the craft,
// the ways past the planets and the camera are worked out once, in steps of 1/96 s, and from then
// on only looked up. So nothing depends on which picture is drawn first.
#include "flight.h"
#include "keys.h"

enum { A_SECOND = 96, STEPS = ((int)T_END + 2) * A_SECOND };
#define STEP (1. / A_SECOND)
#define RAD .017453292519943295 // of a degree

Flight fly;

typedef struct { V o, F, R, U; float view; } View; // place, forward, right, up, angle in degrees
static Flight flights[STEPS];
static View views[STEPS]; // without the trembling
static V worlds[N_WORLDS][STEPS], poles[N_WORLDS];
static V nebula[STEPS];
static V lag[STEPS]; // of the camera, see note_lag()
static V outwards, sideways, upwards; // the axes of space_dir()

// ---- exact numbers --------------------------------------------------------------
// The tables are made in double and kept as float. These are add, mul, cross ... for double.
typedef struct { double x, y, z; } D;
typedef struct { D X, Y, Z; } Axes;

static D dmul(D a, double k) { return (D){a.x * k, a.y * k, a.z * k}; }
static D dmad(D a, D b, double k) { return (D){a.x + b.x * k, a.y + b.y * k, a.z + b.z * k}; }
static D dsub(D a, D b) { return dmad(a, b, -1); }
static double ddot(D a, D b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static D dcross(D a, D b) {
  return (D){a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}
static double dlen(D a) { return sqrt(ddot(a, a)); }
static D dnorm(D a) { return dmul(a, 1 / dlen(a)); }
static V to_float(D a) { return v3(a.x, a.y, a.z); }
static double limit(double x, double a, double b) { return fmin(fmax(x, a), b); }

static double table_at(const double *table, double T) {
  double at = limit(T * A_SECOND, 0, STEPS - 1);
  int i = fmin(at, STEPS - 2);
  return table[i] + (table[i + 1] - table[i]) * (at - i);
}

// ---- turns ----------------------------------------------------------------------
typedef struct { double v[4]; } Turn; // a quaternion

// The turn that takes the world's x, y and z to these three, a set with cross(X, Y) = Z.
static Turn turn_to(Axes a) {
  const double m[3][3] = {{a.X.x, a.Y.x, a.Z.x}, {a.X.y, a.Y.y, a.Z.y}, {a.X.z, a.Y.z, a.Z.z}};
  double sum = m[0][0] + m[1][1] + m[2][2], s;
  Turn q;
  if (sum > 0) {
    s = 2 * sqrt(1 + sum);
    q = (Turn){{s / 4, (m[2][1] - m[1][2]) / s, (m[0][2] - m[2][0]) / s, (m[1][0] - m[0][1]) / s}};
  } else {
    int i = m[0][0] >= m[1][1] && m[0][0] >= m[2][2] ? 0 : m[1][1] >= m[2][2] ? 1 : 2;
    int j = (i + 1) % 3, k = (i + 2) % 3;
    s = 2 * sqrt(1 + m[i][i] - m[j][j] - m[k][k]);
    q.v[0] = (m[k][j] - m[j][k]) / s;
    q.v[1 + i] = s / 4;
    q.v[1 + j] = (m[j][i] + m[i][j]) / s;
    q.v[1 + k] = (m[k][i] + m[i][k]) / s;
  }
  return q;
}

static Axes turned_axes(Turn q) {
  double w = q.v[0], x = q.v[1], y = q.v[2], z = q.v[3];
  return (Axes){{1 - 2 * (y * y + z * z), 2 * (x * y + w * z), 2 * (x * z - w * y)},
                {2 * (x * y - w * z), 1 - 2 * (x * x + z * z), 2 * (y * z + w * x)},
                {2 * (x * z + w * y), 2 * (y * z - w * x), 1 - 2 * (x * x + y * y)}};
}

// From a to b on the arc between them, u: 0..1. Both are n numbers whose squares add up to 1.
static void on_arc(const double *a, const double *b, int n, double u, double *to) {
  double near = 0, p = 1 - u, q = u, sum = 0;
  for (int i = 0; i < n; i++)
    near += a[i] * b[i];
  if (near < .9995) { // else it is as good as straight
    double angle = acos(near);
    p = sin(p * angle), q = sin(q * angle);
  }
  for (int i = 0; i < n; i++) {
    to[i] = p * a[i] + q * b[i];
    sum += to[i] * to[i];
  }
  for (int i = 0; i < n; i++)
    to[i] /= sqrt(sum);
}

static D between_places(D a, D b, double u) {
  double p[3] = {a.x, a.y, a.z}, q[3] = {b.x, b.y, b.z}, r[3];
  on_arc(p, q, 3, u, r);
  return (D){r[0], r[1], r[2]};
}

static Axes between_turns(Turn a, Turn b, double u) {
  Turn r;
  on_arc(a.v, b.v, 4, u, r.v);
  return turned_axes(r);
}

static Turn other_way_round(Turn q) { // the same turn at its end, but reached from the other side
  return (Turn){{-q.v[0], -q.v[1], -q.v[2], -q.v[3]}};
}

static double soft_ends(double T, double from, double to) { // 0..1; its speed has soft ends as well
  double u = limit((T - from) / (to - from), 0, 1);
  return u * u * u * (u * (6 * u - 15) + 10);
}

// ---- from knot to knot ----------------------------------------------------------
// u: 0..1 on the way from a to b, which lie h apart and have slopes of their own.
static double bent(double a, double slope_a, double b, double slope_b, double h, double u) {
  double v = 1 - u;
  return v * v * ((1 + 2 * u) * a + u * h * slope_a) + u * u * ((3 - 2 * u) * b - v * h * slope_b);
}

static double slope(const Knot *k, int n, int i) { // from knot i to the next; past an end: 0
  return i < 0 || i > n - 2 ? 0 : (k[i + 1].v - k[i].v) / (k[i + 1].T - k[i].T);
}

// A line through all knots that never swings past one; level before the first and after the last.
static double through(const Knot *k, int n, double T) {
  int i = 0;
  while (i < n - 2 && T >= k[i + 1].T)
    i++;
  double here = slope(k, n, i), beside[2] = {i ? slope(k, n, i - 1) : here,
                                             i < n - 2 ? slope(k, n, i + 1) : here};
  for (int j = 0; j < 2; j++)
    beside[j] = here * beside[j] > 0 ? 2 * here * beside[j] / (here + beside[j]) : 0;
  double h = k[i + 1].T - k[i].T;
  return bent(k[i].v, beside[0], k[i + 1].v, beside[1], h, limit((T - k[i].T) / h, 0, 1));
}
#define THROUGH(knots, T) through(knots, COUNT(knots), T)

// Each number becomes the soft average of those up to `reach` steps before and after it, so that
// neither speed nor its change ever jumps. The first and the last count for all beyond them.
static void soften(double *a, double seconds, int reach) {
  enum { MOST = 150 };
  static double was[STEPS + 2 * MOST];
  double share[MOST + 1], sum = 0;
  for (int k = 0; k <= reach; k++) {
    share[k] = exp(-.5 * (k * STEP / seconds) * (k * STEP / seconds));
    sum += k ? 2 * share[k] : 1;
  }
  for (int i = -reach; i < STEPS + reach; i++)
    was[i + reach] = a[i < 0 ? 0 : i < STEPS ? i : STEPS - 1];
  for (int i = 0; i < STEPS; i++)
    a[i] = was[i + reach] / sum;
  for (int k = 1; k <= reach; k++)
    for (int i = 0; i < STEPS; i++)
      a[i] += (was[i + reach - k] + was[i + reach + k]) * (share[k] / sum);
}

// ---- the rocket's way -----------------------------------------------------------
#define DECK 6.     // metres from the sea to its foot on the pad
#define STEADY 14.  // until then it rises under a steady push, after that by `growth`
#define PUSH 3.55   // metres in the first second
#define LEAVES 52.4 // from then on the craft flies straight on, off the round Earth
#define AWAY_LEAN 60.

static const Knot growth[] = { // the share of its height that it gains in a second
    {14, .2222}, {16, .275}, {18, .335}, {20, .355},   {22, .345},   {24, .31},
    {26, .25},   {28, .195}, {30, .15},  {32.5, .115}, {35, .095},   {40, .085},
    {45, .07},   {48, .045}, {50, .02},  {51.5, .008}, {52.4, .006}, {60, .006}};
static const Knot along_ground[] = { // metres in a second, for each metre of height
    {0, 0},     {14, 0},    {17, .012},  {20, .05},  {24, .13},  {28, .20},    {32, .245},
    {35, .28},  {40, .335}, {45, .315},  {48, .285}, {50, .27},  {52.4, .264}, {60, .264}};
static const Knot leaning[] = { // degrees from straight up
    {0, 0},   {14, 0},  {17, 2},  {20, 8},  {24, 23}, {28, 40},        {32, 51},
    {36, 58}, {40, 63}, {45, 68}, {50, 66}, {54, AWAY_LEAN}, {60, AWAY_LEAN}};
#define GAINED .4 // Earth radii a second that the probe's own motor adds
// The sun's way over the sky, in degrees: 0 is ahead on the horizon, 90 the highest place.
static const Knot sun_way[] = {{0, 3.7},  {38, 3.7},  {44, 16},  {48, 42},     {52, 78},
                               {56, 118}, {60, 152},  {63, 171}, {160, 172.3}, {180, 172.568}};
#define SUN_NORTH 25.8 // degrees that this way lies north of the flight

static const D UP = {0, 1, 0};
static D ahead, south, away; // level, along the flight; the south side; the way out from the Earth
static struct {              // what is not needed any more once the tables are made
  double high[STEPS], down[STEPS]; // metres above the pad and along the ground
  double lean[STEPS], sun[STEPS];  // radians
  // the camera's numbers: on way A; and on way B its place and its look
  double a[13][STEPS], at[3][STEPS], look[4][STEPS];
  double nebula[3][STEPS]; // to the right, up, and the logarithm of what is still to go
} draft;

static D tilted(double lean) { return dmad(dmul(UP, cos(lean)), ahead, sin(lean)); }
static D sun_at(double way) {
  D v = dmad(dmul(ahead, cos(way)), UP, sin(way));
  return dmad(dmul(v, cos(SUN_NORTH * RAD)), south, -sin(SUN_NORTH * RAD));
}

static void rise(void) {
  double log_high = log(PUSH * (STEADY - T_LIFT) * (STEADY - T_LIFT)), down = 0;
  for (int i = 0; i < STEPS; i++) {
    double T = i * STEP, since = fmax(0, T - T_LIFT);
    if (T > STEADY)
      log_high += THROUGH(growth, T) * STEP;
    draft.high[i] = T > STEADY ? exp(log_high) : PUSH * since * since;
    down += T > LEAVES ? 0 : THROUGH(along_ground, T) * draft.high[i] * STEP;
    draft.down[i] = down;
    draft.lean[i] = THROUGH(leaning, T) * RAD;
    draft.sun[i] = THROUGH(sun_way, T) * RAD;
  }
  soften(draft.sun, .6, 150);
}

// Metres flown by the push of the probe's motor. While it burns, the speed grows with the square of
// the time: the lighter the motor gets, the harder it pushes. After that nothing changes the speed.
static double pushed_out(double T) {
  double burn = T_BURNT - T_KICK, u = limit((T - T_KICK) / burn, 0, 1);
  return GAINED * EARTH_RADIUS * (burn * u * u * u / 3 + fmax(T - T_BURNT, 0));
}

// ---- how the craft stands -------------------------------------------------------
static Axes on_rocket(double T) {
  double lean = table_at(draft.lean, T);
  D Y = tilted(lean);
  return (Axes){south, Y, dcross(Y, south)};
}

static Axes in_space(void) { // the dish looks back home, the record away from the sun
  D sun = sun_at(table_at(draft.sun, 100)), Y = dmul(away, -1);
  D p = dnorm(dmad(sun, Y, -ddot(sun, Y))), q = dcross(Y, p);
  return (Axes){dnorm(dmad(dmul(p, -.633), q, -.774)), Y, dnorm(dmad(dmul(p, .774), q, -.633))};
}

// As numbers X, Y and Z are a mirrored set, since Z = cross(Y, X): no turn leads there from the
// world's x, y and z. With Z pointing the other way there is one.
static Turn turn_of_craft(Axes a) {
  a.Z = dmul(a.Z, -1);
  return turn_to(a);
}

static Axes craft_axes(double T) {
  if (T <= T_TURN)
    return on_rocket(T);
  if (T >= T_TURNED)
    return in_space();
  // Half a turn, equally long both ways round: the dish goes over the north side.
  Turn from = turn_of_craft(on_rocket(T)), to = turn_of_craft(in_space());
  if (ddot(between_turns(from, to, .5).Y, south) > 0)
    to = other_way_round(to);
  Axes a = between_turns(from, to, soft_ends(T, T_TURN, T_TURNED));
  a.Z = dmul(a.Z, -1);
  return a;
}

// ---- past the planets -----------------------------------------------------------
// Lengths are radii of the planet, places are seen from its middle. Each planet is passed on a
// hyperbola, as fast or slow as gravity makes it there: nothing ever brakes before a planet. Only
// how fast the clock runs is ours, by the speed at the closest place.
static const struct {
  double in[2], out[2]; // yaw and pitch of our way, long before it and long after it
  double closest;       // radii from its middle
  double speed;         // radii a second there
  double when;          // seconds of the film; at Saturn those when we cross its rings
} planet[N_WORLDS] = {
    //                 in         out     closest speed  when
    [W_JUPITER] = {{-36, 27},  {-17, 6},   1.85,   .55, T_KING},
    [W_SATURN]  = {{  8, 27},  {-66, 4},    1.5,   .35, T_PLANE},
    [W_URANUS]  = {{ -8, 22},  {8, 11},    1.42,   1.2, T_URANUS},
    [W_NEPTUNE] = {{  3, 26},  {-3, -26},   1.9,  1.78, T_NEPTUNE}};

// A moon flies along with us for a while, so it passes slowly, straight and evenly.
static const struct {
  double way[2];   // yaw and pitch of our way past it
  double off;      // its own radii from its middle at the closest place ...
  double side, up; // ... which lies there from us: so much beside our way, so much above it
  double speed;    // its own radii a second
  double when;     // seconds of the film
} moon[N_WORLDS] = {
    //               way         off side  up speed when
    [W_IO]     = {{-15, 17.5},  2.6,  -1, -.5,  2.2, T_IO},
    [W_TRITON] = {{  8, 17},   1.14, .15,  -1,  .95, T_TRITON}};
#define IO_SIZE (1821 / 71492.) // radii of its planet
#define TRITON_SIZE (1353 / 24622.)

typedef struct {
  D in, out;     // the directions of flight long before and long after the planet
  double e, a;   // the hyperbola's eccentricity and half axis
  D near, along; // from the middle to the closest place, and the way we fly there
  double motion; // how fast the clock of Kepler's equation runs
  double when;   // seconds of the film at the closest place
} Pass;
static Pass pass[N_WORLDS];
static D OUT, SIDE, HIGH; // the axes of space_dir()

static D direction(double yaw, double pitch) {
  D level = dmad(dmul(OUT, cos(yaw * RAD)), SIDE, sin(yaw * RAD));
  return dmad(dmul(level, cos(pitch * RAD)), HIGH, sin(pitch * RAD));
}

static Pass pass_by(Which w) {
  Pass p = {.in = direction(planet[w].in[0], planet[w].in[1]),
            .out = direction(planet[w].out[0], planet[w].out[1]),
            .when = planet[w].when};
  p.e = 1 / sin(.5 * acos(ddot(p.in, p.out)));
  p.a = planet[w].closest / (p.e - 1);
  p.near = dnorm(dsub(p.in, p.out)), p.along = dnorm(dmad(p.in, p.out, 1));
  p.motion = planet[w].speed / p.a * sqrt((p.e - 1) / (p.e + 1));
  return p;
}

static D place_on(const Pass *p, double T) { // Kepler's equation, solved by Newton's way
  double M = p->motion * (T - p->when), H = asinh(M / p->e);
  for (int i = 0; i < 12; i++)
    H -= (p->e * sinh(H) - H - M) / (p->e * cosh(H) - 1);
  return dmad(dmul(p->near, p->a * (p->e - cosh(H))), p->along,
              p->a * sqrt(p->e * p->e - 1) * sinh(H));
}

// So many seconds before the closest place it is `radius` from the middle.
static double seconds_before(const Pass *p, double radius) {
  double H = acosh((radius / p->a + 1) / p->e);
  return (p->e * sinh(H) - H) / p->motion;
}

// The rings are crossed at the place `at`, so their axis stands square to it. It leans by .2
// towards the sun, for we come out on their lit side; of the two that do, the higher one.
static D axis_of_rings(D at) {
  D from = dnorm(at), x = dnorm(dcross(from, OUT)), y = dcross(from, x), best = x;
  double most = -1;
  for (int i = 0; i <= 7200; i++) {
    D n = dmad(dmul(x, cos(i * RAD / 20)), y, sin(i * RAD / 20));
    if (fabs(ddot(n, OUT) + .2) < 2e-3 && ddot(n, HIGH) > most)
      best = n, most = ddot(n, HIGH);
  }
  return best;
}

static void note_planet(Which w, Pass p) {
  pass[w] = p;
  for (int i = 0; i < STEPS; i++)
    worlds[w][i] = to_float(dmul(place_on(&p, i * STEP), -1));
}

static void note_moon(Which w) {
  double size = world_size(w), off = moon[w].off * size, speed = moon[w].speed * size;
  D way = direction(moon[w].way[0], moon[w].way[1]), aside = dnorm(dcross(HIGH, way));
  D to = dnorm(dmad(dmul(aside, moon[w].side), dcross(way, aside), moon[w].up));
  for (int i = 0; i < STEPS; i++)
    worlds[w][i] = to_float(dmad(dmul(to, off), way, -speed * (i * STEP - moon[w].when)));
}

static void fly_past_all(void) {
  Pass saturn = pass_by(W_SATURN);
  saturn.when += seconds_before(&saturn, 2.5); // there we cross the rings, just outside of them
  D rings = axis_of_rings(place_on(&saturn, T_PLANE));
  note_planet(W_JUPITER, pass_by(W_JUPITER));
  note_planet(W_SATURN, saturn);
  note_planet(W_URANUS, pass_by(W_URANUS));
  note_planet(W_NEPTUNE, pass_by(W_NEPTUNE));
  note_moon(W_IO);
  note_moon(W_TRITON);

  poles[W_JUPITER] = to_float(dnorm(dmad(dmul(HIGH, .97), SIDE, .2)));
  poles[W_IO] = to_float(HIGH);
  poles[W_SATURN] = to_float(rings);
  poles[W_URANUS] = to_float(dmul(direction(-12, 28), -1)); // it and its rings face us
  poles[W_NEPTUNE] = to_float(dnorm(dmad(dmad(HIGH, SIDE, .5), OUT, -.2)));
  poles[W_TRITON] = to_float(dnorm(dmad(HIGH, OUT, .4)));
}

// ---- the way through space ------------------------------------------------------
// Metres a second, against the dust and the strokes of space. The motor throws us on, and so does
// every giant that we pass; then comes the rush to the nebula, and in it we only glide.
static const Knot space_speed[] = {
    {50, 0},       {52.4, 0},  {53.2, 40},    {54.8, 105},  {56, 110},  {78, 110},
    {83, 128},     {88, 128},  {93, 142},     {104, 142},   {107, 150}, {149, 150},
    {T_RUSH, 330}, {156, 900}, {158.6, 1150}, {160.4, 300}, {162, 0},   {T_END, 0}};

// The way we fly is what the world shows to which we come: against the change of its place. From
// world to world it bends softly. Behind Neptune it leads straight away from the sun, so that in
// the look back all the strokes of space run together there.
static D flying_past(Which w, double T) {
  return dnorm(dsub(place_on(&pass[w], T + STEP), place_on(&pass[w], T - STEP)));
}

static D bent_to(D a, D b, double u) { return dnorm(dmad(dmul(a, 1 - u), b, u)); }

static D flying_to(double T) {
  static const struct { double from, to; Which w; } next[] = {
      {57, 66, W_JUPITER}, {81.3, 84, W_SATURN}, {91.5, 94.5, W_URANUS}, {105.2, 107.5, W_NEPTUNE}};
  D way = away;
  for (int i = 0; i < COUNT(next) && T > next[i].from; i++)
    if (i == COUNT(next) - 1 || T < next[i + 1].to) // else nothing of it is left
      way = bent_to(way, flying_past(next[i].w, T), soft_ends(T, next[i].from, next[i].to));
  return bent_to(way, direction(0, 0), soft_ends(T, T_ECLIPSE, 132.5));
}

// ---- into the nebula ------------------------------------------------------------
// In heights of its great pillar, see nebula_place(). What is still to go counts to a point one
// height behind that pillar, by its logarithm: so we come nearer by an even share each second.
static const Knot nebula_right[] = {{149, .14}, {160, .16}, {165, .1}, {169, -.04}, {172, -.08},
                                    {175, -.03}, {177.5, 0}, {182, .01}, {198, .018}};
static const Knot nebula_up[] = {{149, -.4}, {160, -.4}, {165, -.32}, {170, -.18}, {175, -.11},
                                 {182, -.08}, {190, 0}, {198, .045}};
static const Knot nebula_to_go[] = {{149, 8.2}, {T_RUSH, 6.1}, {159.2, 1.28}, {160.4, 1},
                                    {162.5, .8}, {165, .58}, {167.5, .37}, {170, .17},
                                    {172.5, -.01}, {175, -.15}, {177.5, -.25}, {182, -.33},
                                    {190, -.46}, {198, -.56}};

static void note_nebula(void) {
  for (int i = 0; i < STEPS; i++) {
    draft.nebula[0][i] = THROUGH(nebula_right, i * STEP);
    draft.nebula[1][i] = THROUGH(nebula_up, i * STEP);
    draft.nebula[2][i] = THROUGH(nebula_to_go, i * STEP);
  }
  for (int c = 0; c < 3; c++)
    soften(draft.nebula[c], .3, 144);
  for (int i = 0; i < STEPS; i++)
    nebula[i] = v3(draft.nebula[0][i], draft.nebula[1][i], 1 - exp(draft.nebula[2][i]));
}

// ---- unrest ---------------------------------------------------------------------
// See the numbers in keys.h.

// A wave without a pattern, -1 to 1, that swings to a new place `rate` times a second. Those with
// other numbers come to rest at other moments.
static double wave(double T, double rate, int number) {
  return 2 * noise(T * rate + .37 * number, 0, 960 + number) - 1;
}

// How far the craft has turned out of its calm stand, round its own X, Z and Y, in radians.
static D sway_at(double T) {
  double loose = soft_ends(T, 52.3, 52.7), alone = soft_ends(T, T_FREE, 60); // the probe
  double restless = THROUGH(unrest, T) * soft_ends(T, T_LIFT, 7), by[3];
  double sway = restless * lerp(heavy_rocket.sway, light_probe.sway, loose);
  double rattle = restless * lerp(heavy_rocket.rattle, light_probe.rattle, loose);
  for (int k = 0; k < 3; k++)
    by[k] = sway * wave(T, .6, k) + rattle * wave(T, 7, 3 + k) +
            DRIFT * alone * wave(T, .13, 6 + k);
  for (int i = 0; i < COUNT(blow) && T > blow[i].T; i++) {
    double since = T - blow[i].T, swing = sin(360 * RAD * blow[i].rate * since);
    swing *= SWING * exp(-since / blow[i].fades);
    by[0] += blow[i].pitch * swing, by[1] += blow[i].yaw * swing, by[2] += blow[i].roll * swing;
  }
  return dmul((D){by[0], by[1], by[2]}, UNREST * RAD);
}

static D turned_by(D p, D axis) { // by as many radians as the axis is long
  double angle = dlen(axis);
  if (angle < 1e-9)
    return p;
  D n = dmul(axis, 1 / angle);
  return dmad(dmad(dmul(p, cos(angle)), dcross(n, p), sin(angle)), n,
              ddot(n, p) * (1 - cos(angle)));
}

static Axes swayed(Axes a, D axis) {
  return (Axes){turned_by(a.X, axis), turned_by(a.Y, axis), turned_by(a.Z, axis)};
}

// How far the camera has fallen back behind the craft, in shares of its distance. It follows like a
// weight on a spring, damped so much that it never swings past.
static void note_lag(void) {
  const double pull = 360 * RAD * .45; // .45 turns a second, if it did swing
  double back = 0, speed = 0;
  for (int i = 0; i < STEPS; i++) {
    double T = i * STEP, to = UNREST * FALLS_BACK * THROUGH(push, T);
    speed += (pull * pull * (to - back) - 2 * pull * speed) * STEP;
    back += speed * STEP;
    lag[i] = to_float(dmul(T < T_FREE ? on_rocket(T).Y : flying_to(T), -back));
  }
}

// ---- the flight, step by step ---------------------------------------------------
// Where the rocket's foot is over the pad's map, which lies flat and moves along below us. At
// LEAVES the craft flies off it: straight on, as fast as it is there, and pushed by its motor.
static D over_map(double T) {
  double at = fmin(T, LEAVES), high = DECK + table_at(draft.high, at);
  D over = dmad(dmul(ahead, table_at(draft.down, at)), UP, high);
  if (T <= LEAVES)
    return over;
  D speed = dmad(dmul(ahead, THROUGH(along_ground, LEAVES) * (high - DECK)), UP,
                 THROUGH(growth, LEAVES) * (high - DECK));
  return dmad(dmad(over, speed, T - LEAVES), away, pushed_out(T));
}

// The middle of the Earth, from the craft: straight below, and after LEAVES below the place where
// we left the map.
static D earth_at(double T) {
  D over = over_map(T), middle = dsub(dmul(ahead, table_at(draft.down, fmin(T, LEAVES))), over);
  middle.y = -over.y - PROBE_UP - EARTH_RADIUS;
  return middle;
}

static double height_at(double T) { // metres from the round sea up to the rocket's foot
  D middle = earth_at(T);
  return dlen((D){middle.x, middle.y + PROBE_UP, middle.z}) - EARTH_RADIUS;
}

static void note_flights(void) {
  double flown = 0;
  for (int i = 0; i < STEPS; i++) {
    double T = i * STEP, fast = THROUGH(space_speed, T);
    float high = height_at(T);
    Axes calm = craft_axes(T), steady = on_rocket(T);
    D by = sway_at(T), sway = dmad(dmad(dmul(calm.X, by.x), calm.Z, by.y), calm.Y, by.z);
    Axes craft = swayed(calm, sway);
    Axes rocket = swayed(steady, dmul(sway, 1 - soft_ends(T, T_FREE - .2, T_FREE + .3)));
    D drifting = dmul(flying_to(T), -fast);
    flown += fast * STEP;
    flights[i] = (Flight){.T = T,
                          .X = to_float(craft.X),
                          .Y = to_float(craft.Y),
                          .Z = to_float(craft.Z),
                          .up = to_float(rocket.Y),
                          .south = to_float(rocket.X),
                          .back = to_float(rocket.Z),
                          .steady_up = to_float(steady.Y),
                          .steady_south = to_float(steady.X),
                          .steady_back = to_float(steady.Z),
                          .unrest = UNREST * THROUGH(unrest, T),
                          .sun = to_float(sun_at(draft.sun[i])),
                          .high = high,
                          .rising = (height_at(T + STEP) - height_at(T - STEP)) / (2 * STEP),
                          .air = exp(-high / 8000),
                          .down = draft.down[i],
                          .heading = to_float(ahead),
                          .over = to_float(over_map(T)),
                          .middle = to_float(earth_at(T)),
                          .drifting = to_float(drifting),
                          .flown = flown};
  }
}

// ---- the camera -----------------------------------------------------------------
typedef struct { D o, F, R, U; double view; } Exact; // a View in double
typedef struct { double T, v[13]; } Key;
enum { HEIGHT = 12 }; // the last number of way A: metres over the sea, by their logarithm

static double key_slope(const Key *k, int n, int i, int c) { // of number c at key i
  double before = i ? (k[i].v[c] - k[i - 1].v[c]) / (k[i].T - k[i - 1].T) : 0;
  double after = i < n - 1 ? (k[i + 1].v[c] - k[i].v[c]) / (k[i + 1].T - k[i].T) : before;
  if (!i || i == n - 1)
    return after;
  double h0 = k[i].T - k[i - 1].T, h1 = k[i + 1].T - k[i].T;
  double slope = (before * h1 + after * h0) / (h0 + h1);
  // the height only rises from key to key; a steeper slope would let it sink first
  return c == HEIGHT ? fmin(slope, 3 * fmin(before, after)) : slope;
}

static void run_keys(const Key *k, int n, int numbers, double softness, double (*to)[STEPS]) {
  for (int c = 0; c < numbers; c++) {
    for (int i = 0, at = 0; i < STEPS; i++) {
      double T = limit(i * STEP, k[0].T, k[n - 1].T);
      while (at < n - 2 && T >= k[at + 1].T)
        at++;
      double h = k[at + 1].T - k[at].T;
      to[c][i] = bent(k[at].v[c], key_slope(k, n, at, c), k[at + 1].v[c],
                      key_slope(k, n, at + 1, c), h, (T - k[at].T) / h);
    }
    soften(to[c], softness, 144);
  }
}

// Way A runs by the logarithm of its distances, so that they grow evenly; way B through places.
static void read_keys(void) {
  Key a[COUNT(way_a)], place[COUNT(place_b)], look[COUNT(look_b)];
  for (int i = 0; i < COUNT(way_a); i++) {
    const KeyA *k = &way_a[i];
    double sea = DECK + table_at(draft.high, k->T) + PROBE_UP; // so far it lies below the craft
    double along = k->sea ? k->sea - sea : k->along;
    a[i] = (Key){k->T,
                 {along, log(k->out), k->round, k->at_along, k->at_out, k->at_round, k->up[0],
                  k->up[1], k->up[2], k->view, k->x, k->y, log(along + sea)}};
  }
  for (int i = 0; i < COUNT(place_b); i++) {
    const PlaceB *k = &place_b[i];
    Axes craft = craft_axes(k->T);
    D point = dmad(dmad(dmul(craft.X, k->to[0]), craft.Y, k->to[1]), craft.Z, k->to[2]);
    D at = dmad(point, direction(k->yaw, k->pitch), -k->far);
    place[i] = (Key){k->T, {at.x, at.y, at.z}};
  }
  for (int i = 0; i < COUNT(look_b); i++) {
    const LookB *k = &look_b[i];
    look[i] = (Key){k->T, {k->yaw, k->pitch, k->roll, k->view}};
  }
  run_keys(a, COUNT(way_a), 13, .2, draft.a);
  run_keys(place, COUNT(place_b), 3, .3, draft.at);
  run_keys(look, COUNT(look_b), 4, .3, draft.look);
}

static D round_axis(Axes rocket, double along, double out, double round) { // round: degrees
  D side = dmad(dmul(rocket.Z, cos(round * RAD)), rocket.X, sin(round * RAD));
  return dmad(dmul(rocket.Y, along), side, out);
}

// Over the water the camera keeps its height, whatever the rocket does; from T 10 on it passes over
// to its place beside the rocket. That one stands upright until T 14, so till then metres of height
// are metres along the axis.
static double along_axis(int i) {
  double beside = draft.a[0][i], craft = DECK + draft.high[i] + PROBE_UP;
  double by_height = exp(draft.a[HEIGHT][i]) - craft;
  return beside + (by_height - beside) * (1 - soft_ends(i * STEP, 10, 13.75));
}

static Exact on_way_a(int i) {
  double k[12];
  for (int c = 0; c < 12; c++)
    k[c] = draft.a[c][i];
  Axes rocket = on_rocket(i * STEP);
  Exact e = {.o = round_axis(rocket, along_axis(i), exp(k[1]), k[2]), .view = k[9]};
  D up = dmad(dmad(dmul(rocket.Y, k[6]), round_axis(rocket, 0, 1, k[2]), k[7]), UP, k[8]);
  D F = dnorm(dsub(round_axis(rocket, k[3], k[4], k[5]), e.o)), R = dnorm(dcross(up, F));
  D U = dcross(F, R);
  // turned away until what stood in the middle stands at its place in the picture
  double half = tan(k[9] * RAD / 2);
  e.F = dnorm(dmad(dmad(F, R, -k[10] * half), U, -k[11] * half));
  e.R = dnorm(dcross(U, e.F));
  e.U = dcross(e.F, e.R);
  return e;
}

static Exact on_way_b(int i) { // past the pole the picture turns over with the pitch, no jump
  double yaw = draft.look[0][i], pitch = draft.look[1][i], roll = draft.look[2][i] * RAD;
  D F = direction(yaw, pitch), up = direction(yaw, pitch + 90), right = dcross(up, F);
  return (Exact){.o = {draft.at[0][i], draft.at[1][i], draft.at[2][i]},
                 .F = F,
                 .R = dmad(dmul(right, cos(roll)), up, sin(roll)),
                 .U = dmad(dmul(up, cos(roll)), right, -sin(roll)),
                 .view = draft.look[3][i]};
}

static Exact camera_of(int i) {
  double T = i * STEP, u = soft_ends(T, JOIN_FROM, JOIN_TO);
  if (T <= JOIN_FROM)
    return on_way_a(i);
  Exact b = on_way_b(i);
  if (T >= JOIN_TO)
    return b;
  Exact a = on_way_a(i);
  Turn from = turn_to((Axes){a.F, a.R, a.U}), to = turn_to((Axes){b.F, b.R, b.U});
  double near = 0, far_a = dlen(a.o), far_b = dlen(b.o);
  for (int k = 0; k < 4; k++)
    near += from.v[k] * to.v[k];
  Axes look = between_turns(from, near < 0 ? other_way_round(to) : to, u);
  D place = between_places(dmul(a.o, 1 / far_a), dmul(b.o, 1 / far_b), u);
  return (Exact){dmul(place, pow(far_a, 1 - u) * pow(far_b, u)), look.X, look.Y, look.Z,
                 a.view * (1 - u) + b.view * u};
}

static void note_views(void) {
  for (int i = 0; i < STEPS; i++) {
    Exact e = camera_of(i);
    views[i] = (View){to_float(e.o), to_float(e.F), to_float(e.R), to_float(e.U), e.view};
  }
}

// ---- looking it up --------------------------------------------------------------
static void prepare(void) {
  static int ready;
  if (ready)
    return;
  ready = 1;
  ahead = (D){sin(10 * RAD), 0, cos(10 * RAD)};
  south = (D){cos(10 * RAD), 0, -sin(10 * RAD)};
  away = tilted(AWAY_LEAN * RAD);
  rise();
  D dish = in_space().Y;
  OUT = dmul(sun_at(table_at(draft.sun, 100)), -1);
  HIGH = dnorm(dmad(dish, OUT, -ddot(dish, OUT)));
  SIDE = dcross(HIGH, OUT);
  outwards = to_float(OUT), sideways = to_float(SIDE), upwards = to_float(HIGH);
  fly_past_all();
  note_nebula();
  note_lag();
  note_flights();
  read_keys();
  note_views();
}

typedef struct { int i; float u; } Moment; // u: 0..1 on the way from step i to the next one

static Moment moment_at(float T) {
  float at = clamp(T * A_SECOND, 0, STEPS - 1);
  int i = at < STEPS - 2 ? (int)at : STEPS - 2;
  return (Moment){i, at - i};
}

Flight flight_at(float T) {
  enum { NUMBERS = sizeof(Flight) / sizeof(float) };
  union { Flight f; float v[NUMBERS]; } a, b;
  prepare();
  Moment m = moment_at(T);
  a.f = flights[m.i], b.f = flights[m.i + 1];
  for (int k = 0; k < NUMBERS; k++)
    a.v[k] = lerp(a.v[k], b.v[k], m.u);
  V *way[] = {&a.f.X, &a.f.Y, &a.f.Z, &a.f.up, &a.f.south, &a.f.back, &a.f.sun, &a.f.heading,
              &a.f.steady_up, &a.f.steady_south, &a.f.steady_back};
  for (int k = 0; k < COUNT(way); k++)
    *way[k] = norm(*way[k]);
  a.f.T = T;
  return a.f;
}

V camera_place(float T) {
  prepare();
  Moment m = moment_at(T);
  return mix(views[m.i].o, views[m.i + 1].o, m.u);
}

V space_dir(float yaw, float pitch) {
  prepare();
  float y = yaw * (float)RAD, p = pitch * (float)RAD;
  V level = add(mul(outwards, cosf(y)), mul(sideways, sinf(y)));
  return norm(add(mul(level, cosf(p)), mul(upwards, sinf(p))));
}

V world_from(Which w) {
  prepare();
  Moment m = moment_at(fly.T);
  return mix(worlds[w][m.i], worlds[w][m.i + 1], m.u);
}

float world_size(Which w) {
  return w == W_IO ? (float)IO_SIZE : w == W_TRITON ? (float)TRITON_SIZE : 1;
}

V world_pole(Which w) {
  prepare();
  return poles[w];
}

V nebula_place(float T) {
  prepare();
  Moment m = moment_at(T);
  return mix(nebula[m.i], nebula[m.i + 1], m.u);
}

int world_place(const Frame *f, Which w, V *at, float *r) {
  // When it is drawn, and so many metres from the camera: only which one is nearer counts. Io
  // stands before Jupiter. Triton belongs to Neptune, so it comes out from behind Uranus, and
  // Neptune is behind both. The sky lies farther away than all of them.
  static const struct { float from, to, away; } stretch[N_WORLDS] = {
      [W_JUPITER] = {60, 90, 60000},   [W_IO] = {60, 80, 20000},
      [W_SATURN] = {78, 107, 60000},   [W_URANUS] = {T_URANUS_IN, 112, 60000},
      [W_TRITON] = {100, 122, 95000},  [W_NEPTUNE] = {96, 150, 130000}};
  V way = world_from(w);
  float far = len(way), size = world_size(w) / far, away = stretch[w].away;
  if (fly.T < stretch[w].from || fly.T > stretch[w].to || size * f->cam.f < .4f)
    return 0;
  *at = mad(f->cam.o, way, away / far);
  *r = size * away;
  return 1;
}

// ---- the moment that is drawn ---------------------------------------------------
// Seconds of the film. From the picture's number, so that it is the same to the last digit however
// the film is cut in pieces; the engine also asks for moments between pictures, those have none.
static float film_time(const Frame *f) {
  float T = f->t;
  for (const Shot *s = film.shots; s < f->shot; s++)
    T += s->seconds;
  return f->n > 0 ? f->n / roundf(f->n / T) : T;
}

// What the unrest does to the camera. Its direction gets only a fine tremor. Its place falls back
// and sways by a few hundredths of its distance, which moves the craft in the picture and nothing
// that is far away. It counts as 40 m away at most, and over the lagoon it keeps its place.
static View trembled(View v) {
  float T = fly.T, fine = (float)TREMOR * fly.unrest;
  float wide = 2 * tanf(v.view * .5f * (float)RAD) * 16 / 9; // the picture, 1 m before the camera
  float far = fminf(len(v.o), 40) * smooth(9, 12, T), sway = (float)PLACE_SWAYS * far * fly.unrest;
  Moment m = moment_at(T);
  v.o = mad(v.o, mix(lag[m.i], lag[m.i + 1], m.u), far);
  v.o = mad(v.o, v.R, sway * (float)(wave(T, 1.1, 10) + .4 * wave(T, 6, 11)));
  v.o = mad(v.o, v.U, sway * (float)(wave(T, 1.3, 12) + .4 * wave(T, 6, 13)));
  v.F = mad(v.F, v.R, fine * wide * (float)wave(T, 11, 14));
  v.F = norm(mad(v.F, v.U, fine * wide * (float)wave(T, 11, 15)));
  float roll = .8f * fine * (float)wave(T, 9, 16);
  V R = norm(mad(v.R, v.F, -dot(v.R, v.F))), U = cross(v.F, R);
  v.R = add(mul(R, cosf(roll)), mul(U, sinf(roll)));
  v.U = add(mul(U, cosf(roll)), mul(R, -sinf(roll)));
  return v;
}

// camera() only takes a roll, counted from a level camera; this one turns to every side. So the
// level camera is worked out as the engine does it, and the roll is what is left between the two.
static void look_through(Frame *f, View v) {
  V at = mad(v.o, v.F, 1e4f), F = norm(sub(at, v.o));
  V up = hypotf(F.x, F.z) > 1e-3f ? v3(0, 1, 0) : v3(0, 0, F.y > 0 ? -1 : 1);
  V R = norm(cross(up, F)), U = cross(F, R);
  camera(f, v.o, at, v.view, atan2f(-dot(v.R, U), dot(v.R, R)), 0);
}

void fly_to(Frame *f) {
  fly = flight_at(film_time(f));
  Moment m = moment_at(fly.T);
  const View *a = &views[m.i], *b = a + 1;
  View v = {.o = mix(a->o, b->o, m.u),
            .F = norm(mix(a->F, b->F, m.u)),
            .R = norm(mix(a->R, b->R, m.u)),
            .U = norm(mix(a->U, b->U, m.u)),
            .view = lerp(a->view, b->view, m.u)};
  f->sun = fly.sun;
  look_through(f, trembled(v));
  f->shadow_at = v3(0, 0, 0); // only the craft throws any
}
