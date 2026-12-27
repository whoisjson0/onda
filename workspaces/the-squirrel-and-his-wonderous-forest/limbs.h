// limbs.h: rounded shapes for whatever grows: branches, roots, arms, legs, a nose.
#pragma once
#include "onda.h"

// Every corner has a place on the shape itself (its local coordinates, in metres), so strokes of a
// LOCAL material stay where they are when the shape turns or moves. Normals point outwards.

// A tapered rod from a to b with round ends of radius ra and rb. Its own y runs from a to b, so
// the slanted strokes of a ROUND material follow it. around: 3 or more sides; 6 to 8 look round.
void limb(Frame *f, V a, V b, float ra, float rb, int around, Part p);

// An ellipsoid. x y z are its half sizes, as directions; y is the pole. down: 2 or more.
void egg(Frame *f, V centre, V x, V y, V z, int around, int down, Part p);

// A shape turned on a lathe, along y, from its lower end to its upper one: each of the n places of
// the profile is v3(radius, height, how far the ring is shifted along x). x y z have length 1, or
// all the same length for another size. Twice the same place makes a sharp edge.
void turned(Frame *f, V at, V x, V y, V z, const V *profile, int n, int around, Part p);

// The turn that takes y to d by the shortest way: what x becomes. (z is then cross(x, d).)
V across_from(V d);
