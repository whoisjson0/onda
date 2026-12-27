// host.m: asks C and the graphics chip the same questions in the middle of drawing a frame, and
// prints to standard error how many answers differ:
//
//   shot TAB question TAB differing TAB asked
//
// BRIDGE_SPOIL=1 in the environment gives the chip a wrong state of the film, to see that the
// numbers notice it. BRIDGE_FAST=1: the chip rounds as in a render. BRIDGE_SHOW=1 prints some of
// the answers that differ. BRIDGE_STANDING=1 asks only for materials that are in the shot.
// Exit status 77: there is no chip.
#import <Foundation/Foundation.h>
#import <Metal/Metal.h>
#include "sides.h"
#include <mach/mach_time.h>
#include <stdlib.h>

extern const char onda_chip_text[];
size_t onda_film_state(void *to);

enum { ASKED = 20000 };
static id<MTLDevice> chip;
static id<MTLCommandQueue> queue;
static id<MTLComputePipelineState> probe;
static NSMutableArray<id<MTLBuffer>> *reached; // what is only reached through addresses

static double now_ms(void) {
  mach_timebase_info_data_t t;
  mach_timebase_info(&t);
  return mach_absolute_time() * 1e-6 * t.numer / t.denom;
}

static _Noreturn void stop(int status, NSString *why) {
  fprintf(stderr, "%s\n", why.UTF8String);
  exit(status);
}

static id<MTLComputePipelineState> program(id<MTLLibrary> all, NSString *name) {
  NSError *e = nil;
  id<MTLFunction> f = [all newFunctionWithName:name];
  id<MTLComputePipelineState> p = f ? [chip newComputePipelineStateWithFunction:f error:&e] : nil;
  if (!p)
    stop(3, [NSString stringWithFormat:@"no program %@: %@", name, e.localizedDescription]);
  return p;
}

static void run(id<MTLComputePipelineState> p, NSArray<id<MTLBuffer>> *given, int n) {
  id<MTLCommandBuffer> work = [queue commandBuffer];
  id<MTLComputeCommandEncoder> e = [work computeCommandEncoder];
  [e setComputePipelineState:p];
  for (NSUInteger i = 0; i < given.count; i++)
    [e setBuffer:given[i] offset:0 atIndex:i];
  for (id<MTLBuffer> b in reached)
    [e useResource:b usage:MTLResourceUsageRead];
  [e dispatchThreads:MTLSizeMake(n, 1, 1) threadsPerThreadgroup:MTLSizeMake(32, 1, 1)];
  [e endEncoding];
  [work commit];
  [work waitUntilCompleted];
  if (work.error)
    stop(3, work.error.localizedDescription);
}

static id<MTLBuffer> room(size_t n) {
  return [chip newBufferWithLength:n ? n : 4 options:MTLResourceStorageModeShared];
}
static id<MTLBuffer> given(const void *data, size_t n) {
  id<MTLBuffer> b = room(n);
  memcpy(b.contents, data, n);
  return b;
}
static void *address(const void *data, size_t n) { // of a copy, as the chip sees it
  id<MTLBuffer> b = given(data, n);
  [reached addObject:b];
  return (void *)b.gpuAddress;
}

static void open_chip(void) {
  chip = MTLCreateSystemDefaultDevice();
  if (!chip)
    stop(77, @"there is no graphics chip");
  queue = [chip newCommandQueue];
  NSError *e = nil;
  MTLCompileOptions *how = [MTLCompileOptions new];
  // Without this a stroke's edge miles from the middle of the land falls on another pixel three
  // times as often: that is rounding, and here only the translation is looked at.
  if (!getenv("BRIDGE_FAST"))
    how.mathMode = MTLMathModeSafe;
  double start = now_ms();
  id<MTLLibrary> all = [chip newLibraryWithSource:@(onda_chip_text) options:how error:&e];
  if (!all || e)
    stop(3, [NSString stringWithFormat:@"the text does not compile: %@", e.localizedDescription]);
  double read = now_ms();
  probe = program(all, @"probe");
  fprintf(stderr, "# text %.0f ms, program %.0f ms\n", read - start, now_ms() - read);
  reached = [NSMutableArray new];
  id<MTLBuffer> size = room(4);
  run(program(all, @"state_size"), @[ size ], 1);
  if (*(int *)size.contents != (int)onda_film_state(0))
    stop(3, [NSString stringWithFormat:@"the film's state has %d bytes on the chip and %zu in C",
                                       *(int *)size.contents, onda_film_state(0)]);
}

static id<MTLBuffer> sides_for_chip(const Frame *f) {
  Sides s = sides(f);
  Frame frame = *f;
  Scene scene = *f->scene;
  size_t table = GRAIN_SIZE * GRAIN_SIZE;
  int8_t *grains = malloc(3 * table);
  memcpy(grains, grain_fine, table);
  memcpy(grains + table, grain_mid, table);
  memcpy(grains + 2 * table, grain_wide, table);
  scene.tris = address(scene.tris, sizeof *scene.tris * scene.n_tris);
  frame.scene = address(&scene, sizeof scene);
  frame.plan = address(f->plan, sizeof *f->plan);
  s.frame = address(&frame, sizeof frame);
  s.materials = address(materials, sizeof materials);
  s.grains = address(grains, 3 * table);
  s.still.depth = address(s.still.depth, sizeof(float) * s.still.size * s.still.size);
  s.moving.depth = address(s.moving.depth, sizeof(float) * s.moving.size * s.moving.size);
  free(grains);
  return given(&s, sizeof s);
}

static int differs(const Answer *a, const Answer *b) { // large numbers: by a share of themselves
  const float *x = &a->v.x, *y = &b->v.x;
  for (int i = 0; i < 5; i++)
    if (!(fabsf(x[i] - y[i]) <= .002f + 1e-5f * fabsf(x[i])))
      return 1;
  return 0;
}

static void ask(const Frame *f, id<MTLBuffer> all, int what, const char *name, id<MTLBuffer> cases,
                int n) {
  if (!n)
    return;
  id<MTLBuffer> state = room(onda_film_state(0)), on_chip = room(sizeof(Answer) * n);
  onda_film_state(state.contents);
  if (getenv("BRIDGE_SPOIL"))
    memset(state.contents, 0, onda_film_state(0));
  Answer *in_c = malloc(sizeof *in_c * n), *there = on_chip.contents;
  answer_in_c(f, what, cases.contents, n, in_c);
  run(probe, @[ all, state, given(&what, sizeof what), cases, on_chip ], n);
  int differing = 0;
  for (int i = 0; i < n; i++)
    differing += differs(&in_c[i], &there[i]);
  fprintf(stderr, "%s\t%s\t%d\t%d\n", f->shot->name, name, differing, n);
  if (getenv("BRIDGE_SHOW") && differing)
    for (int i = 0, k = 0; i < n && k < 5; i++)
      if (differs(&in_c[i], &there[i]) && ++k)
        fprintf(stderr, "#   %d: C %g %g %g %g %g chip %g %g %g %g %g\n", i, in_c[i].v.x,
                in_c[i].v.y, in_c[i].v.z, in_c[i].more[0], in_c[i].more[1], there[i].v.x,
                there[i].v.y, there[i].v.z, there[i].more[0], there[i].more[1]);
  free(in_c);
}

void compare_sides(const Frame *f) {
  static const char *const names[QUESTIONS] = {
      [LIGHT] = "light",          [KIND] = "kind",             [THE_PATH] = "path",
      [NOISES] = "noise",         [KEYS] = "keys",             [STROKES] = "stroke",
      [SKY_TURN] = "sky stroke",  [SKY_COLOUR] = "sky colour", [SIZES] = "stroke size",
      [SHADOWS] = "shadow",       [MARKS] = "mark colour",     [GONE_ROUND] = "gone round"};
  @autoreleasepool {
    if (!chip)
      open_chip();
    [reached removeAllObjects];
    srand(1);
    id<MTLBuffer> all = sides_for_chip(f), cases = room(sizeof(Case) * canvas.w * canvas.h);
    Case *c = cases.contents;
    for (int sky = 0; sky < 2; sky++) { // every pixel
      int n = 0;
      for (int i = 0; i < canvas.w * canvas.h; i++)
        if ((canvas.tri[i] == 0) == sky)
          c[n++] = case_at_pixel(f, i % canvas.w, i / canvas.w);
      ask(f, all, sky ? SKY_ABOVE : SURFACE, sky ? "sky" : "surface", cases, n);
    }
    cases = room(sizeof(Case) * ASKED);
    c = cases.contents;
    for (int mat = 1; mat < POWDER; mat++) {
      // Of a thing that is not in the shot every number would be made up. A film may look such a
      // number up in a list that ends before it.
      if (!materials[mat].paint || (!look_for(f, mat) && getenv("BRIDGE_STANDING")))
        continue;
      for (int i = 0; i < ASKED; i++)
        c[i] = any_case(f, mat);
      ask(f, all, PAINT, [NSString stringWithFormat:@"paint %s", materials[mat].name].UTF8String,
          cases, ASKED);
    }
    look_for(f, 0);
    for (int i = 0; i < ASKED; i++) {
      c[i] = any_case(f, 0);
      c[i].spot.dist = 1 << (i & 7); // the width of a stroke
    }
    for (int what = 0; what < QUESTIONS; what++)
      if (names[what] && (what != MARKS || n_marks))
        ask(f, all, what, names[what], cases, ASKED);
  }
}
