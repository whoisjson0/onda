// fields.h: the ploughed land. One plan of parcels; from it the wood learns where it is felled and
// the ground what grows there.
#pragma once
#include "valley.h"

typedef struct {
  int id;            // number of the parcel, the seed of all its luck
  float opens;       // T at which its trees fall: a half beat from 14.1 on; 1e6: a grove that stays
  float edge;        // metres to its border; the nearest of the four sides is number `side`
  float along, wide; // place in it, along its strips and across them, in metres
  float length;      // of its strips
  int side;
  float late;        // seconds by which it ripens after the fields at the river's bend
} Parcel;
Parcel parcel_here(float x, float z); // the parcel this place belongs to, whatever lies there
// 0..1: from .5 on a field may lie here: floor and gentle slopes, off river, rock, village, ring
float field_land(float x, float z);
float village_land(float x, float z); // 1 in the middle of the village, 0 at its fence and beyond
float village_goes(float x, float z); // T at which the straw roofs make room for the town here
float harvest_at(const Parcel *p);    // T at which the corn is cut at that place

int strip_of(const Parcel *p);
int fallow_strip(const Parcel *p);     // brown until about T 39: the ox teams plough there
int early_strip(const Parcel *p);      // gold at once and reaped from T 34 on, row after row
float strip_wide(const Parcel *p);
float cut_time(const Parcel *p);       // T at which the corn falls at this very place
#define REAPING 12.f                   // metres a second along the strip

// Share of the wood that people leave standing here now: 1 all, 0 felled, between them hedges and
// fruit trees. For wood_at() in valley.c
float fields_leave(float x, float z);
V fields_crop(const Spot *s);           // the colour of what stands there now, in white light
float fields_height(const Parcel *p);   // how high it stands, 0..1
V fields_floor(const Frame *f, const Spot *s, V c); // the colours of the fields
