// camera.c: the film points the camera. What it sees is in both/camera.onda, what it does over the
// whole shot in views.onda.
#include "internal.h"

void camera(Frame *f, V from, V at, float degrees, float roll, float shake) {
  if (live_camera(&from, &at, &degrees))
    roll = shake = 0;
  if (!is_place(from) || !is_place(at) || !is_number(degrees) || !is_number(roll))
    fail(f, "camera() was given something that is not a number");
  if (len(sub(at, from)) < 1e-6f)
    fail(f, "camera() stands exactly at the point it looks at");
  if (degrees < 1 || degrees > 170)
    fail(f, "camera() needs an angle of view from 1 to 170 degrees");
  f->cam = camera_at(f, from, at, degrees * .00872665f, roll, shake);
  V was = f->scene->looks_at;
  if (len(sub(f->shadow_at, was)) == 0) // the film has not chosen another place
    f->shadow_at = at;
  f->scene->looks_at = at;
}
