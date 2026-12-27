// street.h: what the avenue's signs and bridges ask of the walls they hang on (street.c)
#pragma once
// is a sign or a picture on this side of the avenue (-1 left, 1 right) between z0 and z1, y0 and y1
// metres above the street? The same at every time. The two ends of a bridge count as well
int street_sign_between(int side, float z0, float z1, float y0, float y1);
