// onda.h: everything a film may use. Units: metres, seconds, colours 0..1. y is up.
// Looking towards +z, +x is on the right.
#pragma once
#include <math.h>
#include <stdint.h>

// ---- maths and noise ------------------------------------------------------------
typedef struct { float x, y, z; } V; // a point, a direction or a colour (red, green, blue)

static inline V v3(float x, float y, float z) { V a = {x, y, z}; return a; }
static inline V add(V a, V b) { return v3(a.x + b.x, a.y + b.y, a.z + b.z); }
static inline V sub(V a, V b) { return v3(a.x - b.x, a.y - b.y, a.z - b.z); }
static inline V mul(V a, float k) { return v3(a.x * k, a.y * k, a.z * k); }
static inline V mulv(V a, V b) { return v3(a.x * b.x, a.y * b.y, a.z * b.z); }
static inline V mad(V a, V b, float k) { return add(a, mul(b, k)); } // a + b * k
static inline float dot(V a, V b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static inline V cross(V a, V b) {
  return v3(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x);
}
static inline V norm(V a) { return mul(a, 1.f / sqrtf(dot(a, a) + 1e-20f)); }
static inline float len(V a) { return sqrtf(dot(a, a)); }
static inline float clamp(float x, float a, float b) { return x < a ? a : x > b ? b : x; }
static inline float smooth(float a, float b, float x) { // 0 below a, 1 above b, eased between
  x = clamp((x - a) / (b - a), 0, 1);
  return x * x * (3 - 2 * x);
}
static inline float lerp(float a, float b, float t) { return a + (b - a) * t; }
static inline V mix(V a, V b, float t) { return add(mul(a, 1 - t), mul(b, t)); }
static inline int floori(float x) { int i = (int)x; return i - (x < i); }
static inline uint32_t hash(int x, int y, int z) {
  uint32_t h = x * 374761393u + y * 668265263u + z * 2147483647u * 3u + z * 1274126177u;
  h = (h ^ (h >> 13)) * 1274126177u;
  h ^= h >> 16;
  h *= 2246822519u;
  return h ^ (h >> 13);
}
static inline float rnd(int x, int y, int z) { // the upper 24 bits
  return (float)(hash(x, y, z) & 0xffffff00u) * (1.f / 4294967296.f); // quicker than >> on the chip
}
float noise(float x, float y, int seed);  // 0..1, one bump per unit
float wander(float t, int seed);          // -1..1, one turn per unit
// the middle line of the row of strokes that t lies in
static inline float mid_row(float t, float width) { return (floori(t / width) + .5f) * width; }
// A value that goes through keys {time, value}, given in the order of time. Before the first and
// after the last it stands still. STRAIGHT: at an even speed from key to key. EASED: it rests at
// every key. SMOOTH: it glides through them, rests only at both ends and where it turns round, and
// never swings past a key. Two keys at one time make a jump
enum { STRAIGHT, EASED, SMOOTH };
float tween(float t, int how, const V *key, int n);
// The same with the keys written on the spot: TWEEN(f->t, EASED, {0, 2}, {1.5f, 3}, {4, 0})
#define TWEEN(t, how, ...)                                                                         \
  tween(t, how, (const V[]){__VA_ARGS__}, COUNT(((const V[]){__VA_ARGS__})))

// ---- how a surface is drawn -----------------------------------------------------
enum { SKY = 0, GROUND = 1 }; // material 0 is "nothing here"; material 1 is the ground
enum { GRAIN_X, GRAIN_Y, GRAIN_PATH }; // which way strokes run on flat faces

enum {              // flags for a Material; those marked * may also be set on one Part
  NEARSIZE = 4,     // * stroke size follows the distance now (things that move)
  RIDES = 8,        // * not smeared when the camera travels (things that travel with it)
  CASTS = 16,       // * throws a shadow though it is drawn every frame (still things always do)
  ROUND = 32,       // soft shape: slanted strokes, a slightly uneven edge between tones
  LOCAL = 64,       // strokes stick to the object, not to the world: to what tri() was given as
                    // la lb lc, in metres; in box(), lump() and lathe() to that thing
  STEADY = 128,     // paint edges are exact: strokes do not push them about
  HAZENOW = 256,    // haze from the distance now, not from the closest the camera comes
  NOEDGE = 512,     // no dark outline
  NOCREASE = 1024,  // no dark line where two faces meet
  UNSMEARED = 2048, // its colour is never smeared over its surroundings
  FACETS = 4096,    // lump() and lathe() give it flat faces
  OWNLIGHT = 8192,  // shines by itself: always the lit tone, no shadow falls on it
  GLEAMS = 16384,   // a flare runs down it (rails, wires, wet edges)
  EVEN = 32768,     // all its strokes are equally bright, as in one flat colour; for a paint that
                    // draws strokes of its own, see ENGINE.md section 2
  LIFTS = 65536,    // strokes keep their size on the picture at every moment, however near and
                    // far the camera goes: for a long take. Haze goes by the distance now
  THROUGH = 131072, // a veil that is meant to pass through things, as rain and mist among trees do:
                    // onda sheet and onda layers say nothing of it then
  FADES = 262144,   // its paint may leave strokes out (s->fade), and there one sees what is behind:
                    // rain, mist, a wheel that spins. Throws no shadow, has no outline; brings
                    // LIFTS along. Not for the ground
};

typedef struct { // which material, and what is special about this piece
  int mat, grain, id, flags; // id: 0..65535; its last 4 bits pick one of 16 sets of strokes
} Part;

typedef struct { // one stroke on one surface: what a paint function gets
  V p, local, n;         // place in the world, place on the object, direction it faces (our side).
                         // local: in tri() between la lb lc; in lump(), and in box() with LOCAL,
                         // metres from the middle before turning; for lathe() see there; in quad(),
                         // tree() and other boxes the same as p. The ground has none: use p
  float dist;            // metres from the camera (still things: size-weighted, whole shot);
                         // LIFTS: from the middle of the stroke, now
  float nl;              // how squarely it faces the sun, -1..1
  float jn;              // this stroke's own random number, -.5...5; 0 with EVEN, STEADY, no gap
  int tone;              // 0 lit, 1 half, 2 shade
  int shadow, id, mat;
  int glow;              // set to 1: shines, so no haze and no gaps
  int plain;             // set to 1: ground marks here get no accent colours
  float s, t;            // in a LIFTS material: the middle of the stroke on its Course, in metres
  float haze;            // the share of haze this stroke gets; a paint that sets glow mixes it in
                         // itself
  float fade;            // for the paint of a FADES material to set: the share of strokes that are
                         // missing here, 0..1; always the same ones go first [0]
} Spot;

typedef struct Frame Frame;
typedef struct { // how strokes run over one spot, for Material.flow. s runs along them, t across
  float s, t;            // where the spot is, in metres on the surface. A row of strokes is width
                         // wide and begins where t is a multiple of it
  V along, across;       // the way in the world to where s, or t, is one more, on the surface
                         // [both left out: found from s and t, by asking it two to four times more]
  float around;          // if s goes round and meets itself: the way round, in metres [0]
  float length;          // length / width of a stroke [the material's]
  int seed;              // another number, other strokes: for parts that must not look alike [0]
  float width;           // given: width of the strokes now, a power of two
} Course;
typedef struct { // a field left out (0) gets the default in brackets
  const char *name;
  int ink;               // row of Look.ink
  unsigned flags;
  V along, across;       // own stroke directions, both or none; longer than 1: finer strokes
  float nib, length;     // stroke width [15, ROUND 9, ground 19], length / width [9, ROUND 5]
  float gap;             // under-colour showing between strokes [.7]; -1 for none
  float outline;         // brightness of the dark outline [.8]
  float haze;            // share of the haze it takes [1]
  V model;               // edge colour in pass 1
  V (*paint)(const Frame *f, Spot *s); // colour at a point [the ink, by tone]; may call the film's
                                       // own functions, ground.height too
  void (*flow)(const Frame *f, const Spot *s, Course *w); // strokes that bend: fills in w at
                                       // s->p. Is asked for each width there; brings LIFTS along
  int seed;              // of its strokes: another number, other strokes [its number]
  float ragged;          // how far strokes stray in the edge between two tones: .15 for a flat wall
                         // that the sun just grazes [0, ROUND .16]. Not for the ground
} Material;

// ---- colours for one time of day ------------------------------------------------
#define ONDA_INKS 64
typedef struct {
  V ink[ONDA_INKS][3];   // marker colours: lit, half, shade
  V band[7];             // sky, horizon to zenith
  V sun;                 // the sun's (or moon's) disc
  V haze, under;         // far distance; paper colour in the gaps between strokes
  V lit[3];              // tint for colours a paint function mixes itself, by tone [near white]
} Look;

typedef struct { float size, amount; V c; } FrameRing; // size: radians from the middle of the sun
typedef struct { // the sky in one frame. use_look() fills it; change it afterwards if wanted
  V band[7], disc;
  float disc_size;                          // radians [.045]
  FrameRing ring[4];                        // glow round the sun, smallest first
  V cloud[2];                               // light and dark part [paler than the sky]
  int clouds;                               // 1 to draw them [0]
  float stars;                              // 0..1 [0]
  float drift;                              // radians that clouds and strokes have gone round, seen
                                            // from above from +z towards +x [0]
  float turn;                               // the same for the stars [0]
  V opening[2];                             // what shows past the end when f->inside is set
} Sky;

// ---- camera and frame -----------------------------------------------------------
typedef struct { V o, F, R, U; float f, cx, cy; } Cam; // place, forward, right, up; zoom in pixels
typedef struct {       // the camera over the whole shot, known before the first frame
  Cam cam[13];
  V mid;               // where it is halfway
  float zoom;          // its mean zoom
} Plan;
typedef struct {
  float near, far;           // begins and is full this far from the camera, at the closest it
                             // comes to a thing during the shot [far / 10, 9000]
  float most;                // its share there [.62]; -1 for none
} Haze;
typedef struct { V at, core, warm; float size, turn; } FrameFlare; // at: in the world,
                                                                   // nothing hides it; size 0..1
typedef struct { int on; V dark, mid, light; } FrameFlash;    // the picture in three colours
typedef struct { float amount, x, y; V c; } FrameFocus;       // lines towards x, y: 0..1
typedef struct Shot Shot;
typedef struct Scene Scene; // the engine's own lists of triangles, lines and powder

struct Frame {
  // set by the engine
  float t, u, e;       // seconds into the shot; the same as 0..1; and 0..1 with soft ends
  float clock;         // seconds into the whole film, for what runs on across a cut
  float seconds;       // length of the shot
  int n;               // frame number in the whole film; 0 while a shot is being set up
  int pass;            // 1 model, 2 flat colour, 3 strokes, 4 finished
  const Shot *shot;
  const Plan *plan;    // 0 while the engine is only asking where the camera goes
  Cam cam;             // set by camera()
  // set by use_look(); the engine calls use_look(f, 0) before every scene
  V ink[ONDA_INKS][3], lit[3], haze, under;
  Sky sky;
  // set by the shot's scene function; reset before every call to the value in brackets
  V sun;               // direction to the light, any length [.5, .6, -.4]; the engine makes it 1
  Haze fog;            // how far one sees in this shot [film.haze]
  float sunline;       // the sun reaches only what is above this height [-1e9: everything]
  float sunline_rough; // how far that edge wanders up and down, metres [5]
  float lit_from;      // Spot.nl from which a thing is lit, and half lit [.36, .06]. Level ground
  float half_from;     // has nl = f->sun.y: under a low sun set lit_from below that
  int shadows;         // [1]
  V shadow_at;         // middle of the small shadow map [what the camera looks at]
  float shadow_size;   // its half width; it shows things down to about 1/400 of this [230]
  int all_cast;        // 1: everything drawn per frame casts, not only CASTS [0]
  int inside;          // 1 for a whole shot: no ground, sun, sky or haze, as in a tunnel [0]
  V inside_light;      // direction to the light there, of length 1 [.3, .8, .5]
  V velocity;          // how the camera travels, metres a second; blurs above 40 [0 0 0]
  float punch;         // starts zoomed out by this share, less than 1, and springs in [0]
  FrameFlare flare;    // a star of light [size 0: none]
  FrameFlash flash;    // three-colour frame
  FrameFocus focus;    // speed lines [x y .5]
  // set anywhere, also in scenery, world and over, each of which begins with 0
  int layer;           // -2 to 2: what is added from here on covers all of a lower layer and is
                       // covered by all of a higher one, whatever the distance. Inside a layer the
                       // distance decides. Shadows, haze and sizes go by the true distance [0]
  Scene *scene;
};

void use_look(Frame *f, float l); // 0 is the first look, 1 the second, .5 half way
// degrees: angle of view from top to bottom, 1 to 170. roll: radians
void camera(Frame *f, V from, V at, float degrees, float roll, float shake);
V to_camera(const Frame *f, V p);                  // x right, y up, z ahead, in metres
// In the picture q = to_camera(f, p) lies at cx + q.x * cam.f / q.z, cy - q.y * cam.f / q.z: pixels
// from the top left, if q.z > 0. cx, cy of f->cam are its middle, so it is 2 * cx wide
int seen(const Frame *f, V p, float r);            // is a ball at p in the picture now?
int seen_ever(const Frame *f, V p, float r);       // ... at any time in the shot?
float camera_near(const Frame *f, float x, float z); // closest it ever comes, from above
float stroke_size(const Frame *f, V p);            // stroke unit at p for the whole shot

// ---- building the world ---------------------------------------------------------
typedef struct { // how a line is drawn
  float min;           // thinnest it gets, in 1/1080 of the picture height [1]; then it turns paler
  float fade;          // 0 solid, 1 gone. A thick solid line has a shaded side; .02 takes it away
  int taper, smear;    // pointed ends; smeared when the camera travels
  float most;          // the widest it gets, as min; for what comes close to the camera [0: no end]
} Pen;

// Both sides of a face are drawn and lit; its corners may go round either way.
// na nb nc, n: where the surface faces, of length 1, or dark creases come out wrong. Faces that lie
// in one plane must give the same side. la lb lc: the corners' places on the thing, for Spot.local
// and LOCAL; without a use for them give a b c
void tri(Frame *f, V a, V b, V c, V na, V nb, V nc, V la, V lb, V lc, Part p);
void quad(Frame *f, V a, V b, V c, V d, V n, Part p);
void box(Frame *f, V centre, V X, V Y, V Z, Part p); // X Y Z: half sizes, as directions
// turned by turn radians round axis, which must have length 1
void lump(Frame *f, V centre, float r, float squash, float rough, int seed, float turn, V axis,
          int around, int down, Part p);
// A round body, turned like clay on a wheel: vases, tyres, limbs, rockets, balls. profile: its n
// points {radius, height}, from one end to the other. foot: where height 0 is. Height goes along Y,
// the radius along X and Z: directions of length 1 and square to each other give a true circle,
// others stretch the body or make it lean. around: how many sides, 3 to 1000.
// Radius 0 closes an end; an open end shows the inside. The body is smooth where the profile bends
// by up to 45 degrees and has an edge where it bends more, or where a point stands twice. A third
// number moves a point so far along X: a bent stalk.
// Strokes run round it (GRAIN_X) or along the profile (GRAIN_Y) and stick to it. Spot.local is
// {metres round from X, metres along the profile, radius}: x / z is an angle. A material that is
// only ROUND gets strokes and local as from lump(), measured from foot. More: ENGINE.md section 2
void lathe(Frame *f, V foot, V X, V Y, V Z, const V *profile, int n, int around, Part p);
void tree(Frame *f, V foot, float height, int seed, int sides, Part p);
// width in metres. The colour stays as given: no light, shadow or haze. Lines lie over everything
// but faces and solid powder nearer than they are by more than three widths; they hide nothing
void line(Frame *f, V a, V b, float width, V colour, Pen pen);
// A ball in film.powder_ink. density: .1 a veil, from .3 solid in the middle; puffs add up. seed:
// the shape of its edge, to be kept while it lives; turn: radians that is turned in the picture
void powder(Frame *f, V centre, float r, float density, int seed, float turn);

int group_begin(Frame *f);                         // things that can be hidden together
void group_end(Frame *f, int begin, float x, float z);
void hide_groups(Frame *f, int (*gone)(float x, float z)); // in this frame only
// calls put once per cell of a jittered grid, for cells within reach of the camera's path
void scatter(Frame *f, float cell, float reach, int seed,
             void (*put)(Frame *f, float x, float z, float near, int a, int b));

V path_at(float z, float side, float up);          // a point beside the path
V path_dir(float z);
V ground_normal(float x, float z, float e);

// ---- drawing on the finished picture: only inside film.over ---------------------
// Places in the world, sizes in metres, as for line(). Faces and solid powder in front hide them,
// lines and discs do not: what is drawn later covers what is there
void draw_line(Frame *f, V a, V b, float width, V colour, Pen pen);
void draw_disc(Frame *f, V p, float r, V colour, float min); // min: least radius, as Pen.min
// size 1: arms of .55 m and 3.4% of its distance to each side, so it hardly shrinks far away
void draw_star(Frame *f, V p, float size, V core, V glow);
typedef struct { int count; float fade, radius, keep_w, keep_h; V c; } Streaks;
void draw_streaks(Frame *f, Streaks s); // air rushing past along the path, fixed in the world

// ---- the film -------------------------------------------------------------------
struct Shot {
  float seconds;
  void (*scene)(Frame *f); // camera, light, and what moves only in this shot
  const char *name;
  int hold;                // 2: draw every other frame and show it twice [1]
  int id;                  // the number `-s` knows it by [its place in the list, from 1; the film
                           // itself then reads 0 here]
  int take;                // shots in a row with the same number are one take cut into pieces: the
                           // engine plans and builds them as one, so no join shows [0: none]
};
typedef struct { // how marks lie on one kind of ground
  V along;                 // direction of the strokes [downhill]
  float length;            // [3.2]
  int tuft;                // strokes stand up, like grass
  int plain;               // no accent colours
} Lie;
typedef struct {
  float (*height)(float x, float z);   // must not change during a shot. 0: no ground
  int (*kind)(V p, V n);               // row of Look.ink [the ground material's ink]
  int (*hole)(V a, V b, V c, V d, float cell); // 1 leaves this square out
  const Lie *lie; int n_lies;          // one per kind [all downhill]
  float x, z, size;                    // middle and width of the land; width 48 * 2^k [12288].
                                       // Its finest squares are 3 m, near the camera's path
} Ground;
// A way through the world, running towards +z: a road, a river, a track. It draws nothing and does
// not shape the land; path_at(), path_dir(), GRAIN_PATH and draw_streaks() follow it
typedef struct {
  float (*x)(float z), (*y)(float z);  // [0]
  float bed;                           // half width of the strip of ground along x(z) whose strokes
                                       // follow it, without marks [0: none]
} Path;
typedef struct {
  const Shot *shots;         int n_shots;
  const Look *looks;         int n_looks;
  const Material *materials; int n_materials;
  Ground ground;
  Path path;
  int powder_ink;
  Haze haze;
  int early;                 // 1: some things are done as the engine's first version did them,
                             // for a film made with it; ENGINE.md lists them [0]
  void (*begin)(Frame *f);   // before every scene function: the film resets its own state here
  void (*scenery)(Frame *f); // once per shot: things that never move
  void (*casters)(Frame *f); // once per shot: extra shapes for the big shadow map only
  void (*world)(Frame *f);   // every frame, after the camera is final: things in every shot
  void (*over)(Frame *f);    // every frame of pass 4: draw_ calls on the picture
  // a lamp: changes any painted colour, also of what shines. Not sky, lines, powder, draw_ calls
  V (*light)(const Frame *f, const Spot *s, V c);
  // the whole film's sound, made once: fill track[0..n-1], left and right, -1..1; it comes silent.
  // n: samples in the film. begins: the sample at which each shot begins. Use it and do not add up
  // the seconds: a shot is rounded to whole pictures. begin does not run before it [0: a silent film]
  void (*sound)(float (*track)[2], int n, const int *begins);
} Film;
#define ONDA_SOUND_RATE 48000 // samples a second

#define COUNT(a) ((int)(sizeof(a) / sizeof *(a)))
extern const Film film; // the film defines this; the engine holds main()
