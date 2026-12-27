// chip.c: draws a frame with the graphics chip: what it is given, and which passes run in which
// order. The passes themselves are in chip.metal.
#ifdef ONDA_METAL
#include "chip.h"
#include "gpu.h"
#include <limits.h>
#include <mach-o/dyld.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

// made by the bridge out of chip.metal, the engine and the film
extern const char onda_chip_text[];
size_t onda_film_state(void *to);

static _Noreturn void stop(const Frame *f) {
  fail_with(gpu_error_passes() ? PASSING : 1, f, gpu_error());
}

// ---- memory ---------------------------------------------------------------------
static GpuMemory memory(size_t size) {
  GpuMemory m = gpu_memory(size);
  if (!m.at)
    stop(0);
  return m;
}

// Makes room for size bytes; what was there is lost. Nothing on the way may use it.
static void make_room(GpuMemory *m, size_t size) {
  if (m->at && size <= m->size)
    return;
  size_t spare = m->at ? size / 2 : 0; // what has grown once will grow again
  gpu_free(m);
  *m = memory(size + spare);
}

static void fill_memory(GpuMemory *m, const void *from, size_t size) {
  make_room(m, size);
  if (size)
    memcpy(m->at, from, size);
}

static const void *on_chip(const GpuMemory *m) { return (const void *)(uintptr_t)m->address; }

static GpuImage *new_image(GpuFormat format, int w, int h) {
  GpuImage *i = gpu_image(format, w, h);
  if (!i)
    stop(0);
  return i;
}

static int out_w, out_h; // nv12 of this size is given out; 0: rgb24 as drawn

// ---- programs and images --------------------------------------------------------
static struct {
  GpuKernel *shapes, *surfaces, *brushes, *moves, *widen, *blur, *clouds, *finish, *finish_page,
      *scale_nv12;
  GpuPainter *cast_still, *cast_now, *cast_noted_big, *cast_noted_small, *seen, *brush, *pen,
      *front, *sum, *veil;
} program;

static struct {
  GpuImage *seen, *depth, *big_shadows, *small_shadows;
  GpuImage *colour, *blurred, *speeds, *fastest, *widest;
  GpuImage *front, *sums[2], *new_depth, *next_depth, *page;
} pictures;

static int tiles_across(void) { return canvas.w / blur_tile() + 1; }
static int tiles_down(void) { return canvas.h / blur_tile() + 1; }

static const GpuProgram programs[] = {
    {.name = "shapes", .kernel = &program.shapes},
    {.name = "surfaces", .kernel = &program.surfaces},
    {.name = "brushes", .kernel = &program.brushes},
    {.name = "moves", .kernel = &program.moves},
    {.name = "widen", .kernel = &program.widen},
    {.name = "blur", .kernel = &program.blur},
    {.name = "clouds", .kernel = &program.clouds},
    {.name = "finish", .kernel = &program.finish},
    {.name = "finish_page", .kernel = &program.finish_page},
    {.name = "scale_nv12", .kernel = &program.scale_nv12},
    {.painter = &program.cast_still,
     .paint = {"cast_still", "cast_big", {GPU_R32F}, GPU_MAX, 0}},
    {.painter = &program.cast_now,
     .paint = {"cast_now", "cast_small", {GPU_R32F}, GPU_MAX, 0}},
    {.painter = &program.cast_noted_big,
     .paint = {"cast_noted_big", "noted_big", {GPU_R32F}, GPU_MAX, 0}},
    {.painter = &program.cast_noted_small,
     .paint = {"cast_noted_small", "noted_small", {GPU_R32F}, GPU_MAX, 0}},
    {.painter = &program.seen,
     .paint = {"seen_corner", "seen_point", {GPU_R32U}, GPU_REPLACE, 1}},
    {.painter = &program.brush,
     .paint = {"brush_corner", "brush_point", {GPU_RGBA16F}, GPU_OVER, 0}},
    {.painter = &program.pen,
     .paint = {"pen_corner", "pen_point", {GPU_RGBA16F}, GPU_OVER, 0}},
    {.painter = &program.front,
     .paint = {"front_corner", "front_point", {GPU_R32F}, GPU_MIN, 0}},
    {.painter = &program.sum,
     .paint = {"sum_corner", "sum_point", {GPU_RGBA32F, GPU_RGBA32F}, GPU_REPLACE, 0}},
    // the last one is made only for a film that has veils
    {.painter = &program.veil,
     .paint = {"veil_corner", "veil_point", {GPU_RGBA16F, GPU_R32U}, GPU_REPLACE, 1}},
};

// What was compiled is kept beside the program: build/film keeps it in build/film.chip.
static const char *kept_file(void) {
  static char file[PATH_MAX + sizeof ".chip"];
  char path[PATH_MAX];
  uint32_t size = sizeof path;
  int known = !_NSGetExecutablePath(path, &size) && realpath(path, file);
  return known ? strcat(file, ".chip") : 0;
}

// All flags that a triangle can have: of its material, of its part, and two more. TURNED is LOCAL
// under another name, and lathe() sets it also where the material is not LOCAL. FACES comes to a
// material while the film runs if `onda play` turns its along to 0 (with_defaults in main.c).
static unsigned flags_in_use(void) {
  unsigned all = PART_FLAGS | TURNED | FACES;
  for (int i = GROUND; i < film.n_materials; i++)
    all |= materials[i].flags;
  return all;
}

static void make_programs(int keep) {
  const GpuDefine defines[] = {{"ONDA_EARLY", film.early},
                               {"ONDA_KINDS", film.ground.kind != 0},
                               {"ONDA_VEILS", has_veils()},
                               {"ONDA_FLAGS", flags_in_use()},
                               {"ONDA_INKS", ONDA_INKS},
                               {"NEAR_PLANE", NEAR_PLANE},
                               {0, 0}};
  int made = gpu_programs(onda_chip_text, defines, programs, COUNT(programs) - !has_veils(),
                          kept_file(), keep);
  if (!made)
    stop(0);
  if (made == 2) // the film can be drawn, but every start will compile
    fprintf(stderr, "film: what was compiled for the graphics chip is not kept: %s\n", gpu_error());
}

static void make_images(void) {
  const int W = canvas.w, H = canvas.h;
  pictures.big_shadows = new_image(GPU_R32F, BIG_SHADOWS, BIG_SHADOWS);
  pictures.small_shadows = new_image(GPU_R32F, SMALL_SHADOWS, SMALL_SHADOWS);
  pictures.seen = new_image(GPU_R32U, W, H);
  pictures.depth = new_image(GPU_DEPTH, W, H);
  pictures.colour = new_image(GPU_RGBA16F, W, H);
  if (out_w)
    pictures.page = new_image(GPU_RGBA8, W, H);
}

static void make_blur_images(void) { // only a film that travels fast needs them
  if (pictures.blurred)
    return;
  pictures.blurred = new_image(GPU_RGBA16F, canvas.w, canvas.h);
  pictures.speeds = new_image(GPU_RG16F, canvas.w, canvas.h);
  pictures.fastest = new_image(GPU_RG32F, tiles_across(), canvas.h);
  pictures.widest = new_image(GPU_RG32F, tiles_across(), tiles_down());
}

static void make_powder_images(void) { // only a film with powder needs them
  if (pictures.front)
    return;
  int w = canvas.w / 2, h = canvas.h / 2;
  pictures.front = new_image(GPU_R32F, w, h);
  pictures.sums[0] = new_image(GPU_RGBA32F, w, h);
  pictures.sums[1] = new_image(GPU_RGBA32F, w, h);
  pictures.new_depth = new_image(GPU_R32F, canvas.w, canvas.h);
}

// ---- what lies ready for the chip -----------------------------------------------
enum { SLOTS = 3 }; // drawings that may be on the way at once
enum { LAYERS = 2 * MOST_LAYER + 1 };
typedef struct {    // all that the passes reach from their first argument
  ChipFrame chip;
  Frame frame;
  Scene scene;
  Plan plan;
  Shot shot;
} Block;
typedef struct { // one drawing on the way
  GpuMemory block, state, lies, hidden, layers, big_casters, small_casters, pens, balls, puffs, mistakes,
      picture;
  GpuMemory last_block; // the frame as film.over left it, for the last pass
  const Shot *shot;
  GpuBatch *batch; // 0 if there is none
  int balls_from[LAYERS + 1], pens_from[LAYERS + 1]; // where those of each layer begin, and the end
  int shown; // how often it is written
} Slot;
static Slot slots[SLOTS], *slot = slots;

// Triangles: the still ones, then a stretch for the new ones of each slot. So a triangle's number
// is its place in one list, as in C. The picture of what is seen has 24 bits for number + 1.
enum { MOST_TRIS = (1 << 24) - 1 };
static GpuMemory tris, marks_memory, brushes, materials_memory, grains[3];
static GpuMemory layer_numbers[LAYERS]; // -2 to 2, for the program that needs to know its layer
static int still_tris, most_new; // most_new: length of such a stretch; 0: none yet in this shot
static int stretches;            // SLOTS, or 1 that the slots use in turn if there is no more room
static void (*give)(const void *picture, size_t size);

static int first_new(void) { return still_tris + (int)(slot - slots) % stretches * most_new; }

static size_t picture_size(void) {
  return out_w ? (size_t)out_w * out_h * 3 / 2 : (size_t)canvas.w * canvas.h * 3;
}

// Nothing on the way will be written any more.
static void drop_all(void) {
  for (int i = 0; i < SLOTS; i++) {
    if (slots[i].batch)
      gpu_wait(slots[i].batch);
    slots[i].batch = 0;
  }
}

// Stops the program if a kind of ground was wrong; C would have met the first one.
static void check_mistakes(const Slot *s) {
  const uint32_t *first = s->mistakes.at; // the first pixel or mark with each mistake
  if (first[NO_INK] == UINT32_MAX && first[NO_LIE] == UINT32_MAX)
    return;
  drop_all();
  Frame f = {.shot = s->shot};
  fail(&f, kind_mistakes[first[NO_INK] < first[NO_LIE] ? NO_INK : NO_LIE]);
}

static void finish(Slot *s) { // waits for a drawing and writes it
  if (!s->batch)
    return;
  double seconds = gpu_wait(s->batch);
  s->batch = 0;
  if (seconds < 0) {
    drop_all();
    stop(0);
  }
  check_mistakes(s);
  size_t size = picture_size();
  for (; s->shown > 0; s->shown--)
    give(s->picture.at, size);
}

static void finish_all(void) { // in the order they were drawn
  for (int i = 1; i <= SLOTS; i++)
    finish(&slots[(slot - slots + i) % SLOTS]);
}

// Shares out the list so that n new triangles fit. Nothing may be on the way.
static void share_out(const Frame *f, int n) {
  const int still = f->scene->still_tris, room = MOST_TRIS - still;
  if (n > room) {
    static char what[160];
    snprintf(what, sizeof what,
             "%d still and %d moving triangles are more than the %d the graphics chip can draw",
             still, n, MOST_TRIS);
    fail(f, what);
  }
  int spare = n < 1 << 14 ? (1 << 15) - n : n / 2; // so that a few more need no new list
  stretches = n <= room / SLOTS ? SLOTS : 1;
  most_new = n + spare < room / stretches ? n + spare : room / stretches;
}

static void put_still_tris(const Scene *s) {
  size_t size = sizeof(Tri) * (still_tris + (size_t)stretches * most_new);
  if (size > tris.size)
    gpu_free(&tris); // without this make_room() would add half again
  make_room(&tris, size);
  if (still_tris)
    memcpy(tris.at, s->tris, sizeof(Tri) * still_tris);
  for (int i = 0; i < still_tris; i++) // which are hidden is told anew in each frame
    ((Tri *)tris.at)[i].bits &= ~HIDDEN;
}

static void new_shot(const Frame *f) {
  finish_all();
  still_tris = f->scene->still_tris;
  most_new = 0; // what a shot gets does not depend on the shots before it
  fill_memory(&marks_memory, marks, sizeof(Mark) * n_marks);
  make_room(&brushes, (size_t)BRUSH_SIZE * n_marks);
}

static void put_new_tris(const Frame *f) {
  const Scene *s = f->scene;
  int n = s->n_tris - s->still_tris;
  if (!most_new || n > most_new) {
    finish_all();
    share_out(f, n);
    put_still_tris(s);
  } else if (stretches == 1)
    finish_all(); // the drawings on the way read the only stretch
  if (n)
    memcpy((Tri *)tris.at + first_new(), s->tris + s->still_tris, sizeof(Tri) * n);
}

static int put_hidden(const Scene *s) { // 1 if any of the still triangles is hidden
  size_t size = (s->still_tris / 32 + 1) * sizeof(uint32_t);
  int any = 0;
  for (int i = 0; i < s->still_groups; i++) {
    const Group *g = &s->groups[i];
    if (!g->hidden)
      continue;
    if (!any) {
      make_room(&slot->hidden, size);
      memset(slot->hidden.at, 0, size);
      any = 1;
    }
    uint32_t *bits = slot->hidden.at;
    for (int k = g->first; k < g->end; k++)
      bits[k >> 5] |= 1u << (k & 31);
  }
  return any;
}

static int put_layers(const Scene *s) { // 1 if any triangle lies in another layer than 0
  if (!s->n_layers)
    return 0;
  make_room(&slot->layers, s->n_tris);
  int8_t *at = slot->layers.at;
  memcpy(at, s->layers, s->n_layers);
  memset(at + s->n_layers, 0, s->n_tris - s->n_layers);
  return 1;
}

static ShadowPlace place_of(const ShadowMap *m) {
  return (ShadowPlace){m->size, m->half, m->sun, m->right, m->up, m->centre};
}

static ChipFrame chip_frame(const Frame *f) {
  const ShadowMap *big = big_shadow_map(), *small = small_shadow_map();
  ChipFrame c = {
      .materials = on_chip(&materials_memory),
      .lies = film.ground.lie ? on_chip(&slot->lies) : 0,
      .tris = on_chip(&tris),
      .grain_fine = on_chip(&grains[0]),
      .grain_mid = on_chip(&grains[1]),
      .grain_wide = on_chip(&grains[2]),
      .w = canvas.w,
      .h = canvas.h,
      .unit = canvas.unit,
      .path_bed = film.path.bed,
      .n_lies = film.ground.n_lies,
      .powder_ink = film.powder_ink,
      .still_tris = f->scene->still_tris,
      .top_layer = f->scene->top_layer,
      .first_new = first_new(),
      .near_unit = lifted(f->scene->top_layer) / NEAR_PLANE,
      .haze = haze_range,
      .still_ready = big != 0,
      .moving = place_of(small),
      .tile = blur_tile(),
      .across = tiles_across(),
      .down = tiles_down(),
      .out_w = out_w,
      .out_h = out_h,
  };
  c.flares = flare_place(f, &c.flare_x, &c.flare_y);
  if (big)
    c.still = place_of(big);
  return c;
}

// The frame with all it points to. The pointers in it are the chip's.
static Block *put_block(GpuMemory *m, const Frame *f) {
  make_room(m, sizeof(Block));
  Block *b = m->at;
  uint64_t at = m->address;
  b->chip = chip_frame(f);
  b->chip.frame = (const Frame *)(uintptr_t)(at + offsetof(Block, frame));
  b->frame = *f;
  b->frame.plan = (const Plan *)(uintptr_t)(at + offsetof(Block, plan));
  b->frame.scene = (Scene *)(uintptr_t)(at + offsetof(Block, scene));
  b->frame.shot = (const Shot *)(uintptr_t)(at + offsetof(Block, shot));
  b->scene = *f->scene;
  b->scene.tris = (Tri *)on_chip(&tris);
  b->scene.puffs = (Puff *)on_chip(&slot->puffs);
  b->plan = *f->plan;
  b->shot = *f->shot;
  return b;
}

static void put_casters(GpuMemory *m, const ShadowMap *map) {
  fill_memory(m, map->casters, sizeof(Caster) * map->n_casters);
}

static void put_powder(const Frame *f) {
  const Scene *s = f->scene;
  make_room(&slot->balls, sizeof(Ball) * s->n_puffs);
  Ball *balls = slot->balls.at;
  int n = 0;
  for (int k = 0; k < LAYERS; k++) {
    slot->balls_from[k] = n;
    if (f->pass > 2 && s->puff_layers >> k & 1)
      for (int i = 0; i < s->n_puffs; i++)
        if (s->puffs[i].layer == k - MOST_LAYER)
          n += ball_of(f, i, &balls[n]);
  }
  slot->balls_from[LAYERS] = n;
  fill_memory(&slot->puffs, s->puffs, sizeof(Puff) * s->n_puffs); // they know their places now
}

// All that the passes before film.over need.
static void upload(const Frame *f) {
  put_new_tris(f);
  put_powder(f);
  if (film.ground.lie)
    fill_memory(&slot->lies, film.ground.lie, sizeof(Lie) * film.ground.n_lies);
  Block *b = put_block(&slot->block, f);
  if (put_hidden(f->scene))
    b->chip.hidden = on_chip(&slot->hidden);
  if (put_layers(f->scene))
    b->chip.layers = on_chip(&slot->layers);
  make_room(&slot->state, onda_film_state(0));
  onda_film_state(slot->state.at);
  if (big_shadow_map())
    put_casters(&slot->big_casters, big_shadow_map());
  put_casters(&slot->small_casters, small_shadow_map());
  make_room(&slot->mistakes, 2 * sizeof(uint32_t));
  memset(slot->mistakes.at, 255, 2 * sizeof(uint32_t));
  make_room(&slot->picture, picture_size());
  slot->shot = f->shot;
}

// What film.over drew, and the frame as it left it: C draws flare, flash and focus after it.
static void upload_last(const Frame *f) {
  make_room(&slot->pens, sizeof(PenMark) * pen_marks.n);
  PenMark *to = slot->pens.at;
  int count[LAYERS] = {0}, n = 0;
  for (int i = 0; i < pen_marks.n; i++)
    count[pen_marks.list[i].layer + MOST_LAYER]++;
  for (int k = 0; k < LAYERS; k++) {
    slot->pens_from[k] = n;
    if (count[k] == pen_marks.n && n < pen_marks.n) // all in one
      memcpy(to, pen_marks.list, sizeof(PenMark) * (n = pen_marks.n));
    else if (count[k])
      for (int i = 0; i < pen_marks.n; i++)
        if (pen_marks.list[i].layer == k - MOST_LAYER)
          to[n++] = pen_marks.list[i];
  }
  slot->pens_from[LAYERS] = n;
  put_block(&slot->last_block, f);
}

// ---- the passes -----------------------------------------------------------------
enum { SHADOWS, SEEN, SURFACES, MARKS, VEILS, BLUR, POWDERS, LINES, FINISH, PARTS };
static const char *const part_name[PARTS] = {"shadows", "seen",   "surfaces", "marks",
                                             "veils",   "blur",   "powder",   "lines",
                                             "finish"};
static GpuBatch *batch;
static int apart;               // while measuring: every part is a batch of its own
static double part_time[PARTS]; // the least so far, seconds
static double run_time[PARTS];  // of one run: a part may come once for each layer

static void start_batch(void) {
  batch = gpu_begin();
  if (!batch)
    stop(0);
}

static void part_ends(int part) {
  if (!apart)
    return;
  gpu_send(batch);
  double t = gpu_wait(batch);
  if (t < 0)
    stop(0);
  run_time[part] += t;
  start_batch();
}
static void run_ends(void) {
  for (int i = 0; i < PARTS; i++)
    if (!part_time[i] || run_time[i] < part_time[i])
      part_time[i] = run_time[i];
}

// What every pass is given; more is added by name and number.
static GpuBound usual(void) {
  return (GpuBound){
      .memory = {&slot->block, &slot->state, [4] = &slot->mistakes},
      .image = {pictures.seen, pictures.depth, pictures.big_shadows, pictures.small_shadows},
  };
}

static void draw_shadows(const Frame *f, int big_too) {
  const Scene *s = f->scene;
  GpuBound with = {.memory = {&slot->block, &slot->state, &slot->big_casters}};
  if (big_too) {
    gpu_onto(batch, &(GpuTargets){{pictures.big_shadows}, .clear = 1, .empty = {-1e9}});
    gpu_draw(batch, program.cast_still, &with, 0, 3 * s->still_tris, 1);
    gpu_draw(batch, program.cast_noted_big, &with, 0, 3 * big_shadow_map()->n_casters, 1);
  }
  if (!f->shadows)
    return;
  with.memory[2] = &slot->small_casters;
  gpu_onto(batch, &(GpuTargets){{pictures.small_shadows}, .clear = 1, .empty = {-1e9}});
  if (!film.early)
    gpu_draw(batch, program.cast_now, &with, 3 * s->mesh_tris, 3 * (s->still_tris - s->mesh_tris),
             1);
  gpu_draw(batch, program.cast_now, &with, 3 * first_new(), 3 * (s->n_tris - s->still_tris), 1);
  gpu_draw(batch, program.cast_noted_small, &with, 0, 3 * small_shadow_map()->n_casters, 1);
}

static void draw_seen(const Scene *s) {
  GpuBound with = {.memory = {&slot->block}};
  gpu_onto(batch, &(GpuTargets){{pictures.seen}, .depth = pictures.depth, .clear = 1});
  gpu_draw(batch, program.seen, &with, 0, 3 * s->still_tris, 1);
  gpu_draw(batch, program.seen, &with, 3 * first_new(), 3 * (s->n_tris - s->still_tris), 1);
}

static void surfaces(int only_shapes) {
  GpuBound with = usual();
  with.image[5] = pictures.colour;
  gpu_run(batch, only_shapes ? program.shapes : program.surfaces, &with, canvas.w, canvas.h);
}

static void put_marks(void) {
  if (!n_marks)
    return;
  GpuBound with = usual();
  with.memory[2] = &marks_memory;
  with.memory[3] = &brushes;
  gpu_run(batch, program.brushes, &with, n_marks, 1);
  gpu_onto(batch, &(GpuTargets){.target = {pictures.colour}});
  gpu_draw(batch, program.brush, &with, 0, 6, n_marks);
}

// From the first to the last triangle with FADES among first..end-1 of the scene's list. at: where
// the chip has the first.
static void draw_some_veils(const Scene *s, const GpuBound *with, int first, int end, int at) {
  int a = first, b = end;
  while (a < b && !(materials[s->tris[a].mat].flags & FADES))
    a++;
  while (b > a && !(materials[s->tris[b - 1].mat].flags & FADES))
    b--;
  gpu_draw(batch, program.veil, with, 3 * (at + a - first), 3 * (b - a), 1);
}

// Over surfaces and marks, against the depth that is there.
static void put_veils(const Scene *s) {
  GpuBound with = usual();
  with.image[0] = with.image[1] = 0; // it draws into these
  gpu_onto(batch, &(GpuTargets){.target = {pictures.colour, pictures.seen},
                                .depth = pictures.depth});
  draw_some_veils(s, &with, s->mesh_tris, s->still_tris, s->mesh_tris);
  draw_some_veils(s, &with, s->still_tris, s->n_tris, first_new());
}

static void blur(void) {
  make_blur_images();
  GpuBound with = usual();
  with.image[5] = pictures.speeds;
  with.image[6] = pictures.fastest;
  with.image[7] = pictures.widest;
  with.image[8] = pictures.colour;
  with.image[9] = pictures.blurred;
  gpu_run(batch, program.moves, &with, tiles_across(), canvas.h);
  gpu_run(batch, program.widen, &with, tiles_across(), tiles_down());
  gpu_run(batch, program.blur, &with, canvas.w, canvas.h);
}

// The powder of one layer. Gives the image of distances that holds from then on.
static GpuImage *powder_over(GpuImage *picture, GpuImage *depth, int k) {
  const int w = canvas.w / 2, h = canvas.h / 2;
  const int first = slot->balls_from[k], n = slot->balls_from[k + 1] - first;
  if (!n)
    return depth;
  make_powder_images();
  GpuImage *new_depth = pictures.new_depth;
  if (depth == new_depth) {
    if (!pictures.next_depth)
      pictures.next_depth = new_image(GPU_R32F, canvas.w, canvas.h);
    new_depth = pictures.next_depth;
  }
  if (!layer_numbers[k].at) {
    layer_numbers[k] = memory(sizeof(int));
    *(int *)layer_numbers[k].at = k - MOST_LAYER;
  }
  GpuBound with = {.memory = {&slot->block, &slot->state, &slot->balls, &layer_numbers[k]},
                   .image = {[1] = depth, [5] = pictures.front}};
  gpu_onto(batch, &(GpuTargets){.target = {pictures.front}, .clear = 1, .empty = {1e9}});
  gpu_draw(batch, program.front, &with, 6 * first, 6, n);
  gpu_onto(batch,
           &(GpuTargets){.target = {pictures.sums[0], pictures.sums[1]}, .clear = 1});
  gpu_draw(batch, program.sum, &with, 6 * first, 6, n);
  with.image[5] = pictures.sums[0];
  with.image[6] = pictures.sums[1];
  with.image[8] = picture;
  with.image[9] = new_depth;
  with.image[10] = pictures.seen;
  gpu_run(batch, program.clouds, &with, w * 2, h * 2);
  return new_depth;
}

static void pens(GpuImage *onto, GpuImage *depth, int k) { // those of one layer
  const int first = slot->pens_from[k], n = slot->pens_from[k + 1] - first;
  if (!n)
    return;
  GpuBound with = usual();
  with.memory[2] = &slot->pens;
  with.image[1] = depth;
  gpu_onto(batch, &(GpuTargets){.target = {onto}});
  gpu_draw(batch, program.pen, &with, 6 * first, 6, n);
}

static void finish_picture(GpuImage *from) {
  GpuBound with = usual();
  with.memory[0] = &slot->last_block;
  with.memory[2] = &slot->picture;
  with.image[8] = from;
  with.image[9] = pictures.page;
  gpu_run(batch, out_w ? program.finish_page : program.finish, &with, canvas.w, canvas.h);
  if (out_w)
    gpu_run(batch, program.scale_nv12, &with, out_w / 2, out_h / 2);
}

static void all_passes(const Frame *f, int big_too) { // f: as it was before film.over
  int blurs = f->pass > 3 && f->scene->shutter > 0;
  GpuImage *finished = pictures.colour, *depth = pictures.depth;
  draw_shadows(f, big_too);
  part_ends(SHADOWS);
  draw_seen(f->scene);
  part_ends(SEEN);
  surfaces(f->pass == 1);
  part_ends(SURFACES);
  if (f->pass > 2 && !f->inside)
    put_marks();
  part_ends(MARKS);
  if (f->pass > 1 && has_veils())
    put_veils(f->scene);
  part_ends(VEILS);
  if (blurs) {
    blur();
    finished = pictures.blurred;
  }
  part_ends(BLUR);
  for (int k = 0; k < LAYERS; k++) {
    depth = powder_over(finished, depth, k);
    part_ends(POWDERS);
    pens(finished, depth, k);
    part_ends(LINES);
  }
  finish_picture(finished);
  part_ends(FINISH);
}

// ---- one drawing ----------------------------------------------------------------
static double began; // when the film started on this drawing
static int times;    // print how long things take

static double seconds(void) {
  struct timespec t;
  clock_gettime(CLOCK_MONOTONIC, &t);
  return t.tv_sec + t.tv_nsec * 1e-9;
}

static void begin(void) {
  slot = slots + (slot - slots + 1) % SLOTS;
  finish(slot);
  began = seconds();
}

static void measure(const Frame *f, int big_too, double film_time, double upload_time) {
  enum { REPEATS = 7 };
  double all = 0, encoding = 0, sum = 0;
  finish_all(); // nothing else of ours may be at work on the chip
  memset(part_time, 0, sizeof part_time);
  for (int i = 0; i < 2 * REPEATS; i++) {
    apart = i % 2;
    memset(run_time, 0, sizeof run_time);
    double start = seconds();
    start_batch();
    all_passes(f, big_too);
    gpu_send(batch);
    double sent = seconds(), t = gpu_wait(batch);
    if (t < 0)
      stop(f);
    if (apart) {
      run_ends();
      continue;
    }
    if (!all || t < all)
      all = t;
    if (!encoding || sent - start < encoding)
      encoding = sent - start;
  }
  apart = 0;
  fprintf(stderr, "frame %d, shot %d: chip, ms:", f->n, (int)(f->shot - film.shots) + 1);
  for (int i = 0; i < PARTS; i++) {
    fprintf(stderr, " %s %.2f", part_name[i], part_time[i] * 1e3);
    sum += part_time[i];
  }
  fprintf(stderr, ", sum %.2f, all in one %.2f; processor, ms: film %.2f upload %.2f passes %.2f\n",
          sum * 1e3, all * 1e3, film_time * 1e3, upload_time * 1e3, encoding * 1e3);
}

static void draw(Frame *f) {
  static int big_drawn;
  double made = seconds();
  upload(f);
  double upload_time = seconds() - made;
  Scene scene = *f->scene; // film.over may change both, too late for all passes but the last
  Frame before = *f;
  before.scene = &scene;

  pen_marks.n = 0;
  if (f->pass > 2)
    draw_lines(f);
  f->layer = 0;
  if (f->pass > 3 && film.over)
    film.over(f);
  double drawn = seconds();
  upload_last(f);
  double given = seconds();
  upload_time += given - drawn;
  const ShadowMap *big = big_shadow_map();
  int big_too = big && big->times_aimed != big_drawn;
  if (times)
    measure(&before, big_too, given - began - upload_time, upload_time);
  start_batch();
  all_passes(&before, big_too);
  gpu_send(batch);
  slot->batch = batch;
  slot->shown = 1;
  if (big_too)
    big_drawn = big->times_aimed;
}

static void again(void) {
  if (slot->batch)
    slot->shown++;
  else // it was given already, but its slot still has it
    give(slot->picture.at, picture_size());
}

static void open_programs(int keep) {
  if (!gpu_open())
    stop(0);
  make_programs(keep);
}

void chip_check(void) { open_programs(1); }

static void take_materials(void) { fill_memory(&materials_memory, materials, sizeof materials); }

const Chip *chip_open(void (*to)(const void *picture, size_t size), int nv12_w, int nv12_h,
                      int show_times) {
  static const Chip chip = {new_shot, begin, draw, again, take_materials, finish_all};
  give = to;
  out_w = nv12_w;
  out_h = nv12_h;
  times = show_times;
  open_programs(0);
  make_images();
  take_materials();
  const int8_t *tables[3] = {grain_fine, grain_mid, grain_wide};
  for (int i = 0; i < 3; i++) {
    grains[i] = memory((size_t)GRAIN_SIZE * GRAIN_SIZE);
    memcpy(grains[i].at, tables[i], grains[i].size);
  }
  return &chip;
}
#endif
