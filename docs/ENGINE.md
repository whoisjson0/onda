# Onda engine: guide

How the engine, a film and the `onda` command fit together, and why. Section 1 is what the engine offers,
section 2 the film's side with a whole small film. Sections 3 to 5 explain how the first film,
`reference/sierra-night-train/film.c`, was taken apart; line numbers are lines of that file. Sections 6 and 7
are the workspace and the command. What was measured, and what never was, is in section 8. Section 9 is the
second way to draw: on the Mac's graphics chip.

## The idea in one page

- A **film** is C in its own folder, a **workspace**. It fills in one struct, `const Film film`: a list of
  shots, the colours, the materials, a ground height function, and a few functions that add things to a frame.
  The film sees one header, `engine/onda.h`.
- A film can also be written in **Onda**, a language made for this (`docs/LANGUAGE.md`). Its compiler turns it
  into the same C, so all that follows holds for it, too (section 7, "A film in Onda").
- The **engine** owns `main()`, the cameras-over-a-shot plan, the mesh, the drawing and the output. It calls
  the film. It holds no name, number, colour or place from any film.
- The **`onda` command** compiles film and engine into one program per workspace, runs one process for each
  piece of a shot, pipes the frames to ffmpeg and joins the pieces (section 7).
- Hot calls stay cheap through **link-time optimisation** (`-flto`): engine and film are separate files, and
  the linker inlines across them. The result is not slower than the reference (section 8).
- On a Mac the **graphics chip** (Metal) can draw in place of the processor (`engine = metal`). The pictures
  look the same but are not the same to the byte. The C engine stays the reference (section 9).
- **The C engine** is the name of the drawing by the processor (`engine = c`). The engine is written in large part
  in Onda, the rest in C. The compiler makes C of the Onda files, hence the name.

Two facts shape everything else:

1. **Strokes are sized once per shot.** If stroke size followed the camera's distance every frame, the strokes
   would shrink, split and jump while the camera moves. So before a shot starts the engine asks the film where
   the camera will be at 13 moments. For any still point it then takes the *closest* the camera ever comes
   (distance divided by zoom, `stroke_size()` in `both/camera.onda`) and sizes the strokes there for the whole shot.
   Near the closest moment they look right; further away they fade (`definite` in `both/surface.onda`) instead of
   re-forming. The ground mesh, tree detail and ground marks use the same path. Things that move (`NEARSIZE`)
   use the distance of the moment instead.
   For one long take, from 600 m down to 2 m, one size for the whole shot is not enough: with `LIFTS` strokes lie
   in sets, each twice as wide as the next. Where a stroke has become too wide it goes as a whole and shows the
   narrower ones beneath, so sizes on the picture stay the same and nothing re-forms all at once (section 2,
   "A long take").
2. **Everything is a function of time.** A frame depends on the shot and the time, never on the frame before.
   So shots can run in separate processes and any frame can be drawn alone. The film must keep to this: a
   scene function is called for times out of order.

## 1. What the engine offers

One public header, the files of `engine/` below, and `internal.h` for what the files share. Which files are
Onda, which are C, and why: section 7, "The engine's files in Onda".

| Area | File | General: the engine's | The film's |
| --- | --- | --- | --- |
| Vectors, noise | `onda.h`, `both/noise.onda`, `grain.onda` | vectors, `clamp smooth lerp mix`, `rnd`, `noise`, `wander`, the three noise tables | which noise, where |
| Camera | `camera.c`, `both/camera.onda`, `views.onda` | `camera()` with shake and roll, `seen`, `seen_ever`, the 13-moment plan, `stroke_size`, `camera_near`, `path_at`, `path_dir` | where the camera is and looks |
| Shapes | `shapes.onda`, `lists.c` | `tri quad box lump tree line powder`, groups that can be hidden, `scatter` | what is built from them; placement rules |
| Round bodies | `bodies.onda` | `lathe`: a body turned from a profile, with its normals, edges and the places of its strokes | the profiles |
| Values through keys | `both/keys.onda`, `both.c` | `tween`, `TWEEN` | the keys |
| Ground | `ground.onda`, `land.c` | quadtree mesh from a height function, finer near the camera's path; placing the marks | `height`, `kind`, `hole` |
| Rasterizer, shadows | `raster.onda`, `both/shadowed.onda`, `shadowed.c`, `shadows.h` | depth and triangle-number buffers; a big shadow map of the still things (4096, 900 m half width, once per shot) and a small one (2048, every frame) of what moves and `CASTS` and of the still things near it | sun, focus and size of the small map |
| Marker look | `looks.onda`, `both/paint.onda`, `surface.onda`, `lifts.onda`, `runs.onda`, `strokes.onda`, `sky.onda`, `marks.onda`, `pixels.onda`, and `marker.c` | stroke fields, tones, sky strokes, warp and boil, outlines, marks on the ground, haze | colours, paint functions, stroke settings |
| After the strokes | `after.c`, `both/after.onda`, `both/powder.onda` | travel blur, powder clouds, lines, discs, star, air streaks, flare, flash, focus lines, paper grain | when, where, what colour |
| What is no number | `lost.c` | tells of shapes that are not drawn, or wrongly, because a place, a size or a direction in them is no number | nothing |
| Questions | `report.c` | what is where in one picture, for `onda what` and `onda why`; what `--without` leaves out (section 7, "What is there") | nothing |
| Layers | `layers.c` | which things one picture is made of, how far they are, and which veil goes through something or stands still, for `onda layers` and `onda sheet` (section 7, "A picture taken apart") | nothing |
| Running | `main.c` | shot set-up, frame order, the film's clock, passes, arguments, raw output | nothing |
| Sound | `sound.onda` | a wav out of what the film fills; tells of values that cannot be | `Film.sound` |
| C and Onda | `outside.onda`, `glue.c` | what the files in Onda ask of C, and how C calls them | nothing |
| For a window | `live.c` | single pictures into shared memory, as another program asks for them (section 7) | nothing |
| On the graphics chip | `chip.c`, `chip.h`, `chip.metal` | what a frame is given, the order of the passes, the passes themselves (section 9) | nothing: its functions are put into the chip's text |
| Metal | `gpu.h`, `gpu_metal.m` | a small library: memory, images, programs, batches of work; plain C to the outside | nothing |

Passes: 1 the 3D model as line art, 2 flat colour, 3 strokes, 4 finished. Travel blur, `over` and focus lines
appear only in pass 4. `flash` and `flare` appear in all passes.

Sparks belong to the film (`train.c`). They fly along -z with that film's timing, and are 20 lines on top of
`draw_line`. Move them to the engine when a second film wants them.

### The public header

This is `engine/onda.h`; only the bodies of the small maths functions are left out here.

```c
// onda.h: everything a film may use. Units: metres, seconds, colours 0..1. y is up.
// Looking towards +z, +x is on the right.
#pragma once
#include <math.h>
#include <stdint.h>

// ---- maths and noise ------------------------------------------------------------
typedef struct { float x, y, z; } V; // a point, a direction or a colour (red, green, blue)

// V:     v3 add sub mul mulv mad cross norm mix        mad(a, b, k) is a + b * k
// float: dot len clamp smooth lerp rnd                 smooth(a, b, x) goes 0 to 1 between a and b
// other: int floori(float); uint32_t hash(int, int, int)   rnd(x, y, z) is 0..1 for whole numbers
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
```

Rules worth knowing:

- **In a struct, 0 means "the default".** Where 0 would be a real choice there is a flag or -1.
- **The size of the smallest shadow follows `shadow_size`.** The small map has 2048 points across, so with the
  default 230 m it shows things from about half a metre up; with `shadow_size = 5` an animal of 30 cm has a
  proper shadow. Set it to the size of the scene. Outside it only the big map counts, with a point every 44
  cm. A long wall throws its whole shadow into the small map, however far away its corners lie. Lines cast a
  shadow when they are solid and made in `scenery`, or in any case with `all_cast`.
- **A sun that moves during a shot** makes the engine draw the big shadow map again for every frame: about 45
  ms each on the M2 Pro. `casters` is then called every frame too, for the moment of that frame, but always
  with the camera of mid-shot and velocity 0. Frames with the very sun of mid-shot have the casters of
  mid-shot.
- **`punch` stays below 1.** At 1 the picture would shrink to a point, so more than .99 counts as .99, with
  one complaint on standard error.
- **Material numbers and part ids are stroke seeds.** Renumbering a material redraws every stroke of it.
  Tested: closing one gap in the numbers changed 48 of 50 frames. Give new materials new numbers. Where a
  material must stand elsewhere in the table, `.seed` with its old number keeps its strokes.
- The unit is the metre. Several constants assume it (near plane .25 m, camera kept .7 m above ground, mesh
  squares of 3 m at the finest, marks down to 1 m). Bumps in `height` narrower than about 6 m are therefore
  lost, and things placed at `height(x, z)` then float or sink. A film about an ant should scale its world up.
- A material's own `along` needs its own `across` too.
- **Directions of length 1.** The engine makes `f->sun` (after the scene function), `Lie.along` and the
  camera's own directions that long by itself. It does not do so with `na nb nc` and `n`, the `axis` of
  `lump()` and `f->inside_light`: use `norm()`. `lathe()` makes its normals itself, right also where X Y Z
  stretch the body. Normals half as long darken the whole face. `Material.along` and `across` may have another
  length on purpose.
- **A normal is turned to the camera's side**, so a wall is lit rightly from both. The pictures of pass 1 and
  the creases compare the normals as they were given. For a shape of material `GROUND` nothing is turned: its
  normals must point up.
- **What is seen in front of what.** Only triangles and the solid parts of powder have a depth. Lines are
  drawn after them, then what `over` adds, each over what is there: a star drawn with `draw_disc()` shines
  through a `line()` in front of it. A line is also seen through a face that is up to three of its drawn
  widths nearer (at most 2.2 m and 30% of its distance), a disc through 1.5% of its distance, so end them
  before the thing that shall hide them.
- **Layers.** `f->layer = -1; curtains(f); f->layer = 0;` puts all that is made between the two behind everything
  of layer 0, however near it is; 1 puts it in front, however far. From -2 to 2, and `scenery`, `world`, `casters`
  and `over` each begin with 0. Inside one layer the distance decides as always. Triangles (veils, too), lines,
  powder and `draw_` calls take part: what lies in a higher layer covers also lines and powder of a lower one. The
  ground is in layer 0, and so are its marks. Shadows, haze, focus, travel blur and the size of strokes go by the
  true place. A `draw_` call waits until `over` has ended or reads the picture, and is drawn with the camera that `f`
  had when it was made. In a film in Onda: `layer -1 { curtains() }`; `guide/layers.md` says when one needs it.
- **What `light` reaches**: every colour of a material, of the ground and its marks, `OWNLIGHT` and `glow` as
  well, before the haze. Not the sky, lines, powder and `draw_` calls: work the lamp into their colours
  yourself. The gaps between strokes keep `Look.under`, and three in ten ground marks have an accent mixed in
  from the unlit inks: a lamp that darkens the land leaves them bright, unless its paint sets `s->plain = 1`.
- **Powder** gets its four tones from `powder_ink`, `f->sun` and up; no shadow falls on it and it throws none.
  It takes up to 35% of the haze's colour even with `.most = -1`; a large `f->fog.near` keeps that away. Near
  the camera a puff thins out: from 2.6 of its radii, and at .9 it is gone. Large puffs read as balls of
  cotton; mist is many small ones, half sunk in the ground.
- A part's `id` picks one of only 16 sets of strokes, by its last four bits. More would redraw the first film,
  whose ids run through all numbers. Paint functions can use the whole number.
- **Make everything in a film `static`** except what its files share. The engine's own functions and lists
  have plain names (`marks`, `canvas`, `materials`), and two public ones of the same name do not link.

## 2. The film's side

### Call order

Once per shot, in `start_shot()` of `main.c`:

| | Engine does | Calls the film |
| --- | --- | --- |
| 1 | 13 times, at `seconds * i / 12 * .999`: note the camera (`f->plan` is 0). Between two of them where the camera turns or passes far, up to 63 times more, for `seen_ever()` | `begin`, the shot's `scene` |
| 2 | once more at half time, so the film's state is that of mid-shot | `begin`, `scene` |
| 3 | fill `Plan`; throw away geometry added so far. If `inside`: stop here | |
| 4 | ground mesh | `height`, `hole` |
| 5 | keep still things: triangles, lines, groups. `powder()` is refused here | `scenery` |
| 6 | camera = `plan->cam[6]`, velocity = 0, everything counts as seen: ask for casters, which stay apart from the scene; if `shadows`: draw the big shadow map | `casters`, unless `all_cast` |
| 7 | place ground marks | `height`, `kind` |

Every frame, in `draw_frame()`:

| | Engine does | Calls the film |
| --- | --- | --- |
| 1 | reset lists and `Frame` defaults; show all groups; `use_look(f, 0)` | `begin`, `scene` |
| 2 | check what the scene set; lift the camera to .7 m above ground (not `inside`); apply `punch`; work out travel; if the sun is not that of mid-shot, draw the big shadow map again, with casters as in row 6 above but for this moment | `height`, `path`, `casters` |
| 3 | | `world` |
| 4 | small shadow map; rasterize; one or two strokes per pixel | `paint`, `light`, `path.x`, `kind` per pixel |
| 5 | passes 3, 4: ground marks; veils; travel blur (4 only) | `paint`, `light` per mark |
| 6 | passes 3, 4: `over` (4 only), whose `draw_` calls are noted; then layer by layer, the lowest first: powder, lines, what `over` drew | `over` |
| 7 | flare, flash, focus lines (4 only), paper grain, write | |

`scene` runs before step 2, so `seen()` in a scene function uses the camera before it is lifted and punched,
and in `world` the one after. Call `camera()` before anything that asks what is seen.

What is set when: **per film** the `Film` struct; **per shot** `scenery`, `casters` and the length; **per
frame** the `Frame` fields; **per pixel** only `Spot`. A small film needs `shots`, `looks`, `materials` and
usually `ground.height`. Everything else may be left out.

A mistake stops the program with `film: shot 3 "Name": ...` and status 1. It checks that the scene function
calls `camera()`, with real numbers, two different points and an angle from 1 to 170 degrees; that `f->sun`
has a direction and `shadow_size` is above 0; that `use_look()` is given a number; that a shape's material is
in the list; that `height` gives a number, and `kind` a row of `Look.ink` with an entry in `ground.lie`; that
`lathe()` gets real numbers, a profile of 2 or more points and 3 to 1000 sides. A mistake in the lists
themselves, or a shot shorter than one frame, is told before the first frame.

### A whole small film

This is `templates/film.c`, the film a new workspace in C starts with. It compiles without warnings with `-Wall`
and `-Wextra -Wno-missing-field-initializers -Wno-unused-parameter`.

```c
// A hut on a hill: one shot, eight seconds. Change anything, then look: onda still 0:03
// Metres; y is up, and looking towards +z, as the camera does here, +x is on the right.
#include "onda.h"

enum { GRASS, HEATH, TRAIL, LEAF, STONE, WALL, SMOKE };    // inks: rows of Look.ink
enum { TREE = GROUND + 1, ROCK, HUT, ROOF, DOOR, WINDOW }; // materials: never renumber

static const Look looks[] = {{
    .ink = {[GRASS] = {{.68f, .80f, .32f}, {.30f, .62f, .38f}, {.12f, .32f, .50f}},
            [HEATH] = {{.98f, .70f, .34f}, {.70f, .48f, .46f}, {.28f, .26f, .56f}},
            [TRAIL] = {{1, .86f, .62f}, {.84f, .62f, .60f}, {.44f, .36f, .66f}},
            [LEAF] = {{.36f, .70f, .28f}, {.08f, .50f, .42f}, {.08f, .20f, .46f}},
            [STONE] = {{1, .80f, .62f}, {.72f, .54f, .68f}, {.38f, .30f, .62f}},
            [WALL] = {{1, .46f, .28f}, {.82f, .26f, .34f}, {.42f, .16f, .50f}},
            [SMOKE] = {{1, 1, .95f}, {.86f, .88f, 1}, {.58f, .62f, .96f}}},
    .band = {{1, .90f, .62f},
             {1, .82f, .60f},
             {.92f, .86f, .78f},
             {.62f, .84f, .92f},
             {.34f, .72f, .94f},
             {.18f, .56f, .92f},
             {.10f, .42f, .86f}},
    .sun = {1, .97f, .80f},
    .haze = {.60f, .74f, .97f},
    .under = {1, .46f, .24f},
}};

// ---- the land ----
static float trail(float z) { return -1.2f + 7 * sinf((z + 3) / 17); }

static float height(float x, float z) { // bumps narrower than 6 m are lost
  float hill = 30 * smooth(150, 12, hypotf(x, z));
  float far = smooth(350, 1500, hypotf(x, z)); // mountains all round
  float peaks = noise(x / 380, z / 380, 9) + .25f * noise(x / 130, z / 130, 10);
  return hill + 26 * noise(x / 190, z / 190, 1) + 3 * noise(x / 34, z / 34, 2) +
         far * (50 + 420 * peaks * peaks);
}

static int kind(V p, V n) { // which ink the ground has here
  if (p.z < -3 && p.z > -90 && fabsf(p.x - trail(p.z)) < 1.1f)
    return TRAIL;
  if (n.y < .80f && p.y > 120)
    return STONE;
  return noise(p.x / 44, p.z / 60, 7) + .4f * noise(p.x / 9, p.z / 9, 8) > .92f ? HEATH : GRASS;
}

static const Lie lies[SMOKE + 1] = {
    [GRASS] = {.tuft = 1, .length = 1.7f}, [HEATH] = {.tuft = 1, .length = 1.7f}};

// ---- things that never move ----
static int hides_hut(Frame *f, V p, float r) { // does it ever stand between the camera and the hut?
  for (int i = 0; i < COUNT(f->plan->cam); i++) {
    V from = f->plan->cam[i].o, way = sub(v3(0, p.y, 0), v3(from.x, p.y, from.z));
    V off = sub(p, v3(from.x, p.y, from.z));
    float k = clamp(dot(off, way) / dot(way, way), 0, 1);
    if (len(sub(off, mul(way, k))) < r)
      return 1;
  }
  return 0;
}

static void put_tree(Frame *f, float x, float z, float near, int a, int b) {
  V p = v3(x, height(x, z), z);
  float h = 6 + 7 * rnd(a, b, 4);
  if (near < 26 || p.y > 120 || noise(x / 60, z / 60, 3) < .50f || hides_hut(f, p, 11))
    return;
  p.y -= h * .1f;
  tree(f, p, h, a + b, 7, (Part){TREE, .id = (a * 13 + b) & 1023});
}

static void put_rock(Frame *f, float x, float z, float near, int a, int b) {
  float r = .5f + 1.4f * rnd(a, b, 5);
  V p = v3(x, height(x, z) + r * .25f, z);
  if (near < 8 || rnd(a, b, 6) < .72f || fabsf(x - trail(z)) < 4 || hides_hut(f, p, 5))
    return;
  lump(f, p, r, .8f, .45f, a * 31 + b, 0, v3(0, 1, 0), 8, 6,
       (Part){ROCK, .id = 2000 + ((a * 7 + b) & 1023)});
}

static void scenery(Frame *f) {
  scatter(f, 13, 900, 10, put_tree);
  scatter(f, 17, 300, 20, put_rock);
}

// ---- things drawn every frame: functions of f->t, the seconds into the shot ----
static void bird(Frame *f, int i) {
  float t = f->t + i * .7f, flap = .9f * sinf(t * 7 + i);
  V p = v3(-34 + 5.5f * t + 5 * (i % 3), height(0, 0) + 19 + 3.2f * (i % 2) + sinf(t), 26 + 6 * i);
  V ink = v3(.16f, .14f, .40f);
  line(f, p, add(p, v3(-.5f, flap, 1.5f)), .22f, ink, (Pen){.min = 2, .taper = 1});
  line(f, p, add(p, v3(-.5f, flap, -1.5f)), .22f, ink, (Pen){.min = 2, .taper = 1});
}

static void world(Frame *f) {
  V o = v3(0, height(0, 0), 0), x = v3(1, 0, 0), y = v3(0, 1, 0), z = v3(0, 0, 1);
  box(f, mad(o, y, 2), mul(x, 4), mul(y, 2.6f), mul(z, 3), (Part){HUT, GRAIN_Y, 1});
  for (int s = -1; s <= 1; s += 2) // two halves of the roof
    box(f, add(o, v3(0, 5.6f, s * 1.7f)), mul(x, 4.6f), mul(norm(v3(0, 1, s * .8f)), .15f),
        mul(norm(v3(0, -.8f, s)), 2.3f), (Part){ROOF, GRAIN_X, 2});
  box(f, add(o, v3(2.4f, 7, 0)), mul(x, .5f), mul(y, 1.4f), mul(z, .5f), (Part){HUT, GRAIN_Y, 3});
  box(f, add(o, v3(-1.2f, 1.6f, -3)), mul(x, .7f), mul(y, 1.5f), mul(z, .08f),
      (Part){DOOR, GRAIN_Y, 4});
  box(f, add(o, v3(1.6f, 2.3f, -3)), mul(x, .8f), mul(y, .7f), mul(z, .08f),
      (Part){WINDOW, GRAIN_X, 5});
  for (int i = 0; i < 14; i++) { // smoke: each puff rises for four seconds, then starts again
    float k = fmodf(f->t / 4 + i / 14.f, 1);
    powder(f, add(o, v3(2.4f + 9 * k * k, 8.6f + 13 * k, .6f * wander(k * 3, i))), .5f + 2.2f * k,
           .9f * (1 - k), i, k);
  }
  for (int i = 0; i < 5; i++)
    bird(f, i);
}

static V paint_door(const Frame *f, Spot *s) { return mulv(f->ink[LEAF][1], v3(.9f, .8f, 1)); }

static V paint_window(const Frame *f, Spot *s) { // somebody is at home
  s->glow = 1;
  return s->jn > .1f ? v3(1, .93f, .55f) : v3(1, .84f, .34f);
}

static const Material materials[] = {
    [GROUND] = {"grass", GRASS, ROUND, .gap = -1},
    [TREE] = {"tree", LEAF, ROUND},
    [ROCK] = {"rock", STONE, ROUND | LOCAL | FACETS},
    [HUT] = {"hut", WALL, CASTS},
    [ROOF] = {"roof", STONE, CASTS},
    [DOOR] = {"door", .paint = paint_door},
    [WINDOW] = {"window", .paint = paint_window},
};

// ---- the shot ----
static void hut(Frame *f) {
  use_look(f, 0);
  f->sky.clouds = 1;
  f->sky.cloud[0] = v3(1, .99f, .94f);
  f->sky.cloud[1] = v3(.84f, .92f, 1);
  f->sun = norm(v3(-.6f, .45f, -.5f));
  f->shadow_size = 90;
  V from = v3(lerp(-46, 16, f->e), 0, lerp(-62, -40, f->e));
  from.y = height(0, 0) + lerp(9, 5, f->e);
  camera(f, from, v3(0, height(0, 0) + 5, 0), lerp(46, 40, f->e), 0, .2f);
}

static const Shot shots[] = {{8, hut, "The hut on the hill"}};

const Film film = {
    .shots = shots,
    .n_shots = COUNT(shots),
    .looks = looks,
    .n_looks = COUNT(looks),
    .materials = materials,
    .n_materials = COUNT(materials),
    .ground = {.height = height, .kind = kind, .lie = lies, .n_lies = COUNT(lies)},
    .powder_ink = SMOKE,
    .haze = {.near = 150, .far = 1700, .most = .8f},
    .scenery = scenery,
    .world = world,
};
```

### The film's own state

A film like Sierra needs facts that its scene function sets and its paint and world functions read (where the
train is, how far the snow has come). It keeps them in **one** named struct, `Story now`, declared in
`story.h`. `begin` resets all of it: `now = (Story){.t = f->t, .wave_from = -1e9, ...}`. That is ordinary C,
visible in one place, and it makes frames independent.

**A clock across shots.** `f->t` begins at 0 in every shot; `f->clock` counts the seconds of the whole film.
Use it for waves, clouds or a lamp that run on through a cut. In a picture it is the picture's number divided
by the rate, so it has the same digits however the film is cut into shots and pieces, and with `hold` it
stands as `f->t` does. While a shot is planned it goes with `f->t`, and in `scenery` and `casters` both are
those of mid-shot. `f->n` counts the pictures of the film, but is 0 while a shot is planned and its `scenery`
is made. `f->shot - film.shots` is the number of the shot, from 0.

**From the world to the picture**, for framing and for sizes in pixels (a metre at `p` is `f->cam.f / q.z` of
them):

```c
V q = to_camera(f, p);                               // q.z > 0: ahead
float x = f->cam.cx + q.x * f->cam.f / q.z, y = f->cam.cy - q.y * f->cam.f / q.z;
V ray = add(f->cam.F, add(mul(f->cam.R, (x - f->cam.cx) / f->cam.f),
                          mul(f->cam.U, (f->cam.cy - y) / f->cam.f)));   // and back: p = o + ray * q.z
```

The picture is drawn larger than the video at the qualities `normal` and `high` (section 7), so count in
1/1080 of its height, which is `f->cam.cy / 540` pixels.

### Round bodies

`lathe()` turns a profile round an axis. A profile is a list of points {radius, height}:

```c
static const V X = {1, 0, 0}, Y = {0, 1, 0}, Z = {0, 0, 1};
static const V vase[] = {{0, 0}, {.5f, 0}, {.9f, .8f}, {.4f, 1.9f}, {.6f, 2.3f}}; // open above
lathe(f, v3(-3, 0, 0), X, Y, Z, vase, COUNT(vase), 48, (Part){CLAY});

V ball[25]; // of r metres, finer than lump() can be
for (int i = 0; i < COUNT(ball); i++)
  ball[i] = v3(r * sinf(i * 3.1416f / 24), -r * cosf(i * 3.1416f / 24), 0);
lathe(f, middle, X, Y, Z, ball, COUNT(ball), 48, (Part){CLAY});

V tyre[17]; // .3 m thick, 1 m from the axle, which lies along z; the last point is the first again
for (int i = 0; i < COUNT(tyre); i++)
  tyre[i] = v3(1 + .3f * cosf(i * 6.2832f / 16), .3f * sinf(i * 6.2832f / 16), 0);
lathe(f, hub, X, Z, Y, tyre, COUNT(tyre), 48, (Part){RUBBER});

static void rod(Frame *f, V a, V b, float r, Part p) { // from a to b, r thick
  V up = sub(b, a), side = norm(cross(up, fabsf(up.y) < .9f * len(up) ? Y : X));
  V bar[] = {{0, 0}, {r, 0}, {r, len(up)}, {0, len(up)}};
  up = norm(up);
  lathe(f, a, side, up, cross(side, up), bar, COUNT(bar), 24, p);
}
```

- **How many sides**: three times the root of the radius in pixels keeps the outline within about half a pixel
  of round: 30 sides for 100 pixels, 95 for 1000. The steps of a curved profile should be about as long.
- **Give the profile in metres** and use X Y Z for the direction. `mul(X, 1.5f)` makes an ellipse of the cross
  section; a Y that is not square to X and Z makes the body lean. Strokes are measured on the profile, so they
  keep their places while a body is squashed. From 1.41 times the length on (or below .71) they are measured
  anew: `Spot.local` then counts 2 (or 1/2) for a metre of the profile, and they jump once.
- **Colour by place**, in `paint`: `s->local.y` is the way along the profile from its first point, a lid
  included; `s->local.x / s->local.z` is the angle from X towards Z, 0 to 6.28. Take the angle: the metres in
  `local.x` are those at the radius `local.z`, which goes down by halves towards a pole. Twelve stripes:
  `(int)(s->local.x / s->local.z * 12 / 6.2832f) & 1`. Parts of quite different material are bodies of their
  own.
- **Strokes that run round it meet at X**, a seam that hardly shows; turn X away from the camera. Strokes
  along it end towards a pole, every second one each time the body has become half as wide, so that they do
  not crowd. Equal bodies side by side get another `id` each, or they show the same strokes.
- **A paint that draws its own strokes** needs `EVEN`, `STEADY` and `.gap = -1` here, too (see below):
  `lathe()` gives every point a place of its own, so without `EVEN` the engine's strokes show through.
- A profile may lead up or down; normals look outwards either way. Walls of some thickness are a profile that
  turns back inside.

### Values through keys

```c
static const V lid[] = {{1, 0}, {1.6f, 1}, {3, 1}, {3.4f, 0}}; // shut, open, open, shut
float open = tween(f->t, EASED, lid, COUNT(lid));
V place = mix(a, b, TWEEN(f->u, SMOOTH, {0, 0}, {.3f, .2f}, {1, 1})); // how far on the way from a to b
```

`EASED` is for what goes and stops, one move after the other; `SMOOTH` for a path or a turn that goes on
through its keys; `STRAIGHT` for even speed. A place that goes its own way in x, y and z takes three. `SMOOTH`
begins and ends at rest: for a move that is under way when the shot begins, put a key before 0, and one after
the end if it goes on. With `f->clock` in place of `f->t` it runs on across a cut. `paint` may call both, on
the chip as well.

### A long take

Strokes that keep their size while the camera goes from far to near and back in one shot, or in several that
must join without a trace:

1. Give **every** material `LIFTS`, also `[GROUND]`. `NEARSIZE` beside it does no harm and has no effect.
2. In pieces: shots in a row with the same `.take` are planned and built as one: the plan's 13 cameras, ground,
   marks, scenery, haze and the big shadow map. A moment looks the same as the end of one piece, as the start of
   the next and in one long shot. In a run all of it is built once for the take; a piece that is drawn by itself
   builds all of it again.
3. So `begin`, `scenery`, `casters` and `ground.height` must not ask which piece it is; `scenery` runs at the
   middle of the take. `f->inside` must be the same in all pieces. Time goes by `f->clock`, not `f->t`.
4. Without `.take` pieces differ at the join in the ground mesh and its outline, in what `scatter` and
   `camera_near` say, in the place of the big shadow map, and in haze and stroke size of things without `LIFTS`.
5. With `LIFTS` on the ground, or `.take`, the camera is asked for four times a second (1024 times at most) for
   mesh, marks, `camera_near` and `scatter`. `stroke_size()` and `f->plan` keep their 13 cameras, so what has
   neither `LIFTS` nor `NEARSIZE` gets rough sizes in a take of minutes.
6. Haze and `s->dist` go by the distance now, of the middle of the stroke. A paint gets `s->p` on the middle line
   of the stroke; with `STEADY` the pixel itself.
7. Marks of a `LIFTS` ground ask `ground.kind` in every frame, so the ground may change its kinds during the take.
   Its height may not: ice or a flood is a thing of its own.
8. **Things that grow**: give `tri()` the places on the finished thing as `la lb lc` and set `LOCAL`; the strokes
   stay and more of them come. If the whole thing is scaled instead, its strokes are chosen anew while it grows,
   at the right size. `box()` and `lump()` count from their middle: when they grow, strokes slide.
9. What is narrower than a stroke breaks into dabs, like a road of 6 m seen from 600 m. Build it as a thing.
10. When the camera rushes, strokes of a `LIFTS` ground do not turn along the way, as those of other grounds do.
11. The big shadow map reaches 900 m to each side; beyond it nothing throws a shadow. `Film.early` takes `LIFTS` away.

**Strokes that bend**, round a ball, along a river: `Material.flow`; it brings `LIFTS` along. It gets `s->p` (and
`local`, `n`, `id`) and `w->width`, and fills in the rest: where the spot lies along and across the strokes, in
metres on the surface, and the steps in the world that belong to it. It must say the same whenever it is asked for the
same spot, and `along` and `across` must be right, or strokes go in pieces instead of whole. If both are left out,
the engine finds them (`feel_out` in `both/lifts.onda`): it asks the flow at two more places on the same triangle,
.15 of a stroke's width away, and near the edge of a row on the other side, too, so up to four. So the flow may
look at nothing but the spot it is given. On a face along which `s` stands still a stroke is as long as the face. That saves working them out by hand, and time where they are
dear; a flow that is quick itself is quicker with them. Where rows get
shorter (rings on a ball) take the length at the middle of the row, `mid_row(w->t, w->width)`, for all of it. In a
paint `s->s` and `s->t` are the middle of the stroke, the same for all its points.

**Strokes that are missing**: rain, mist, a wheel that spins. The paint of a material with `FADES` sets `s->fade`,
the share of strokes that are not there; `LIFTS` comes along. Where one is missing, and in the gaps that otherwise
show `under`, one sees what is behind. Each stroke has its own number and goes when `s->fade` passes that, always the
same first: a `fade` that rises slowly takes them away one by one, one that changes over the surface makes an edge of
stroke ends, a `flow` carries the pattern along. With `fade` 0 it is a surface like others, but for its outline and
the gaps. Such a veil can be a few triangles across the whole picture.
- `draw_veils` paints it after surfaces and marks, before travel blur, powder and lines, against the depth that is
  there. A point is there or not, so veils need no order: the nearest stroke is seen. A stroke that `LIFTS` is just
  bringing or taking away is not mixed in as elsewhere, but grows from its middle to its ends.
- It throws no shadow and has no outline. Pass 1 shows it as a shape without gaps. It is not for the ground, and an
  `early` film does not have it.
- Each veil costs as much as another picture's strokes with `LIFTS`, for all of its points that nothing hides,
  also for those where a stroke is missing.
- One that is meant to pass through things, as mist among trees, says so with `THROUGH` (`.through`); `onda sheet`
  is then silent about it. It draws nothing otherwise.

A whole film with all of it:

```c
#include "onda.h"

enum { GRASS, STONE, BARK };
enum { TOWER = GROUND + 1, BALL };
static const Look looks[] = {{.ink = {[GRASS] = {{.7f, .8f, .3f}, {.3f, .6f, .4f}, {.1f, .3f, .5f}},
                                      [STONE] = {{1, .8f, .6f}, {.7f, .5f, .7f}, {.4f, .3f, .6f}},
                                      [BARK] = {{1, .5f, .3f}, {.8f, .3f, .3f}, {.4f, .2f, .5f}}},
                              .band = {{1, .9f, .6f}, {1, .8f, .6f}, {.9f, .9f, .8f},
                                       {.6f, .8f, .9f}, {.3f, .7f, .9f}, {.2f, .6f, .9f},
                                       {.1f, .4f, .9f}},
                              .haze = {.6f, .7f, 1}, .under = {1, .5f, .2f}}};
static const V ball = {30, 14, 0};

static float height(float x, float z) { return 9 * noise(x / 90, z / 90, 1); }

static void round_the_ball(const Frame *f, const Spot *s, Course *w) { // rings, one above the other
  V d = sub(s->p, ball), up = v3(0, 1, 0);
  float r = len(d), out = fmaxf(hypotf(d.x, d.z), .01f), high = asinf(clamp(d.y / r, -1, 1));
  w->t = high * r;                                      // across: metres up over its skin
  float ring = fmaxf(cosf(mid_row(w->t, w->width) / r) * r, .1f); // one radius for the whole row
  w->s = atan2f(d.x, d.z) * ring;
  w->around = 6.2831853f * ring;
  w->along = mul(v3(d.z, 0, -d.x), 1 / ring);           // what one more on s is in the world
  w->across = mad(mul(up, out / r), v3(d.x, 0, d.z), -d.y / (r * out));
}

static const Material materials[] = {
    [GROUND] = {"grass", GRASS, ROUND | LIFTS, .gap = -1},
    [TOWER] = {"tower", STONE, LOCAL | CASTS | LIFTS},
    [BALL] = {"ball", BARK, NOCREASE, .nib = 14, .length = 6, .flow = round_the_ball},
};

static void scenery(Frame *f) { // the same for all pieces: may not ask for f->shot
  lump(f, ball, 9, 1, 0, 1, 0, v3(0, 1, 0), 32, 24, (Part){BALL});
}

static void world(Frame *f) { // a tower that grows; la lb lc keep its strokes where they are
  float high = 4 + 3 * f->clock;
  V foot = v3(-14, height(-14, 0) - 1, 0), x = v3(12, 0, 0), y = v3(0, high, 0), o = {0, 0, 0};
  V n = v3(0, 0, -1), a = foot, b = add(foot, x);
  tri(f, a, b, add(b, y), n, n, n, o, x, add(x, y), (Part){TOWER});
  tri(f, a, add(b, y), add(a, y), n, n, n, o, add(x, y), y, (Part){TOWER});
}

static void fly(Frame *f) { // from 400 m down to 3 m and up again
  float away = 3 * powf(400 / 3.f, fabsf(f->clock / 6 - 1)); // clock, not t: it runs on
  use_look(f, 0);
  f->sun = norm(v3(-.6f, .5f, -.6f));
  V from = v3(0, height(0, -30 - away) + away * .7f + 2, -30 - away);
  camera(f, from, v3(8, 12, 0), 50, 0, 0);
}

static const Shot shots[] = {
    {5, fly, "down", .take = 1}, {3, fly, "low", .take = 1}, {4, fly, "up", .take = 1}};

const Film film = {.shots = shots, .n_shots = COUNT(shots), .looks = looks, .n_looks = COUNT(looks),
                   .materials = materials, .n_materials = COUNT(materials),
                   .ground = {.height = height}, .haze = {.near = 200, .far = 3000},
                   .scenery = scenery, .world = world};
```

### Surfaces that draw their own strokes

The engine sizes strokes once per shot by the closest the camera comes, and lays them out in straight rows.
That fails on a planet, on a sky of the film's own, on water up to the horizon and on anything seen from very
far and very near in one shot: giant strokes here, dust there. `LIFTS` and `flow` ("A long take")
do most of that. For what they cannot do the paint function draws the strokes, and the engine's are switched off:

```c
[GLOBE] = {"globe", .flags = OWNLIGHT | EVEN | STEADY | NEARSIZE | NOEDGE | NOCREASE, .gap = -1,
           .paint = paint_globe}
```

`EVEN` takes away the brightness of the engine's strokes, `.gap = -1` the paper between them, `STEADY` their
shifting of `s->p`, which is then the very place of the pixel. With these three the engine does not look for
its own strokes at all: it asks the paint once for each pixel, not twice near a change of width, and `s->jn`
is 0. `OWNLIGHT` takes away tone and shadow; without it `s->tone` and `s->shadow` are those of the pixel.
`NEARSIZE` makes `s->dist` the distance now. Add `RIDES` where the travel blur must not smear it, and set
`s->glow = 1` against the haze. `la lb lc` are free for the film's own use.

**How a paint finds its stroke**: `stroke_of()` in `workspaces/the-long-way-out/space.c`. It is given a place
on the surface as two numbers, `s` along the strokes and `t` across, and the width and length of a stroke.
`t / width` gives the row; a random shift of that row and `s / (width * length)` give the stroke in it. Row
and number seed `rnd()` for its brightness, its luck and its round end. It returns the place on the stroke's
middle line where the colour is to be taken.

**The stroke decides, not the pixel.** Work out colour, light and day or night at the returned place, once for
the whole stroke. Then an edge between two colours is made of the ends of strokes; decided at the pixel it
cuts through them.

**Width**: choose it in 1/1080 of the picture's height,
`want = units * f->cam.cy / 540 * distance / f->cam.f`, in the unit of `s` and `t`. It must not follow the
camera smoothly, or all strokes slide. `widths_for()` allows only widths a factor of two apart. Over the last
30% of the way to the next it returns both with their shares; draw both and mix the colours. At the step the
second has become the first, so nothing jumps.

Traps:

- The seed must not depend on which of the two widths it is, or every stroke changes at the step.
- A pattern that closes, round a globe or the sky, needs a whole number of strokes in the round: `around`.
- Rows that move by themselves need the middle of the same row that `stroke_of()` finds: `row_middle()`.
- Near a pole a turn is short. Shrink `s` by the cosine of the latitude of the row's middle, not of the pixel.
- On a ball of fewer than some 60 pixels at 720p the strokes sparkle: give it plain colours.
- The film's `even()` and its `local` corners at (0, 0, 0) did by hand what `EVEN` does. A new film needs
  neither.
- On the graphics chip the paint must keep to section 9.

**Water.** The ground cannot move, so a sea is a mesh of `tri()` made in `world`: squares of 2 m where the
camera is, each row outwards a fifth wider, to the horizon, and none under the land. Its height is a sum of
three sines of place and clock that dies out where the squares get coarse; the normals come from the same
function. `NOEDGE | NOCREASE`, strokes level (`.along = {1, 0, 0}, .across = {0, 0, 1}`, nib 13, length 8, gap
.3) and the engine's own strokes are enough while the camera stays about as near. The paint takes the ink by
the height of the wave, mixes in the sky's low band with distance, and sets foam where `height(x, z)` is just
below the water. A lamp's reflection is a narrow strip towards the camera, broken up with `noise()`.

### Sound

A picture depends only on its shot and time, a sound likewise. But a room and a limiter remember, so the sound
is made once for the whole film, in one go: `film.sound` gets the whole track, silent, and fills it. There are
no instruments and no toolbox. `begins[i]` is the sample at which shot `i` (from 0) begins, `n` is the number
of samples in the film, both at the film's rate of pictures: what a shot shows `s` seconds after its beginning
sounds at `begins[i] + s * ONDA_SOUND_RATE`. A knock and its picture should use the same constant.
`film.begin` does not run before it: what `begin` sets, the sound does not find.

```c
static void sound(float (*track)[2], int n, const int *begins) {
  int at = begins[4] + (int)(LANDS * ONDA_SOUND_RATE); // shot 5; its scene uses LANDS, too
  for (int i = 0; i < ONDA_SOUND_RATE && at + i < n; i++) {
    float t = i / (float)ONDA_SOUND_RATE, v = .5f * expf(-6 * t) * sinf(6.2832f * 70 * t);
    track[at + i][0] += v;
    track[at + i][1] += v;
  }
}
```

It runs in C on one core, in a program of its own, also when the graphics chip draws: `double`, `static` and
`malloc` are allowed there. The same rules as for pictures: no `rand()`, no clock, no file. A value that is no
number is made silent, one beyond 1 is cut off, and the command says how many there were and where the first
is. A second of room lies before and behind the track; a sound that writes there is told how many samples too
far it went.

## 3. Materials and shading

### From stroke to colour

For each stroke the engine works out the place, the shadow and the tone. Then: `paint(f, &s)` or, without one,
`f->ink[material.ink][s.tone]`; then `light(f, &s, c)` if the film has one; then haze. For the ground without
a paint function the ink is `kind(p, n)`.

Colours for a time of day live in a `Look`. `use_look(f, 1.25f)` mixes looks 1 and 2 (a number outside the
list counts as the nearest in it) and writes the results into `f->ink`, `f->lit`, `f->sky.band`, `f->haze` and
`f->under` **once per frame**. Half way between two looks inks and sky bands get a small boost, because mixing
makes them grey. A film may change `f->ink` and `f->sky` after `use_look`. Sierra does so in `hour()`
(`looks.c`) for sun rings, disc, clouds and stars, which it chooses by the hour and does not mix.

The sky stands still unless the film turns it: `f->sky.drift` says how far the clouds have gone round by now, and
with them the strokes of the sky, `f->sky.turn` the same for the stars, round the point overhead. The sun with its
disc and rings and the heights of the bands stay; clouds and the disc hide the stars. A turn is 6.2832, and the
strokes meet after it, so `f->sky.drift = 6.2832f * f->u` takes the clouds round once in a shot and ends where
it began; more turns do no harm.

A `paint` function returns its own colour for a stroke, usually `f->ink[INK][s->tone]` with something on top.
It sets `s->glow = 1` for things that shine and `s->plain = 1` where ground marks should have no accents.
`light` comes after it, for every material: in Sierra the headlight and the glow of the windows.

With `engine = metal`, `paint`, `light`, `ground.kind`, `path.x` and `path.y`, with all they call, run on the
graphics chip. What they must avoid there is in section 9.

### Haze, light and OWNLIGHT

Haze goes by the closest the camera comes to a thing during the shot, like the strokes, so it does not creep
over still things while the camera moves. `HAZENOW` and `LIFTS` use the distance now. `f->fog` gives one
shot, or a moment of it, another haze than the film's. An `OWNLIGHT` material always has
the lit tone and takes no shadow; `s->glow = 1` in its paint function also keeps the haze off.
`s->haze` is the share that would be mixed in there: `mix(c, f->haze, s->haze * .5f)` is a lamp that shows half through it.
The share goes in steps of a seventh, so that a stroke has one colour. A material with `LIFTS`, where a stroke
has one distance, and a `haze` of its own (not 1) gets it without steps. A thing is lit from
`nl` .36 and half lit from .06, so under a sun lower than 21 degrees level ground is half lit; `f->lit_from` and
`f->half_from` move these limits. When `inside`
is set there is no shadow of the sun at all.

### What `early` keeps

`Film.early = 1` makes the engine do these things as its first version did. Only the first film sets it, in
C and in Onda (`early = true` in the `film` block); its frames would change without it. A new film leaves it
out.

| | early | otherwise |
| --- | --- | --- |
| shadows | tested .9 m and a stroke off the surface, so nothing under about 1.5 m throws one; still things only in the big map | tested one map point off the surface; still things in both maps |
| haze | from where the camera is halfway through the shot | from the closest it comes |
| `OWNLIGHT` | has a dark side and shadows, tested with the slope of the pixel before | always lit |
| `seen()`, `seen_ever()` | balls at the edge of a wide view are missed | not missed |
| `seen_ever()` | asks the 13 planned cameras | more of them on fast pans and passes |
| ground marks | only in the middle square of the land | everywhere on it |
| `LOCAL` | shadows and strokes on a turned thing go by the world's directions; no use on a `box()` | they go by the thing's own |
| lines | seen through what is up to 2.2 m, and 30%, nearer | through no more than three of their widths |
| an edge two triangles share | may leave out single pixels, and what is behind shows | closed |
| light at the edge of a round thing | in places that of its far side | its own |
| powder | thins out 3 m before what it touches | thins out within its own radius |
| shapes of material `GROUND` | `la.x lb.x lc.x` are the stroke sizes at the corners | the engine works them out |
| the place that a paint is given | where the ray through the pixel's corner meets the depth of its middle: up to half a pixel off the surface | on the surface |
| places on a long thin triangle | `Spot.local` is centimetres off from about 100 times the width on; from 1000 times on it and the normal are rounding errors | right (section 5, traps) |
| the edge of a shadow | up to a hundredth of the triangle's height too far out, so it depends on how a shape is cut into triangles | at most half a map point too far out |
| what reaches the small shadow map | triangles whose first corner, and lines whose first end, lie near | all that reaches into it |
| large triangles that pass the camera | metres too deep, on a square of 10 km up to kilometres; where two of them meet, single pixels of what is behind | right, and closed |
| `draw_disc()` with a radius above the picture's width | nothing | the part in the picture |
| `tree()` with a seed above a million | its sides part, and with 100 million it is gone | like any other |
| stars where a cloud or the disc of the sun or moon is | shine through | hidden |
| paper, and the grain in the edges of strokes and powder | blends the four nearest corners of a lattice: soft squares, seen in calm skies at 4K; the paper comes again after 2048 pixels there | every corner is a round spot, so there are no squares; the paper's coarser patterns repeat only outside the picture |

### Sierra's materials

The numbers are the reference's; 9 is not used.

| No. | Material | Flags | along / across | nib, length | gap | outline | haze |
| --- | --- | --- | --- | --- | --- | --- | --- |
| 1 | ground | ROUND | | | -1 | | |
| 2 | train | NEARSIZE RIDES CASTS LOCAL STEADY HAZENOW NOCREASE UNSMEARED | (0,0,1) / (.45,1,0) | 13, 16 | .25 | | |
| 3 | concrete | | | | | | |
| 4 | steel | | | | | | |
| 5 | snowcap | ROUND LOCAL NEARSIZE RIDES NOCREASE | (.8,.2,.55) / (-.25,1,.4) | 20, 4 | | .90 | .5 |
| 6, 7 | tree, bush | ROUND | | | | | |
| 8 | rock | ROUND LOCAL FACETS | | | | | |
| 10 | tunnel lining | NOCREASE OWNLIGHT | | | | | |
| 11, 13 | dark, wheel | NEARSIZE | | | | | |
| 12 | rail | NOEDGE GLEAMS | | | | | |
| 14 | lamp | OWNLIGHT STEADY NOEDGE NOCREASE | | | | | |
| 15 | sleeper | | | | | | |
| 16 | slab | NEARSIZE RIDES | | | -1 | | |

A `Part` adds flags for one piece: `NEARSIZE`, `RIDES`, `CASTS`. They are OR-ed with the material's and packed
with `grain` into one byte, so a triangle is 112 bytes.

- Train, wheels and the boxes of the tunnel mouth: `RIDES | CASTS`. In the reference this was "id 900 to 999".
- Rock that moves (stones dancing on the track bed, falling chunks): `NEARSIZE`. That was "rock with id 5700
  or more".
- One bush in ten has an id from 900 to 999 by chance, and so counted as part of the train. That shows in
  moving shots, so `put_bush()` gives those bushes `RIDES | CASTS` as well.

At the start the engine copies the film's materials into a table of 256 and fills in the defaults there. So
inner loops never test for "left out", and a look-up for number 255 (powder) or an unused number is safe.

### Where the reference's tests for its own film went

| Lines | In the reference | Now |
| --- | --- | --- |
| 522-530 | mesh leaves out tunnel mouths | `ground.hole` |
| 536, 559 | `cell > 3.1f` | unchanged: finest cell is 3 m |
| 557, 565, 2511 | heights 500, 900, 250, 420, 700 | gone: squares of land are tested at their real height (`is_in_sight()` in `ground.onda`), so land may lie at any height |
| 595, 2517, 4774 | land centre and size; root of marks 32768 | `ground.x z size`; the root is the largest power of two not above `size`, and eight more like it round it cover the rest, except in an `early` film |
| 596 | `hood()` by camera place | film `scenery`, using `plan->mid` |
| 620 | `m == M_ROCK` flat faces | `FACETS` |
| 657 | `tree()` always `M_TREE` | takes a `Part` |
| 1691, 1810, 1833, 2477, 3567, 3580, 3584, 4459, 4479 | `M_SKY` | `SKY`, engine constant 0 |
| 1812 | train or id 900-999 casts | `CASTS`, or `f->all_cast` for `dynStruct` |
| 2338, 2418 | `smooth` | `ROUND` |
| 2340 | `dyn` | `LOCAL` |
| 2341, 2348, 2380, 2422, 2423, 2559, 2561, 2564, 2573, 2607 | `M_TERR` | `GROUND`, engine constant 1 |
| 2346, 2347 | `mov`, rock id >= 5700 | `NEARSIZE` |
| 2355-2388 | stroke direction and size | `along across nib length`; default by `ROUND`; else `grain` |
| 2371, 2391, 2530 | distance from the track | `path.x`, `path.bed` (4; marks keep `bed + .5`) |
| 2383, 2587, 4429 | `tT` | `path_dir` |
| 2415 | train, lamp | `STEADY` |
| 2420 | lamp, lining | `OWNLIGHT` with `early` (see the traps in section 5) |
| 2429 | gap colour by material | `gap` |
| 2009-2320 | the big switch | `ink`, `paint`, `light`; distance for haze (2312) `HAZENOW`; puff (2313) `haze` |
| 2577-2596 | marks by ground class | `kind` stored in the mark; `Lie`: sage and scrub tuft 1.7, river along (1,0,.2) 4, ballast plain |
| 2752, 2785 | train, puff, slab, ids 900-999 not blurred | `RIDES` |
| 2753 | rock id >= 5900 | removed: only the unused shot 24 could reach it |
| 2828 | train colour not spread | `UNSMEARED` |
| 3029-3031, 3080 | `C_PUFF`, `M_PUFF` | `powder_ink`; material 255, reserved for powder |
| 3556, 3586 | glint colours; `M_RAIL` | `flare.core`, `flare.warm`; `GLEAMS` |
| 4610-4627 | air streaks follow the track and miss the train | `path_at`, `path_dir`; `Streaks.keep_w keep_h` (2.2, 5) |
| 4496-4498 | line colours of pass 1 | `model` |
| 4561, 4566, 4568 | crease and outline by material | `NOCREASE`, `NOEDGE`, `outline` |
| 3658, 3659, 3701 | shots 1, 4, and a list | film: `beam_soft`, `beam_blocked`, `windows_run`, set in those shots' scene functions |
| 4417 | shot 16 | `!f->inside` |
| 4447, 4609, 4631-4641, 4665, 4673 | shots 15, 3, 16, 1, 21, 22, 0 | film: fields of `Story`, read in `world` and `over` |
| 4511 | tunnel end colours | `sky.opening` |
| 4747 | shots 13, 14 | `f->all_cast` (the same two shots set it) |
| 415, 1796, 4583 | line alpha .98-1 means "tapered"; `curMv` | `Pen.taper`, `Pen.smear`. A tapered line has fade .01 and so casts no shadow; keep both |

## 4. State

- **What the film may see is passed in**: `Frame *f` is the first argument of every function that reads or
  changes the frame. It holds camera, light, colours and settings as plain fields.
- **What only the engine needs** (buffers, triangle, line, powder and mark lists, shadow maps, noise tables)
  is kept at the top level of the file that owns it (in C `static`); the few that C files share are declared in
  `internal.h`.
  `f->scene` points at the lists, so a film never names them.

Why not one context for everything: a process draws one film, one shot at a time, on one thread. A context
would have one instance and would be passed to every inner function for nothing. The part that another
language or a thread would need explicit, the film's side, is already explicit. Reading the camera, colours
and sun through a pointer costs nothing measurable.

**Several shots at once are several processes.** Each owns its memory; a crash in one shot cannot damage
another. The program draws a range of film frames and calls `start_shot()` when the range enters a new shot,
so a single process can also draw the whole film.

The program built from engine and film has the reference's arguments, because `tests/compare.sh` uses them:

```
film W H PASS FIRST END [RATE]     raw rgb24 frames on standard output; END not included; RATE default 24
film W H PASS -n [RATE]            first, end, drawings a second, name; tab separated. Where the hold does not
                                   go into the rate, the third is RATE/HOLD, as 24/5
film W H PASS -s ID:SHARE ...      single moments; ID is Shot.id, or the place from 1; SHARE 0 to under 1
film W H PASS -as NUMBER RATE SHOT:PICTURE...
                                   pictures (from 0) of shots (from 1), each drawn as number NUMBER of the
                                   film, so with the same paper. PICTURE may be the shot's length: what would
                                   follow it
film W H PASS -ask RATE SHOT:PICTURE...
                                   draws nothing: sets each moment and calls film.world, which here says what
                                   `onda ask` wants to know. Without ground and scenery
film -sound [RATE]                 the whole film's sound, a 24 bit wav; no byte if the film has none
film -live FD PLACES W H [RATE]    single pictures, as a window asks for them (section 7, The window)
```

What the film prints goes to standard error; standard output holds only pictures, the list or the sound. A
line break in a shot's name is given as a space.

A program built for the chip (section 9) also takes these, before `W`:

```
film -chip W H PASS ...            the same, drawn by the graphics chip
film -chip -times W H PASS ...     also how long each part of a drawing takes, to standard error
film -chip -nv12 OW OH W H ...     frames for a video encoder: nv12, BT.709, limited range, scaled down
                                   to OW x OH (both even, at most W x H)
film -chip -live FD PLACES W H ... as -live above
film -chip -check                  can the chip draw this film? status 0; or the reason and status 1
```

A program built without Metal refuses `-chip` with status 2. The chip draws up to three drawings at once, so
each gets its own copy of the film's variables that the chip's functions read: at most 10 MB, else the
message names one that is too large. A film keeps its variables as before.

It checks them: `W` and `H` 16 to 16384, both even; pass 1 to 4; rate 1 to 240; frames inside the film. A bad
argument gives one line on standard error and status 2. A failed write or allocation gives status 1. When all
is well it writes nothing to standard error. Status 75: macOS stopped the chip for a reason outside the film, and
the same again may well work.

The edges of shapes and the paper change ("boil") every `max(1, (RATE + 4) / 8)` frames, on twos every `max(1,
(RATE + 3) / 6)`: 3 and 4 at 24.

## 5. The split

### Files of the film

`workspaces/sierra-night-train/`:

| File | What |
| --- | --- |
| `onda.conf` | title and settings |
| `story.h` | places along the track, material and ink numbers, `Story`, what the files share |
| `film.c` | the `Film`, `begin`, `scenery`, `world`, `over` |
| `shots.c` | 25 scene functions in film order, and the list of shots |
| `looks.c` | three looks, the hour, the sky, materials and their paint |
| `terrain.c` | the track, the mountains, ground kinds and their paint, bushes, trees, rocks |
| `train.c` | the train and its paint, headlight, lamps, sparks |
| `structures.c` | rails, wires, viaduct, trestle, gallery, tunnel |
| `snow.c` | cracks, slab, avalanche |

### Map of film.c

Where each line of the reference went. Every line belongs to exactly one row (checked by script).

| Lines | What | To |
| --- | --- | --- |
| 1-6 | includes | `onda.h` |
| 7-33 | vectors, `cl ss mx` | `onda.h` |
| 34-37 | `mix1` (clamped lerp) | plain `lerp` |
| 38-53 | `mix hu h01 fl` | `onda.h` |
| 54-64 | `n2 vn` | `both/noise.onda` |
| 65-66 | `W H S` | `main.c` |
| 67-88 | `NB gf gm gl mknoise NT` | `grain.onda` |
| 89-96 | places along the track | `story.h` |
| 97-105 | `tX tY` | `terrain.c`, as `film.path` |
| 106-108 | `tT` | `both/camera.onda` `path_dir` |
| 109-110 | `quA quT` | `Story` |
| 111-120 | `trk` | `terrain.c`: the shake, then `path_at` (`both/camera.onda`) |
| 121-232 | `foot ridge onbridge gorgeC bowl bowlH Hh Hq` | `terrain.c`; `Hq` is `height`, `o` is always 5 |
| 233-266 | material and ink numbers | `story.h`, minus the bird |
| 267-331 | `PAL SKY TMUL HAZE UNDER` | `looks.c`, minus the bird's rows |
| 332-334 | `LK La Lb Lf` | `glue.c`, inside `use_look` |
| 335-336 | `sunline SUN_` | `Frame` |
| 337-352 | `setlook viv pal tmul` | `looks.onda` `set_look` |
| 353-354 | `NIGHT` | `Story.night` |
| 355-398 | `Prim P np tri quad obox` | `lists.c`; `shapes.onda` |
| 399-404 | `tbox` | `structures.c` |
| 405-423 | `Line L line`, `curMv` | `lists.c`; `Pen.smear` |
| 424-436 | `Cam C tocam ray`, `camV` | `camera.c`; `both/camera.onda` `to_camera` |
| 437-448 | `visAll vis` | `both/camera.onda` `seen` |
| 449-504 | `camS refO refF pxrAt path2 visAny`; `nStat` | `both/camera.onda`: `stroke_size`; `views.onda`: `camera_near`, `seen_ever`; `lists.c` |
| 505-569 | `patch quadt` | `ground.onda`; 522-530 to `terrain.c` `hole` |
| 570-593 | `hood` | `terrain.c` |
| 594-599 | `terrain` | `ground.onda`; the `hood` call to `scenery` |
| 600-634 | `blob` | `shapes.onda` `lump` |
| 635-647 | `puff` | removed |
| 648-660 | `tree` | `shapes.onda` |
| 661 | `clearR clearB` | `Story` |
| 662-681 | `Inst IN inst` | `lists.c` groups |
| 682-777 | `scatter` | `terrain.c`, three `put` functions; the `CELLS` loop to `shapes.onda` `scatter` |
| 778-984 | `TL zN hasTrain bankA prof trBlur hop tp train trainCol` | `train.c`; variables to `Story` |
| 985-987 | `T0` | removed |
| 988-1249 | `collapse0 tailAt shZ0 shV shT structures tunnel` | `structures.c`; variables to `Story` |
| 1250-1623 | falcon | removed |
| 1624-1732 | `zb idb grp col rtri raster` | `raster.onda` |
| 1733-1862 | shadow maps | `raster.onda`, `both/shadowed.onda`; `sme smon dynStruct` to `Frame` |
| 1863-1868 | `boil tunl headl hlSoft hlOcc mvT headP headD` | `main.c`, `Frame.inside`, `Story` |
| 1869-1903 | `st warp dn` | `both/strokes.onda`, `both/pixels.onda`, `marker.c` |
| 1904-1906 | `starson sunR cloudson` | removed; `Sky.disc_size`; `Sky.clouds` |
| 1907-1972 | `skyCol skyst` | `both/sky.onda`; colour choices to `looks.c` |
| 1973-1975 | `zc` | removed |
| 1976-1998 | `tclass` | `terrain.c`, as `kind` |
| 1999-2005 | `tone` | `both/sky.onda` |
| 2006-2008 | `avT avOn` | `Story` |
| 2009-2019 | `shade`, start | `both/paint.onda` |
| 2020-2060 | ground | `terrain.c` `paint_ground` |
| 2061-2067 | train | `train.c` paint |
| 2068-2105 | concrete to slab | `looks.c` paints |
| 2106-2245 | bird | removed |
| 2246-2264 | lining to wheel | `looks.c` paints |
| 2265-2308 | headlight, window glow | `train.c`, as `light` |
| 2309-2320 | haze | `both/paint.onda`, `both/surface.onda` |
| 2321-2330 | `bary` | `both/runs.onda` |
| 2331-2332 | `smearK smearD` | `main.c` |
| 2333-2484 | `surf stroke` | `both/surface.onda`, `both/runs.onda`, `both/strokes.onda` |
| 2485 | `camp` | removed |
| 2486-2541 | `Mark pxrLo node` | `ground.onda` |
| 2542-2610 | `marks` | `both/marks.onda`, `marker.c` |
| 2611-2695 | `drawline disc` | `after.c`, `both/after.onda` |
| 2696-2723 | `wipe` | removed |
| 2724-2847 | `worldBlur impact` | `after.c`, `both/after.onda`; `impact` is `flash` |
| 2848-2853 | `Shot` | `onda.h` |
| 2854-2860 | `BIRD12 birdy` | removed |
| 2861-2886 | `SH NS` | `shots.c`; the numbers become `Shot.id` |
| 2887-2889 | `mode outb noshake` | `main.c` |
| 2890-2925 | `look` | `camera.c` `camera` |
| 2926-2928 | `airA airC airN` | `Story` |
| 2929-2942 | `Pf PF powder` | `lists.c` |
| 2943-3084 | `renderPowder` | `after.c`, `both/powder.onda` |
| 3085-3217 | `avJ slF slLag wvF wvTop avPassed aground dust block slide wave` | `snow.c`; variables to `Story` |
| 3218-3237 | `cloudTrack` | removed |
| 3238-3242 | `chunk` | `snow.c` |
| 3243-3331 | `ejecta bolt` | removed |
| 3332 | `chX0 chZ` | `story.h` `BOWL_X BOWL_Z` |
| 3333-3373 | `slide2 slideCloud` | removed |
| 3374-3386 | `hmax` | `terrain.c` `above` |
| 3387-3390 | `hn` | `land.c` `ground_normal` |
| 3391-3510 | `SLX chW crackline sift slab` | `snow.c` |
| 3511-3527 | `runners` | removed |
| 3528-3636 | `focusLines glint` | `after.c`, `both/after.onda` |
| 3637-3643 | `bpass`; bird leftovers; `dry` | `main.c` (`bpass`); the rest removed |
| 3644-3704 | `frame`, resets | `main.c` defaults; the film's own in `begin` |
| 3705-4325 | shots 0 to 23 | `shots.c`, one function each; debris loop of shot 14 to `structures.c` |
| 4326-4363 | `case 24` | removed |
| 4364-4414 | shot 25 | `shots.c` |
| 4415-4433 | camera lift, punch, travel | `main.c` |
| 4434-4437 | headlight aim | `train.c`, first in `world` |
| 4438-4473 | portal boxes, hiding trees, structures, train | `film.c` `world`; the boxes are `structures.c` `tunnel_mouth` |
| 4474-4479 | shadow, raster, groups | `main.c` |
| 4480-4574 | the pixel loop | `marker.c`, `both/pixels.onda` |
| 4575-4606 | marks, blur, powder, lines | `main.c`; lines to `after.c` |
| 4607-4630 | air streaks | `after.c` `draw_streaks`; the call to `over` |
| 4631-4655 | sparks | `train.c`, called from `over` |
| 4656-4695 | headlight star | `train.c`; drawing from 4678 on to `after.c` `draw_star` |
| 4696-4702 | flare, flash, focus | `main.c` |
| 4703-4721 | paper and output | `both/after.onda`, `after.c`, `main.c` |
| 4722-4776 | `prep` | `main.c` `start_shot`; `structures` is `film.casters` |
| 4777-4844 | `main` | `main.c` |

### Unused code that was left out

About 900 of the 4,844 lines never ran. A trimmed copy without them passed `tests/compare.sh`.

- Falcon: 1250-1623 whole, `case M_BIRD` 2106-2245, the `M_BIRD` tests at 2270, 2297, 2752, 2786, 2828,
  `C_BIRD` 264 and its palette rows. Material number 9 was the bird's.
- In `frame()`: the bird's variables and the blocks that only feed them (3681-3684 to 4420). They only read
  state, or save and restore `quA`.
- Never called: `zc` 1973, `wipe` 2696, `bolt` 3294, `slide2` 3333, `slideCloud` 3368, `runners` 3511.
- Only for `case 24` (4326-4363), which is not in the shot table: `puff` 635, `cloudTrack` 3218, `ejecta`
  3245, and the rock test in 2753.
- Set or declared, never read: `T0` 987, `starson` 1904, `camp` 2485, `wA wC wR` 3675, `bfr hasB bpC bdC bfs
  bfb bWG` 3637-3641, `BIRD12` and `birdy` 2854-2860. Always 1: `bankA`. Set but without effect in all shots
  but 3 and 16: `airA airC airN`.
- No effect: 3874-3882 (result thrown away), 4232-4233 (overwritten), 4443-4445 (sets 1 to 1), the `.0f` mix
  in 2089.

### How it was checked

`make strict` builds the Sierra film with `tests/strict.flags`; `tests/compare.sh` compares it with the
reference built with the same flags. After every change to `engine/`:

    make strict && tests/compare.sh            # 158 frames of all shots, passes and sizes; half a minute
    tests/compare.sh --full 14                 # every frame of one shot, 1 to 25
    make strict-onda && tests/compare.sh build/strict/film-onda    # the same film written in Onda
    tests/engine.sh                            # small films, by their pixels; half a minute

`tests/engine.sh` looks for what the first film cannot show: small things, wide lenses, fast pans, a moving
sun, land far from height 0, bodies turned from a profile, values through keys, the film's clock, mistakes.
Its films are in `tests/films/`: flat pure colours, one scene for each question, so that counting red or blue
pixels answers it. It also runs every scene with the sanitizers. Give it another engine's folder to try the
checks on that one.

`tests/wild.sh BASE [COUNT]` looks for what nobody thought of: it draws films made up out of numbers
(`tests/films/wild.c`), a third of them with numbers far too large and a third with some that are none, with this
engine and with that of the Onda in `BASE`, and compares pictures, sound, words and exit status. It is for a
change that must not change any picture and is not part of `make test`: 200 films take some minutes. It names
apart the films where C itself leaves open what becomes of a number, as a float too large for an `int`; a real
fault can hide behind that, so look at new ones.

`engine/` must name nothing of a film. This may find only general examples in comments: `grep -rniE
'train|track|snow|avalanche|slab|tunnel|gorge|viaduct|trestle|sierra' engine`

### Traps

- **Order is part of the picture.** Of two triangles at equal depth the first added wins; lines and powder are
  drawn in the order added. Keep the order: scene, then portal boxes, structures, train.
- **The slope left over from the last pixel.** In an `early` film an `OWNLIGHT` material does not set
  `last_slope` in `marker.c`, so its shadow test uses the previous pixel's. Dropping this changes one pixel of
  film frames 2192 and 2217. It is reset to .5 before the pixel loop, so that no frame depends on the one
  before.
- `plan->mid` is the camera at `.4995` of the shot; the film's state in `scenery` and `casters` is that of
  `.5`.
- `rails()` leaves out the sleepers when the camera is fast (`len(f->velocity) >= 60`). During `casters`
  the velocity is 0, so they are in the still shadow map.
- `track_ripples()` works out the camera **before** it sets `now.shake`. After that every `track()` heaves.
- `slab_lets_go()` leaves `now.snow` unset although it calls `slide()`: the ground there keeps its colours.
- A line with any `Pen.fade` casts no shadow. The tapered lines on the snow have .01 for that reason.
- **Pass 1 differs below 1080 rows.** The reference draws no edges there, the engine does. So
  `tests/moments.txt` compares pass 1 at 1920x1080.
- The release flags include `-ffast-math`, which removes `isnan()`, `isfinite()` and any plain test of the bits.
  Use `is_number()` of `internal.h`. For that reason `tests/engine.sh` tries the mistakes with the release
  flags.
- When a frame differs, compare pass 2 first: passes 3 and 4 can paint over a wrong pixel.
- Compile the strict build without `-flto` and with exactly `tests/strict.flags`. `-fwrapv` matters: seeds
  overflow. So does the `-fno-builtin-*` list: from `-O2` clang merges `sinf(x)` and `cosf(x)` in one function
  into `__sincosf_stret`, which rounds differently for about 8% of all values. Moving a sine or a cosine to
  another function would then change pixels.
- The release build uses `-ffast-math`, so its bytes may differ from the reference's release build. Only the
  strict build is compared.
- Linux does not draw the Mac's bytes: glibc's `sinf`, `powf` and the like round some values differently.
  Compare strict frames on one machine only (section 8).
- The order in which a call's arguments are worked out is not defined, and gcc on x86 goes right to left: never
  `f(wait_child(&status), status)`.
- **A number that is none.** In Onda `max(a, b)` and `min(a, b)` give `a` if `b` is no number, and no number if
  `a` is none; C's `fmaxf` always gives the other. So the one that surely is a number comes first:
  `max(1e-3, stretch)`. Where the ends of a slice come from a float ask `is_number()` first, for `-ffast-math`
  may order such numbers in any way, and a slice that ends before it begins ends the film.
  What gets a place, a size or a direction from it is not drawn. Then `still`, `sheet`, `render` and `play` say so, once
  in a shot for each line: `film: shot 2 "...": film.onda:41, skin: some of its points are no numbers, and it is not
  drawn there (9 of 81, the first in row 0, column 8).` (`engine/lost.c`). `onda check` draws nothing and cannot
  know. The colours that a `paint` gives are not looked at.
- Under `-ffast-math` clang drops a NaN that it can work out while compiling, so a test that needs one takes a
  value from a `volatile`.
- **Two large numbers that are almost equal leave only rounding.** So `fill()` in `raster.onda` counts from the
  farthest corner, since one just before the camera may lie millions of pixels away; `plane_between()` in
  `both/runs.onda` takes cross products instead of `aa * bb - ab * ab`; and an edge that two triangles share is
  cut at the near plane from the same end, so that both cut it alike. `early` films keep the older ways.
- **Which side of a line?** A cross product of floats gets the wrong sign where three corners almost lie in one line, and
  with `-ffast-math` and fused multiply-add even where they do. The window frames of `plate` lost their holes by that. So
  `turn_left()` in `language/own/shapes.onda` is C (`onda-film.h`) and works in doubles, which hold the products of two
  differences of floats without rounding: its sign is right in every build.
- **A long thin triangle blurs places.** `Spot.local` comes from where the pixel lies in its triangle, and
  floats run out: on a strip .1 m wide about 100 m from the origin it was wrong by up to .001 m at 320 times
  its width and .006 m at 1000 times. A film that calls `tri()` or `quad()` with paint by place on something
  longer than that should cut it. (In an `early` film it is .006 m at 80 times already, .1 m at 320 and 17 m
  at 1000.) `lathe()` cuts at 32 times the width; the pictures of `tests/films/lathe.c` are the same without.

## 6. A workspace

| File | |
| --- | --- |
| `onda.conf` | marks the folder as a workspace; settings |
| `film.c` | the film, in C. Every `*.c` in this folder (not in subfolders) is compiled |
| `film.onda` | in its place for a film in Onda. All `*.onda` in this folder are the film |
| `CLAUDE.md`, `AGENTS.md` → `CLAUDE.md` | short: how to render, how a film is built up, the rules, where `onda.h` and this guide are |
| `.gitignore` | `/.onda/` and `/out/` |
| `out/` | finished videos and stills |
| `.onda/` | build and pieces; safe to delete |

`onda.conf` has one `key = value` a line; `#` starts a comment line; spaces round key and value are dropped.
An unknown key, a key given twice, a missing `=` or a bad value is an error with the line number.

```
title = The squirrel and his wonderous forest
size = 720p        # 480p 720p 1080p 4k, or WIDTHxHEIGHT (both even)
fps = 24           # 12 to 60
quality = normal   # draft normal high
engine = metal     # c, or metal: the graphics chip of a Mac
encoder = x264     # x264, or hevc: H.265 by the video encoder of a Mac
```

After the other values ` #` starts a comment; a title takes the whole line. Width and height go from 16 to
12288 pixels. Only `title` is required; the others default as shown, but for `engine`: without a line it is `metal`
on a Mac and `c` elsewhere, as `onda new` writes it.

`onda new workspace -n "NAME"` makes a folder in the current folder; the film in it is in Onda, with
`--language c` in C. `.c` and `.onda` files side by side are an error. The folder name is the title with A-Z
made small, apostrophes dropped (the curly one too), every other run of ASCII characters that are not
letters or digits turned into one `-`, and `-` trimmed from the ends; letters outside ASCII are kept. It is
cut at a `-` to at most 60 bytes, or, in one long word, before the letter that does not fit. So "The
squirrel and his wonderous forest" gives `the-squirrel-and-his-wonderous-forest`. An empty result, a control
character in the name, or a folder that exists is an error, and nothing is changed. The files are written to
a temporary folder beside it, which is then renamed. In the templates `@TITLE@` and `@DRAW@` (the engine)
are replaced. No path of this machine is written into a film. It does not run git.

**Finding things.** The workspace is the nearest folder upwards from the current one that holds `onda.conf`.
The engine is found from the command itself: the real path of the running `onda` (links followed) is
`ROOT/bin/onda`, and `ROOT/engine` and `ROOT/templates` lie beside it. `ONDA_HOME` overrides `ROOT`. So a link to
`bin/onda` in a folder that is on the PATH is all the installation there is.

## 7. The `onda` command

`cli/`, plain C and POSIX, and since `onda sheet` also Onda, built to `bin/onda` by `make`, which first builds
`bin/onda-language`: every film needs both, as parts of the engine are written in Onda. `tests/cli.sh` tests it with a small stand-in
engine, `tests/cli.sh --real` with `engine/` and `templates/`.

```
onda new workspace -n NAME [--language c|onda]
onda check
onda explain NAME...
onda ask VALUES TIME | TIME-TIME [--every N]
onda render [SHOT | FROM-TO | TIME-TIME] [--size S] [--quality Q] [--pass N] [--jobs N] [--engine E] [--encoder E]
            [--fit LIMIT]
onda gif [SHOT | FROM-TO | TIME-TIME] [--fit LIMIT] [--size S] [--fps N] [--engine E] [--jobs N]
onda sound [SHOT | FROM-TO | TIME-TIME]
onda still TIME [--size S] [--pass N] [--engine E]
onda layers TIME [--size S] [--engine c|metal] [--fps N]
onda sheet [SHOT | FROM-TO | TIME-TIME] [--count N | --every N] [--crop X,Y,WIDTH,HEIGHT] [--all] [--size S]
           [--pass N] [--engine E] [--jobs N]
onda compare [TIME | SHOT | FROM-TO | TIME-TIME] [--with FOLDER] [--crop X,Y,WIDTH,HEIGHT] [--size S] [--pass N]
             [--engine E] [--jobs N]
onda compare --keep
onda play [TIME] [--size S] [--pass N]
onda live [TIME | stop | go | picture [NAME] | changes]
onda shots
onda add [NAME | FOLDER | PICTURE]... [--replace] [--cut] [--name N]
onda new library -n NAME
onda guide [PAGE]
onda help [COMMAND]        # or: onda COMMAND --help
onda --version             # or: onda -v
```

`TIME` is seconds or `minutes:seconds`, such as `1:18.5`. Options override `onda.conf` for one run. Shots
count from 1 in film order. All commands for a film take `--size`, `--quality`, `--engine`, `--encoder` and `--jobs`,
also where they change nothing; only `onda play` refuses `--engine`, for its window always draws with the chip.

`onda guide` lists the pages in `guide/*.md` and those of the film's libraries, `library/*/GUIDE.md`, and says
where the manuals lie on this machine; `onda guide NAME` prints one as it stands. If a page and a library of the
film have one name, the library's is printed; so that this does not happen, `onda add` and `onda new library`
refuse the name of a page. The first line of a page is `# NAME: one sentence`. All that the help says comes from
one table in `cli/help.onda`; `tests/cli.sh` tries every option of it, and looks that none is missing there.

**Libraries.** A library is a folder with `*.onda`, `library.conf` (`version = 1`, `needs = NAME NAME`), `GUIDE.md` and
`example/`, a small film. `onda add` lists those in `ROOT/library/` and says which the film has; `onda add NAME` copies
one into the film's `library/NAME/`, with those it needs; `onda add FOLDER` (written with a `/`) takes one from anywhere
on the disk, and what it needs from beside it. Several may be named; if one of them is wrong, nothing is added. It
then prints the first block of code of each page. Nothing comes from the network. Links, hidden files and `out/` are not
copied. A copy holds `.added`: the version, and a hash of the names and bytes of its files. If they still have that
hash, the library as it is now replaces the copy, and one is told what is new: the version, or how many files; if not, somebody has changed it, and `onda add` leaves it alone and ends with
status 1. `--replace` gives up the changes of those that are named, never of one that they need. A copy is made in
`.onda/` and moved there whole. Every `*.onda` and `library.conf` in `library/*/` counts as a source of the film: a
change builds it again. `onda new library -n NAME` makes the frame of one, from `templates/library/`: in the film's
`library/`, or outside a film in the current folder. `tests/library.sh` tries all of those in `library/`, and
that frame.

**Pictures.** `onda add fox.png` makes a library of a picture, `library/fox/`, which is then one like any other: copied
whole, replaced if the picture is another one now, left alone if somebody has changed it. An argument is a picture if a
file of that name is there and no library of Onda's is called so. `cli/picture_in.onda` reads it with ffmpeg, twice: the
first time for the size and the times of the pictures (`-f framecrc`), then for the points. A name with a `%` or a `*`
goes by a link, for ffmpeg would look for many files. `cli/outline.onda` follows the line where the picture is half
opaque and leaves out corners that change it by less than .35 of a field; the longer side has at most 1024 fields. Lines
that then cross or touch are followed more closely, so that `plate` can take them. More than 4,000 corners (1,000 for one
of several pictures): fields twice as wide. The colours are kept in a list, 256 along the longer side at most: strokes
show no more. The pattern of the library is `templates/picture/`; the data stand in its `points.onda`.

| Limit | What happens |
| --- | --- |
| more than 96 pictures in a file | each second, third ... is kept, with its time; a line says so |
| more than 500,000 colours in all of them | fewer for each picture; the line about the picture says how many |
| more than 600 pictures | refused: that is a video |
| pieces under 4 fields, fine parts, what is less than half opaque | left out; a line says so. Refused if nothing else is there |

Its paint finds its own size in `spot.local.y`, for the plate lies `64 * size` out there: so two of them in one picture
may differ in size without another `id`. The number of the picture that a GIF shows is in the `id` of the part.
`--cut` takes away what has the colour of the edge, within 30 of 255, and hangs together with it; four fifths of the edge must
have that colour. `--name N` calls it otherwise: the name of the file gives a small one, and one that Onda needs itself, such as
`tree`, or that the film has already, is refused.

If a command fails with status 1 and an older file has the name of what it was to make, one more line says so:
`onda: out/NAME-720p.mp4 is still the old one, made 2026-12-25 14:03:09`.

`onda shots` prints number, start, end, seconds and name of every shot. Start and end can be given to `onda render`.

`onda check` says what is wrong in the film, or `all is right`. For a film in Onda that takes no time and
nothing is built; a film in C is compiled. With `engine = metal` it also says if the graphics chip cannot draw
a film in Onda, and why: that is no mistake, the status stays 0. `onda explain NAME` is only for a film in
Onda: what does NAME lean on, and in which shots does it move (LANGUAGE.md, section 5)? It takes several names.
What the engine or a library has, such as `lump`, it shows as it is written there, with its comments; of a
library in `library/` also before the film says `use`. If NAME is that of a library, it lists all that this
offers, and `onda explain engine` all that the engine offers a film.
`onda check` also names the lines of the film that `print`: what the compiler works out for the whole film is printed
at once, the rest only when something is drawn (`cli/check.onda`).

`onda ask "boat.p, gust" 0:12` says what these are in the picture that `onda still 0:12` draws, `0:40-0:50` in
a table, 20 lines or `--every N` pictures (only for a film in Onda). The compiler
(`language/compiler/ask.onda`) puts the question into the shot that is on, as a block behind its lets: so it
knows what the shot knows, and a name of another shot, or one inside a thing, is told as that. The C that it
writes (`write_answer.onda`, `language/own/onda-ask.h`) has no scenery, no world and no paint, and of the lets
at the top only those that the question or the camera's shot needs: its `world_` says the values as one writes
them in a film. The program (`film ... -ask`) follows the camera through the shot, sets the moment and calls
that; it draws nothing. `cli/ask.c` builds it with `-O1`, and what is worked out only once with the flags
`exact`, as in every build (below, "It is compiled twice"), so that a long fall ends where it does in the film.
It does so in `.onda/ask/`, in which no build looks: the engine's objects stay there (`engine-KEY`, by the
contents of `engine/` and `language/own/`, `cc` and its flags; another Onda replaces them), what is made of a
question goes with it. A let that takes longer than a second is named on standard error. Not to be asked: `spot` and the finished picture (`onda what`), and what a
thing works out inside itself.

| Status | Meaning |
| --- | --- |
| 0 | done |
| 1 | the film did not compile, the compiler was killed, a shot failed, a file could not be written, or another render is at work here |
| 2 | wrong use: bad option, no such shot or time, not in a workspace, bad `onda.conf`, `cc`, `ffmpeg` or the engine missing, hevc off a Mac |
| 3 | `onda live`: no window shows this film |
| 128 + signal | stopped: 130 with Ctrl-C, 143 with TERM, 129 with HUP |

Errors go to standard error, start with `onda: ` and say what to do. For example: `onda: this is not a
workspace (no onda.conf here or above). Make one with: onda new workspace -n "Name"`.

### Building

The command runs `cc` **in the workspace folder** with relative names, and lets its messages through
untouched. So an error reads `film.c:42:32: error: use of undeclared identifier 'heigth'`. Then `onda: the
film did not compile` and status 1. If the linker finds no `film`, add: `onda: some .c file must define "const
Film film"`. A public variable or function of the film with the name of one of the engine's gets: `onda: two
files, or the film and the engine, have something of the same name. Write static before it`.

```
cc -std=gnu11 -O3 -mcpu=native -ffast-math -flto -Wall -fno-common -I ROOT/engine -c ...   # -march=native on x86
```

`-fno-common`: else Apple's `cc` makes one variable of a film's public variable and an engine's of the same
name, without a word.

On a Mac the C made from Onda gets `-fno-strict-float-cast-overflow -DONDA_CASTS_HOLD`, too. In Onda `int(x)`
of a number that is too large is the nearest whole number; C leaves open what it is, and clang makes use of
that. With the flag it does not, and still cuts several numbers at once. The processor's own instruction,
which `onda-run.h` takes without it, does one at a time.

Off a Mac `-flto` is `-flto=auto`: gcc then links in parallel and without a warning. In the name of an object
`@` is made `+`, because gcc's `-flto` crashes on `name@1`. Off a Mac each file also gets a fixed
`-frandom-seed`: gcc puts a random number into an object otherwise.

**When it builds.** `cc` lists what it read for each `.c` file (`-MD`), headers of the system included: on
Linux they change without the compiler, and on a Mac they belong to the SDK. `onda` keeps the names and a hash
of the contents. A build is used again if all of these are as they were:

- the contents of every file that `cc` read, wherever it lies and whatever its name ends in, and of
  `chip.metal`;
- the names of the `.c` (and `.m`) files of film and engine;
- which files of the same name lie in the folders `cc` looks through (`rivals()` in `cli/build.c`): a new
  `parts/tone.h` may now be found before `engine/tone.h`. So do names in `__has_include`. If a macro, a
  comment or a line break stands where the name should, only `cc` knows it: such a file is compiled at every
  run;
- `cc --version`, the flags, the processor (for `-mcpu=native`; its name, on Linux its flags too), the folder
  of the engine, and variables such as `CPATH` and `SDKROOT`.

Times of change do not count. Not noticed: a new library or linker with the same `cc --version`, a file that
assembler text reads (`.incbin`), a new file in a folder of `CPATH`. A film must not read files or the clock
while it runs.

**What it does again.** Each `.c` file is judged by itself in the same way, and only what changed is compiled.
If all objects come out as before (a comment was changed), the program is not linked either. The program has
the same bytes whether its objects are new or old, so the pieces of a render stay of use. What `cc` said of a
file is kept with its object and shown at every build, also when the file was not compiled again: a warning
stays true until its file changes, and one that is shown once is missed. When nothing is built nothing is
said.

A file that changes while `cc` is at work: `onda` compares contents and time of the last change (`ctime`, by
the disk's own clock) before and after; what it did not know before must be older than the build. The same
goes for the folders `cc` looked through, in which a file could come or go. If in doubt it builds again. This
is the only use of a time.

| In `.onda/build/` | |
| --- | --- |
| `c-KEY/`, `metal-KEY/` | the last build for each engine: `film`, `made-from.txt` (what it was made from), for the chip also `chip.metal`, `chip-text.c`, `film.d/`, `film.chip` (what Metal compiled, section 9), or `no-chip.txt` |
| `.objects/` | `COMMAND-CONTENTS-name.c.o` and beside it `.txt`: what it was made from and what `cc` said. The last used stay, three times as many as the film has units: enough for both engines and for going back a few changes |
| `.linked-SETUP/` | only for the chip: what Apple's linker keeps (below). `SETUP` is a hash of compiler, flags, processor and engine folder; that of another setup is removed |
| `.made/` | C that the bridge and the compiler for Onda write, while it is compiled |

A compiler that is killed leaves nothing but the finished objects of the others. Damaged objects and notes
have the wrong hash and are not used.

**The link** takes most of the time, for with `-flto` the code is made there.

- With the chip: `-flto=thin`, and Apple's linker keeps the code of unchanged files (`-cache_path_lto`) and
  prunes them itself. If a link fails with what it kept, it is tried once more without; only if that works is
  the kept thrown away.
- With the C engine: `-flto` as before, all of it each time. Thin was measured on the train film and is too
  slow for drawing: 5.7 to 9.3% more instructions. gcc's `-flto-incremental` (from 15 on) is not used: it took
  old code again after some interrupted or pruned links, and after an update of gcc.

That is the build with `engine = c`: no bridge, nothing of Metal. With `engine = metal` there is more:

- The bridge makes the chip's text out of `chip.metal`, the engine and the film (section 9). The build folder
  keeps it as `chip.metal`, and `chip-text.c`, which carries it into the program.
- A film file with `static` variables that the chip reads is compiled from a copy in `film.d/` in the build
  folder: the unchanged text, and one added function that hands them over. The copies are made in
  `.onda/build/.made/film.d/` and moved to the build folder when it is done. `cc`'s messages still name the
  file and line. Other files are compiled as they are. The names added start with `onda1_` (or `onda2_` ...),
  a prefix the film does not use. `chip-text.c` is compiled with `-fno-lto`. The engine asks the linker for
  the text and the film's variables as `onda_chip_text` and `onda_film_state`.
- In the C from Onda a table `X_` beside a whole number `X_n_` has only its first `X_n_` entries in use. Only
  these are copied; they lie behind the other variables, and `FilmState` says where (`filled` in
  `cli/bridge.c`). So the lists that strokes read and the values that parts bring along cost what a picture
  uses of them.
- Every `.c` file is compiled with `-DONDA_METAL`, the engine's `.m` files with `-fobjc-arc` too, and
  `Foundation` and `Metal` are linked.
- The program is then asked `film -chip -check`, every time `onda render` or `onda still` runs and in every
  build of `onda play`. That also keeps what Metal compiled beside the program (section 9). `onda shots` builds
  with the engine of `onda.conf` and says nothing about the chip.

A film the chip cannot draw is drawn by the C engine, and the command says so in two lines on standard error,
with its status as usual:

```
onda: the graphics chip cannot draw this film: REASON
onda: the C engine draws it instead, which takes much longer
```

There are four such cases: this is no Mac, or the engine has no `chip.metal` or `gpu_metal.m`; the bridge
refuses the film; the made text, a copy of a film file or the `.m` file does not compile, or the program does
not link; or `-check` fails, as it does before macOS 15 (`to draw with the graphics chip needs macOS 15 or
later`). For the second and third the reason is kept in `no-chip.txt` in the build folder, and the program
there is that of the C engine, byte for byte. The pieces of the C engine are then of use.

A compiler or linker that crashed by itself (SEGV, BUS, ABRT, ILL, TRAP, FPE) on what `onda` makes for the chip
counts as "does not compile" and is remembered. One that was killed (KILL, TERM, INT, HUP ...) is none of the
four cases: the command ends with status 1 and `onda: the compiler was stopped by signal 9 (Killed: 9). Try
again`, and keeps nothing (`crashed()` in `cli/build.c`).

### A film in Onda

`bin/onda-language` is its compiler, a program of its own: a fault in it cannot take `onda` along.
`cli/build.c` starts it before `cc`; `cli/language.c` knows its words:

```
onda-language film    [--rate N] OWN FOLDER FILE.onda...    # checks, and writes FOLDER/film.c
onda-language check   [--chip] [--rate N] OWN FILE.onda...  # only checks; --chip: can that draw it, too?
onda-language explain [--rate N] OWN NAME FILE.onda...
onda-language ask     [--rate N] OWN FOLDER QUESTION FROM UNTIL EVERY FILE.onda...
                      # FOLDER/film.c, which answers, and FOLDER/moments: the film's length in pictures; for
                      # each moment SHOT:PICTURE and its number; a line with each value as it was asked.
                      # FROM and UNTIL in microseconds; UNTIL 0: one moment
onda-language system  OWN OUT.c FILE.onda...                # system files: the compiler itself
```

`OWN` is `ROOT/language/own`: what the compiler knows of the engine (`film.onda`), things written in Onda
(`shapes.onda`), and the headers that the written C stands on. `N` is `fps` of `onda.conf`, for lengths such
as `50frames`: a shot keeps its length if it is drawn with another number of pictures a second. Mistakes go to
standard error with file, line and column, status 1; 2 is wrong use.

- **One `film.c` for both engines.** It is written to `.onda/build/.made/`, compiled with `-I OWN -w`, and
  kept in the build folder. In a build for the chip `cc` also gets `-DONDA_CHIP=1` and the bridge
  `-DONDA_CHIP=2`: the few things that must be said in another way there stand behind that word.
- **It is compiled twice** if the film works something out only once, for itself or for a shot: a second time
  with the flags `exact` of `cli/build.c`, without `-ffast-math`, and with `ONDA_ONCE` 2. The first calls it for
  those values. So a fall of a thousand steps, each on top of the one before, has the same digits in every build,
  whatever else changes in the film. That object is the same for both engines. `OWN/onda-film.h` says more
  ("worked out only once"). It does not ask the engine for `noise`, `wander`, `path_dir`, `path_at` and
  `ground_normal`, for that is compiled with `-ffast-math`: `onda-run.h` and `onda-film.h` have twins of them,
  which change with their originals. Without `ONDA_ONCE`, as in the strict build, `film.c` does it all by itself.
- **Libraries** (LANGUAGE.md, section 10) the compiler looks for itself, in `library/` beside the first film
  file: `onda` names only the film's own. The film in `library/NAME/example/` finds them in `../../`, for
  `../library.conf` is there.
- **What the chip cannot draw** the compiler knows itself. Then `film.c` has a line `// no chip: film.onda:57:
  REASON`. `onda` says it, and does not ask the bridge.
- **No change is missed.** The `.onda` files, all files of `library/`, those in `OWN` and its headers, the
  compiler and `fps` count like the files that `cc` read. After a change the whole film is translated again.
- **A comment that moves lines draws all shots again**, other than in C: the program knows file and line of
  what can go wrong while it runs, so its bytes are others.
- If `cc` refuses the C of a film that the compiler took, that is a fault of Onda, not of the film, and `onda`
  says so. So it does if the compiler crashes.

**The compiler is written in Onda, too**: `language/compiler/*.onda`, and `glue.c` for files and memory. It
cannot be built without itself, so `language/seed/` holds the C that it made of itself, and `make` needs only
`cc`. After a change in `language/`, `make language` (`language/renew.sh`) translates the sources with the
compiler that is there, then with the result, until two in a row write the same bytes; it tests that compiler
and only then puts its C into the seed.

### The engine's files in Onda

A file of the engine is C (`NAME.c`) or Onda (`NAME.onda`), and nobody who builds a film sees which. All the
`.onda` files of `engine/` are one program for `onda-language system`, which writes one `engine-onda.c`.
`glue.c` includes that text: so there is one more object, and the two languages know each other's types.

- **So a film in C needs `bin/onda-language`, too.** `make` builds it from the seed with `cc` alone, before
  anything else needs it. Without it `onda` says: run make.
- **From Onda to C**: `outside.onda` lists with `extern fn` all that the files in Onda ask of the others, and
  `glue.c` answers. Values go over, never the address of a struct of `onda.h` or `internal.h`: a second
  description of the same memory would be wrong one day, and the compiler may think that two types never share
  a place. A `Frame` is a `long` in Onda that is only handed on.
- **From C to Onda**: an `export fn` has its own name (`find_seen`); in `glue.c` a function with the name and
  the parameters of `internal.h` or `onda.h` calls it (`rasterize`). Names of the film's own functions, which
  Onda cannot call, are handed on as a `long` as well (`scatter`).
- **Their names stay inside.** A film may have a `land_at()` of its own. So `glue.c` makes the functions of the
  border `static` (`BORDER_`, which the compiler writes before each); `tests/engine.sh` tells if one is public.
- **What C may keep the address of**: a list that is a `var` at the top never moves, however it grows; one in
  a struct may. So `show_picture()` and `show_shadows()` hand the lists over each time that they are ready.
- **What the bridge takes for the chip is C or lies in `engine/both/`** (section 9): it reads the engine's `.c`
  files, and `glue.c` is empty without `-DONDA_ENGINE`. Therefore `shadowed.c`, `shadows.h` and `land.c` stand beside `raster.onda` and
  `ground.onda`.
- **What both engines use** lies in `engine/both/`: a program of its own, which becomes `both-onda.c`, and `both.c`
  includes it. The bridge reads that file, too, and takes `tween()` for a film that calls it in its `paint`. Such files
  may look at the engine's structs (`extern struct`, LANGUAGE.md section 11), but keep nothing, make no lists and have
  no list at the top; at a list the bridge stops and says so. What C calls of them stands in `internal.h`, with
  `OWN(name)`: the linker knows it as `onda_name`, so that a film may have a function of the same name.

**What is still C, and why.** Of the engine without the graphics chip:

| File | What | Why |
| --- | --- | --- |
| `onda.h`, `internal.h` | types, vectors, `hash`, `rnd`, `grain` | a film in C includes `onda.h`; Onda reads the same structs through `extern struct` |
| `main.c` | arguments, order of a frame, set-up of a shot | it calls the film through pointers and writes to standard output |
| `live.c` | shared memory for a window | system calls |
| `lists.c`, `land.c` | the scene's lists, the film's `height` and `kind` | C owns the memory of a `Scene`; both call the film |
| `glue.c`, `both.c` | the border itself | there two languages meet |
| `marker.c`, `land.c`: `film_paint`, `film_light`, `film_flow`, `film_kind`, `lie_of` ... | what `both/` asks of the film | they call the film through pointers, which Onda cannot. For the chip the bridge writes those that begin with `film_` |
| `marker.c`: `surface_shadowed_early` | shadows of an early film | keeps the slope of the pixel before, and `engine/both/` keeps nothing |
| `marker.c`: `draw_*`, `outline`, `brush_on_ground` | the loops over the picture | they read and write the picture's memory; the chip has its own |
| `marker.c`: `surface` | one spot as the chip asks for it | a few lines that fetch from the scene's memory; the work is in `both/` |
| `internal.h`: `seen_at`, `near_at`, `flat_normal` | one look into the picture or the scene, for `both/` | C's memory; the chip has its own in `chip.metal`, but for the last |
| `camera.c` | `camera()`: looks at the numbers, then asks `camera_at()` | it says with the shot's name what is wrong, and writes into the frame |
| `shadowed.c` | the two shadow maps, and a look into one | it keeps memory; the chip has its own images there |
| `shadows.h` | which points of a map a triangle covers | the chip reads it, and it stands in the innermost loop of `raster.onda`, where `cc` must see it whole; `engine/both/` is compiled apart from that |
| `after.c` | the loops over the pixels for lines, travel blur, powder, flare, paper | they read and write the picture, which the chip keeps in images |

`chip.c`, `gpu_metal.m` and `chip.metal` are the door to Metal and stay as they are.

The build (`translate_engine()` in `cli/build.c`) translates when an `.onda` file of the engine, `system.onda`
or the compiler has other contents, or an `.onda` file has come or gone. `glue.c` is compiled again only if the C
that comes out is another: a comment changes nothing. `make strict` does the same for the tests, in
`build/strict/`, and `tests/onda.sh` for the engines that they build themselves. The C is never committed.

If the compiler refuses a file, `onda` shows its words and `the engine did not compile`; if `cc` refuses the C, it
says that this is a fault of Onda.

### The command's files in Onda

As in the engine: all `cli/*.onda` are one program for `onda-language system`, `make` writes it to
`build/cli/cli-onda.c`, and `cli/glue.c` includes that. `outside.onda` lists what they ask of C; `glue.c`
answers, and holds the functions by which C calls them (`sheet()`, `enter_workspace()`); what takes more than
a line of C for it is in `system.c`, and a film program with the ffmpeg behind it in `pairs.c`.
`workspace.onda` finds Onda and the workspace, reads `onda.conf` and makes new workspaces; `pieces.onda` plans
how a film is drawn: its shots, the pieces, the arguments of all programs; `render.onda` has the pieces drawn
and joined, and makes stills; `share.onda` makes what is sent to somebody; `picture_in.onda` and
`outline.onda` make a library of a picture; `texts.onda` has the work on texts.
The language has no `double`, and a `float` has seven digits: bytes and bits a second are counted as `long`.
The language cuts a text only between letters, or the program stops. But the name of a folder and an old file
need not be UTF-8, so the command cuts with `part()`, by bytes, and searches by bytes. A top `var` that is a
list is filled in a function, not where it stands: on Linux the first thing put into one takes .07 ms, and
every start of `onda` would pay it. Two names meet there: `add` is a function of `cli.h` and one for vectors
in the C that comes out, so `glue.c` gives the second another name. A mistake that only shows while it runs
ends `onda` with file and line; the film programs then end as their pipes close.

### Pieces

A shot is drawn in pieces, so that a long one uses more than one core: `drawings / 32` equal pieces, with the
chip `drawings / 96`, rounded down, at least one, and never cut between the frames that show one drawing. The
cut depends on nothing but the shot and the engine. If it depended on `--jobs` or on the shots asked for,
finished pieces would be of no use to the next run. Set-up costs a piece up to a second, one drawing about half
a second at 720p; with the chip .3 s and a few hundredths.

A piece is `.onda/pieces/1280x720-normal-pass4/NN-KEY.mp4`, `NN` being the shot. The folder's name ends in
`-metal` for the chip and then `-hevc` for hevc, so that trying one deletes no pieces of another. This `KEY`
hashes the **built program's bytes**, the piece's first and end frame, size, rate, pass, quality, the ffmpeg
arguments and `ffmpeg -version`; with the chip also the drawn size, which ffmpeg is not told.
That one rule covers the film, the engine, the compiler and the settings. Tested: the build gives
the same bytes in two different folders, and after a change to a comment only, so such edits redo nothing. The
price: a change to one shot's code redoes all shots. While working on a shot, use `onda render 5` or `onda
still`.

For each missing piece, most drawings first, a job runs `film ... | ffmpeg ... NN-KEY.PID.part.mp4`. Only when
**both** ended with status 0 is the file flushed (`fsync`) and renamed to its final name. A stopped run
therefore leaves only `.part` files, which the next run deletes. If a job fails, no new ones start, the
running ones finish, and the message names the shot, once, and shows the last 10 lines of the piece's error
output, with the number of those left out before them (all is kept in `.onda/log/NN-P.txt`, `P` counting the pieces of a shot from 1). They are shown for a piece
that succeeds too, so a film and the engine must be silent when all is well. Ctrl-C ends the children, then
the command; TERM and HUP do the same, and a child that one of the three ended counts as a wish to stop, for a
signal to the whole group can reach the child first. (`cli/proc.c` uses no `sigwait`: on macOS it now and then
returns signal 0 and the signal is lost. The signals stay blocked but for `sigsuspend` and `let_in()`.) A lock
(`flock` on `.onda/lock`) stops a second render in the same workspace: `onda: another onda
is at work here`. `onda still` and `onda shots` work during a render.

A piece counts only if the table in its mp4 holds as many pictures as were asked for and no part of the file
is missing. If the film ended early without a fault, the shot fails: `the film ended by itself after 10 of 24
pictures. Does its code call exit()?`. A finished piece is looked at in the same way before it is used again;
a damaged one is drawn again, and a line says so. The joined video must have as many pictures as the list of
shots. If joining fails, every piece is read through, those with a fault are drawn again and it is joined a
second time. If the disk fills while joining, nothing is searched: the command says so and keeps all pieces,
and the same command goes on once there is room. What this does not find: a piece as long as before, with
other bits that ffmpeg can still copy.

ffmpeg's status 228 is told as `ffmpeg found the disk full`, 243 as `ffmpeg may not write there`. Whether
`out/` can be written is looked at before drawing. Left files in `out/` are removed only if
their name begins as this command's do and holds the number of a process that has ended.

`onda render 1:21-1:31` makes `out/NAME-720p-0121.00-0131.00.mp4`; `gif` and `sound` do the same. The pieces stay
those of the whole film: the ones that lie in the stretch are used if they are there, else drawn and kept for the
film. At its two ends only the missing pictures are drawn, as pieces with `cut-` in their names: to take them out of a
finished piece would mean encoding them a second time. The next render in that size deletes them, unless it is of
the same stretch. A stretch begins and ends at whole drawings.

If joining needs it, ffmpeg mends decoding times (a shot of one or two pictures); the list is therefore not
joined with `-xerror`, and the count of pictures finds what is missing.

At the end the pieces are joined (`ffmpeg -f concat -c copy -movflags +faststart`) to a part file in `out/`
and renamed: `out/FOLDER-720p.mp4`, or `-shot05` / `-shots05-09` before `.mp4` for a range, and `-pass2` for
an earlier pass. Pieces with an old key in the same folder are then deleted; pieces of other sizes, qualities
and passes stay.

What the user sees:

```
building the film
25 shots, 1280x720, normal, 6 at a time; 3 already done
shot 25 done (4 of 25)  Gone
...
done: out/sierra-night-train-720p.mp4 (1:59.3)
```

The first line says `, hevc` and `, on the graphics chip` where they apply.

With the chip a piece that fails ends the render as above, with status 1 and one more line: `if the graphics
chip is at fault: --jobs 1 needs less memory, --engine c draws without the chip`. When it is the chip that
failed, the program says in plain words what happened: another program made the chip start anew (start the
render again), a drawing took too long, the memory ran out, macOS put the screen first or takes no more
drawings from this program after earlier faults, or else Metal's own words. The next `onda render` keeps the
finished pieces.

Three of these say nothing against the film: another program made the chip start anew, macOS put the screen first,
macOS takes no more from this program. Then the film program ends with status 75 (`PASSING`), and `onda render`,
`gif`, `sheet` and `still` draw the piece again by themselves, at most three times each, after two seconds of rest
and one fewer at a time than were running, also with `--jobs`. They say so once. `film -chip -check` is asked
again in the same way, without a word: else a whole film would be drawn by the C engine for one such moment.

The second line says how much is to be drawn: `to draw: 1:52.0 of film in 96 pieces`. If the output is no terminal,
each tenth of the pieces gives one more, unless a shot is done with it: `30% drawn, 29 of 96 pieces, after 0:41`.
What fails is named with its time: `shot 5 "Gone" failed: ... (0:21.00-0:25.00)`.

A shot is done when all its pieces are. After 30 seconds without a line comes `at work for 0:30, 3 of 6 pieces
drawn`. The first line goes to standard error. From a subfolder `done:` prints the full path.

### To send and to hear

**`onda render --fit 10MB`** renders as always and then makes one more file of at most that size from the
finished video, `out/FOLDER-720p-10MB.mp4`. `MB` is 10^6 bytes, `MiB` 2^20. Two passes of x264 (`-preset slow
-tune ssim`, H.264 high, yuv420p, `+faststart`), the bit rate from length and limit, less the sound (a third
at most, in one channel below 100 kbit/s in all, but not less than 14 kbit/s, for ffmpeg's AAC gives no less
than 13.7) and the file's own lists. If the file is still too large, the second pass runs again with a lower
rate. If the video is small enough as it is, there is no second file, and a line says so.

- *How large the picture is.* Few bits look better in a smaller picture. Measured with 4 pieces of 8 to 12 s
  (train, the long way out, squirrel, and "the GIF film": an endless zoom in C, made to be a GIF, that is not in
  this repository) at 720 lines (the GIF film 960), 4 heights each, 150, 400, 1000 and
  2500 kbit/s, by SSIM after scaling back to the full size. The best height did not follow the bits alone (a
  calm film kept 540 lines where the train needed 240) but the share `x` of the bits that the same film needs
  in `normal`: height = full height * sqrt(8 x), all of it from x = 1/8 on. So each pixel keeps at least an
  eighth of the bits it has in `normal`. The least height is 144. Checked on the whole train film at 10 MB (x
  = .063): SSIM .863 with 720 lines, .876 with 542, .879 with 432, .874 with 360; the rule takes 512.
- *Settings.* At equal bits (train, 1500 kbit/s, 720 lines) `-tune grain` was worst with SSIM .909, no tune
  .918, `animation` .920, `ssim` .923; the order was the same for the long way out, and at 600 kbit/s with 480
  lines, where strokes on the ground also look cleanest with `ssim`. SSIM favours that tune by its nature, so
  the eye decided, on one picture. Taking out grain first (hqdn3d, two strengths) gave nothing. The preset
  `slower` gains .001 to .005 and takes 1.9 times the processor time.

**`onda gif`** draws the shots without loss at the size of the GIF (480 on the longer side unless `--size`
says more), 25 pictures a second unless `--fps` says so: a GIF counts in hundredths of a second, and 100/24 is
not even. One table of colours for all pictures, no dithering, endless. No dithering is both nearest to the
film and smallest (rocket, 75 pictures: none 4.30 MB, SSIM .9945; bayer 5 4.64 MB, .9935; sierra2_4a 4.55 MB,
.9937). With `--fit` it takes 256, 128, 64 colours, then a smaller picture down to 240, then every second
picture, then down to 120. Fewer colours come first: squirrel at about 2.6 MB: .975 with 64 colours at 480,
.944 with 256 at 360.

*The seam.* `film ... -as` draws the picture that would follow the last one (`t = seconds`) as if it had the
number of the loop's first picture, so that paper and strokes are the same. In a loop the two are then equal.
They are compared in squares of 16 pixels, and the square that differs most decides: more than 2 of 255 is a
jump, however small the thing and however wild the rest. Measured at 480x270 with the C engine: six loops 0 to
.44 (the .44 is a camera that goes round once, by rounding), 26 with a jump 4.9 and more. Then the command
says that one sees where the GIF begins again, and writes it all the same. The usual mistake has words of its
own: `t / (seconds - one picture)` shows the first picture twice, and the loop stands still there (the last
picture differs from the first by less than .3 of a step). A shot of 2.5 s at 25 a second is 62.5 pictures
long: that is no loop either. If the picture after the last cannot be drawn, because a table ends there, the
GIF is written and the reason told. Of a GIF that is one single drawing nothing is said. A film may set its clock back at the end, as the GIF film
does. Two cases pass as "it repeats without a seam" and do jump. Both pictures are drawn with the same `f->n`,
so a thing that is moved by `f->n` instead of `f->t` looks the same in them. And a clock that is set back only
at exactly `t = seconds` mends the picture that is compared, which the GIF does not show, and not the way
there.

**Sound.** The program writes the track once (`film -sound`); it is kept as `.onda/sound/ENGINE-KEY.wav`,
keyed by the program's bytes and the rate, one for each engine, and is made before the first piece, so that a
mistake shows at once. When the pieces are joined it goes in as AAC, 192 kbit/s, pictures copied. AAC begins
with a delay, which the file's edit list takes back. `onda render 5` cuts the track to the shot. `onda sound`
writes the wav to `out/` and prints length, loudness (EBU R 128) and true peak. A film without `.sound` gets
the same pictures as before.

*When a picture is shown.* ffmpeg knows the length of a piece only in whole milliseconds, and the errors add
up: at 60 a second the picture ran 39 ms ahead of the sound after 2:08. So the list of pieces names every
length. In a film whose pieces are no whole milliseconds long the times in the file differ from before (by
less than .5 ms a piece); the packets are the same.

Any change to the code, also of the sound alone, redoes all pieces of a render; `onda sound` needs none.

`onda sound` works beside a render, `onda gif` counts as one. `onda play` is silent.

### Before and now

`onda compare` draws two versions of a film and says what is different (`cli/compare.onda`). "Before" is never a
guess. In `.onda/versions/` lie at most three programs of each engine with their `made-from.txt` (hard links to the
files of the build, so that `.onda/build/` still has one build for each): the last that was built, the version before
it, and the one marked with `--keep`; `c.txt` and `metal.txt` say which is which, in this order. All of it is written
under the build lock, and what these files do not name is removed with the next version. The last one becomes the
version before only if two things differ: the film's own files (those with relative names in
`made-from.txt`, libraries too) and the program made of them. So a comment, another size or a newer Onda makes no
version, and going back to an older state makes one. Each engine has its own. If a file changed while it was built,
nobody can say what the program was made of: then there is no "before" until the change after the next. While
`onda play` is open every save is built, and "before" is the save before the last; `--keep` marks a version that
stays, `--with FOLDER` builds the film of another folder, by `onda -build ENGINE` started there. An old program has
its engine inside, and runs also when Onda is another by now; the first line then says so.

Shots are compared by name and by time within the shot, several of one name in their order; a shot with a new name
that stands behind the same shot as one whose name is gone counts as renamed. New shots, lost ones and other lengths are said.

For a moment both pictures are drawn and compared 1280 points wide, and shown at half of it. For a stretch at
most 240 moments (or three of each shot, its first and its last picture among them) are drawn 480 points wide,
all as picture 0 of the film, as for the sheet; only then the four that differ most are drawn larger. What
happens only between two of these moments, or is smaller than a point there, is not seen: the line `looking at N
moments` says how close they lie. It is quick: on a busy M2 Pro with `metal` the whole train film (265 moments)
took 11 s, building the changed film included, and the hut 4 s; on a busy Linux machine with `c` they took 104 s
and, without building, 33 s.

A point counts as different if one of its bytes is. There is no threshold, for none is needed. Measured on the hut
(M2 Pro, 12 moments, 480x270), with `metal` and with `c`: the same program twice, and the film with a shot more, with a
thing that appears later, and with one ink more, gave the same bytes in all 12 pictures each time.
`--crop` of the output is the smallest rectangle, on a grid of 64x36, that holds nine tenths of the points that
differ.

### What is there

`onda what 1:18.5 640,360 80%,40%` says what a picture shows at some places: for each a sentence, then always the
same facts in the same order, one in a line, with `-` where there is nothing. Places are points of the picture
that `onda still` writes, or hundredths of it. Status 1: the film gave no answer; 2: there is no such place or time.

| Fact | What |
| --- | --- |
| `material`, `id` | of the triangle seen; a stroke of a veil (`FADES`) counts if it covers the place |
| `thing`, `line` | what made it, a `thing` or a block such as `world`, and at which line |
| `library`, `called at` | whose thing it is, and the line that called it; of a library's thing: the film's line |
| `place`, `distance` | in the world, in metres; the distance is measured along the camera's axis |
| `tone`, `light` | `lit`, `half`, `shade`; `sun`, `shadow`, `away` (it faces away) or `glows` (`OWNLIGHT`) |
| `to light` | how far it faces the light, from 1 to -1 |
| `shadow of` | what throws the shadow there: the nearest to the sun; `a line`; or what `casters` adds |
| `colour` | what the engine paints there before outlines, marks on the ground, lines and paper |
| `behind` | what one would see without the veil; `the sky` |
| `over` | `a line`, `powder`: drawn over the thing seen, they have no triangle |

- The C engine answers, whatever `engine` says, with the functions that draw: the same shadow maps, the same
  strokes. `film W H PASS -report NUMBER RATE X,Y...` (`engine/report.c`) gives the facts, `cli/what.onda` the words.
  Nothing of it runs for an ordinary picture.
- Which thing is at work at which line, the compiler writes into the C of every film in Onda ("who makes what" in
  `language/own/onda-film.h`), and the engine notes from which triangle on that holds (`onda_made_by`). So there is
  one program: what it answers is what `onda still` draws. The names cost nothing that can be measured: in a film of
  1.2 million triangles the cycles changed by -0.6 to +0.4 %, less than from one run to the next. A film in C
  does not tell; then these four are `-`.
- `tone` is the engine's, for the middle of the pixel. A `paint` of the film may do as it likes; `colour` is
  asked of it.
- Ground has no thing: the engine makes it.
- A film that works out much before its first picture pays for that with each call; the last line then says how
  long it took. Several places in one call pay once.
- `onda why NAME TIME` (`-why NUMBER RATE`, `cli/why.onda`) asks the other way round: of all triangles of a thing or
  of a material, how many are seen, and where are the others? The middle of each decides: outside the picture;
  behind something nearer, and behind what; faded (a veil); smaller than a point; turned off with its group. A name
  that makes nothing at that moment is told from one that does not exist; then the nearest ones are named.
- `--without NAME`, `--only NAME`, as often as one likes, for `still`, `sheet`, `render` and `play`: a thing with all
  that it calls, a material, `lines`, `powder`, in a film in Onda also `world` and `scenery`. The command sets
  `ONDA_PICK` for all programs that it starts. After each list is filled, `leave_out()` takes them out of it: a
  triangle becomes a point, so all others keep their numbers, and with them their groups and strokes. The picture
  is byte for byte that of a film that never made the thing (`tests/engine.sh`), its shadow is gone, too. The
  names of files say it, `out/still-0118.50-without-cloud.png`, and pieces of videos are kept apart.
- While `onda play` runs, the running program can be asked: `what FRAME PASS X,Y...` (`engine/live.c`).

### A picture taken apart

`onda layers 1:18.5` takes one picture apart. A layer is here what the film's own `world`, `scenery` or shot calls in one
line; the ground and the sky are layers, too, and in a film in C each material is one. If nearly all is in one, its
parts are taken. At most 12 are shown, the largest and those with a fault, from far to near; the rest is one line.

| Column | What |
| --- | --- |
| `distance` | of what is seen of it, along the camera's axis, without the outermost 2 % at both ends |
| `seen` | its share of the picture |
| `hidden` | how much of the thing itself is behind what lies before it |
| `moves` | metres a second, if it moves as one; `in place`: it turns or sways; `strokes`: only these move (`flow`); `still`; `changes`: its shapes come and go, or go different ways, so no number would be true |
| `thing` | its number in the picture, its name and line, the material of a veil, and what it goes through |

Then each fault in a sentence, and `out/NAME-layers-0118.50.png`: the picture with the numbers in it, the faults in
red, each layer alone on one plain colour, and all of them from the side, the distance logarithmic. The layers are
drawn by the engine of the film; the answers are the C engine's, of a picture 426 on the longer side.

Two faults are known, both of veils (`FADES`) that one sees through:

- **goes through**: part of it lies before a thing and part behind, and their surfaces meet where it has a stroke.
  Each part is at least a thousandth of the picture. Ground and roofs that look up do not count: rain ends on them.
  Nor do parts of one thing, nor two things that `layer N { }` or `f->layer` sets apart. A cloud whose strokes are all there is no veil here, but a thing that a veil can cut.
- **stands still**: for a second or more its corners and its strokes stay where they are, on more than a hundredth
  of the picture.

`onda sheet` looks for them in the whole film, four pictures a second (two in shots longer than 30 s), and says how
many see-through things it has looked at in how many pictures: silence is never taken for "all is right". It leaves
out what no one sees: a veil that goes through something with less than .3 % of the picture before it, unless it
stays at its place for more than three seconds. `--all`, and `onda layers`, tell of it all the same. Lines and
powder are not judged: the engine does not know which of them belong together. An `early` film has no veils.

`film W H PASS -layers NUMBER RATE` and `-faults FIRST END RATE` give the facts (`engine/layers.c`), `cli/layers.onda`
the words and the picture; `-apart NUMBER RATE NAMES...` draws one picture again and again with other names in the
place of `ONDA_PICK`. Nothing of it runs for an ordinary picture.

*What it tells of the films in `workspaces/`* (2026-12-25): nothing. All but three have no veil, or are `early`. A
sheet of mist planted in the tide and one of smoke in a copy of the train without `early` were both found.

### The sheet

`onda sheet` puts many moments side by side in one picture, `out/NAME-sheet.png` (`-shot05`, `-shots02-03`,
`-pass2`), with the time under each, and the shot if the film has several. The time is rounded up, so that `onda
still` with it draws that picture. One shot gives 12 pictures from its first to its last, up to six shots three each,
more shots one each, from the middle; `--count` says otherwise. A picture is 480 on its longer side or as `--size`
says, and smaller if the sheet would pass 4000 points. It is drawn at twice that and halved.

`--every 3` shows every third picture instead, a held drawing once; `--crop 400,200,320,240` only that part, in
points of the video's picture. The whole picture is drawn for it, for strokes go by its size. The search for jumps
looks at the whole picture all the same. If it finds none, the sheet says `nothing jumps`. What the film itself
says is shown for the sheet's own pictures, not for the hundreds that the search draws, unless one fails.

`onda sheet 1:21-1:31` is for a film that is one long take: the pictures and the jumps of these ten seconds only,
in `out/NAME-sheet-0121.00-0131.00.png`. For the jumps 24 drawings more are drawn on both sides, so it says of a stretch
what the sheet of the whole film says there.

Then it draws **every** picture small (320 on the longer side) and says where something jumps, the worst first, at
most 8 lines (with `--all` every one), and nothing if nothing does. The film program draws all with `-as 0`: as picture 0 the strokes and
the paper stay as they are, so what changes is the film's doing, and `f->clock` is right. Of a drawing that
stands for two pictures (`hold`) only one is drawn. `cli/jumps.onda`:

- *The change.* The small picture is halved and laid out in fields of 12 x 12 points, 4 apart. A field may have
  moved: it is held against the last drawing in its place and wherever the fields near it moved in the 3
  drawings before and after (up to 6 points). What is left is its change, 0 to 255, and there are two: point by
  point, and of the mean colour of the field. In grass that shimmers as the camera moves, all points change by 15 all
  the time; the mean colour changes by 3, and a crate that pops up there by 35.
- *A jump* is a change of 5 or more, more than twice what the field and its neighbours change in those 3 drawings on
  both sides (of the mean colour: four times), that is still there when the drawing before is held against the one
  after. If that is not so, but the way back is as large, the thing was there in one picture only.
- *What the scene does all the time is none*: the change must be 1.3 times (2.6 times) the third largest nearby within
  14 drawings to both sides. The score is how far the weaker of these two conditions is passed; from 1.5 on a jump
  is told, with 3 fields that hang together. From 1.0 on it is told if the mean colours hardly change: then a thing
  leaps, or gets other strokes.
- *Never judged*: the first 3 and the last 2 drawings of a shot, a cut, and the outermost fields.
- *What is meant* has a line of its own: a flash (three colours suddenly have more than .95 of the picture), and
  speed lines or `over` (the two pictures are drawn again in passes 3 and 4; in 3 there is less than half the change).

At last it says which veils go through something or stand still (above, "A picture taken apart").

*What the search for jumps tells of the films in `workspaces/`* (2026-12-25, drawn by the chip), and of the GIF film: there nothing; one tide 1
line, the lighthouse going out; the train 1, the cut inside shot 21, and its two flashes; the squirrel 2,
leaps of the animal; ten thousand winters 6, of them the windows lit all at once and the power cut; the long
way out 12, of them a ring and streaks that cross the lens for one picture. Drawn in C these two have one less
each. So it tells what is sudden, not whether the film means it. Of 14 faults planted in the tide and the
train film it found 8: things that appear or vanish, are there for one picture, leap by 3% of the width,
strokes that grow. Not found: a dark ball in a dark sky, two of 6% of the height, one that appears before the
avalanche and one that leaps there, new strokes on a ball before moving water.

*Time* on the M2 Pro with the chip, `--jobs 2`, beside other work: one tide (24 s) 5 to 9 s, the train (1:59) 24 to
44 s, winters 1:53, the squirrel 2:10. With the C engine on the Linux machine: one tide 1:34, the train 3:00 to 3:29.

### The window

`onda play` shows the film live, drawn by the chip, and goes on with the new pictures when its code is saved.
It needs a Mac. Title, size, `fps` and `quality` are those of `onda.conf` when it starts; `engine` there does
not matter to it.

| Key | |
| --- | --- |
| space | play, stop |
| left, right | one picture back, on; with shift one second; both stop |
| up, down | previous, next shot (if no number is in the hand) |
| L | repeat this shot, or again the whole film |
| 1 2 3 4 | 3D model, flat colour, strokes, finished |
| S | save this picture in `out/`, as `onda still` would |
| C | take the camera in the hand, give it back; Esc gives it back, too |
| K | copy the line for the film of the camera in the hand |
| N | take the number that was changed last in the hand, lay it down; Esc lays it down, too (a film in Onda) |
| up, down, the wheel | with a number in the hand: turn it. With shift ten steps, with option a tenth of one |
| Z | with a number in the hand: bring the old one back |
| Tab | lay it down and take the next number of the film; with shift the one before |
| U | take back the last change of a number in the film's files, by the hand or by an editor; again: the one before |
| F | full screen; Esc leaves it |
| Esc, Q, Cmd-W, Cmd-Q | end |

At most four stills are saved at a time; more, by a key that is held down, are refused in the bar.

Moving the mouse shows a line along the lower edge with a mark where each shot begins: click or drag. The time in
the title is the one that `onda still` takes. On twos, one picture is one drawing, two frames.

- **The camera in the hand.** C takes the camera out of the film: the clock stops, and the camera stands still
  where it was, without shake and roll. Dragging looks round, dragging with shift moves aside and up or down, the
  wheel or two fingers go nearer or away. What the mouse has grabbed goes with it, near or far: the film says how
  far away the middle of the picture is. The camera does not go into the ground. The bar shows the line for the
  film, in its own language, and K copies it. The picture is byte for byte that of a film whose `camera` is this
  line, unless the scene uses the numbers of its own camera for something else. So strokes are sized for a camera
  that stands still, and scenery that keeps out of its way (`f->plan`) moves. Left and right show other
  moments, space plays the shot again and again with this camera. Given back, the film goes on from the moment at
  which it was taken. Going to another shot gives it back, too. S does not save a picture that is not in the film.
- **Clock.** The Mac's clock leads. A picture that is late is left out, and the title says `19 of 24 pictures
  a second`. After a jump the clock starts when the first picture is there. While nobody can see the window
  (minimised, wholly covered, on another space) the clock goes on, but no pictures are asked for; seen again,
  it goes on with the one that is due.
- **Saving a `.c`, `.h` or `.onda` file** in the film's folder builds the film beside the running one. So does
  saving `onda.conf`, because a mistake there stops the build; what it sets is read again at the next start. The
  window changes over when the new film has the picture that is due. The moment is kept: the same shot by
  name, else the same time. A new save stops a build that is still at work. While the code does not compile,
  the old film goes on, the first error stands in a red bar and all of the compiler's words in the terminal.
  From 2 s after the save until the new film is shown the bar says what it waits for:
  `building the film: 12 s` (after a change in a big film Metal's compiler alone can take more than a minute),
  then, once the film can draw, `waiting for the first picture: 3 s`. The first film after the start says the
  same.
- **Numbers at once.** When a save has changed only numbers in a film in Onda, the picture has them after .1
  to .3 s, long before the film is built. That goes for numbers with a point or where one is wanted (`5` in
  `(0, 5, 0)`), with their minus, and for colours, also those of a `look`. So it does for the settings of a
  material (its `ink`, `traits` and `shadow_only` are no numbers) and for the end of a loop, `14` in `for i in
  0..14`, if both ends are written there and `i` does not count through a list, `xs[i]`. It does not go for
  other whole numbers (ids, seeds, and `2` where there was `1.5`), the seconds of a shot and the settings of
  `ground` (its functions are fine). Nor does it when the save moves lines or changes other text: then all
  waits for the build, as it always does in a film in C. The numbers are shown by a second program that has
  them in a table. **When the ordinary build takes over some seconds later, a few strokes may twitch**: with
  `-ffast-math` the C compiler works with a number that it knows in another order than with one from a table,
  and the last digit decides about a stroke now and then (.007 to .18% of the pixels). So S waits for the
  ordinary build and saves the picture then; the bar says so. The camera in the hand stays where it is while
  numbers change.
- **The number in the hand.** N takes the number that was changed last, or, if none was, one of the `sun` or
  the camera of this shot; Tab goes to the next one of the film. Keys or wheel turn it while the picture
  follows; the camera may be in the hand at the same time (then the wheel is the camera's). The bar shows file
  and line, what it is called, the old value and the new one, and says when nothing in the picture that is
  shown changes by it. A step is .5 to 5 in a hundred of the number, .01 for a colour, 1 for a small whole
  number. When it has stood still for .6 s, is laid down, or the window closes, it is written into the file:
  at exactly its place, with its digits (`2.0` and not `2` where there was `1.5`, for `2` is a whole number),
  below 0 in brackets where a minus stands before it. What an editor has saved goes before the hand: it writes
  only into the very text of the file from which its places come, else the bar says why not. The new text is
  written whole into a copy, `.onda/put-NAME-` and six letters, with rights, tags and attributes, and flushed
  to the disk; then the two change places in one step, and if somebody has saved in that moment, back again.
  (Only if the file is a link to another disk does the copy lie beside it.) The copy goes only if its text is
  the one of before or the one of the hand. Any other text stays, and the bar and the terminal say where; so
  does the next `onda play` if it finds a copy that a stopped window left. Two gaps stay: a copy beside the
  file is not looked for then, and what a program still writes into the old file after the last look at it is
  lost. A file that is protected against writing or has a second name (a hard link) is left alone. Z brings
  back what stood there before the hand took it, also after it was written. An editor that has the file open
  will want to read it again.
- **From outside.** `onda live`, in the film's folder, says what the window shows: a sentence, then a fact
  in each line, always the same ones in the same order: film, shot, moment, clock, pass, size, camera (as it
  can stand in a shot), view (the film's, or turned by hand), the number in the hand, the last click into
  the picture of the film's camera (place in a still, and moment), whether the last save is shown, the
  mistake. `onda live 0:42`, `stop` and `go` move its clock; the window says so for two seconds. They do
  nothing while a number or the camera is in the hand there, or within two seconds of a key or the mouse,
  but say why, with status 1. `onda live picture` writes what is shown into `out/`, as large as a still and
  also with the turned camera. It is the picture of the window's program, made smaller by the Mac: not the
  bytes of `onda still`. A file that is there is never replaced: without a name it takes the next number.
  `onda live changes` lists what was changed since the window was opened. A save that changed only numbers
  is listed number by number, if they were ready to be shown at once; any other as its file. U takes numbers
  back, the last one first, and passes over those that read otherwise by now. The window neither moves nor
  comes to the front. If two windows show a film, the first one answers.
- **The socket** is `.onda/live`, only for the same user (0600, and the window asks the system who it is).
  Both sides use the relative name: the full one would be too long in a deep folder. One line of at most 400
  bytes comes in, a few words are known, and nothing of it is run or used as a path; a picture's name may
  hold no `/`. The window that holds `.onda/live.lock` has the socket and removes one that a killed window
  left.
- **A film that crashes, fails or hangs** (no picture for 20 s, with the C engine 60) leaves its last picture
  and the reason in the bar. Time in which the window itself stood still, by Ctrl-Z, does not count. A healthy
  picture of "the long way out" took up to 2.5 s at 4K, with a load of 11 to 16. The next save starts it
  again, and so does going to another moment. What it prints goes to the terminal, at most 1000 lines a second
  from each film program. The rest is left out, and one line says so.
- **A film the chip cannot draw** is drawn by the C engine, on several cores and with pictures left out. The title
  says so, the terminal why.

How the parts work together:

| Part | What it does |
| --- | --- |
| `cli/play.c` | `onda play`: finds film and settings, then becomes the window. Three hidden commands for it: `-play-build` builds the film and prints the program's path, `-play-numbers` does so with the numbers in a table, `-play-still` saves a still with a program that is there |
| `cli/window.m` | `bin/onda-window`, a program of its own: window, keys, clock, watching the files, asking for pictures, answering `onda live` |
| `cli/live.onda` | `onda live`: one line to the window, and its answer in words |
| `engine/live.c` | the film program's side: `film -chip -live` |

The film program gets shared memory with room for `PLACES` pictures (each `W * H * 3` bytes, rounded up to
16384) as open file `FD`. It lists its shots (`shot`, first, end, hold, name, with tabs), then `ready`, and
`open` when the engine is set up and can draw. Until `open` the chip's compiler may be at work and no code of
the film runs, so the window has 10 minutes of patience; its 20 seconds count from there. Then it reads lines
`FRAME PASS PLACE`, draws each into its place and answers with the same line. Before that comes a line with
the picture's camera, `camera` and from, to and angle as `camera()` got them. A line `hand` with seven such
numbers takes the camera out of the film from the next picture on; `free` gives it back. Each makes the shot
be set up again. Then the line before an answer is `hand AHEAD LIFT`: how far away the middle of the picture
is (0: sky) and by how much the ground has lifted the camera. `number PLACE X` gives a number in the table of
the film another value, and `shot` says that the shot has to be set up again for it; both count from the next
picture on. What the film prints goes to the terminal. It ends when its input does, or a second after the
window has died. A build whose window was killed gets to its end by itself, and is there for the next start.

`-play-build` runs `film -chip -check`, which keeps what Metal compiled in `film.chip` (section 9). The film
program that the window then starts reads it there and compiles nothing. The window starts a film program only
when no other is on its way to `open`. A change in the chip's part of "the long way out" was on the screen 37 s
after the save, .3 s after the end of the build, with a load of 11 to 25; that was before the real calls
(section 9), with which Metal's compiler takes 5.6 s there instead of 34.

For the numbers `onda-language film --numbers` writes a `film.c` that is the same text for every film that
differs only in them, `numbers.h` with their values, and `numbers.txt`: for each its place in the table,
whether the shot has to be set up again (`shot`) or not (`picture`), and where it stands in which file.
`files.txt` says for which text of each file these places are right. `-play-numbers` builds that, in
`.onda/build/numbers-*`, as soon as the ordinary build is shown and nothing else is to do. After a save
`-play-numbers PROGRAM` only makes the text again and compares it with that of the program, which takes about
as long as `onda check`. If it is the same, the window sends the program what has changed. That program has
set up the shot on the screen beforehand. Values that the film works out once, when it starts, are worked out
again after each change.

The window runs two film programs: one draws the shot that plays, up to 5 pictures ahead, the other sets up the
next shot and draws its beginning, so a cut costs nothing. If a film spends more than .7 of a core on its
pictures (the C engine, or much computing in `world`), several programs draw side by side, at most one for each
fast core and as many as fit in 40% of the memory. The pictures are drawn at 4/3 of `--size` as for a video and
scaled to the window on the chip, by the mean over the area. They are byte for byte those that `onda still
--engine metal` hands to ffmpeg.

Keys, signals, the clock and what all the programs write are served by one thread, so nothing on it may wait
without a limit; no key and no Ctrl-C would work meanwhile. It reads at most 128 KB of a program's lines at a
time, writes to the terminal from a queue of its own (a terminal stands still by Ctrl-S), takes a lock that
somebody else has for an error, gives the chip 3 s to draw the window, and gives up on a process that does not
die 2 s after its KILL.

Without a window, for tests: `ONDA_PLAY_SCRIPT=FILE` takes keys from a file (the words are listed in
`window.m`), `ONDA_PLAY_LOG=FILE` notes when each picture came and was shown and how late it was,
`ONDA_PLAY_PATIENCE=S` replaces the 20 seconds, the 60 and the 10 minutes, `ONDA_PLAY_BEHIND=1` opens a window
that takes no focus, with a script too. (While others cover it wholly, it shows nothing new, and a script that
waits for a picture waits.)

**Measured** on the M2 Pro beside other work (load 6 to 20). From a key to the picture, the window's part
included but not the wait for the screen: one picture on 1 ms, with the key held down 4 to 8; the next shot 1
ms; any other shot of the train film 111 ms in the middle, 195 at worst. From saving to the new picture: the hut
film 1.5 s, the train film 2.5 s, nearly all of it the build. The window takes 1 to 3 ms for a picture. Copying
one into the shared memory takes .1 ms at 720p, .3 at 1080p and 1 at 4K, so there is no need for memory that
only the chip fills. The train film and "the long way out" ran from beginning to end at 720p and 1080p without
leaving out a picture; the train film at 4K left out 45 of 2152. When another program holds the chip for a third
of a second, pictures are lost. The squirrel film, which computes about .12 s for each drawing itself, lost
between 101 and 425 of about 1900 at 720p, depending on what else the Mac did.

### Size and quality

The picture is drawn at 4/3 of the output size and scaled down by ffmpeg with `flags=area`: width and height
each become `(n * 4 / 3 + 1) / 2 * 2` in whole numbers. With the C engine and x264, ffmpeg arguments are those
of the reference's `render.sh` except for the values below.

| | drawn at | x264 preset | crf | hevc `-q:v` |
| --- | --- | --- | --- | --- |
| draft | output size | veryfast | 23 | 60 |
| normal | 4/3 | veryfast | 19 (as `render.sh`) | 75 |
| high | 4/3 | medium, `-rc-lookahead 20` | 14 | 85 |

So at 4K `draft` draws 3840x2160 points, not 5120x2880: "ten thousand winters" takes 3:54 against 5:37. Its
video is also packed more coarsely (crf 23, not 19).

x264 gets one thread with the C engine, which needs the cores itself. With the chip it gets as many as there
are fast cores (6 on the M2 Pro); the number is part of a piece's key, so it does not depend on `--jobs`.

`encoder = hevc` is `-c:v hevc_videotoolbox -q:v N -g 48 -tag:v hvc1`; without the tag QuickTime and iPhones do
not play the file. It needs a Mac and works with either engine.

With the chip, frames for a video come out of the program as nv12 in the video's size, scaled down on the chip
(mean over the area, BT.709, limited range), and pass through `setparams=range=tv:colorspace=bt709` in place of
`scale`. Primaries and transfer stay unset, so that the video carries the tags of the C engine's: matrix and
range only (ffmpeg 8.1 ignores `-color_primaries` and `-color_trc` here).

`high` was judged by eye and is good. Preset slow takes ffmpeg twice as long for .04 to .1 dB, which cannot be
seen at twice the size, and files up to 4% smaller. Medium's own lookahead of 40 frames takes 1.34 GB at 4K, not
.87, for less than .03 dB.

`onda still` draws and scales the same way and writes `out/still-0118.50.png` (the time asked for, in minutes,
seconds and hundredths; `-pass2` if asked). So a still shows exactly what the film will show. (`still.sh`
draws 1920x1080 without scaling down.) With the chip a still is drawn by the chip too, as rgb24, and scaled by
ffmpeg.

The last line of `onda still` says what the picture costs: `1,234,567 triangles, 80,005 of them still; the film
program needs 2.6 GB`. Still ones are made once for a shot. The film program writes the numbers into the file that `ONDA_COST`
names. The memory is the most it has had: on a Mac the footprint, with what the chip holds; on Linux VmHWM and
VmSwap. ffmpeg is not in it, and a piece of a render can need more than one still.

### How many at a time

Buffers, bytes per drawn pixel: distance 4, triangle number 4, material 1, colour 12, output 3, blur copy 12,
motion 8, powder 9: 53. Fixed: noise 48 MB, shadow maps 80 MB. Triangles and marks: up to about 110 MB in this
film. ffmpeg needs memory too, most of it for the frames that x264 looks ahead.

| Output (drawn) | film program, all shots of the train film | ffmpeg, `normal` / `high` | One drawing |
| --- | --- | --- | --- |
| 720p (1706x960) | 104-313 MB | 81 / 113 MB | 1.5 G cycles, about 0.43 s |
| 1080p (2560x1440) | 153-404 MB | 167 / 235 MB | 3.4 G, about 1 s |
| 4K (5120x2880) | 419-990 MB | 668 / 917 MB | 12 G, about 3.7 s |
| 4K `draft` (3840x2160) | up to 648 MB | 628 MB | |

macOS holds on to freed memory, and ffmpeg frees a raw frame (44 MB at 4K) for each one it reads. So `onda`
sets `MallocSpaceEfficient=1` for the programs it starts. Without it ffmpeg takes 990 MB at 4K, not 668; the
film program takes the same with and without. It costs no processor time and changes no byte of the video. Apple
does not document it. If a later macOS ignores it, each piece at 4K takes .3 GB more: measure again.

The figures above and in the next two tables are the C engine's.

Default: `min(performance cores, half of the memory / need)`, at least 1, where `need = 245 MB + drawn pixels *
96 bytes` (113 for `high`, 125 for `draft`), as in the heaviest shot of the train film. On the 16 GB M2 Pro that
is 6 at 720p and 1080p, and 5 at 4K (4 for `high`, 6 for `draft`). Cores come from `hw.perflevel0.physicalcpu`,
elsewhere from `nproc`'s count. `--jobs` overrides it.

**What the pieces really take** is looked at once a second while they are drawn, film program and ffmpeg
together: on a Mac the footprint, which counts compressed and swapped memory, too; on Linux Pss and SwapPss.
From then on only so many are drawn at a time as fit into half of the memory with the greatest that any pair
has had. If too many run, those begun last are ended and drawn again later, and `onda` says once: `this film
needs 2.6 GB for each piece: 2 at a time from now on`. The number never rises again in that run. One piece
alone always goes on. With `--jobs` nothing is ended. The pieces are the same in any case, so the video is, too.
`onda sheet` does the same with its film programs; one that is begun again goes on after its last picture.
All begin at once, and their memory comes within about two seconds: six of 2.0 GB (the storm film, 720p) never
passed half of 16 GB before the watch had cut them to 4; six of 2.6 GB would for a second or two (not measured).
If such a film comes, let them begin one after the other.

Why not 6 at 4K: shots 14 to 25, stopped after 80 to 210 s, on that Mac with 11 GB of other programs open and a
few of them drawing too. Work is what film and ffmpeg did, in thousand million instructions a second.

| At a time | film + ffmpeg | compressed by macOS | swapped out | Work |
| --- | --- | --- | --- | --- |
| 4 | 5.3 GB | .04 GB a second | 0 | 47 |
| 5 | 6.6 GB | .1 to .2 GB a second | 0 | 49 to 55 |
| 6 | 8.2 GB | 1.1 to 1.2 GB a second | 0 and .9 GB | 50 to 52 |
| 6 without `MallocSpaceEfficient` | 10.3 GB | 1.4 GB a second | 2.8 GB | 48 |

What fits is faster with 6. Shots 3 to 14, cut down to 6 drawings each, took 70 to 77 s (5.6 GB); with 5 at a
time 83 to 86 s (4.6 GB), with 4 at a time 93 to 110 s (3.7 GB).

**With the chip** `need = 560 MB + drawn pixels * 42 bytes + video pixels * B`, with `B` 150 bytes for x264
(`draft`, `normal`), 180 for x264 `high` and 40 for hevc. Again at most the performance cores; above 1080p at
most 2 with x264, which in a film that the chip draws quickly is then the slowest part and has all the cores
with two, and 3 with hevc, where the film's own C code can be the slowest part. On the 16 GB M2 Pro: 6 up to
1080p, 2 at 4K with x264, 3 with hevc.

Memory with the chip, one piece of the train film, measured, in MB:

| Output | film program | ffmpeg |
| --- | --- | --- |
| 4K `normal` | 1,176 | 1,227 |
| 4K `high` | 1,123 | 1,476 |
| 4K `draft` | 883 | 1,212 |
| 4K hevc | 1,163 | 327 |
| 1080p | 640 | 327 |
| 720p | 536 | 138 |

The squirrel film, with millions of triangles, takes 1,700 to 2,010 MB for its film program at 4K, and once
2,800 for the whole film in one process: with 3 pieces of hevc in its biggest shots that is a little over half
the memory.

**Whole films on the chip** with `onda render`, video included (M2 Pro, 2026-12-25, one film at a time; beside
it only a storage check of macOS, about a core, and now and then a short test build). The films last: train
1:59, squirrel 1:18, "ten thousand winters" 2:12 (3,180 pictures), "the long way out" 3:20 (4,800 pictures, one
take), "one tide" 0:24, the GIF film (not in this
repository) 0:10.

"Before" is an earlier engine, "after" the same one with 1,024 threads and only what the film uses (section 9,
both points); `-`: no undisturbed measurement.

| Film, size | Encoder | At a time | Before | After | Processor time (before) | Video |
| --- | --- | --- | --- | --- | --- | --- |
| train 720p | x264 | 6 | 0:12 | 0:12 | 84 s | 159 MB |
| train 1080p | x264 | 6 | 0:25 | 0:26 | 193 s | 334 MB |
| train 4K | x264 | 2 | 1:38 to 1:40 | - | 709 s | 1,153 MB |
| train 4K, `draft` | x264 | 2 | 1:23 | 1:22 | 605 s | 771 MB |
| train 4K | hevc | 3 | 1:12 | 1:05 | 25 s | 1,163 MB |
| squirrel 720p | x264 | 6 | 0:36 | 0:36 | 232 s | 110 MB |
| squirrel 4K | x264 | 2 | 1:47 | 1:50 | 534 s | 846 MB |
| squirrel 4K | hevc | 3 | 1:14 | 1:12 | 171 s | 1,076 MB |
| ten thousand winters 720p | x264 | 6 | 1:13 | 1:00 | 166 s | 254 MB |
| ten thousand winters 4K | x264 | 2 | 7:28 | 5:37 | 829 s | 1,697 MB |
| ten thousand winters 4K, `draft` | x264 | 2 | 4:38 | 3:54 | 717 s | 1,203 MB |
| ten thousand winters 4K, `high` | x264 | 2 | 8:53 | - | 3,547 s | 3,456 MB |
| ten thousand winters 4K | hevc | 3 | 7:23 | 5:27 | 99 s | 2,213 MB |
| the long way out 720p | x264 | 6 | 1:51 | 1:32 | 139 s | 182 MB |
| the long way out 4K | x264 | 2 | 14:53 | 12:07 | 970 s | 1,240 MB |
| one tide (0:24, written in Onda) 4K | x264 | 2 | 0:28 | - | 134 s | 223 MB |
| the GIF film (0:10), 960x960, `high` | x264 | 6 | 0:05 | 0:04 | 30 s | 32 MB |

In the two long films at 4K the chip is busy all the time (samples once a second: 100%, in `high` 92%), so the
encoder makes no difference there: hevc and x264 take equally long.

x264's own processor time grows by up to 1.8 times when the chip works at full power beside it, for the Mac
then lowers the processor's clock: four busy cores do 3.26 thousand million steps a second alone, 3.13 and then
2.22 beside "ten thousand winters" at 4K. So processor seconds of two versions cannot be compared: with
the "after" engine the whole render of "ten thousand winters" at 4K took 1,475 s of processor time, against
829 s.

The train film has 2,864 frames but 2,098 drawings (shots on twos). With the C engine:

| | At a time | Time | Processor time | Video |
| --- | --- | --- | --- | --- |
| 720p, a quiet Mac | 6 | 3:00 | | 155 MB |
| 720p, other work running | 6 | 4:20 to 4:31 | | |
| 720p, other work running | 4 | 5:39 | 20 minutes | |
| 4K, other work running | 4 | 34:46 | 8,553 s | 1.13 GB, 75 Mbit/s |

The 4K video decodes without an error and shows the same picture as the one in 720p: SSIM .951 on average over
239 frames, compared at 720p. The one 8-second shot of the starter film takes 16 to 18 s, against 63 s in one
piece.

## 8. Measured, never tried, limits

### Measured

On the M2 Pro, 2026-12-23.

| Question | Result |
| --- | --- |
| Does the engine draw the same bytes? | yes: every frame of all 25 shots at 854x480 in pass 4 (2,864 of 2,864) at 480x270 in passes 2 and 3, at 1920x1080 in pass 1, and 158 of 158 moments in `compare.sh`, which cover all passes |
| Does a frame depend on earlier frames? | no: `compare.sh` draws single moments, `--full` draws runs |
| Memory errors, undefined behaviour? | none found: both films with `-fsanitize=address,undefined,float-cast-overflow`, all frames at 160x90 in pass 4, moments in all passes and at 1280x720 |
| Is it right for films unlike the first? | `tests/engine.sh`: 420 checks with small films, and one for each film in `workspaces/` (does it link?). The first engine failed 54 of the first 71 |
| Speed | below |
| Is the engine in Onda slower than the C engine it came from? | no (2026-12-25, processor cycles): 1.8 to 4.9% fewer for the finished picture of the train film and of "ten thousand winters", the same within 1.2% in pass 1 of the train film |
| Does the chip's picture look like the C engine's? | yes, not to the byte: section 9 |
| Does the video look the same? | the train film from both engines, x264 `normal`, luma PSNR and SSIM: at 720p 39.6 on average and 35.3 at worst, .973 and .948; at 4K (all 2,864 pictures) 41.5 on average, .973 and .958 at worst. That is what two compressions of one picture differ by |
| Speed on the chip | below |

Speed: least CPU cycles (thousand millions) of 6 runs at 1706x960 with the release flags, set-up included. The
machine was busy, so differences under about 3% mean little.

| Frames | reference | engine |
| --- | --- | --- |
| 480-483 Viaduct | 6.87 | 6.67 |
| 1300-1307 Converging | 7.11 | 6.91 |
| 2300-2303 Racing the sun | 6.66 | 6.54 |
| 2600-2603 Gone | 8.53 | 8.42 |

Without `-flto` the split into files cost 3 to 5% in a prototype. So: separate files and `-flto`. When you
change an inner loop, measure cycles (`/usr/bin/time -l`), not seconds.

**On the chip** (M2 Pro, 2026-12-24, macOS 27.2). The whole train film drawn at 5120x2880 and scaled to
3840x2160 by the chip, without an encoder: 57 s for 119 s of film, 10.5 s of processor time. (The C engine takes
8,553 s of processor time with x264.) A drawing at 5120x2880 takes 18 to 42 ms, on average over the film 24.6,
against 3,730 ms of processor time on average in C:

| Part | chip, ms | C, ms |
| --- | --- | --- |
| surfaces and sky (C: strokes and paint) | 16.3 | 2,701 |
| travel blur | 2.6 | 664 |
| powder | 1.7 | 111 |
| finish (C: paper and bytes) | 1.4 | 45 |
| marks | 1.3 | 62 |
| what is seen (C: triangles) | 1.0 | 123 |
| lines | .15 | |
| small shadow map | .12 | |

**`LIFTS`** against `NEARSIZE` and neither, a take from 600 m to 2 m and up again over a valley with a wood and a
village, all materials (2026-12-24; the least of 2 times 7 drawings, five moments, processor busy). At 3840x2160
12.4 to 16.8 ms a drawing, 12.5 to 18.2 and 11.0 to 15.6. Its surfaces cost a third less than those of `NEARSIZE`
(6.0 to 8.2 ms, 8.9 to 11.9), its marks 2.2 to 2.9 ms more, for all that are ever needed lie there: 422,478, not
120,635. At 1920x1080 the marks decide: 6.8 to 9.7 ms, 4.8 to 8.1 and 4.4 to 7.5. In C, on Linux, 576 pictures at
640x360 took 114 s of processor time, 111 and 108. A take of 120 s begins 1.5 s later, for its marks and its mesh.

In the first drawing of a shot both shadow maps together take 1.4 to 2.1 ms. At 1706x960 a drawing takes 3 to
4 ms. Starting takes .18 s for the tables of grain (as in C), .05 s for the chip and .05 to .15 s for the
first drawing. The film program takes 1.1 to 1.4 GB at 5120x2880 for the train film, 1.6 to 2.8 GB for the
squirrel film, whose millions of triangles lie in memory twice.

**Encoders** at 4K. Frames a second with the processor free: x264 25 with one job, 27.5 with two; hevc 44 to 47
with any number. x264 takes 290 ms of processor time a frame, hevc 4. Mean of shots 3, 14 and 24:

| | Mbit/s | SSIM | luma PSNR |
| --- | --- | --- | --- |
| x264 `normal` | 93 | .972 | 41.2 |
| hevc `-q:v 75` | 112 | .977 | 42.9 |
| x264 `high` | 192 | .987 | 45.2 |
| hevc `-q:v 85` | 223 | .989 | 46.7 |

hevc smooths the finest grain of the paper a little. To look as good as x264 `normal`, grain included, it needs
about 20% more bytes.

**On Linux** (i7-4790, 4 cores with 8 threads, Arch, gcc 16 and clang 23; tests of 2026-12-25, figures of 2026-12-24).
All tests pass; those of the chip say that they skip, but for
Ctrl-C in a terminal, which needs `expect`. With gcc and 8 jobs a still of
the starter film takes 1.4 s at 720p and 8 s at 4K, the whole film 27 s and 215 s. The train film at 720p took
7:58, before the engine's latest repairs, against 3:00 on the M2 Pro. clang's film program is about 10% faster
than gcc's. Strict frames of the two machines differ in a few hundred pixels at most, of 921,600, and are the
same bytes when libm is called in double on both; the release builds differ in up to 6%, not to be seen.

### Never tried

A film at another rate than 24 looked at by eye; a whole film at 1080p through `onda` with the C
engine; the chip on another Mac than this M2 Pro, or on another version of macOS than 27.2 (it asks for macOS 15
and an M1 or later; the refusal before macOS 15 was only imitated).

### Limits

1. **One code change redoes the whole film.** Accepted. Guessing which shots a change touches would risk a
   film with stale shots.
2. **`path` runs towards +z only.** Enough for tracks, roads and rivers that do not turn back. A winding path
   needs another interface; wait until a film asks. The hut film draws its footpath as a kind of ground.
3. **Only one ground**, a height for each x and z. Caves and overhangs must be built from shapes with a
   `hole`.
4. **Numbers**: 60,000 powder puffs a frame (more are left out, with one warning), 254 materials, 64 inks,
   part ids to 65535.
5. **Marker sizes were tuned for one film.** Haze and the small shadow map can be set. Other constants, such as
   the 900 m of the big shadow map, cannot. Add a field when a second film needs it, not before.
6. **`-mcpu=native`** ties a build and its pieces to one kind of machine. On another processor `onda` builds
   again by itself.
7. **On the chip, 16,777,215 triangles**, the still and the moving ones of one frame together. More ends the run
   with a message. The room is shared out anew for each shot; a frame so large that three drawings do not fit
   takes them one after the other.
8. **On the chip, memory of films with millions of triangles.** The first guess at how many pieces fit at a time
   was measured on the train film and does not count triangles. `onda render`, `onda gif` and
   `onda sheet` correct it while they draw.
9. **What holds the chip back.** In a film that the chip draws quickly, first x264, which runs on the processor
   (hevc does not). Then the film's own C code: the squirrel film computes its squirrel anew for every drawing,
   120 ms on one core; more pieces at a time help there. In heavy films at 4K it is the chip, and there the
   film's own `paint`, which it runs for each of 14.7 million points. One drawing at 5120x2880, all passes:
   "ten thousand winters" 56, 88, 92, 104 and 67 ms (frames 100, 700, 1500, 2400, 2800); "the long way out" 86,
   530, 95, 59, 55, 157 and 147 ms (200, 1000, 1900, 2600, 3300, 4000, 4600); the train film 17 to 33; the
   squirrel film 22 to 30. At 24 pictures a second there are 42 ms for each. Without the three points of section
   9 (1,024 threads, only what the film uses, `int(x)` by the bridge) the mean over these frames is 133 ms for
   "ten thousand winters" (with them 82), 224 for "the long way out" (161), 40 for the train film (26) and 37
   for the squirrel film (25). With the paint left out, 97% of the surfaces' time is gone in "the long way out"
   and three quarters in "ten thousand winters": the rest is the engine's strokes, shadows and outlines and the
   film's `light`. `noise`, `rnd` and `hash` are about a fifth in both. (These shares are from before the
   kernels had 1,024 threads and held only what the film uses.)

### Open

- x264 or hevc as the usual encoder. It is x264: smaller for the same look. hevc is quicker at 4K only
  for films that the chip draws quickly (train, squirrel); for the two long films it is not.

## 9. On the graphics chip

`engine = metal` in `onda.conf`, or `--engine metal` for `render` and `still`. It needs a Mac with macOS 15 and
an M1 or later, and nothing else to install. The C engine stays the reference and the only engine elsewhere.
On a Mac the chip draws, also without a line; `engine = c` or `--engine c` switches to the C engine. If the chip
cannot draw a film, `onda` says why and the C engine draws it.

### How it works

- **One program holds both engines** when it is built for the chip: `film` draws with the C engine, `film -chip`
  with the chip (section 4).
- **The look is written once**, part in Onda (`engine/both/`), part in C. `chip.metal` holds by hand only what
  touches memory in another way than on the processor, and a few twins (below). The bridge (`cli/bridge.c`) reads
  the C files of engine and film after `cc -E -dD`, the C made of `engine/both/` among them, takes every type,
  table, variable and function that `chip.metal` names and does not declare, with all they need, and writes them
  as Metal at its two `#pragma onda` lines. The materials' `paint` functions are chosen there by the number of
  the material; `light`, `ground.kind`, `path.x` and `path.y` are called by fixed names. The film's variables
  are copied for each drawing, the `static` ones of a file too. Before the bridge reads the text from `cc -E`,
  `cc` checks that very text, less its `#define` lines (`-fsyntax-only`), not the file, which may be saved in
  between. So the bridge only ever reads what is C; a film that is no C gets the words of `cc` from the plain
  build, as with the C engine.
- **The text is compiled once** (no Xcode, no `metal` compiler). `film -chip -check` writes what Metal's
  compiler made of the film into a file beside the program, `metal-KEY/film.chip`. `onda` runs `-check`
  before every render or still on the chip and in every build of `onda play`, so the file is there before the
  programs that draw start. They only read it, and with it a start compiles nothing, however many start at once.
  Without it a start depends on what macOS itself keeps, and programs that start at the same moment often each
  compile again (`onda render` starts all its jobs at once).
- **The time it takes.** "ten thousand winters" takes 3.3 s to compile and .09 s with the file, of which
  checking the file is about 2.2 ms (macOS's own store shut off, much other work on the Mac). After a change in
  a paint function `-check` compiles again: 1 to 1.5 s, and 4.2 to 4.7 s for the space film (an earlier form), whose
  paint functions are large (both measured with other work on the Mac). For the space film made as one take,
  Metal's compiler takes 5.6 s; without the real calls below it took 34 s. After a change that does not show in
  the chip's text, `-check` finds the file of the build beside this one, uses it and copies it.
- **The file** is Metal's own archive (`MTLBinaryArchive`: the compiled text and the programs for this chip),
  then a key and a sum (SHA-256) of all before it. The key is a sum of the made text, every option of the
  compiler (macros, language version, math mode), the build of macOS and the name of the chip. A file whose key
  or sum does not fit (another macOS, cut short, damaged, empty) counts as none: the text is compiled, and the
  next `-check` writes the file anew. It is 2.3 MB for the hut film and 3.8 MB for "ten thousand winters". There
  is nothing to set and nothing to clean: it goes with its build folder.
- **Writing it.** It is written as `film.chip.part` and renamed when whole, under a lock, so two programs never
  write it at once. HUP, INT and TERM wait the fraction of a second that takes. What a killed program left is
  written over by the next. If it cannot be written, the film is drawn all the same, every start compiles, and
  `-check` says so on standard error (`film: what was compiled for the graphics chip is not kept: ...`). `onda`
  does not show that line when the check passes.
- **What Metal leaves.** Metal puts that file together in `com.apple.gpuarchiver/gpuarchiver-XXXXXX` in the
  user's folder for caches, about 2 MB each time, and never removes it. So a program that writes `film.chip` has
  a folder for caches of its own, `onda-chip-PID-TIME`: the variable `DIRHELPER_USER_DIR_SUFFIX` tells macOS so,
  from before the first compile until the file is written. A link in it leads to what Metal keeps for all
  programs (`com.apple.metal`). The folder goes when the program ends. What a killed program left goes with the
  next one that compiles, once no process has its number; links and folders with any other name stay. While the
  variable is set, nothing here may ask macOS for the folder of temporary files: it would make one that nobody
  can remove. If macOS takes no notice of the variable one day, all works as before but the folders stay, and
  `tests/engine.sh --chip` fails.
- **In a large film the large functions stay functions of their own** on the chip (`noinline`). Else Metal puts
  all that paints into one function. In a large film that function runs out of registers, so everything the film
  might need costs time, also where it never runs, and Metal's compiler needs half a minute and more for it.
  The rule (`choose_calls`, `cli/bridge.c`): a function's size is its words of C (names, numbers, signs) with
  those of all it calls, each time it calls it. If all that the film paints with comes to 200,000 words or more,
  each function of the film above 8,000 becomes a real call and counts as 10 words for its callers. So does
  `film_paint`, which chooses the material's `paint`: the engine calls it in three places, and else all that the
  materials paint stands there three times. The engine's own functions never do: it is quicker without. Only the
  text decides; the author sets nothing.
  - Sizes: the hut 1,700 words, the GIF film 4,800, the train film 43,000, the squirrel film
    65,000, the space film as one take 1,770,000.
  - Below the limit the made text is the same as without this rule, byte for byte. A small film is quicker
    without calls: a drawing of the train film would take a quarter to a half longer.
  - When they were new, real calls took the surfaces of a 5120x2880 drawing of the one-take film, alone, from
    314 to 110 ms (frame 200), from 852 to 592 (frame 1000), from 304 to 88 (2600) and from 477 to 200 (4000).
    The same frames take less today.
  - The line `// real calls: ...` in the build folder's `chip.metal` names them. A film that grows past the
    limit may change single points once: in 42 pictures of three films up to one in a thousand, mostly far
    fewer.
  - What costs time are words, above all large helper functions called from many places: each place counts.
  - Without `film_paint` as one call the surfaces of "ten thousand winters" take 26% more time, those of "the
    long way out" 2% (2560x1440, 1,024 threads). In a small film `film_paint` as a call would cost about 40%
    (train, squirrel).
- **32 threads run in step.** What some of them do, all wait for. So what is dear stands in one place, after the
  search for it: `lifting()` first looks for the next stroke that is seen, then paints (8% of the surfaces' time
  in "ten thousand winters"). And a thread group is 16 wide and at most 32 high, so that 32 threads lie on two
  rows of 16 points and see the same more often (`hand_out` in `gpu_metal.m`): 64 high is 2 to 3% slower in the
  train and squirrel films, 32 wide 1 to 6% slower in three of the four films.
- **1,024 threads.** Left to itself, Metal's compiler gives each thread of a large kernel 124 to 128 registers,
  and then only 384 threads of `surfaces` (448 in the squirrel film) have room at once. So every kernel asks for
  1,024, the most that a Mac's chip allows (`maxTotalThreadsPerThreadgroup`, `kernel_wanted` in `gpu_metal.m`).
  Each thread then gets 52 registers, the kernel has 3 to 5% more instructions (it keeps some values in memory
  for a while), and nearly three times as many threads are on the way, so that while some wait for memory others
  work. By itself this takes from the surfaces' time (2560x1440) 32% in "ten thousand winters", 21% in "the long
  way out", 25% in the train film and 14% in the squirrel film, and not one point of the pictures changes. If
  Metal refuses the number, the kernel is made without the wish (`ask_less`). Never tried on another chip: those
  from the M3 on hand out registers while a program runs, so there it may bring less.
- **Only what the film uses is compiled.** Code that never runs costs time too, since it takes registers from
  all threads: with the code for strokes on turned things in it, the train film, which has no such thing, took
  22.9 ms a drawing for its surfaces instead of 17.9. So `chip.c` tells the chip's text all flags that a
  triangle of the film can have (`ONDA_FLAGS`, `flags_in_use`), `flags_of` in `chip.metal` masks with it, and
  the compiler drops what belongs to the others, in most films the code for `LIFTS` and `EVEN`. `TURNED` and
  `FACES` always count: `lathe()` sets the first also without `LOCAL`, and `onda play` can bring the second
  about while the film runs. The code for turned things goes another way: `is_turned()` (`both/runs.onda`) asks
  `film.early` first, which the compiler knows, so an early film, as the train film is, has none of it. By
  itself (2560x1440, with 1,024 threads) all this takes 11% of the surfaces' time in the train film, 9% in the
  squirrel film, 2% in "the long way out" and 0.4% in "ten thousand winters". Single points of a picture may
  change when code goes (Metal's compiler then rounds in another order): up to 84 of 6.5 million in four
  pictures of the train film, 5 in the hut, none in the squirrel film.
- **Looked at and left out**, with 1,024 threads but for sorting by material and shared noise, which were tried
  before the kernels had that many: Metal's setting for small code (3% less time in "ten thousand winters", 15%
  more in "the long way out"), loops not unrolled (3% less in one of the two, nothing in the other, and the
  other passes get slower), sorting the points by material (2% in a pass of its own, 10 to 15% slower inside a
  group), noise shared between neighbours (9% slower in one film, no gain in the other), other limits than 8,000
  words (16,000 gives 1% less in one of the two long films and 4% more in the other; 4,000 and less, and 40,000,
  are slower in both).
- **The processor still does** everything that builds the frame: scene functions, `scenery`, `world`, `casters`,
  `over`, the ground mesh, placing the marks, placing the powder. A `draw_` call in `over` only notes its line
  or disc (`PenMark`), and a shadow caster that is no triangle of the scene is noted the same way; the chip
  draws both.
- **The passes, in this order**: the big shadow map (once a shot, or when the sun has moved), the small shadow
  map, what is seen (material and triangle number in 32 bits, and depth), surfaces and sky (in pass 1 the model),
  marks, veils (`FADES`, only in a film that has them), travel blur, then for each layer that has any powder (the
  nearest, then sums in order, then the clouds) and lines, then flare, flash, focus lines and paper in one, and out as rgb24 or nv12.
- **Three drawings are on the way at once**, so the processor builds the next while the chip draws. They are
  written in order. A kind of ground that is wrong is found by the chip and told with the same message as in C.
- **In memory, seen by both**: the triangles (the still ones once, then a stretch for the moving ones of each
  drawing on the way, so that a triangle's number is its place in one list, as in C), the marks, the materials,
  the tables of grain, and for each drawing its frame, the film's variables, puffs, lines, shadow casters and
  the finished picture. The pictures in between lie in images of the chip, the colours in 16-bit floats.

| File | What |
| --- | --- |
| `engine/chip.metal` | the passes of one frame, written by hand |
| `engine/chip.c` | what a frame is given, the order of the passes, the drawings on the way |
| `engine/chip.h` | the types both sides share, and what `main.c` calls |
| `engine/gpu.h`, `gpu_metal.m` | the only door to Metal: a small library, plain C to the outside |
| `cli/bridge.c` | what is taken out of the C code, the names, the glue |
| `cli/metal.c` | one C declaration written as Metal; most refusals |
| `cli/ctext.c` | reads C: words, signs, what a file declares |
| `cli/whole.c` | types of expressions: the rule for doubles cut or compared, the rule for small structs, the engine's pointers |

The engine builds and runs without Metal: `chip.c` is empty without `ONDA_METAL`, and `gpu_metal.m` is only
compiled for the chip.

### What a film must avoid

`paint`, `light`, `ground.kind`, `path.x`, `path.y` and all they call run on the chip. What it cannot draw is
refused, mostly with file, line and reason, and the C engine draws the film (section 7). The likely ones:

| Not on the chip | Write instead |
| --- | --- |
| a `static` variable inside a function that is not `const` | a variable of the file; painting only reads it |
| changing a variable of the film while painting | work it out in the scene function or `world` |
| `double`, `long double` | `float`, and `.5f`, `sinf` |
| `== .1`, `!= .1` (no float is .1) | `.1f` |
| a double cut to a whole number or compared, also in constants, tables, enums and sizes, or through `floorf`: `(int)(.29 * 100)`, `i * .01 * 100 < 5` (a bare `x < .5` is fine) | `.29f`, `.01f` |
| a pointer in the film's variables that painting follows or counts with | the number of the entry in a list |
| a table of pointers: `const char *rows[]` | `const char rows[][9]` |
| a text in a table that painting reads (it may only ask whether it is there) | a number |
| `f->shot->name`, or comparing `f->shot` with anything but 0 | `f->shot->id` |
| `printf` and other functions of the system | leave it out |
| pointers to functions, functions that call themselves | a `switch`, a loop |
| engine variables, and functions that the engine has only for the processor, such as `seen_ever` | ask in the scene function, keep the answer |

Rare: a local pointer without a first value, or of another type than what it points at; `goto`; `typedef` inside
a function; a pointer that hides in a `typedef` (`typedef const int *Way;`), which counts like one written out;
`_Alignas`, `packed`, `aligned` or `#pragma pack` in the film's variables (they would lie elsewhere on the
chip); `/=` or `%=` on a field of a few bits; an enum that names its type or has a number beyond an `int`;
`sizeof` of something worked out, such as `sizeof 'a'`; a list whose size is made from a table that names
functions or variables; a `const` table with small structs (see Traps) that names functions or variables, or one
declared together with its type inside a function; `materials` that are not a `const` list, or one entry for
several materials (`[A ... B]`). Of names, which may also be Metal's, only these are refused: a public variable
or function called `onda_film_state` or `onda_chip_text`, a struct called like one the engine declares
(`struct Scene`), and a variable, function, field or type called like a C type (`size_t`, `int8_t`).

`tests/bridge.sh` has the cases it is tried with. Some faults only Metal's compiler finds, such as a list whose
size is known only at run time; `-check` then gives its words, with the file and the function, and the C engine
draws the film. As a last guard the chip's compiler compares where every variable of the film lies with what `cc`
says; if one lies elsewhere the film does not start on the chip (`... does not lie in the same place in C and on
the graphics chip`).

For whoever works on the bridge: a name added to the made text is written `mine("@name")`, which gives
`onda1_name`. Names that begin with `@the` belong to the film: its own become `onda1_the1_NAME` at the top level
and `onda1_the_NAME` for fields, parameters and locals, and so stand in the words of Metal's compiler.
`tests/bridge.sh` gives a film a table, a variable, a type, a function ... named after every word of the made
texts (`tests/bridge/names.awk`). With `CALLS=n` set, `tests/bridge/pull.c` makes `film_paint` and every function
of the film a real call if it is above n words, whatever the film; `tests/bridge/calls` is a film with little text
and 286,000 words.

**Drawn, but with another result than in C** (not refused):

- constants without `f`, and `sin()` for `sinf()`, are worked out as float. No shade shows it, but a hash such as
  `sin(p * 12.9898) * 43758.5453` gives other random numbers. The engine's `rnd` and `noise` agree. (Where such
  a number is cut to a whole number or compared the film is refused, above.)
- A double that first goes into a float variable, a parameter or a field (`v3(i * .01, 0, 0).x`) is worked out
  as float and may differ in the last digit, so an `(int)` or `==` on it can then give another number.
- A signed whole number that overflows and is then compared or goes through `abs()`, such as
  `abs(2147483647 + (y & 7))` or `y + 40 < y`. C leaves the answer open: the tests build C with `-fwrapv`,
  `onda` builds a film without it, so C and the chip may differ there. Sums that wrap in seeds and hashes agreed
  everywhere.
- `powf` with a whole exponent from 1 to 9 is exact, so `(int)powf(10, 2)` is 100. A base next to 1 with a huge
  exponent is off: `powf(1.0000001f, 8388607.5f)` is 4, in C 2.72.
- `sinf` and `cosf` follow C up to 1e10; far beyond, they only stay between -1 and 1.
- Numbers below 2^-126 count as 0, except in the functions made of a float's bits (`ldexpf`, `frexpf`, `ilogbf`
  ...).
- What C leaves open: a float out of range turned into `uint8_t` or `int8_t`, a whole number divided by 0.

The maths functions of `math.h` for floats are there, except `lgammaf`, `tgammaf`, `remquof`, `nanf`, `sincosf`
and the `isnan` family.

### Layers

Both engines compare `near`, 1 / distance. A layer multiplies it: by 2^20 for layer 1, by 2^-40 for layer -2
(`lifted()`, `internal.h`). So all comparisons stay as they are, and whoever needs the distance takes the layer out
again: `metres_ahead()` for a point of the picture, `lifted(-layer)` for a thing whose layer is known. A film
without layers multiplies by 1, and no byte changes.

- **Why 20 bits.** Two things could change places only if one were a million times as far away as the other (.25 m
  and 262 km). Five layers take 80 bits more of the exponent, and a float has 126 below 1. More would be too many on
  the chip: its depth image holds floats from 0 to 1, so the highest layer in use lies at 1 and the others below
  it, and corners that close to 0 no longer meet as they should. Tried with walls that cross, at 640x480 and
  5120x2880: down to 2^-84 every depth was the same to the bit as in one layer; at 2^-88 two walls 5 cm apart at 4 km
  came out wrongly, at 2^-96 those that were 20 m apart.
- **The near plane.** The chip cuts at depth 1, and there a lower layer has none, so `seen_corner` gives a
  `clip_distance` as well. Metal does not let a painter take that in: `seen_point` gets a struct without it.
- **Where the number is kept.** A `Tri` has no byte left. `Scene.layers` has one for each triangle up to the last
  that is not in layer 0 (`n_layers`), so a film without layers keeps nothing. Lines, puffs and `draw_` calls have it
  in their own struct.
  A point that shows powder has no triangle to ask, so `colour_cloud` notes its layer (`cloud_layers`): from `near`
  alone it cannot be told, since powder may be a millimetre away. A `draw_` call keeps its camera, too.
- **Where the chip asks for it.** `surface_or_sky` looks up the triangle and its layer before anything else, while it
  has nothing to remember. The same line further down made all surfaces 3% slower, also without layers; first, they
  are 10% quicker than before there were layers (23.3 ms, not 25.9, for shot 14 of the train film at 5120x2880).
- **Powder leaves its depth in the picture, a line does not.** So `after.c` and `chip.c` go through the layers from
  -2 to 2, and in each draw the powder, then the lines, then the calls of `over`.

### The twins written by hand

These are written a second time in `chip.metal`. **Whoever changes an original changes its twin**, and runs
`tests/look.sh`.

| `chip.metal` | Original |
| --- | --- |
| `outline` | `outline`, `marker.c` |
| `surface_or_sky` | the pixel loop of `draw_surfaces`, `marker.c`: only the order of the steps |
| `flags_of` | `flags_of`, `both/surface.onda` |
| `brush_corner`, `brush_point` | `brush_on_ground`, `marker.c` |
| `veil_at`, `veil_point` | `draw_veil`, `marker.c`; `is_veil`: the same, `glue.c` |
| `seen_at`, `near_at` | the same, `internal.h` |
| `layer_at`, `power_of`, `own_of` | `layer_of`, `lifted`, `internal.h`; `own`, `after.c` |
| `has_kinds`, `has_lie`, `lie_of`, `wrong_kind` | the same, `land.c`; there `wrong_kind` stops the film, here it notes the place |
| `path_dir` | `path_dir`, `both/camera.onda` |
| `covered`; `cast_corner`, `cast_at`, `cast_still`, `cast_now`, `cast_noted_big`, `cast_noted_small`, `cast_big`, `cast_small`, `noted_big`, `noted_small` | `covered`, `shadowed.c`; `cast`, `cast_still`, `cast_moving`, `raster.onda` |
| `seen_corner`, `seen_point`, `depth_of` | `find_seen`, `fill`, `raster.onda` |
| `moves`, `widen`, `blur` | `blur_travel`, `blurred`, `after.c` |
| `front_corner`, `front_point`, `sum_corner`, `sum_point`, `clouds` | `draw_powder`, `add_ball`, `colour_cloud`, `after.c` |
| `pen_corner`, `pen_point` | `stroke`, `draw_disc`, `draw_star`, `after.c` |
| `finished` | `draw_flare`, `draw_flash`, `draw_focus`, `draw_paper`, `after.c` |

Which points of a shadow map a triangle covers is written once, in C for both: `casts_on` and
`margins` in `shadows.h`.
`for_flash` has no twin: it keeps the chip's 16-bit colours on C's side of the limits of a flash frame, by
asking `flash_at`. Two twins go another way than their originals to the same end, since a triangle or a line
may reach far out of the picture. Where `fill` counts from the farthest corner, `depth_of` takes the place at
which the pixel's ray meets the plane of the triangle: the chip's own depth loses digits there. And
`pen_corner` cuts what it draws of a line to the picture: with a corner billions of pixels away the chip draws nothing.

The order of the passes in `chip.c` is the twin of `draw_frame` in `main.c`. The maths functions at the top of
`chip.metal` stand for C's, and `scale_nv12` does what ffmpeg does for the C engine. A new field of `film` that
a taken function reads must also be in `FilmFacts`; a new pointer in a `Frame` or a `Scene` needs the chip's
address in `put_block` (`chip.c`).

Every kernel and painter stands in a list in `chip.c`, and `gpu_programs()` (`gpu.h`) makes them all at once,
from the file if it can. `tests/engine.sh --chip` runs the program where neither Metal's compiler nor what macOS
keeps can be reached (`sandbox-exec`), and so shows that nothing is compiled. It also tries damaged files, eight
starts at once, a stop while the file is written and a folder that cannot be written.

### How close

The chip rounds corners to a fine grid, its divisions and roots differ in the last digit, and a stroke changes
tone at a threshold, so single ends of strokes, single shadow strokes and edge pixels come out differently. Faces
of two boxes in the same plane fight in both engines, each in its own pattern.

Chip against C in one program (release build), finished pictures at 1706x960 unless said, the worst picture of
each. "Apart": share of pixels with a channel more than 24 of 255 apart.

| Pictures | PSNR | SSIM | apart |
| --- | --- | --- | --- |
| train film, all 2,864 frames | 36.1 | .968 | .232% |
| train film, 50 frames at 5120x2880 | 38.1 | .984 | .203% |
| squirrel film, 5 moments a shot | 46.5 | .998 | .045% |
| space film, 5 moments a shot | 49.5 | .9985 | .019% |
| the GIF film (not in this repository), 5 moments a shot | 38.2 | .953 | .527% |
| starter film, all 192 frames | 48.8 | .999 | .028% |

The space film is an earlier form of "the long way out": 14 shots, 1:40.

In the train film the mean colour of a block differs by 27.8 of 255 at most.

Some pictures hang on rounding. The paper of the GIF film (960x960) has strokes finer than a pixel,
so single specks fall on the pixel beside. Its shot 3 at .9: chip against release C 38.2 dB and .51% apart; the
strict C build against the release C build 37.4 dB and .62%. A `paint` that chooses by `floori` of a logarithm
hangs on it too: in shot 9 of the space film 120 of 20,000 points of its rings take the neighbouring tone.

Against the strict C build the chip is a median 2.7 dB further off than the release C build is (74 moments of
the train film in every pass, at 1706x960, pass 1 at 1920x1080; passes 2 to 4), at most 11 dB, and that where
the two C builds hardly differ (shot 1 at .5: 61.9 and 50.5 dB). Where a picture is hard, it is so for both:
shot 25 at .9 has 31.3 dB for the release C build and for the chip. In pass 1, whose lines are one pixel wide,
the medians are 41.0 for the chip and 46.0 for the release C build. From one drawing to the next both engines
change by the same amount to within .03% (four stretches in each of two films): the chip does not flicker
more. The shadow maps differ from the release C build's in fewer points than the strict C build's do.

### Looking for a fault

- Is it the chip? Make the same still with `--engine c`. Compare pass 2 first.
- `tests/look.sh` compares both engines at the listed moments, `--full SHOT` at every frame of a shot of the
  train film, `--film FOLDER SHOT:SHARE...` for any film. It leaves a picture of the worst places in
  `build/look/worst.png`: C, the chip, the difference.
- A finished picture fails there below PSNR 32 or SSIM .95, above .6% apart, or where a block's mean colour is
  more than 45 of 255 off or 20% of its pixels have no match near them.
- A share that falls on the border between two drawings can ask two builds for different drawings (`10:.9` of
  the train film: strict and release C), which looks like a grave fault (14 dB). Take a share beside it.
- `film -chip -check` says why the chip cannot draw a film. `chip.metal` as it was compiled lies in the build
  folder, `.onda/build/metal-KEY/`.
- `film -chip -times` prints the milliseconds of each part of a drawing.

### Traps

- **ffmpeg 8 takes raw yuv without tags for another colour space** when the output has BT.709 tags, and darkens
  it without a word. `setparams` comes first.
- **`path_dir` is rounded strictly** on the chip (`math_mode(safe)`), the rest with fast maths. A stroke's place
  is this direction times how far along the path it lies, so its last digit moves strokes.
- **`sinf` and `cosf` are made by hand** in `chip.metal`. Metal's quick ones are not exact enough for large
  angles, its exact ones too slow.
- **A whole-number division can lose its guard.** With Metal's compiler `n ? i % n : i` gives 0 for n = 0: it
  lifts the `%` out of the condition, and then takes it for proof that n is not 0. `/` and `%`, `int`, `uint` and
  `long`, `if` and `?:` alike. The bridge therefore writes every divisor that is not a constant as
  `onda1_divisor(n)`, which is `n ^ state.onda1_zero`, a zero only the running film knows (`write_divisor`,
  `cli/bridge.c`; `write_division`, `cli/metal.c`). A `/` or `%` written by hand in `chip.metal` whose divisor
  can be 0 must do the same.
- **Metal divides some whole numbers wrongly.** An unsigned constant from 2^32 - 128 up, divided by a number
  known only while the film runs, comes out one off for some divisors: `4294967295u / b`, or `-7 % b` with an
  unsigned `b` (there -7 is 4294967289). 64-bit numbers have the same fault with values just below 2^32
  (`4294967289l / b`). It need not be written as a constant: a variable, an argument or the counter of a short
  loop will do, if Metal's compiler can work out its value. So the bridge hides the number on the left too:
  `onda1_divisor(n)` gives back a small struct, and the bridge's own `/ % /= %=` for that struct put the left
  side through the same zero (`write_dividing`, `cli/bridge.c`). `tests/bridge/edges` tries such numbers with
  every one of these operators. No `/` or `%` written by hand in `chip.metal` has such a number today (the
  largest is the modulo behind `fmodf`, at most 4294967040); one added by hand with a large unsigned number on
  the left must hide it too.
- **`int(x)` of a float is written by the bridge.** `int_()` in `onda-run.h` promises the nearest int for what
  is out of range and 0 for what is no number. Asked for in the text, that takes about 20 instructions, and
  `stroke_at`, `noise` and `width_of` do it all the time: the train film's surfaces then take 20% longer, the
  squirrel film's 36% (5120x2880). The chip's own conversion keeps the promise by itself, for every one of the
  4,294,967,296 floats (`tests/bridge.sh` asks for all of them). Only what Metal's compiler works out
  beforehand is wrong: it makes any int of a constant beyond the ends. So the bridge writes `int_`
  (`write_whole`, `cli/bridge.c`), and there the bits of x go through a zero that only the running film knows,
  as with what divides. `tests/language.sh` draws a film that asks for such constants
  (`tests/language/films/wholes_in_paint.onda`).
- **A table of small structs is read wrongly.** A `static const` table of a struct with an alignment below 4
  (only `char`, `short`, `bool`, `uint8_t` and the like in it), at any depth, is stored by Metal's compiler with
  one spacing and read with another, when the row is not known while compiling. The bridge sends such tables
  through `FilmState` (`cli/whole.c`, `cli/bridge.c`). Plain arrays such as `uint8_t t[N][3]` are right. A table
  written by hand in `chip.metal` must not hold such a struct.
- **Faces in one plane** show another pattern on the chip.
- **Powder is summed in the order added**; of the heaviest puffs at a point the first wins, as in C.
- A pass sees what an earlier one wrote into memory reached only through an address only if that memory is bound
  (`gpu.h`).
