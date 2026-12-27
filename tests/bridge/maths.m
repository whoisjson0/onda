// maths.m: asks C and the graphics chip every maths function (maths.h) with the numbers that are
// hard: zeros of both signs, whole numbers and halves, very small and very large ones, all pairs of
// them. The chip rounds as in a render: the quick maths are where the faults are. Then it asks the
// chip what int(x) is, for every float.
//
//   maths CHIP.metal maths.h       prints wrong answers, then "NAME TAB wrong TAB asked" for each
//
// Exit status 77: there is no chip; 3: it could not be asked.
#import <Foundation/Foundation.h>
#import <Metal/Metal.h>
#include <math.h>
#include "maths.h"

static const float values[] = {
    0, -0.f, 1, -1, 2, -2, 3, -3, 10, .5f, -.5f, 1.5f, -1.5f, 2.5f, -2.5f, 1 / 3.f, -.7f, .1f, 45,
    -100, 255, .99999994f, 1.0000001f, 3.1415927f, -1.5707964f, 1e-3f, -1e-7f, 1e-20f, -1e-20f,
    1e-30f, 2e-38f, -2e-38f, 1e4f, 98765.43f, -1e6f, 8388607.5f, 8388609, 16777216, -3e7f, 1e9f,
    -2147483520.f, 2147483520.f, 1e10f, -1e15f, 1e20f, -1e20f, 1e30f, 8e37f, -8e37f,
    1e-40f, -1e-45f}; // the last two are below 2^-126, where the chip has 0
enum { ALL = sizeof values / sizeof *values, TINY = 2 };

typedef struct {
  const char *name;
  int two, exact;
} Name;
#define NAME_ONE(name) {#name, 0, 0},
#define NAME_TWO(name) {#name, 1, 0},
#define NAME_EXACT(name) {#name, 1, 1},
static const Name names[] = {ALL_MATHS(NAME_ONE, NAME_TWO, NAME_EXACT)};

static _Noreturn void stop(int status, NSString *why) {
  fprintf(stderr, "%s\n", why.UTF8String);
  exit(status);
}

static const char kernel[] =
    "kernel void ask_maths(constant float *values [[buffer(0)]], device float *out [[buffer(1)]],"
    "                      uint3 at [[thread_position_in_grid]], uint3 size [[threads_per_grid]]) {"
    "  out[(at.z * size.y + at.y) * size.x + at.x] = maths(at.z, values[at.x], values[at.y]);"
    "}";

// On the chip int_() is a plain cast, of a number that Metal's compiler does not know (write_whole
// in cli/bridge.c). It must stop at the ends and make 0 of what is no number. The chip works that
// out a second time, from the bits alone.
static const char every_float[] =
    "static int whole(uint bits) {"
    "  int e = bits >> 23 & 255; uint part = (bits & 0x7fffff) | 0x800000;"
    "  if (e == 255 && (bits & 0x7fffff)) return 0;"
    "  if (e >= 127 + 31) return bits >> 31 ? -0x7fffffff - 1 : 0x7fffffff;"
    "  if (e < 127) return 0;"
    "  int size = e >= 150 ? part << (e - 150) : part >> (150 - e);"
    "  return bits >> 31 ? -size : size;"
    "}"
    "kernel void ask_every_float(device atomic_uint *wrong [[buffer(0)]],"
    "                            device atomic_uint *first [[buffer(1)]],"
    "                            uint2 at [[thread_position_in_grid]]) {"
    "  uint bits = at.y << 16 | at.x;"
    "  if (int(as_type<float>(bits)) == whole(bits)) return;"
    "  atomic_fetch_add_explicit(wrong, 1, memory_order_relaxed);"
    "  atomic_fetch_min_explicit(first, bits, memory_order_relaxed);"
    "}";

static NSString *read_text(const char *path) {
  NSError *e = nil;
  NSString *s = [NSString stringWithContentsOfFile:@(path) encoding:NSUTF8StringEncoding error:&e];
  if (!s)
    stop(3, e.localizedDescription);
  return s;
}

// Where C defines nothing, anything will do.
static int undefined(int what, float x, float y, float in_c) {
  int edge = what == IS_to_int ? !(fabsf(x) < 2147483648.f)
             : what == IS_to_uint ? !(x > -1 && x < 4294967296.f)
             : what == IS_to_char ? !(x > -1 && x < 256)
             : what >= IS_lroundf && what <= IS_llrintf ? !(fabsf(x) < 9e18f)
                                                        : 0;
  return edge || isnan(in_c);
}

static int right(int what, float in_c, float there, float x, float y) {
  if (isinf(in_c) || names[what].exact)
    return in_c == there;
  int wave = what == IS_sinf || what == IS_cosf;
  if (wave && fabsf(x) > 2e10f) // the chip does not know where in its turn that is
    return fabsf(there) <= 1;
  float share = 4e-6f * fabsf(in_c), least = 1.2e-38f;
  if (wave)
    share = 3e-7f, least = 1.3e-15f * fabsf(x); // C knows more digits of pi
  if (what == IS_logf || what == IS_log2f || what == IS_log10f)
    least = 1e-7f; // next to 1
  if (what == IS_powf && in_c) // made of a logarithm, whose error next to 1 counts y times
    share += (2.4e-7f * fabsf(y) + 6e-8f * fabsf(logf(fabsf(in_c)))) * fabsf(in_c);
  return fabsf(in_c - there) <= share + least;
}

static id<MTLComputePipelineState> program(id<MTLLibrary> all, NSString *name, NSError *e) {
  id<MTLFunction> f = [all newFunctionWithName:name];
  id<MTLComputePipelineState> p =
      f ? [all.device newComputePipelineStateWithFunction:f error:&e] : nil;
  if (!p)
    stop(3, [NSString stringWithFormat:@"no program: %@", e.localizedDescription]);
  return p;
}

static void run(id<MTLComputePipelineState> p, id<MTLBuffer> one, id<MTLBuffer> two, MTLSize all) {
  id<MTLCommandBuffer> work = [[p.device newCommandQueue] commandBuffer];
  id<MTLComputeCommandEncoder> w = [work computeCommandEncoder];
  [w setComputePipelineState:p];
  [w setBuffer:one offset:0 atIndex:0];
  [w setBuffer:two offset:0 atIndex:1];
  [w dispatchThreads:all threadsPerThreadgroup:MTLSizeMake(8, 8, 1)];
  [w endEncoding];
  [work commit];
  [work waitUntilCompleted];
  if (work.error)
    stop(3, work.error.localizedDescription);
}

static void ask_every_float(id<MTLLibrary> all, NSError *e) {
  uint32_t none = 0, last = UINT32_MAX;
  id<MTLBuffer> wrong = [all.device newBufferWithBytes:&none length:4 options:0];
  id<MTLBuffer> first = [all.device newBufferWithBytes:&last length:4 options:0];
  run(program(all, @"ask_every_float", e), wrong, first, MTLSizeMake(1 << 16, 1 << 16, 1));
  uint32_t n = *(uint32_t *)wrong.contents;
  if (n) {
    float x;
    memcpy(&x, first.contents, 4);
    printf("#   every_float(%.9g): int(x) is not what int_() promises\n", x);
  }
  printf("every_float\t%u\t%llu\n", n, 1ull << 32);
}

int main(int argc, char **argv) {
  @autoreleasepool {
    if (argc != 3)
      stop(2, @"usage: maths CHIP.metal maths.h");
    id<MTLDevice> chip = MTLCreateSystemDefaultDevice();
    if (!chip)
      stop(77, @"there is no graphics chip");
    NSError *e = nil;
    NSString *text = [[[read_text(argv[1]) componentsSeparatedByString:@"\n#pragma onda types"][0]
        stringByAppendingString:read_text(argv[2])] stringByAppendingString:@(kernel)];
    text = [text stringByAppendingString:@(every_float)];
    id<MTLLibrary> all = [chip newLibraryWithSource:text options:nil error:&e];
    id<MTLBuffer> given = [chip newBufferWithBytes:values length:sizeof values options:0];
    id<MTLBuffer> out = [chip newBufferWithLength:sizeof(float) * MATHS * ALL * ALL options:0];
    run(program(all, @"ask_maths", e), given, out, MTLSizeMake(ALL, ALL, MATHS));
    const float *there = out.contents;
    for (int what = 0; what < MATHS; what++) {
      int wrong = 0, asked = 0, n = names[what].exact ? ALL : ALL - TINY;
      for (int j = 0; j < (names[what].two ? n : 1); j++)
        for (int i = 0; i < n; i++) {
          float x = values[i], y = values[j], c = maths(what, x, y);
          float chips = there[(what * ALL + j) * ALL + i];
          if (undefined(what, x, y, c))
            continue;
          asked++;
          if (right(what, c, chips, x, y))
            continue;
          wrong++;
          if (names[what].two)
            printf("#   %s(%.9g, %.9g): C %.9g, chip %.9g\n", names[what].name, x, y, c, chips);
          else
            printf("#   %s(%.9g): C %.9g, chip %.9g\n", names[what].name, x, c, chips);
        }
      printf("%s\t%d\t%d\n", names[what].name, wrong, asked);
    }
    ask_every_float(all, e);
  }
}
