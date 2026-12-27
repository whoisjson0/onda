// shots.c: one take, stored in chapters on its beat of 96 a minute. They join without a trace.
#include "story.h"

const Shot shots[N_SHOTS] = {
    {.seconds = 2 * BAR, .scene = the_flight, .name = "Morning"},
    {.seconds = 3 * BAR, .scene = the_flight, .name = "Lift-off"},
    {.seconds = 3 * BAR, .scene = the_flight, .name = "Along the rocket"},
    {.seconds = 4 * BAR, .scene = the_flight, .name = "Out of the blue"},
    {.seconds = 3 * BAR, .scene = the_flight, .name = "Boosters away"},
    {.seconds = 3 * BAR, .scene = the_flight, .name = "The first stage"},
    {.seconds = 2 * BAR, .scene = the_flight, .name = "The nose opens"},
    {.seconds = 3 * BAR, .scene = the_flight, .name = "Goodbye"},
    {.seconds = 3 * BAR, .scene = the_flight, .name = "Unfolding"},
    {.seconds = 2 * BAR, .scene = the_flight, .name = "The record"},
    {.seconds = 2 * BAR, .scene = the_flight, .name = "Fire"},
    {.seconds = 3 * BAR, .scene = the_flight, .name = "The king"},
    {.seconds = 3 * BAR, .scene = the_flight, .name = "The ring plane"},
    {.seconds = 3 * BAR, .scene = the_flight, .name = "Ten thousand grooves"},
    {.seconds = 4 * BAR, .scene = the_flight, .name = "The tilted one"},
    {.seconds = 3 * BAR, .scene = the_flight, .name = "Pink ice"},
    {.seconds = 5 * BAR, .scene = the_flight, .name = "The blue one"},
    {.seconds = 2 * BAR, .scene = the_flight, .name = "Nothing"},
    {.seconds = 3 * BAR, .scene = the_flight, .name = "Looking back"},
    {.seconds = 9 * BAR, .scene = the_flight, .name = "On"},
    {.seconds = 7 * BAR, .scene = the_flight, .name = "The pillars"},
    {.seconds = 8 * BAR, .scene = the_flight, .name = "The names"},
};
