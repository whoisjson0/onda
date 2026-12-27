// gpu.h: a small library for the graphics chip: memory, images, programs and batches of work.
//
// For one thread. A call that fails returns 0 (or -1 where it says so); gpu_error() then says why.
#pragma once
#include <stddef.h>
#include <stdint.h>

int gpu_open(void); // 1 if there is a chip that can be used
const char *gpu_error(void);
int gpu_error_passes(void); // 1: macOS stopped a drawing for a reason outside this program

// ---- memory and images ----------------------------------------------------------
typedef struct { // both sides see it: C through at, a program on the chip through address
  void *at;
  uint64_t address;
  size_t size;
  void *own; // the library's
} GpuMemory;
GpuMemory gpu_memory(size_t size); // at is 0 if there is none left
void gpu_free(GpuMemory *m);       // no work on the way may still use it

typedef enum {
  GPU_NONE,
  GPU_DEPTH, // 32-bit float, for the depth test
  GPU_R32U,
  GPU_R32F,
  GPU_RG32F,
  GPU_RG16F,
  GPU_RGBA16F,
  GPU_RGBA32F,
  GPU_RGBA8, // 0..1 in 255 steps
} GpuFormat;
typedef struct GpuImage GpuImage;
GpuImage *gpu_image(GpuFormat format, int w, int h);

// ---- programs -------------------------------------------------------------------
typedef struct GpuKernel GpuKernel;   // runs once for each of many points
typedef struct GpuPainter GpuPainter; // draws triangles
typedef struct {
  const char *name;
  double value;
} GpuDefine;

typedef enum { GPU_REPLACE, GPU_OVER, GPU_MIN, GPU_MAX } GpuBlend; // OVER: by the drawn alpha
enum { GPU_TARGETS = 2 };
typedef struct {
  const char *vertex, *fragment;
  GpuFormat target[GPU_TARGETS];
  GpuBlend blend;
  int depth; // 1: only what is nearer (greater) than what is there is drawn, and written
} GpuPaint;

typedef struct { // a program to be made, and where it goes: a kernel or a painter
  const char *name;
  GpuKernel **kernel;
  GpuPaint paint;
  GpuPainter **painter;
} GpuProgram;
// Makes n programs out of one text, with the defines set (the list ends with a name of 0). What was
// compiled is read from file, or from one of the same name in a folder beside file's own (another
// build), if it was kept there by the same text, macOS and chip. One that is not there, damaged or
// of something else counts as none; then all is compiled. With keep, file is there afterwards. file
// is a whole path, or 0.
// Returns 1, or 2 if only the writing failed, or 0; gpu_error() then holds the compiler's messages.
int gpu_programs(const char *text, const GpuDefine *defines, const GpuProgram *list, int n,
                 const char *file, int keep);

// ---- work -----------------------------------------------------------------------
// A batch holds passes that run one after the other. Several batches may be on the way; they run
// in the order they were sent. What one pass writes, the next can read, if it is bound: the library
// does not see memory that a program reaches only through an address.
typedef struct GpuBatch GpuBatch;
enum { GPU_MEMORY = 6, GPU_IMAGES = 12 };
typedef struct { // by number, as [[buffer(n)]] and [[texture(n)]] in the program
  const GpuMemory *memory[GPU_MEMORY];
  GpuImage *image[GPU_IMAGES];
} GpuBound;
typedef struct {
  GpuImage *target[GPU_TARGETS], *depth;
  int clear;                       // 1: starts empty; 0: draws on what is there
  float empty[GPU_TARGETS];        // what a cleared target is filled with; depth with 0
} GpuTargets;

GpuBatch *gpu_begin(void);
void gpu_run(GpuBatch *b, GpuKernel *k, const GpuBound *with, int w, int h); // once per point
void gpu_onto(GpuBatch *b, const GpuTargets *t); // the draws that follow go there
void gpu_draw(GpuBatch *b, GpuPainter *p, const GpuBound *with, int first, int vertices,
              int copies);
void gpu_send(GpuBatch *b);
// Until it is done; the seconds the chip took, or -1 if it failed. If several failed, gpu_error()
// tells what the first one died of.
double gpu_wait(GpuBatch *b);
