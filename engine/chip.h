// chip.h: what chip.c and the text for the graphics chip (chip.metal) share, and what main.c calls.
//
// The bridge puts these types into the chip's text, so both sides have the same layout. A pointer
// here holds the chip's address of the thing; C must not follow it.
#pragma once
#include "internal.h"

typedef struct { // a ShadowMap without its points
  int size;
  float half;
  V sun, right, up, centre;
} ShadowPlace;

typedef struct { // one frame, as every pass gets it
  const Frame *frame;
  const Material *materials;
  const Lie *lies; // 0 if the film has none
  const Tri *tris;
  const uint32_t *hidden; // one bit for each still triangle; 0 if none is hidden
  const int8_t *layers;   // of the still triangles, then of the new ones; 0: all lie in layer 0
  int top_layer;          // the highest that has triangles: its depth begins at 1
  int first_new;          // where in tris the new ones begin
  float near_unit;        // a point of the depth image times this is what canvas.near is in C
  const int8_t *grain_fine;
  const int8_t *grain_mid;
  const int8_t *grain_wide;
  int w, h;
  float unit;
  float path_bed;
  int n_lies, powder_ink, still_tris;
  Haze haze;
  int still_ready;
  ShadowPlace still, moving;
  int tile, across, down; // the travel blur's tiles: size in pixels, how many
  int flares;             // a flare is in the picture, here:
  float flare_x, flare_y;
  int out_w, out_h; // the size of the picture that is given out
} ChipFrame;

enum { BRUSH_SIZE = 64 }; // bytes that hold one Brush, which only the chip makes and reads

// ---- what main.c calls ----------------------------------------------------------
typedef struct {
  void (*new_shot)(const Frame *f); // the still things are ready
  void (*begin)(void);              // before the film is asked for a drawing
  void (*draw)(Frame *f);           // everything after film.world
  void (*again)(void);              // the last drawing is shown once more
  void (*materials)(void);          // they have changed; no drawing is on the way
  void (*close)(void);              // waits for the drawings on the way and writes them
} Chip;
#ifdef ONDA_METAL
// Stops the program if there is no chip that can draw this film. give() gets the raw pictures: rgb24,
// or if out_w is not 0, nv12 scaled down to out_w x out_h. times: print how long each part takes.
const Chip *chip_open(void (*give)(const void *picture, size_t size), int out_w, int out_h,
                      int times);
// Only the first half of that: can this film be drawn? What was compiled for it is kept in a file
// beside the program, where later starts find it.
void chip_check(void);
#endif
