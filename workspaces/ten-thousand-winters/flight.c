// flight.c: the camera's way through the keys of keys.h, once round in SHOWN_SECONDS. Its clock is
// the film's as it is shown, which is T up to 116.1; so the camera goes on while T lingers.
#include "keys.h"
#include "ice.h"
#include "valley.h"

enum { N_KEYS = COUNT(KEYS), HEADING = 4 };

static float key(int i, int c) { // before the first and after the last key the way goes on
  int n = N_KEYS - 1, turn = i < 0 ? -1 : i >= n ? 1 : 0;
  i -= turn * n;
  return KEYS[i][c] + turn * (c == 0 ? SHOWN_SECONDS : c == HEADING ? 360 : 0);
}

static float along_keys(float T, int c) { // T from -1 to SHOWN_SECONDS + 1
  int i = 0, turn = T < 0 ? -1 : T >= SHOWN_SECONDS ? 1 : 0;
  T -= turn * SHOWN_SECONDS;
  while (i < N_KEYS - 2 && KEYS[i + 1][0] <= T)
    i++;
  float t0 = key(i - 1, 0), t1 = key(i, 0), t2 = key(i + 1, 0), t3 = key(i + 2, 0);
  float p1 = key(i, c), p2 = key(i + 1, c), h = t2 - t1, u = (T - t1) / h;
  float m1 = (p2 - key(i - 1, c)) / (t2 - t0), m2 = (key(i + 2, c) - p1) / (t3 - t1);
  float y = (2 * u * u * u - 3 * u * u + 1) * p1 + (u * u * u - 2 * u * u + u) * h * m1 +
            (3 * u * u - 2 * u * u * u) * p2 + (u * u * u - u * u) * h * m2;
  return y + (c == HEADING ? 360 * turn : 0);
}

static float soft(float T, int c) { // the mean of seven moments, so that no key is felt
  static const float w[7] = {.06f, .12f, .20f, .24f, .20f, .12f, .06f};
  float y = 0;
  for (int i = 0; i < 7; i++)
    y += w[i] * along_keys(T + (i - 3) * .18f, c);
  return y;
}

static float round_clock(float T) { return T - SHOWN_SECONDS * floorf(T / SHOWN_SECONDS); }

V eye_at(float T) {
  T = round_clock(T);
  V p = v3(soft(T, 1), soft(T, 2), soft(T, 3));
  p.y += 3 * (1 - smooth(6, 34, p.y)); // the rise the stone stands on: keys count from its top
  return p;
}

// `turns` times to and fro in the story's 120 seconds, and some whole times more while T lingers
static float whole_turns(int turns) {
  const float late = SHOWN_SECONDS - FILM_SECONDS;
  float ahead = now.run < 0 ? (now.T - FILM_SECONDS - now.run) / late : 0; // 1 to 0
  float more = ahead > 0 && ahead < 1 ? (1 - ahead) * roundf(turns * late / FILM_SECONDS) : 0;
  float T = now.T < FILM_SECONDS ? now.T : 0; // so that the end is the beginning to the bit
  return sinf(T * turns * (6.2831853f / FILM_SECONDS) + more * 6.2831853f);
}

static float bank(float T) { // radians, into the turn
  const float h = .3f;
  V a = eye_at(T - h), b = eye_at(T), c = eye_at(T + h);
  V pull = mul(add(sub(a, b), sub(c, b)), 1 / (h * h));
  float head = soft(round_clock(T), HEADING) * .01745329f;
  float side = pull.x * cosf(head) - pull.z * sinf(head);
  return 6 * .01745329f * tanhf(side / 30);
}

// The camera loses its calm as the age grows faster; and single blows shake it. In degrees.
static float blow(float T, float at, float size) {
  return T < at || T > at + .8f ? 0 : size * expf(-6 * (T - at));
}

static float tremble(float T) {
  static const float GROWS[6][2] = {
      {87.5f, 0}, {90, .02f}, {95, .05f}, {98, .08f}, {101, .14f}, {102.4f, .20f}};
  float size = 0;
  if (T >= 87.5f && T < 102.5f) {
    int i = 0;
    while (i < 4 && T >= GROWS[i + 1][0])
      i++;
    float u = clamp((T - GROWS[i][0]) / (GROWS[i + 1][0] - GROWS[i][0]), 0, 1);
    size = lerp(GROWS[i][1], GROWS[i + 1][1], u);
  }
  size += blow(T, ICE_LANDS, .12f); // the tower of ice hits the snow
  for (int i = 0; i < 8; i++)      // the standing stones, one a beat
    size += blow(T, at(12, 1) + i * BEAT, .03f);
  size += .05f * smooth(78, 79.4f, T) * smooth(80.8f, 80.2f, T); // the train over our heads
  // What strikes the street (towers.c): the crane and with it the first sheet of the facade, the
  // second sheet, the great tower, its head.
  size += blow(T, 112.171f, .06f) + blow(T, 112.463f, .06f);
  size += blow(T, 113.12f, .10f) + blow(T, 113.506f, .12f);
  return size + .05f * smooth(117, 118.2f, T) * smooth(118.5f, 118.3f, T); // the ice arrives
}

static float knock(float T, int way) { // -1..1, about nine a second, never the same twice
  return 1.3f * (noise(T * 9, way * 5.3f, 300 + way) - .5f) +
         .7f * (noise(T * 11 + 40, way * 3.1f, 310 + way) - .5f);
}

void flight(Frame *f) {
  float clock = now.run < 0 ? now.run + SHOWN_SECONDS : now.run;
  V eye = eye_at(clock);
  // after the light goes out nothing sways
  float awake = now.T < 102.5f ? 1 : smooth(107, 109, now.T);
  float calm = awake / (1 + eye.y / 40), shake = tremble(now.T);
  eye.x += .030f * whole_turns(23) * calm;
  eye.y += .022f * whole_turns(37) * calm;
  float least = ground_at(eye.x, eye.z) + 1;
  if (eye.y < least)
    eye.y = least;
  float head = (soft(clock, HEADING) + .16f * awake * whole_turns(19) + shake * knock(now.T, 0)) *
               .01745329f,
        pitch = (soft(clock, 5) + .12f * awake * whole_turns(29) + shake * knock(now.T, 1)) *
                .01745329f;
  float roll = (bank(clock - .5f) + 2 * bank(clock) + bank(clock + .5f)) / 4 +
               shake * knock(now.T, 2) * .01745329f;
  V way = v3(sinf(head) * cosf(pitch), sinf(pitch), cosf(head) * cosf(pitch));
  camera(f, eye, mad(eye, way, 100), soft(clock, 6), roll, 0);
}

float nearest(float x, float y, float z) {
  enum { PLACES = 530 };
  static V way[PLACES];
  static int known;
  if (!known)
    for (int i = 0; i < PLACES; i++)
      way[i] = eye_at(i * (SHOWN_SECONDS / PLACES));
  known = 1;
  float least = 1e18f;
  for (int i = 0; i < PLACES; i++) {
    float dx = way[i].x - x, dy = way[i].y - y, dz = way[i].z - z;
    least = fminf(least, dx * dx + dy * dy + dz * dz);
  }
  return sqrtf(least);
}
