// looks.c: the colours of the night, of sunrise and of the morning, and how surfaces are painted.
#include "story.h"

const Look
    looks[3] =
        {
            {
                // night
                .ink =
                    {
                        [INK_SNOW] = {{.74, .84, 1}, {.43, .54, .98}, {.22, .24, .74}},
                        [INK_ROCK] = {{.46, .38, .88}, {.29, .20, .64}, {.13, .10, .40}},
                        [INK_SAGE] = {{.14, .50, .66}, {.12, .30, .56}, {.09, .13, .38}},
                        [INK_SCRUB] = {{.10, .38, .52}, {.09, .22, .44}, {.07, .10, .30}},
                        [INK_BALLAST] = {{.40, .36, .70}, {.26, .21, .52}, {.13, .11, .34}},
                        [INK_CONCRETE] = {{.62, .64, .98}, {.38, .36, .78}, {.20, .16, .50}},
                        [INK_TREE] = {{.07, .40, .46}, {.06, .23, .38}, {.05, .08, .26}},
                        [INK_STEEL] = {{.70, .76, 1}, {.40, .42, .82}, {.17, .15, .44}},
                        [INK_POWDER] = {{.80, .88, 1}, {.50, .58, 1}, {.28, .28, .80}},
                        [INK_RIVER] = {{.30, .80, 1}, {.16, .52, .90}, {.10, .26, .70}},
                        [INK_BUSH] = {{.18, .60, .66}, {.13, .36, .58}, {.09, .14, .40}},
                    },
                .band = {{.86, .32, .68},
                         {.60, .26, .76},
                         {.40, .22, .76},
                         {.26, .20, .70},
                         {.16, .16, .60},
                         {.10, .11, .46},
                         {.07, .07, .34}},
                .lit = {{.80, .88, 1.08}, {.52, .55, .96}, {.32, .29, .70}},
                .haze = {.40, .26, .74},
                .under = {.80, .10, .52},
            },
            {
                // sunrise
                .ink =
                    {
                        [INK_SNOW] = {{1, .80, .66}, {1, .52, .58}, {.44, .42, .98}},
                        [INK_ROCK] = {{1, .47, .13}, {.90, .22, .30}, {.36, .17, .62}},
                        [INK_SAGE] = {{1, .70, .10}, {.92, .38, .24}, {.38, .22, .60}},
                        [INK_SCRUB] = {{.70, .52, .14}, {.45, .28, .36}, {.22, .15, .46}},
                        [INK_BALLAST] = {{1, .66, .50}, {.70, .40, .58}, {.33, .22, .56}},
                        [INK_CONCRETE] = {{1, .84, .62}, {.90, .55, .62}, {.42, .30, .74}},
                        [INK_TREE] = {{.34, .62, .24}, {.08, .40, .40}, {.10, .15, .44}},
                        [INK_STEEL] = {{1, .86, .66}, {.80, .48, .62}, {.30, .18, .52}},
                        [INK_POWDER] = {{1, .93, .82}, {1, .66, .64}, {.56, .50, 1}},
                        [INK_RIVER] = {{1, .76, .50}, {.50, .62, .96}, {.24, .30, .80}},
                        [INK_BUSH] = {{1, .62, .12}, {.72, .34, .30}, {.30, .18, .52}},
                    },
                .band = {{1, .74, .30},
                         {1, .55, .28},
                         {1, .42, .44},
                         {.96, .40, .66},
                         {.72, .40, .84},
                         {.48, .38, .90},
                         {.30, .32, .84}},
                .lit = {{1.03, .90, .80}, {.92, .64, .76}, {.52, .40, .84}},
                .haze = {1, .56, .52},
                .under = {1, .16, .40},
            },
            {
                // gold morning
                .ink =
                    {
                        [INK_SNOW] = {{1, .99, .93}, {.80, .88, 1}, {.42, .56, 1}},
                        [INK_ROCK] = {{1, .62, .22}, {.94, .36, .26}, {.46, .24, .70}},
                        [INK_SAGE] = {{1, .84, .10}, {1, .60, .08}, {.62, .32, .52}},
                        [INK_SCRUB] = {{.90, .72, .14}, {.58, .62, .20}, {.28, .30, .52}},
                        [INK_BALLAST] = {{.98, .80, .62}, {.72, .55, .70}, {.40, .30, .66}},
                        [INK_CONCRETE] = {{1, .95, .80}, {.82, .76, .92}, {.48, .42, .84}},
                        [INK_TREE] = {{.40, .76, .20}, {.04, .54, .42}, {.06, .24, .50}},
                        [INK_STEEL] = {{1, .96, .86}, {.75, .70, .88}, {.34, .26, .62}},
                        [INK_POWDER] = {{1, 1, .95}, {.82, .90, 1}, {.55, .64, 1}},
                        [INK_RIVER] = {{.60, .96, 1}, {.10, .74, .94}, {.06, .44, .86}},
                        [INK_BUSH] = {{1, .76, .06}, {.90, .48, .10}, {.50, .24, .46}},
                    },
                .band = {{1, .90, .42},
                         {1, .74, .34},
                         {.98, .86, .66},
                         {.52, .90, .90},
                         {.18, .78, .95},
                         {.06, .60, .95},
                         {.06, .40, .88}},
                .lit = {{1, 1, .96}, {.84, .87, 1}, {.52, .54, .92}},
                .haze = {.72, .84, .98},
                .under = {1, .40, .16},
            },
};

V moon(void) { return norm(v3(.50f, .56f, -.42f)); }
V dawn(void) { return norm(v3(.90f, .20f, -.22f)); }
V gold(void) { return norm(v3(.86f, .30f, .38f)); }

static void ring(Sky *s, int i, float size, float amount, V c) {
  s->ring[i].size = size;
  s->ring[i].amount = amount;
  s->ring[i].c = c;
}

void hour(Frame *f, float l) {
  use_look(f, l);
  now.night = 1 - smooth(.3f, .95f, l);
  Sky *s = &f->sky;
  s->clouds = 1;
  s->stars = clamp((now.night - .35f) * 4, 0, 1);
  s->opening[0] = v3(1, .99f, .90f);
  s->opening[1] = v3(1, .90f, .46f);
  if (now.night >= .5f) {
    s->disc = v3(.93f, .95f, 1);
    ring(s, 0, .12f, .75f, v3(.62f, .66f, 1));
    ring(s, 1, .22f, .45f, v3(.45f, .45f, .95f));
    s->cloud[0] = v3(.44f, .36f, .88f);
    s->cloud[1] = v3(.32f, .26f, .80f);
    return;
  }
  int high = l > 1.5f; // the sun has left the horizon
  s->disc = v3(1, 1, .93f);
  ring(s, 0, .10f, 1, v3(1, .97f, .62f));
  ring(s, 1, .20f, 1, v3(1, .86f, .25f));
  ring(s, 2, .34f, 1, v3(1, .70f, .14f));
  ring(s, 3, .46f, 1, high ? v3(1, .86f, .46f) : v3(1, .50f, .30f));
  s->cloud[0] = high ? v3(1, .98f, .92f) : v3(1, .72f, .62f);
  s->cloud[1] = high ? v3(.80f, .90f, 1) : v3(1, .50f, .60f);
}

// ---- paint ----------------------------------------------------------------------
static V paint_steel(const Frame *f, Spot *s) { // red primer showing through
  V primer = mulv(v3(1, .30f, .20f), f->lit[s->tone]);
  return mix(f->ink[INK_STEEL][s->tone], primer, .55f);
}

static V paint_snowcap(const Frame *f, Spot *s) {
  int t = s->nl > .30f ? 0 : s->nl > -.12f ? 1 : 2;
  if (s->p.y < f->sunline && t < 2)
    t++;
  return f->ink[INK_POWDER][t];
}

static V paint_bush(const Frame *f, Spot *s) {
  V c = f->ink[INK_BUSH][s->tone];
  return rnd(s->id, 2, 1) > .6f ? mix(c, f->ink[INK_SAGE][s->tone], .8f) : c;
}

static V paint_rock(const Frame *f, Spot *s) {
  int snowy = s->n.y > .8f && s->p.z > 4100;
  return f->ink[snowy ? INK_SNOW : INK_ROCK][s->tone];
}

static V paint_lining(const Frame *f, Spot *s) {
  s->glow = 1;
  if (rnd(s->id, 5, 1) > .6f)
    return v3(.30f, .14f, .62f);
  return s->tone < 2 ? v3(.42f, .16f, .66f) : v3(.24f, .12f, .54f);
}

static V paint_dark(const Frame *f, Spot *s) { return v3(.10f, .06f, .26f); }

static V paint_rail(const Frame *f, Spot *s) { return f->ink[INK_STEEL][s->n.y > .5f ? 0 : 2]; }

static V paint_wheel(const Frame *f, Spot *s) {
  return s->tone < 2 ? v3(.62f, .64f, .92f) : v3(.34f, .32f, .68f);
}

static V paint_lamp(const Frame *f, Spot *s) { // close by, it dazzles less
  s->glow = 1;
  return mix(v3(.52f, .20f, .70f), v3(1, .80f, .16f), smooth(9, 34, s->dist));
}

static V paint_sleeper(const Frame *f, Spot *s) {
  return f->ink[INK_CONCRETE][s->tone < 1 ? 1 : s->tone];
}

static V paint_slab(const Frame *f, Spot *s) { // its sides are in shade
  V c = f->ink[INK_SNOW][s->tone];
  return s->n.y < .35f ? mix(c, f->ink[INK_POWDER][2], .6f) : c;
}

const Material paints[N_MATERIALS] = {
    [GROUND] = {.name = "ground",
                .flags = ROUND,
                .gap = -1,
                .model = {.12f, .50f, .60f},
                .paint = paint_ground},
    [TRAIN] = {.name = "train",
               .flags = NEARSIZE | RIDES | CASTS | LOCAL | STEADY | HAZENOW | NOCREASE | UNSMEARED,
               .along = {0, 0, 1},
               .across = {.45f, 1, 0},
               .nib = 13,
               .length = 16,
               .gap = .25f,
               .model = {.95f, .25f, .12f},
               .paint = paint_train},
    [CONCRETE] = {.name = "concrete", .ink = INK_CONCRETE},
    [STEEL] = {.name = "steel", .paint = paint_steel},
    [SNOWCAP] = {.name = "snowcap",
                 .flags = ROUND | LOCAL | NEARSIZE | RIDES | NOCREASE,
                 .along = {.8f, .2f, .55f},
                 .across = {-.25f, 1, .4f},
                 .nib = 20,
                 .length = 4,
                 .outline = .90f,
                 .haze = .5f,
                 .model = {.72f, .66f, .95f},
                 .paint = paint_snowcap},
    [TREE] = {.name = "tree", .ink = INK_TREE, .flags = ROUND},
    [BUSH] = {.name = "bush", .flags = ROUND, .paint = paint_bush},
    [ROCK] = {.name = "rock", .flags = ROUND | LOCAL | FACETS, .paint = paint_rock},
    [LINING] = {.name = "lining", .flags = NOCREASE | OWNLIGHT, .paint = paint_lining},
    [DARK] = {.name = "dark", .flags = NEARSIZE, .paint = paint_dark},
    [RAIL] = {.name = "rail", .flags = NOEDGE | GLEAMS, .paint = paint_rail},
    [WHEEL] = {.name = "wheel", .flags = NEARSIZE, .paint = paint_wheel},
    [LAMP] = {.name = "lamp", .flags = OWNLIGHT | STEADY | NOEDGE | NOCREASE, .paint = paint_lamp},
    [SLEEPER] = {.name = "sleeper", .paint = paint_sleeper},
    [SLAB] = {.name = "slab", .flags = NEARSIZE | RIDES, .gap = -1, .paint = paint_slab},
};
