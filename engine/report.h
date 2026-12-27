// report.h: answers for `film ... -report`: what is where in one picture. main.c sets it up.
#pragma once
#include "internal.h"

// What a picture keeps of depth is 1 / metres ahead, lifted by the layer. For questions only these
// two know that.
static inline float metres_at(size_t i) { return metres_ahead(i); }
static inline float depth_of(const Tri *t, float metres) {
  return lifted(layer_of(canvas.scene, t - canvas.scene->tris)) / metres;
}

// at: x, y of each place, in pixels. casters: what film.casters has added for the big shadow map.
// The triangles seen are in canvas; it is drawn over. give: takes the lines, place by place.
typedef void Give(const char *lines, size_t size);
void report_places(Frame *f, const Scene *casters, const int *at, int n, Give *give)
    OWN(report_places);
// Of each material, and in a film that tells it of each thing: how many triangles there are and why
// one sees none of the others.
void report_shares(const Frame *f, Give *give) OWN(report_shares);

// Things that a run leaves out (ONDA_PICK in the environment, which the command sets).
void read_pick(void) OWN(read_pick);
void pick(const char *all) OWN(pick); // others from now on; as ONDA_PICK, "": all is there
int is_ground_out(void) OWN(is_ground_out);
void leave_out(Scene *s, int tri, int line, int puff) OWN(leave_out);
