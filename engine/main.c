// main.c: runs a film: sets a shot up, draws its frames in order, writes them as raw rgb24.
//
//   film W H PASS FIRST END [RATE]     frames FIRST..END-1 to standard output
//   film W H PASS -n [RATE]            the shots: first frame, end frame, drawings a second, name; if
//                                      those are no whole number, as RATE/HOLD
//   film W H PASS -s ID:SHARE...       single moments of shots, SHARE from 0 to 1
//   film W H PASS -as NUMBER RATE SHOT:PICTURE...
//                                      pictures of shots (both counted in the film, a shot from 1,
//                                      a picture from 0) drawn as if each were number NUMBER of the
//                                      film, so that two can be compared: the paper is then the
//                                      same. PICTURE may be the length of the shot: what would
//                                      follow if it went on, which in a loop is its first picture
//   film W H PASS -ask RATE SHOT:PICTURE...
//                                      draws nothing: sets each of these moments (counted as for
//                                      -as) and calls film.world, which says what it was made to
//                                      say (onda ask). Neither ground nor scenery is built
//   film W H PASS -report NUMBER RATE X,Y...
//                                      no picture: what picture NUMBER of the film shows at these
//                                      pixels, one fact in a line (report.c)
//   film W H PASS -why NUMBER RATE     no picture: what there is in it, and why one sees it or not
//   film W H PASS -layers NUMBER RATE  no picture: what lies in front of what in it (layers.c)
//   film W H PASS -faults FIRST END RATE
//                                      no picture: where among these a veil goes through something or
//                                      stands still
//   film W H PASS -apart NUMBER RATE NAMES...
//                                      picture NUMBER again and again, each time with other things
//                                      left out. NAMES: as ONDA_PICK, or "" for all
//   film -sound [RATE]                 the sound of the whole film, a wav to standard output; no
//                                      byte if the film has none
//
//   film [-chip] -live FD PLACES W H [RATE]
//                                      single pictures, as another program asks for them (live.c)
//
//   film -chip [-times] [-nv12 OW OH] W H PASS ...
//                                      the same, drawn by the graphics chip; -times: how long each
//                                      part takes, to standard error; -nv12: frames for a video
//                                      encoder (BT.709, limited range), scaled down to OW x OH
//   film -chip -check                  can the chip draw this film? If not, says why, status 1
// What the film itself prints goes to standard error.
//
// ONDA_PICK in the environment names things that are left out, or alone drawn: report.c.
// ONDA_COST=FILE in the environment: into it, at the end, how many triangles the last picture has,
// how many of them stand still, and the most memory the program has had, in thousands of bytes.
#define _GNU_SOURCE // Linux: fdopen
#include "chip.h"
#include "layers.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#ifdef __APPLE__
#include <libproc.h>
#endif

Canvas canvas;
Material materials[256];
Haze haze_range;

static Scene scene;
// What film.casters adds, which is never seen: in the middle of the shot, where the sun is mid_sun,
// and at the moment of a frame that has another sun.
static Scene mid_casters = {.see_all = 1}, own_casters = {.see_all = 1};
static V mid_sun;
static Frame frame = {.scene = &scene};
static Plan plan;
static int rate = 24, pass;
static int live; // another program asks for the pictures
static struct { // -report: places of the picture that is asked about
  const int *at;
  int n;
  Give *give;
} asked;
// -layers, -faults: gets each picture as shapes, and nothing is drawn. 0: it is
static void (*look_at)(Frame *f, int number);
static uint8_t *picture;
static const Chip *chip; // draws in place of the engine's own C code; 0: it does not

_Noreturn void fail_with(int status, const Frame *f, const char *what) {
  const Chip *drawing = chip;
  chip = 0; // if closing it fails too, that ends the program
  if (drawing)
    drawing->close(); // the frames before this one are still written
  if (f && f->shot)
    fprintf(stderr, "film: shot %d \"%s\": %s\n", (int)(f->shot - film.shots) + 1, f->shot->name,
            what);
  else
    fprintf(stderr, "film: %s\n", what);
  exit(status);
}
_Noreturn void fail(const Frame *f, const char *what) { fail_with(1, f, what); }

static _Noreturn void misuse(const char *what) {
  fprintf(stderr, "film: %s\n", what);
  exit(2);
}

// ---- the film's description, checked and with its defaults filled in ------------
static Material with_defaults(Material m, int number) {
  int round = number == GROUND || m.flags & ROUND;
  if (round)
    m.flags |= ROUND;
  if (dot(m.along, m.along) <= 0) {
    m.along = v3(.30f, .88f, .36f);
    m.across = v3(.8f, -.1f, -.6f);
    if (!round)
      m.flags |= FACES;
  }
  if (m.flow || m.flags & FADES)
    m.flags |= LIFTS;
  if (film.early)
    m.flags &= ~(LIFTS | FADES);
  if (m.nib <= 0)
    m.nib = number == GROUND ? 19 : round ? 9 : 15;
  if (m.length <= 0)
    m.length = round ? 5 : 9;
  m.gap = m.gap < 0 ? 0 : m.gap > 0 ? m.gap : .7f;
  if (m.outline <= 0)
    m.outline = .80f;
  if (m.haze <= 0)
    m.haze = 1;
  if (dot(m.model, m.model) <= 0)
    m.model = v3(.45f, .30f, .80f);
  if (!m.seed)
    m.seed = number;
  return m;
}

static void settle(void) { // the drawings on the way are done
  if (chip)
    chip->close();
}

// A film whose numbers can change has those of its materials here, for its list is const.
__attribute__((weak)) void onda_film_set_materials(Material *all) { (void)all; }

static void take_materials(void) {
  memset(materials, 0, sizeof materials);
  if (film.n_materials > 0)
    memcpy(materials, film.materials, sizeof *materials * film.n_materials);
  onda_film_set_materials(materials);
  for (int i = 0; i < 256; i++) {
    if (materials[i].ink < 0 || materials[i].ink >= ONDA_INKS)
      fail(0, "a material's ink is not a row of Look.ink");
    materials[i] = with_defaults(materials[i], i);
  }
}

static void materials_anew(void) { // a number of them has changed while the film runs
  settle();
  take_materials();
  if (chip)
    chip->materials();
}

static void check_film(void) {
  if (film.n_shots < 1 || film.n_looks < 1)
    fail(0, "a film needs at least one shot and one look");
  if (film.n_materials > POWDER)
    fail(0, "a film can have 254 materials");
  if (film.ground.height && (film.n_materials <= GROUND || !film.materials[GROUND].name))
    fail(0, "there is ground, but no material for it: add [GROUND] to the materials");
  if (film.powder_ink < 0 || film.powder_ink >= ONDA_INKS)
    fail(0, "powder_ink is not a row of Look.ink");
  take_materials();
  if (materials[GROUND].flags & FADES)
    fail(0, "the ground cannot have FADES: there is nothing behind it");
  for (int i = 0; i < film.n_shots; i++)
    if (!film.shots[i].scene || !film.shots[i].name || film.shots[i].seconds <= 0)
      fail(0, "every shot needs a length, a scene function and a name");
  if (film.ground.lie && film.ground.n_lies < 1)
    fail(0, "film.ground.lie needs film.ground.n_lies, the number of its entries");
}

int has_veils(void) {
  int any = 0;
  for (int i = 0; i < film.n_materials; i++)
    any |= materials[i].flags & FADES;
  return any != 0;
}

static void set_haze(Haze h) {
  haze_range = h;
  if (haze_range.far <= 0)
    haze_range.far = fmaxf(9000, haze_range.near * 10);
  if (haze_range.near <= 0)
    haze_range.near = haze_range.far / 10;
  haze_range.most = haze_range.most < 0 ? 0 : haze_range.most > 0 ? haze_range.most : .62f;
}

// ---- one frame ------------------------------------------------------------------
static int hold_of(const Shot *s) { return s->hold > 1 ? s->hold : 1; }
static int at_least(int least, int n) { return n > least ? n : least; }
static int first_frame(int shot); // its number in the whole film

static void check_scene(Frame *f) { // what a scene function left behind
  if (f->cam.f <= 0)
    fail(f, "its scene function does not call camera()");
  float l = len(f->sun);
  if (!is_place(f->sun) || l <= 0)
    fail(f, "f->sun has no direction");
  if (fabsf(l - 1) > 1e-6f) // what norm() made keeps its bits
    f->sun = mul(f->sun, 1 / l);
  if (!is_number(f->shadow_size) || f->shadow_size <= 0)
    fail(f, "f->shadow_size must be more than 0; f->shadows = 0 turns shadows off");
}

// Asks the film for the camera, the light and what moves, at t seconds into the shot.
static void set_scene(Frame *f, const Shot *shot, float t, int n) {
  const V nowhere = v3(1e30f, 0, 0);
  float u = t / shot->seconds;
  // From the number of the frame, so that it has the same digits however the film is cut into
  // shots. While a shot is being set up there is none: n is 0, as in the film's first frame.
  float clock = n ? n / (float)rate : first_frame(shot - film.shots) / (float)rate + t;
  scene.n_tris = scene.still_tris;
  scene.n_lines = scene.still_lines;
  scene.n_groups = scene.still_groups;
  scene.n_layers = scene.still_layers;
  scene.top_layer = scene.still_top;
  scene.n_puffs = scene.puff_layers = 0;
  scene.looks_at = nowhere;
  show_groups(&scene);
  *f = (Frame){
      .t = t,
      .u = u,
      .e = .5f - .5f * cosf(u * 3.14159f),
      .clock = clock,
      .seconds = shot->seconds,
      .n = n,
      .pass = pass,
      .shot = shot,
      .plan = f->plan,
      .sun = norm(v3(.5f, .6f, -.4f)),
      .fog = film.haze,
      .sunline = -1e9,
      .sunline_rough = 5,
      .lit_from = .36f,
      .half_from = .06f,
      .shadows = 1,
      .shadow_at = nowhere,
      .shadow_size = 230,
      .inside_light = v3(.3f, .8f, .5f),
      .focus = {.x = .5f, .y = .5f},
      .scene = &scene,
  };
  use_look(f, 0);
  if (film.begin)
    film.begin(f);
  shot->scene(f);
  check_scene(f);
  set_haze(f->fog);
  if (film.ground.height && !f->inside) {
    float least = land(f, f->cam.o.x, f->cam.o.z) + .7f;
    if (f->cam.o.y < least)
      f->cam.o.y = least;
  }
}

static void set_travel(Frame *f) {
  int on_twos = hold_of(f->shot) > 1;
  scene.boil = f->n / (on_twos ? at_least(1, (rate + 3) / 6) : at_least(1, (rate + 4) / 8)) % 4;
  scene.twelfth = (long)f->n * 12 / rate;
  scene.shutter = 0;
  if (len(f->velocity) > 40) {
    scene.shutter = on_twos ? 1 / 34.f : 1 / 44.f;
    scene.heading = norm(f->velocity);
    scene.follows_path = dot(scene.heading, path_dir(f->cam.o.z)) > .9f;
    // in steps of an eighth of a right angle, or every stroke would be a new one in each frame
    float step = 1.5708f / 8, a = roundf(atan2f(scene.heading.x, scene.heading.z) / step) * step;
    scene.way = v3(sinf(a), 0, cosf(a));
  }
}

// Always with the camera of mid-shot and no speed, so that the film leaves out the same things.
static void ask_for_casters(Frame *f, Scene *into) {
  const Frame before = *f;
  into->n_tris = into->n_lines = into->n_groups = into->n_puffs = into->n_layers = 0;
  if (!film.casters || f->all_cast)
    return;
  f->cam = plan.cam[PLAN_CAMS / 2];
  f->velocity = v3(0, 0, 0);
  f->scene = into;
  f->layer = 0;
  film.casters(f);
  leave_out(into, 0, 0, 0);
  *f = before;
}

// The big shadow map. It lies ahead of the camera, less far when the camera travels far itself.
static void draw_still_shadows(Frame *f, const Scene *casters) {
  const Cam *cam = plan.cam, *middle_cam = &cam[PLAN_CAMS / 2];
  V from = cam[0].o, to = cam[PLAN_CAMS - 1].o;
  V ahead = norm(v3(middle_cam->F.x, 0, middle_cam->F.z));
  V middle = mad(mul(add(from, to), .5f), ahead, len(sub(to, from)) > 200 ? 260 : 430);
  middle.y = film.ground.height ? land(f, middle.x, middle.z) * .5f : 0;
  shadow_still(f, middle, casters);
}

// The map from the start of the shot is for the sun of mid-shot. Under another sun the casters are
// asked for this very frame, each time: a map that is kept would hold those of the frame before.
static void fit_still_shadows(Frame *f) {
  int is_mid = len(sub(f->sun, mid_sun)) == 0;
  if (still_shadows_fit(f) && (is_mid || !film.casters))
    return;
  if (!is_mid)
    ask_for_casters(f, &own_casters);
  draw_still_shadows(f, is_mid ? &mid_casters : &own_casters);
}

static float punch_of(const Frame *f) { // at 1 the whole picture would shrink to a point
  const float most = .99f;
  static int told;
  if (f->punch > most && !told++)
    fprintf(stderr, "film: shot %d \"%s\": f->punch must stay below 1, %g counts as %g\n",
            (int)(f->shot - film.shots) + 1, f->shot->name, f->punch, most);
  return fminf(f->punch, most);
}

static void set_frame(Frame *f, const Shot *shot, float t, int n) {
  set_scene(f, shot, t, n);
  if (f->punch > 0)
    f->cam.f *= 1 - punch_of(f) * expf(-t * 7);
  set_travel(f);
}

static void draw_frame(Frame *f, const Shot *shot, float t, int n) {
  if (chip)
    chip->begin();
  set_frame(f, shot, t, n);
  if (look_at)
    f->shadows = 0;
  if (f->shadows && !f->inside)
    fit_still_shadows(f);
  f->layer = 0;
  if (film.world)
    film.world(f);
  leave_out(&scene, scene.still_tris, scene.still_lines, 0);
  if (look_at) {
    look_at(f, n);
    return;
  }
  live_look(f);
  if (f->shadows)
    shadow_moving(f);
  if (chip) {
    chip->draw(f);
    return;
  }
  rasterize(f);
  if (asked.n) {
    int is_mid = len(sub(f->sun, mid_sun)) == 0;
    if (!asked.at) {
      report_shares(f, asked.give);
      return;
    }
    report_places(f, is_mid ? &mid_casters : &own_casters, asked.at, asked.n, asked.give);
    return;
  }
  draw_surfaces(f);
  if (pass > 2) {
    if (!f->inside)
      draw_marks(f);
  }
  draw_veils(f);
  if (pass > 3 && scene.shutter > 0)
    blur_travel(f);
  if (pass > 2)
    hold_over(f);
  f->layer = 0;
  if (pass > 3 && film.over)
    film.over(f);
  end_over();
  draw_flare(f);
  draw_flash(f);
  if (pass > 3)
    draw_focus(f);
  draw_paper(f, picture);
}

// ---- one shot -------------------------------------------------------------------
static struct { // the shots that are planned and built as one: a take, or one shot by itself
  const Shot *first, *last;
  float seconds;
} take;

static void find_take(const Shot *shot) {
  const Shot *a = shot, *b = shot, *end = film.shots + film.n_shots;
  while (shot->take && a > film.shots && a[-1].take == shot->take)
    a--;
  while (shot->take && b + 1 < end && b[1].take == shot->take)
    b++;
  take.first = a;
  take.last = b;
  take.seconds = 0;
  for (; a <= b; a++)
    take.seconds += a->seconds;
}

static void set_moment(Frame *f, float t) { // t: since the take began
  const Shot *s = take.first;
  for (; s < take.last && t >= s->seconds; s++)
    t -= s->seconds;
  set_scene(f, s, t, 0);
}

static Cam cam_at(Frame *f, float u) {
  set_moment(f, take.seconds * u * .999f);
  return f->cam;
}

static void make_plan(Frame *f) {
  const int last = PLAN_CAMS - 1;
  Plan p = {.zoom = 0};
  f->plan = 0;
  for (int i = 0; i <= last; i++) {
    set_moment(f, take.seconds * i / (float)last * .999f);
    p.cam[i] = f->cam;
    p.zoom += f->cam.f / PLAN_CAMS;
  }
  p.mid = p.cam[PLAN_CAMS / 2].o;
  plan_views(f, &p, cam_at);
  plan_way(f, cam_at, materials[GROUND].flags & LIFTS || take.first->take ? take.seconds : 0);
  set_moment(f, take.seconds * .5f); // the film's own state is now that of mid-shot
  plan = p;
  f->plan = &plan;
}

static void start_shot(Frame *f, const Shot *shot) {
  scene.mesh_tris = scene.still_tris = scene.still_lines = scene.still_groups = 0;
  scene.still_layers = scene.still_top = 0;
  shadows_new_shot();
  lost_from_here();
  find_take(shot);
  make_plan(f);
  mid_sun = f->sun;
  scene.n_tris = scene.n_lines = scene.n_groups = scene.n_layers = scene.top_layer = 0;
  f->layer = 0;
  if (f->inside)
    return;
  if (film.ground.height)
    build_ground(f);
  scene.mesh_tris = scene.n_tris;
  scene.building = 1;
  if (film.scenery)
    film.scenery(f);
  scene.building = 0;
  leave_out(&scene, 0, 0, 0);
  scene.still_tris = scene.n_tris;
  scene.still_lines = scene.n_lines;
  scene.still_groups = scene.n_groups;
  scene.still_layers = scene.n_layers;
  scene.still_top = scene.top_layer;
  f->cam = plan.cam[PLAN_CAMS / 2];
  f->velocity = v3(0, 0, 0);
  ask_for_casters(f, &mid_casters);
  if (f->shadows && !look_at)
    draw_still_shadows(f, &mid_casters);
  if (!asked.n && !look_at && !is_ground_out()) // a question is about shapes
    place_marks(f);
}

// ---- the program ----------------------------------------------------------------
static int first_frame(int shot) {
  int n = 0;
  for (int i = 0; i < shot; i++)
    n += (int)(film.shots[i].seconds * rate + .5f);
  return n;
}

static FILE *output;

static void take_output(void) { // before any function of the film runs: it may print
  int fd = dup(1);
  output = fd < 0 ? 0 : fdopen(fd, "wb");
  if (!output || dup2(2, 1) < 0)
    fail(0, "cannot reach standard output and standard error");
}

void write_out(const void *data, size_t size) {
  if (fwrite(data, 1, size, output) != size || fflush(output))
    fail(0, "cannot write to standard output");
}

static void give_picture(const void *raw, size_t size) {
  if (live)
    live_give(raw, size);
  else
    write_out(raw, size);
}

static int started = -1, drawn = -1; // the shot that is set up, the last frame

static void draw_numbered(int shot, int k, int n) { // picture k of a shot as number n of the film
  const Shot *s = &film.shots[shot];
  if (started < 0 || s < take.first || s > take.last) {
    start_shot(&frame, s);
    if (chip)
      chip->new_shot(&frame);
  }
  draw_frame(&frame, s, k / (float)rate, n);
  started = shot;
  if (!chip && !asked.n && !look_at)
    give_picture(picture, (size_t)canvas.w * canvas.h * 3);
}

static void draw_moment(int shot, int k) { // frame k of a shot
  k -= k % hold_of(&film.shots[shot]);
  int n = first_frame(shot) + k;
  if (n != drawn || look_at) // each look sees its picture, also the same one again
    draw_numbered(shot, k, n);
  else if (chip)
    chip->again();
  else
    give_picture(picture, (size_t)canvas.w * canvas.h * 3);
  drawn = n;
}

static int number(const char *text, int least, int most, const char *complaint) {
  char *end;
  long n = strtol(text, &end, 10);
  if (end == text || *end || n < least || n > most)
    misuse(complaint);
  return n;
}

static void check_lengths(void) { // at this rate
  static Frame f;
  for (int i = 0; i < film.n_shots; i++) {
    f.shot = &film.shots[i];
    if (first_frame(i + 1) == first_frame(i))
      fail(&f, "is shorter than one frame");
  }
}

static void set_rate(int argc, char **argv, int at) {
  if (argc > at + 1)
    misuse("too many arguments");
  if (argc > at)
    rate = number(argv[at], 1, 240, "RATE must be 1 to 240 frames a second");
}

static void list_shots(void) {
  for (int i = 0; i < film.n_shots; i++) {
    int hold = hold_of(&film.shots[i]);
    fprintf(output, "%d\t%d\t%d", first_frame(i), first_frame(i + 1), rate % hold ? rate : rate / hold);
    if (rate % hold)
      fprintf(output, "/%d", hold);
    fputc('\t', output);
    for (const char *c = film.shots[i].name; *c; c++)
      fputc(*c == '\n' ? ' ' : *c, output);
    fputc('\n', output);
  }
  if (fflush(output))
    fail(0, "cannot write to standard output");
}

static void draw_single(const char *text) {
  int id;
  float share;
  char rest;
  if (sscanf(text, "%d:%f%c", &id, &share, &rest) != 2 || share < 0 || share >= 1)
    misuse("a moment is written ID:SHARE, with SHARE from 0 to just under 1");
  int numbered = 0; // the film numbers its shots itself
  for (int i = 0; i < film.n_shots; i++)
    numbered |= film.shots[i].id;
  for (int i = 0; i < film.n_shots; i++)
    if ((numbered ? film.shots[i].id : i + 1) == id) {
      int k = share * film.shots[i].seconds * rate, last = first_frame(i + 1) - first_frame(i) - 1;
      draw_moment(i, k < last ? k : last);
      return;
    }
  misuse("there is no shot with that number");
}

static int read_picture(const char *text, int *k) { // SHOT:PICTURE; gives the shot, from 0
  int shot;
  char rest;
  if (sscanf(text, "%d:%d%c", &shot, k, &rest) != 2 || shot < 1 || shot > film.n_shots || *k < 0 ||
      *k > first_frame(shot) - first_frame(shot - 1))
    misuse("a picture is written SHOT:PICTURE, and there is none like that");
  return shot - 1;
}

static void draw_as(int argc, char **argv) { // -as NUMBER RATE SHOT:PICTURE...
  int as = number(argv[5], 0, 1 << 30, "-as: NUMBER must be a whole number"), k;
  for (int i = 7; i < argc; i++) {
    int shot = read_picture(argv[i], &k);
    draw_numbered(shot, k, as);
  }
}

static void ask_film(int argc, char **argv) { // -ask RATE SHOT:PICTURE...
  int k;
  for (int i = 6; i < argc; i++) {
    const Shot *s = &film.shots[read_picture(argv[i], &k)];
    if (!take.first || s < take.first || s > take.last) {
      find_take(s);
      make_plan(&frame);
    }
    set_frame(&frame, s, k / (float)rate, first_frame(s - film.shots) + k);
    film.world(&frame);
  }
}

// Values of the film that hold for all of it are worked out before main() begins.
static double prepared; // seconds of the processor
static void note_preparation(void) {
  struct timespec t;
  if (!clock_gettime(CLOCK_PROCESS_CPUTIME_ID, &t))
    prepared = t.tv_sec + t.tv_nsec * 1e-9;
}

static void give_lines(const char *lines, size_t size) { write_out(lines, size); }
static void report(int argc, char **argv) { // -report NUMBER RATE X,Y..., -why NUMBER RATE
  int is_why = !strcmp(argv[4], "-why");
  if (is_why && argc != 7)
    misuse("-why needs NUMBER and RATE");
  if (!is_why && argc < 8)
    misuse("-report needs NUMBER, RATE and at least one X,Y");
  rate = number(argv[6], 1, 240, "RATE must be 1 to 240 frames a second");
  check_lengths();
  int n = number(argv[5], 0, 1 << 30, "NUMBER must be a whole number"), all = first_frame(film.n_shots);
  int *places = buffer(sizeof *places * 2 * (argc - 7));
  asked.at = is_why ? 0 : places;
  asked.n = is_why; // no place, but a question
  asked.give = give_lines;
  for (int i = 7; i < argc; i++) {
    int *at = &places[2 * asked.n++];
    char rest;
    if (sscanf(argv[i], "%d,%d%c", &at[0], &at[1], &rest) != 2 || at[0] < 0 || at[1] < 0 ||
        at[0] >= canvas.w || at[1] >= canvas.h)
      misuse("-report: a place is written X,Y, and lies in the picture");
  }
  char line[64];
  write_out(line, snprintf(line, sizeof line, "prepared\t%.1f\nframes\t%d\n", prepared, all));
  if (n >= all) // whoever asks sees by the number of frames that the film has ended by then
    return;
  int shot = 0;
  while (n >= first_frame(shot + 1))
    shot++;
  draw_moment(shot, n - first_frame(shot));
}

static int shot_with(int n) { // a frame of the film
  int shot = 0;
  while (n >= first_frame(shot + 1))
    shot++;
  return shot;
}
// Four pictures a second tell of a veil what there is to tell, in a long shot two. Gives the next
// one after k, or -1.
static int next_look(int shot, int k) {
  int hold = hold_of(&film.shots[shot]), last = first_frame(shot + 1) - first_frame(shot) - 1;
  int step = at_least(1, rate / (film.shots[shot].seconds > 30 ? 2 : 4));
  last -= last % hold;
  step = (step + hold - 1) / hold * hold;
  return k >= last ? -1 : k + step < last ? k + step : last;
}
static void look_for_all(Frame *f, int number) {
  layers_look(f, number, rate, TELL_THROUGH | TELL_STILL);
}
static void look_for_still(Frame *f, int number) { layers_look(f, number, rate, TELL_STILL); }
static void look_for_through(Frame *f, int number) { layers_look(f, number, rate, TELL_THROUGH); }
static void tell_layers(Frame *f, int number) { layers_tell(f, number, rate, give_lines); }

static void report_faults(int argc, char **argv) { // -faults FIRST END RATE
  if (argc != 8)
    misuse("-faults needs FIRST, END and RATE");
  rate = number(argv[7], 1, 240, "RATE must be 1 to 240 frames a second");
  check_lengths();
  int all = first_frame(film.n_shots);
  int first = number(argv[5], 0, all, "FIRST is not a frame of the film");
  int end = number(argv[6], first, all, "END is not a frame of the film, or is before FIRST");
  if (first == end)
    return;
  look_at = look_for_all;
  onda_asks_ways = 1;
  for (int shot = shot_with(first); has_veils() && shot < film.n_shots && first_frame(shot) < end; shot++) {
    int before = first_frame(shot), k = at_least(0, first - before);
    layers_new_shot();
    for (k -= k % hold_of(&film.shots[shot]); k >= 0 && before + k < end; k = next_look(shot, k))
      draw_moment(shot, k);
  }
  layers_tell_faults(TELL_THROUGH | TELL_STILL, give_lines);
}

static void report_layers(int argc, char **argv) { // -layers NUMBER RATE
  if (argc != 7)
    misuse("-layers needs NUMBER and RATE");
  rate = number(argv[6], 1, 240, "RATE must be 1 to 240 frames a second");
  check_lengths();
  int n = number(argv[5], 0, first_frame(film.n_shots) - 1, "NUMBER is not a frame of the film");
  int shot = shot_with(n), before = first_frame(shot), hold = hold_of(&film.shots[shot]);
  int k = (n - before) / hold * hold, long_ = first_frame(shot + 1) - before;
  onda_asks_ways = 1;
  layers_new_shot();
  if (has_veils()) { // what stands still does so for a second at least: before or after it
    look_at = look_for_still;
    for (int i = at_least(0, k - rate - rate / 4) / hold * hold; i >= 0 && i <= k + rate + rate / 4;
         i = next_look(shot, i))
      draw_moment(shot, i);
    look_at = look_for_through;
    draw_moment(shot, k);
  }
  look_at = layers_remember;
  draw_moment(shot, k + hold < long_ ? k + hold : at_least(0, k - hold));
  look_at = tell_layers;
  draw_moment(shot, k);
  layers_tell_faults(TELL_THROUGH | TELL_STILL, give_lines);
}

static void draw_apart(int argc, char **argv) { // -apart NUMBER RATE NAMES...
  if (argc < 8)
    misuse("-apart needs NUMBER, RATE and at least one list of names");
  rate = number(argv[6], 1, 240, "RATE must be 1 to 240 frames a second");
  check_lengths();
  int n = number(argv[5], 0, first_frame(film.n_shots) - 1, "NUMBER is not a frame of the film");
  int shot = shot_with(n);
  for (int i = 7; i < argc; i++) {
    settle();
    pick(argv[i]);
    started = drawn = -1; // things of the shot itself may be left out, too
    draw_moment(shot, n - first_frame(shot));
  }
}

static void make_sound(int argc, char **argv) {
  set_rate(argc, argv, 2);
  check_film();
  check_lengths();
  if (!film.sound)
    return;
  int *begins = buffer(sizeof *begins * (film.n_shots + 1));
  if (first_frame(film.n_shots) / rate > 3 * 3600) // a wav counts its bytes in 32 bits
    fail(0, "a film with sound can be 3 hours long");
  for (int i = 0; i <= film.n_shots; i++)
    begins[i] = sample_at(first_frame(i), rate);
  give_sound(begins, begins[film.n_shots]);
  free(begins);
}

typedef struct { // what follows -chip
  int wanted, check, times, w, h;
} Wish;

static Wish wish_for_chip(int *argc, char ***argv) { // takes its words out of the arguments
  Wish w = {0};
  int i = 1;
  if (*argc > i && !strcmp((*argv)[i], "-chip")) {
    w.wanted = 1;
    for (i++; i < *argc; i++) {
      const char *word = (*argv)[i];
      if (!strcmp(word, "-times"))
        w.times = 1;
      else if (!strcmp(word, "-check"))
        w.check = 1;
      else if (!strcmp(word, "-nv12") && i + 2 < *argc) {
        w.w = number((*argv)[++i], 2, 16384, "-nv12 OW OH: OW must be 2 to 16384");
        w.h = number((*argv)[++i], 2, 16384, "-nv12 OW OH: OH must be 2 to 16384");
        if (w.w % 2 || w.h % 2)
          misuse("-nv12 OW OH: both must be even");
      } else
        break;
    }
  }
  *argc -= i - 1;
  *argv += i - 1;
  return w;
}

static const Chip *open_chip(Wish w) {
#ifdef ONDA_METAL
  if (!w.check)
    return chip_open(give_picture, w.w, w.h, w.times);
  chip_check();
  exit(0);
#else
  (void)w;
  misuse("-chip: this program was built without the graphics chip");
#endif
}

static void set_canvas(const char *w, const char *h) {
  canvas.w = number(w, 16, 16384, "W must be 16 to 16384");
  canvas.h = number(h, 16, 16384, "H must be 16 to 16384");
  if (canvas.w % 2 || canvas.h % 2)
    misuse("W and H must be even");
  canvas.unit = canvas.h / 1080.f;
}

static void open_engine(Wish w) {
  make_grain();
  read_pick();
  if (w.wanted)
    chip = open_chip(w);
  else {
    make_buffers();
    picture = buffer((size_t)canvas.w * canvas.h * 3);
  }
}

// A question between two pictures. The C engine answers, also where the chip draws: it works in
// memory of its own, which is given back.
static void report_live(int shot, int k, const int *at, int n) {
  const Chip *drawing = chip;
  const Shot *s = &film.shots[shot];
  int is_set_up = started >= 0 && s >= take.first && s <= take.last;
  settle();
  chip = 0;
  if (drawing) {
    make_buffers();
    shadows_new_shot(); // those there are without the maps themselves
  }
  asked.at = at;
  asked.n = n;
  asked.give = live_say;
  k -= k % hold_of(s);
  draw_numbered(shot, k, first_frame(shot) + k);
  asked.n = 0;
  if (!is_set_up) // without its marks
    started = drawn = -1;
  if (drawing) {
    drop_buffers();
    shadows_new_shot();
  }
  chip = drawing;
}

static void run_live(int argc, char **argv, Wish wish) {
  if (argc < 6 || wish.w || wish.times)
    misuse("usage: film [-chip] -live FD PLACES W H [RATE]");
  int fd = number(argv[2], 3, 1 << 20, "FD must be an open file");
  int places = number(argv[3], 1, 64, "PLACES must be 1 to 64");
  set_canvas(argv[4], argv[5]);
  set_rate(argc, argv, 6);
  check_film();
  check_lengths();
  live_open(fd, places);
  live = 1;
  for (int i = 0; i < film.n_shots; i++)
    live_shot(first_frame(i), first_frame(i + 1), hold_of(&film.shots[i]), film.shots[i].name);
  live_ready();
  open_engine(wish);
  int n, wanted, anew;
  const int *at;
  while (live_order(&n, &wanted, &anew, settle, materials_anew)) {
    if (n < 0 || n >= first_frame(film.n_shots))
      misuse("-live: that is not a frame of the film");
    if (anew)
      drawn = -1;
    if (wanted != pass || anew == SHOT_ANEW)
      started = drawn = -1; // scenery may look at the pass; strokes are sized by the camera
    pass = wanted;
    int shot = 0;
    while (n >= first_frame(shot + 1))
      shot++;
    int places_asked = live_places(&at);
    if (places_asked > 0)
      report_live(shot, n - first_frame(shot), at, places_asked);
    if (places_asked)
      live_answered();
    else
      draw_moment(shot, n - first_frame(shot));
  }
}

static long long most_memory(void) { // with what the chip holds, and what was swapped out
#ifdef __APPLE__
  struct rusage_info_v4 all;
  int bad = proc_pid_rusage(getpid(), RUSAGE_INFO_V4, (rusage_info_t *)&all);
  return bad ? 0 : (long long)(all.ri_lifetime_max_phys_footprint / 1000);
#else
  char line[256];
  long long sum = 0, n;
  FILE *f = fopen("/proc/self/status", "r");
  while (f && fgets(line, sizeof line, f))
    if (sscanf(line, "VmHWM: %lld", &n) == 1 || sscanf(line, "VmSwap: %lld", &n) == 1)
      sum += n * 1024;
  if (f)
    fclose(f);
  return sum / 1000;
#endif
}

static void tell_cost(void) {
  const char *path = getenv("ONDA_COST");
  FILE *f = path ? fopen(path, "w") : 0;
  if (!f)
    return;
  fprintf(f, "%d %d %lld\n", scene.n_tris, scene.still_tris, most_memory());
  fclose(f);
}

int main(int argc, char **argv) {
  note_preparation();
  Wish wish = wish_for_chip(&argc, &argv);
  if (argc < 2 || strcmp(argv[1], "-live")) // live.c does it for itself
    take_output();
  if (wish.check) {
    check_film();
    open_chip(wish);
  }
  if (argc > 1 && !strcmp(argv[1], "-live")) {
    run_live(argc, argv, wish);
    return 0;
  }
  if (argc > 1 && !strcmp(argv[1], "-sound")) {
    make_sound(argc, argv);
    return 0;
  }
  if (argc < 5)
    misuse("usage: film W H PASS (FIRST END | -n) [RATE], or film W H PASS -s ID:SHARE...");
  set_canvas(argv[1], argv[2]);
  if (wish.w > canvas.w || wish.h > canvas.h)
    misuse("-nv12 OW OH: the picture is only scaled down, to W x H at most");
  pass = number(argv[3], 1, 4, "PASS must be 1 to 4");
  check_film();
  if (!strcmp(argv[4], "-n")) {
    read_pick(); // every command asks for the list first: a wrong name ends it before any work
    set_rate(argc, argv, 5);
    check_lengths();
    list_shots();
    return 0;
  }
  if (!strcmp(argv[4], "-ask")) {
    if (argc < 7 || !film.world)
      misuse("-ask needs RATE, at least one SHOT:PICTURE and a film that answers");
    rate = number(argv[5], 1, 240, "RATE must be 1 to 240 frames a second");
    check_lengths();
    ask_film(argc, argv);
    return 0;
  }
  if (!strcmp(argv[4], "-report") || !strcmp(argv[4], "-why")) {
    if (wish.wanted)
      misuse("-report and -why ask the C engine: leave out -chip");
    open_engine(wish);
    report(argc, argv);
    return 0;
  }
  if (!strcmp(argv[4], "-layers") || !strcmp(argv[4], "-faults")) {
    if (wish.wanted)
      misuse("-layers and -faults ask the C engine: leave out -chip");
    open_engine(wish);
    if (!strcmp(argv[4], "-layers"))
      report_layers(argc, argv);
    else
      report_faults(argc, argv);
    return 0;
  }
  if (!strcmp(argv[4], "-apart")) {
    onda_asks_ways = 1;
    open_engine(wish);
    draw_apart(argc, argv);
    settle();
    return 0;
  }
  int single = !strcmp(argv[4], "-s"), as = !strcmp(argv[4], "-as"), first = 0, end = 0;
  if (single && argc < 6)
    misuse("-s needs at least one ID:SHARE");
  if (as && argc < 8)
    misuse("-as needs NUMBER, RATE and at least one SHOT:PICTURE");
  if (as)
    rate = number(argv[6], 1, 240, "RATE must be 1 to 240 frames a second");
  else if (!single) {
    if (argc < 6)
      misuse("give the first frame and the end frame");
    set_rate(argc, argv, 6);
    int all = first_frame(film.n_shots);
    first = number(argv[4], 0, all, "FIRST is not a frame of the film");
    end = number(argv[5], first, all, "END is not a frame of the film, or is before FIRST");
  }
  check_lengths();
  open_engine(wish);
  if (as)
    draw_as(argc, argv);
  if (single)
    for (int i = 5; i < argc; i++)
      draw_single(argv[i]);
  for (int n = first, shot = 0; n < end; n++) {
    while (n >= first_frame(shot + 1))
      shot++;
    draw_moment(shot, n - first_frame(shot));
  }
  settle();
  tell_cost();
  return 0;
}
