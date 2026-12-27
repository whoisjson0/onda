// looks.c: the colours of each time of the story, the sun, and how surfaces are painted.
#include "story.h"

const Look looks[N_LOOKS] = {
    [AUTUMN] = {.ink = {[INK_GRASS] = {{1, .85f, .50f}, {.92f, .66f, .54f}, {.46f, .34f, .74f}},
                        [INK_PATCH] = {{.95f, .72f, .60f}, {.76f, .52f, .68f}, {.38f, .28f, .68f}},
                        [INK_EARTH] = {{.76f, .44f, .46f}, {.52f, .28f, .50f}, {.29f, .17f, .48f}},
                        [INK_ROCK] = {{.96f, .76f, .80f}, {.72f, .58f, .86f}, {.48f, .44f, .82f}},
                        [INK_SNOW] = {{1, .93f, .86f}, {.86f, .78f, .96f}, {.58f, .58f, .92f}},
                        [INK_BARK] = {{.90f, .64f, .62f}, {.56f, .36f, .62f}, {.25f, .17f, .48f}},
                        [INK_LEAF] = {{1, .80f, .14f}, {.90f, .60f, .18f}, {.14f, .38f, .50f}},
                        [INK_LEAF2] = {{1, .90f, .38f}, {.82f, .68f, .20f}, {.24f, .30f, .58f}},
                        [INK_SPROUT] = {{.70f, .96f, .12f}, {.36f, .80f, .20f}, {.08f, .50f, .42f}},
                        [INK_POWDER] = {{1, .90f, .70f}, {.94f, .72f, .64f}, {.62f, .48f, .80f}},
                        SQUIRREL_LOW_SUN},
                .band = {{1, .89f, .60f},
                         {1, .79f, .57f},
                         {.98f, .67f, .62f},
                         {.85f, .59f, .76f},
                         {.63f, .51f, .85f},
                         {.45f, .43f, .85f},
                         {.33f, .35f, .78f}},
                .sun = {1, .99f, .92f},
                .haze = {.80f, .70f, .92f},
                .under = {.98f, .32f, .46f}},
    [DUSK] = {.ink = {[INK_GRASS] = {{.80f, .50f, .62f}, {.56f, .36f, .66f}, {.30f, .23f, .60f}},
                      [INK_PATCH] = {{.66f, .40f, .64f}, {.46f, .30f, .62f}, {.25f, .19f, .54f}},
                      [INK_EARTH] = {{.52f, .28f, .50f}, {.36f, .19f, .46f}, {.19f, .11f, .38f}},
                      [INK_ROCK] = {{.70f, .48f, .78f}, {.52f, .40f, .78f}, {.36f, .31f, .70f}},
                      [INK_SNOW] = {{.92f, .74f, .88f}, {.70f, .60f, .92f}, {.46f, .43f, .84f}},
                      [INK_BARK] = {{.52f, .34f, .56f}, {.36f, .23f, .52f}, {.17f, .11f, .40f}},
                      [INK_LEAF] = {{.92f, .60f, .24f}, {.56f, .38f, .42f}, {.10f, .25f, .46f}},
                      [INK_LEAF2] = {{.94f, .70f, .34f}, {.50f, .42f, .44f}, {.17f, .20f, .50f}},
                      [INK_SPROUT] = {{.70f, .96f, .12f}, {.36f, .80f, .20f}, {.08f, .50f, .42f}},
                      [INK_POWDER] = {{.96f, .68f, .66f}, {.70f, .48f, .74f}, {.40f, .30f, .70f}},
                      SQUIRREL_LOW_SUN},
              .band = {{1, .66f, .40f},
                       {1, .50f, .44f},
                       {.92f, .40f, .58f},
                       {.66f, .34f, .70f},
                       {.44f, .30f, .72f},
                       {.29f, .25f, .66f},
                       {.20f, .19f, .56f}},
              .sun = {1, .90f, .62f},
              .haze = {.56f, .40f, .76f},
              .under = {.90f, .22f, .50f}},
    [NIGHT] = {.ink = {[INK_GRASS] = {{.56f, .56f, .92f}, {.38f, .36f, .80f}, {.21f, .20f, .60f}},
                       [INK_PATCH] = {{.46f, .44f, .84f}, {.32f, .29f, .72f}, {.18f, .16f, .54f}},
                       [INK_EARTH] = {{.40f, .30f, .66f}, {.27f, .19f, .54f}, {.14f, .10f, .40f}},
                       [INK_ROCK] = {{.62f, .64f, .98f}, {.42f, .42f, .88f}, {.27f, .27f, .70f}},
                       [INK_SNOW] = {{.82f, .88f, 1}, {.52f, .57f, .97f}, {.27f, .28f, .76f}},
                       [INK_BARK] = {{.46f, .38f, .82f}, {.27f, .20f, .58f}, {.13f, .10f, .38f}},
                       [INK_LEAF] = {{.40f, .40f, .80f}, {.26f, .24f, .62f}, {.13f, .12f, .44f}},
                       [INK_LEAF2] = {{.46f, .44f, .84f}, {.30f, .28f, .66f}, {.15f, .14f, .48f}},
                       [INK_SPROUT] = {{.5f, .8f, .5f}, {.3f, .6f, .5f}, {.1f, .3f, .4f}},
                       [INK_POWDER] = {{.82f, .88f, 1}, {.52f, .60f, 1}, {.30f, .31f, .80f}},
                       SQUIRREL_WINTER_NIGHT},
               .band = {{.62f, .42f, .82f},
                        {.46f, .32f, .79f},
                        {.33f, .26f, .73f},
                        {.23f, .21f, .65f},
                        {.16f, .17f, .55f},
                        {.11f, .12f, .44f},
                        {.08f, .08f, .34f}},
               .sun = {.97f, .97f, 1},
               .haze = {.38f, .34f, .80f},
               .under = {.66f, .20f, .62f}},
    [SPRING] = {.ink = {[INK_GRASS] = {{.99f, .85f, .69f}, {.85f, .66f, .68f}, {.52f, .44f, .74f}},
                        [INK_PATCH] = {{.82f, .58f, .56f}, {.60f, .40f, .56f}, {.36f, .27f, .55f}},
                        [INK_EARTH] = {{.68f, .43f, .45f}, {.49f, .30f, .47f}, {.29f, .19f, .45f}},
                        [INK_ROCK] = {{.97f, .87f, .91f}, {.76f, .76f, .95f}, {.56f, .58f, .90f}},
                        [INK_SNOW] = {{1, .97f, .94f}, {.83f, .88f, 1}, {.57f, .63f, .96f}},
                        [INK_BARK] = {{.82f, .62f, .64f}, {.54f, .39f, .62f}, {.28f, .21f, .50f}},
                        [INK_LEAF] = {{.92f, .74f, .50f}, {.72f, .56f, .52f}, {.40f, .32f, .56f}},
                        [INK_LEAF2] = {{.96f, .66f, .62f}, {.76f, .48f, .60f}, {.42f, .28f, .58f}},
                        [INK_SPROUT] = {{.74f, 1, .10f}, {.42f, .88f, .14f}, {.04f, .58f, .40f}},
                        [INK_POWDER] = {{1, .95f, .90f}, {.90f, .82f, .90f}, {.66f, .64f, .90f}},
                        [INK_TEAL] = {{.56f, .92f, .62f}, {.24f, .72f, .60f}, {.08f, .42f, .54f}},
                        [INK_MINT] = {{.84f, .98f, .62f}, {.54f, .86f, .56f}, {.20f, .52f, .56f}},
                        [INK_GOLD] = {{.98f, .94f, .46f}, {.76f, .82f, .36f}, {.32f, .48f, .50f}},
                        [INK_PINK] = {{1, .82f, .82f}, {.96f, .60f, .72f}, {.56f, .34f, .66f}},
                        [INK_VIOLET] = {{.94f, .84f, .96f}, {.74f, .62f, .92f}, {.42f, .36f, .74f}},
                        [INK_GREEN] = {{.74f, 1, .10f}, {.42f, .88f, .14f}, {.04f, .58f, .40f}},
                        SQUIRREL_DAY},
                .band = {{1, .82f, .70f},
                         {1, .75f, .72f},
                         {.99f, .81f, .80f},
                         {.86f, .89f, .92f},
                         {.68f, .89f, .95f},
                         {.50f, .80f, .94f},
                         {.36f, .68f, .91f}},
                .sun = {1, 1, .95f},
                .haze = {.80f, .82f, .97f},
                .under = {1, .42f, .46f}},
    [YEAR_SPRING] =
        {.ink = {[INK_GRASS] = {{.80f, .90f, .42f}, {.46f, .74f, .48f}, {.20f, .42f, .58f}},
                 [INK_PATCH] = {{.96f, .84f, .60f}, {.74f, .66f, .60f}, {.38f, .38f, .66f}},
                 [INK_EARTH] = {{.68f, .43f, .45f}, {.49f, .30f, .47f}, {.29f, .19f, .45f}},
                 [INK_ROCK] = {{.96f, .88f, .92f}, {.74f, .76f, .95f}, {.54f, .57f, .90f}},
                 [INK_SNOW] = {{1, .98f, .95f}, {.83f, .89f, 1}, {.57f, .64f, .96f}},
                 [INK_BARK] = {{.82f, .62f, .64f}, {.54f, .39f, .62f}, {.28f, .21f, .50f}},
                 [INK_LEAF] = {{.86f, .92f, .34f}, {.52f, .76f, .32f}, {.14f, .44f, .50f}},
                 [INK_LEAF2] = {{.94f, .92f, .50f}, {.64f, .78f, .38f}, {.20f, .40f, .54f}},
                 [INK_SPROUT] = {{.74f, 1, .10f}, {.42f, .88f, .14f}, {.04f, .58f, .40f}},
                 [INK_POWDER] = {{1, .98f, .94f}, {.86f, .92f, .98f}, {.62f, .70f, .95f}},
                 [INK_TEAL] = {{.56f, .92f, .62f}, {.24f, .72f, .60f}, {.08f, .42f, .54f}},
                 [INK_MINT] = {{.84f, .98f, .62f}, {.54f, .86f, .56f}, {.20f, .52f, .56f}},
                 [INK_GOLD] = {{.98f, .94f, .46f}, {.76f, .82f, .36f}, {.32f, .48f, .50f}},
                 [INK_PINK] = {{1, .82f, .82f}, {.96f, .60f, .72f}, {.56f, .34f, .66f}},
                 [INK_VIOLET] = {{.94f, .84f, .96f}, {.74f, .62f, .92f}, {.42f, .36f, .74f}},
                 [INK_GREEN] = {{.74f, .96f, .30f}, {.38f, .80f, .32f}, {.10f, .46f, .46f}},
                 SQUIRREL_DAY},
         .band = {{1, .90f, .74f},
                  {1, .84f, .76f},
                  {.92f, .90f, .88f},
                  {.74f, .92f, .95f},
                  {.54f, .84f, .95f},
                  {.36f, .72f, .93f},
                  {.24f, .58f, .89f}},
         .sun = {1, 1, .95f},
         .haze = {.76f, .86f, .98f},
         .under = {1, .46f, .44f}},
    [YEAR_SUMMER] =
        {.ink = {[INK_GRASS] = {{.72f, .84f, .30f}, {.34f, .66f, .42f}, {.10f, .36f, .52f}},
                 [INK_PATCH] = {{.94f, .80f, .42f}, {.66f, .62f, .46f}, {.28f, .34f, .58f}},
                 [INK_EARTH] = {{.70f, .44f, .44f}, {.50f, .30f, .46f}, {.28f, .18f, .46f}},
                 [INK_ROCK] = {{.98f, .88f, .86f}, {.72f, .74f, .94f}, {.50f, .55f, .90f}},
                 [INK_SNOW] = {{1, .99f, .94f}, {.80f, .89f, 1}, {.52f, .62f, .97f}},
                 [INK_BARK] = {{.88f, .64f, .60f}, {.56f, .38f, .60f}, {.27f, .19f, .50f}},
                 [INK_LEAF] = {{.62f, .82f, .20f}, {.22f, .62f, .32f}, {.06f, .32f, .48f}},
                 [INK_LEAF2] = {{.74f, .86f, .28f}, {.32f, .66f, .36f}, {.10f, .30f, .52f}},
                 [INK_SPROUT] = {{.70f, .96f, .12f}, {.36f, .80f, .20f}, {.08f, .50f, .42f}},
                 [INK_POWDER] = {{1, 1, .94f}, {.84f, .93f, .98f}, {.58f, .68f, .96f}},
                 [INK_TEAL] = {{.26f, .78f, .62f}, {.06f, .54f, .56f}, {.05f, .28f, .50f}},
                 [INK_MINT] = {{.62f, .92f, .58f}, {.28f, .74f, .56f}, {.08f, .42f, .56f}},
                 [INK_GOLD] = {{.90f, .88f, .28f}, {.58f, .70f, .26f}, {.20f, .38f, .48f}},
                 [INK_PINK] = {{.88f, .78f, .46f}, {.62f, .62f, .44f}, {.30f, .34f, .56f}},
                 [INK_VIOLET] = {{.50f, .74f, .72f}, {.28f, .50f, .70f}, {.16f, .26f, .58f}},
                 [INK_GREEN] = {{.50f, .82f, .20f}, {.16f, .62f, .30f}, {.05f, .34f, .46f}},
                 SQUIRREL_DAY},
         .band = {{1, .92f, .66f},
                  {.96f, .90f, .74f},
                  {.76f, .92f, .90f},
                  {.50f, .86f, .94f},
                  {.28f, .74f, .93f},
                  {.15f, .60f, .91f},
                  {.10f, .46f, .86f}},
         .sun = {1, 1, .92f},
         .haze = {.66f, .84f, .98f},
         .under = {1, .44f, .30f}},
    [YEAR_AUTUMN] =
        {.ink = {[INK_GRASS] = {{1, .85f, .48f}, {.90f, .64f, .50f}, {.44f, .33f, .72f}},
                 [INK_PATCH] = {{.96f, .72f, .54f}, {.76f, .50f, .62f}, {.38f, .28f, .66f}},
                 [INK_EARTH] = {{.76f, .44f, .46f}, {.52f, .28f, .50f}, {.29f, .17f, .48f}},
                 [INK_ROCK] = {{.98f, .80f, .80f}, {.74f, .62f, .88f}, {.50f, .47f, .85f}},
                 [INK_SNOW] = {{1, .95f, .88f}, {.87f, .81f, .97f}, {.59f, .60f, .93f}},
                 [INK_BARK] = {{.90f, .64f, .62f}, {.56f, .36f, .62f}, {.25f, .17f, .48f}},
                 [INK_LEAF] = {{1, .80f, .14f}, {.90f, .60f, .18f}, {.14f, .38f, .50f}},
                 [INK_LEAF2] = {{1, .90f, .38f}, {.82f, .68f, .20f}, {.24f, .30f, .58f}},
                 [INK_SPROUT] = {{.70f, .96f, .12f}, {.36f, .80f, .20f}, {.08f, .50f, .42f}},
                 [INK_POWDER] = {{1, .94f, .80f}, {.94f, .80f, .80f}, {.64f, .54f, .86f}},
                 [INK_TEAL] = {{.98f, .82f, .28f}, {.76f, .62f, .28f}, {.30f, .32f, .56f}},
                 [INK_MINT] = {{1, .92f, .46f}, {.92f, .74f, .32f}, {.44f, .38f, .58f}},
                 [INK_GOLD] = {{1, .84f, .16f}, {.94f, .64f, .20f}, {.46f, .30f, .54f}},
                 [INK_PINK] = {{.98f, .60f, .56f}, {.86f, .36f, .52f}, {.44f, .18f, .52f}},
                 [INK_VIOLET] = {{.84f, .52f, .70f}, {.62f, .32f, .66f}, {.34f, .18f, .56f}},
                 [INK_GREEN] = {{.80f, .82f, .32f}, {.48f, .62f, .36f}, {.16f, .34f, .52f}},
                 SQUIRREL_DAY},
         .band = {{1, .89f, .60f},
                  {1, .80f, .60f},
                  {.97f, .74f, .72f},
                  {.80f, .74f, .88f},
                  {.60f, .68f, .92f},
                  {.44f, .58f, .91f},
                  {.33f, .47f, .86f}},
         .sun = {1, .99f, .92f},
         .haze = {.82f, .76f, .94f},
         .under = {.98f, .32f, .46f}},
    [YEAR_WINTER] =
        {.ink = {[INK_GRASS] = {{.94f, .95f, 1}, {.70f, .78f, .99f}, {.44f, .50f, .90f}},
                 [INK_PATCH] = {{.86f, .88f, 1}, {.62f, .69f, .96f}, {.38f, .43f, .84f}},
                 [INK_EARTH] = {{.62f, .48f, .66f}, {.44f, .32f, .58f}, {.26f, .19f, .48f}},
                 [INK_ROCK] = {{.92f, .88f, 1}, {.70f, .72f, .97f}, {.50f, .54f, .92f}},
                 [INK_SNOW] = {{1, .98f, .97f}, {.80f, .87f, 1}, {.54f, .61f, .96f}},
                 [INK_BARK] = {{.70f, .60f, .80f}, {.46f, .37f, .68f}, {.24f, .19f, .50f}},
                 [INK_LEAF] = {{.90f, .88f, .99f}, {.66f, .64f, .92f}, {.36f, .36f, .74f}},
                 [INK_LEAF2] = {{.98f, .92f, .98f}, {.74f, .70f, .94f}, {.42f, .40f, .78f}},
                 [INK_SPROUT] = {{.70f, .96f, .12f}, {.36f, .80f, .20f}, {.08f, .50f, .42f}},
                 [INK_POWDER] = {{1, .98f, .97f}, {.84f, .90f, 1}, {.60f, .66f, .97f}},
                 [INK_TEAL] = {{.78f, .90f, .98f}, {.50f, .68f, .92f}, {.28f, .40f, .76f}},
                 [INK_MINT] = {{.90f, .96f, .99f}, {.64f, .78f, .96f}, {.36f, .48f, .82f}},
                 [INK_GOLD] = {{.98f, .94f, .96f}, {.76f, .74f, .94f}, {.44f, .43f, .78f}},
                 [INK_PINK] = {{.98f, .88f, .96f}, {.78f, .66f, .92f}, {.46f, .37f, .76f}},
                 [INK_VIOLET] = {{.86f, .82f, .99f}, {.60f, .57f, .92f}, {.34f, .31f, .74f}},
                 [INK_GREEN] = {{.84f, .92f, .98f}, {.56f, .70f, .93f}, {.31f, .42f, .78f}},
                 SQUIRREL_DAY},
         .band = {{1, .88f, .80f},
                  {.98f, .84f, .86f},
                  {.90f, .86f, .95f},
                  {.76f, .85f, .97f},
                  {.60f, .78f, .96f},
                  {.46f, .68f, .94f},
                  {.36f, .57f, .90f}},
         .sun = {1, 1, .97f},
         .haze = {.82f, .84f, .99f},
         .under = {.80f, .36f, .66f}},
    [WONDER] = {.ink = {[INK_GRASS] = {{.96f, .84f, .46f}, {.60f, .68f, .52f}, {.24f, .34f, .60f}},
                        [INK_PATCH] = {{.98f, .70f, .62f}, {.74f, .50f, .66f}, {.36f, .28f, .64f}},
                        [INK_EARTH] = {{.76f, .44f, .46f}, {.52f, .28f, .50f}, {.29f, .17f, .48f}},
                        [INK_ROCK] = {{1, .80f, .82f}, {.78f, .64f, .92f}, {.54f, .52f, .90f}},
                        [INK_SNOW] = {{1, .93f, .86f}, {.90f, .82f, .98f}, {.62f, .62f, .95f}},
                        [INK_BARK] = {{.96f, .66f, .56f}, {.60f, .36f, .60f}, {.27f, .17f, .50f}},
                        [INK_LEAF] = {{.96f, .90f, .32f}, {.46f, .74f, .38f}, {.07f, .38f, .50f}},
                        [INK_LEAF2] = {{1, .84f, .40f}, {.66f, .74f, .34f}, {.12f, .33f, .56f}},
                        [INK_SPROUT] = {{.70f, .96f, .12f}, {.36f, .80f, .20f}, {.08f, .50f, .42f}},
                        [INK_POWDER] = {{1, .95f, .86f}, {1, .80f, .80f}, {.72f, .64f, .95f}},
                        [INK_TEAL] = {{.46f, .86f, .70f}, {.10f, .60f, .64f}, {.07f, .32f, .56f}},
                        [INK_MINT] = {{.84f, .98f, .72f}, {.46f, .84f, .72f}, {.20f, .50f, .68f}},
                        [INK_GOLD] = {{1, .90f, .38f}, {.97f, .70f, .34f}, {.56f, .36f, .60f}},
                        [INK_PINK] = {{1, .74f, .70f}, {.97f, .50f, .66f}, {.54f, .26f, .62f}},
                        [INK_VIOLET] = {{.92f, .70f, .94f}, {.64f, .46f, .90f}, {.36f, .25f, .70f}},
                        [INK_GREEN] = {{.80f, .92f, .36f}, {.28f, .70f, .44f}, {.07f, .38f, .52f}},
                        SQUIRREL_LOW_SUN},
                .band = {{1, .90f, .54f},
                         {1, .78f, .54f},
                         {1, .66f, .62f},
                         {.93f, .62f, .76f},
                         {.72f, .62f, .92f},
                         {.54f, .63f, .95f},
                         {.42f, .60f, .93f}},
                .sun = {1, 1, .94f},
                .haze = {.88f, .76f, .96f},
                .under = {1, .36f, .40f}},
};

V sun_at(float hour) {
  const float noon = .55f; // its height at midday, radians: it never stands high here
  float a = (hour - 6) / 12 * 3.14159f;
  return v3(-cosf(a), sinf(a) * sinf(noon), sinf(a) * cosf(noon));
}

static V vivid(V c, float l) { // half way between two looks colours go grey: push them back out
  float k = 1 + 1.1f * l * (1 - l), grey = .3f * c.x + .59f * c.y + .11f * c.z;
  return v3(clamp(grey + (c.x - grey) * k, .04f, 1), clamp(grey + (c.y - grey) * k, .03f, 1),
            clamp(grey + (c.z - grey) * k, .05f, 1));
}

void mood(Frame *f, int a, int b, float k) {
  use_look(f, a); // sets everything that has a default
  const Look *p = &looks[a], *q = &looks[b];
  k = clamp(k, 0, 1);
  for (int i = 0; i < ONDA_INKS; i++)
    for (int t = 0; t < 3; t++)
      f->ink[i][t] = vivid(mix(p->ink[i][t], q->ink[i][t], k), k);
  for (int i = 0; i < 7; i++)
    f->sky.band[i] = vivid(mix(p->band[i], q->band[i], k), k);
  f->sky.disc = mix(p->sun, q->sun, k);
  f->haze = mix(p->haze, q->haze, k);
  f->under = mix(p->under, q->under, k);
  for (int t = 0; t < 3; t++) // what he digs up is the same ground
    f->ink[SQ_EARTH][t] = f->ink[INK_EARTH][t];
  copy_land_inks(f);
}

// Close to him the world behind should step back: more haze, sooner, than the whole film has.
V film_light(const Frame *f, const Spot *s, V c) {
  if (now.close <= 0 || s->glow)
    return c;
  float k = smooth(now.close * .12f, now.close, s->dist) * .55f;
  return mix(c, f->haze, (int)(k * 6 + .5f) / 6.f);
}

// ---- paint ----------------------------------------------------------------------
static V paint_loose_leaf(const Frame *f, Spot *s) {
  int row = rnd(s->id, 1, 720) > .5f ? INK_LEAF : INK_LEAF2;
  return f->ink[row][s->tone == 2 ? 1 : s->tone];
}

// Blades are too thin for the shadow map, so some of them simply stand in the shade of others.
static V paint_blade(const Frame *f, Spot *s) {
  float luck = rnd(s->id, 1, 721);
  int t = luck > .86f ? 2 : luck > .52f ? 1 : 0;
  V c = f->ink[rnd(s->id, 2, 721) > .80f ? INK_PATCH : INK_GRASS][t];
  return t ? c : mix(c, v3(1, .97f, .80f), .4f * rnd(s->id, 3, 721));
}

// In winter there is a warm light in the hollow: brightest at its mouth, deep amber at the back.
static V paint_hollow(const Frame *f, Spot *s) {
  const V dark = v3(.17f, .10f, .36f);
  if (now.glow <= 0)
    return dark;
  s->glow = 1;
  V c;
  if (s->id >= 100) { // the dry leaves of his bed
    float luck = rnd(s->id, 1, 722);
    int t = s->local.y > .55f ? 0 : s->local.y > .2f ? 1 : 2;
    static const V gold[3] = {{1, .82f, .30f}, {.95f, .58f, .20f}, {.66f, .30f, .20f}},
                   rust[3] = {{.98f, .66f, .26f}, {.84f, .42f, .20f}, {.54f, .22f, .24f}};
    c = luck > .45f ? gold[t] : rust[t];
  } else {
    float in = s->local.z + .05f * s->jn; // 0 at the mouth, 1 at the back
    c = in < .14f   ? v3(1, .70f, .28f)
        : in < .30f ? v3(.93f, .49f, .20f)
        : in < .50f ? v3(.72f, .30f, .20f)
        : in < .74f ? v3(.48f, .17f, .25f)
                    : v3(.31f, .11f, .27f);
  }
  return mix(dark, c, now.glow);
}

// Snow on boughs; on the sill of his hole it catches the light from inside.
static V paint_snow(const Frame *f, Spot *s) {
  V c = f->ink[INK_SNOW][s->tone];
  if (now.glow > 0 && s->id >= SILL)
    c = s->nl > -.2f || s->n.y > .5f ? v3(1, .84f, .66f) : v3(.90f, .56f, .52f);
  return c;
}

static V paint_print(const Frame *f, Spot *s) {
  s->plain = 1;
  return f->ink[INK_SNOW][2];
}

// Mist lies like bare paper. Only the long shadows of the crowns fall on it.
static V paint_mist(const Frame *f, Spot *s) {
  float thin = noise(s->p.x / 90, s->p.z / 34, 723) + .3f * s->jn;
  return s->shadow ? mix(f->ink[INK_POWDER][1], f->ink[INK_POWDER][2], .45f)
                   : mix(f->ink[INK_POWDER][0], f->ink[INK_POWDER][1], thin > .64f ? .55f : 0);
}

static V paint_bird(const Frame *f, Spot *s) {
  return f->ink[INK_POWDER][s->id & 1 ? 0 : 2]; // odd: seen from above
}

// He is the one hot colour of the film. Far away he may have a light of his own to stay it.
static V paint_him(const Frame *f, Spot *s) {
  if (dot(now.his_light, now.his_light) > 0) {
    s->nl = dot(s->n, now.his_light);
    s->shadow = 0;
    s->tone = s->nl > .36f ? 0 : s->nl > .06f ? 1 : 2;
  }
  return squirrel_paint(f, s);
}

static V paint_sprout(const Frame *f, Spot *s) { // light shines through it
  int t = s->shadow || s->nl < -.35f ? 2 : s->nl < .16f ? 1 : 0;
  V c = f->ink[INK_SPROUT][t];
  if (fabsf(s->local.x) < .10f) // the vein
    c = mix(c, v3(1, 1, .70f), .55f);
  return c;
}

static V paint_crown(const Frame *f, Spot *s) {
  float nl = dot(norm(s->local), f->sun) + s->jn * .24f;
  int ink = s->id >> 8, t = nl > .26f ? 0 : nl > -.12f ? 1 : 2;
  if (s->id & 128) // the core under the leaves
    t = 2;
  else if (s->shadow && t < 2)
    t++;
  return f->ink[ink][t];
}

// The sun stands low and mounds are flat, so they too are judged against level ground.
static V paint_earth(const Frame *f, Spot *s) {
  float level = fmaxf(f->sun.y, .02f);
  int t = s->shadow || s->nl < level * .25f ? 2 : s->nl < level * .8f ? 1 : 0;
  if (s->id < 200) // crumbs are too small for a shadow of their own
    t = s->shadow || s->nl < 0;
  return f->ink[INK_EARTH][t];
}

#define squirrel_paint paint_him // in his materials

const Material materials_of_film[N_MATERIALS] = {
    [GROUND] = {"ground", .flags = ROUND, .nib = 13, .length = 3, .gap = -1, .paint = paint_ground,
                .model = {.2f, .5f, .5f}},
    // on dark bark a pale gap between strokes looks like a scratch, so they are faint there
    [BARK] = {"bark", .flags = ROUND | LOCAL, .along = {0, 1, 0}, .across = {1, 0, 0}, .nib = 11,
              .length = 8, .gap = .25f, .paint = paint_bark},
    [OAK_LEAF] = {"oak leaf", .flags = ROUND | NOCREASE, .paint = paint_oak_leaf},
    [LOOSE_LEAF] = {"loose leaf", .flags = NEARSIZE | LOCAL | NOCREASE, .paint = paint_loose_leaf},
    [EARTH] = {"earth", .flags = ROUND, .paint = paint_earth},
    [STONE] = {"stone", INK_ROCK, ROUND | LOCAL | FACETS},
    [SNOW] = {"snow", .flags = ROUND, .paint = paint_snow},
    [HOLLOW] = {"hollow", .flags = OWNLIGHT | NOCREASE, .paint = paint_hollow},
    [STEM] = {"stem", INK_SPROUT, ROUND | LOCAL | NOCREASE},
    [SPROUT] = {"sprout", .flags = ROUND | LOCAL | NOCREASE, .along = {0, 1, 0},
                .across = {1, 0, 0}, .paint = paint_sprout},
    [CROWN] = {"crown", .flags = ROUND | NOCREASE, .paint = paint_crown},
    [WOOD] = {"wood", INK_BARK, ROUND},
    [BLADE] = {"blade", .flags = ROUND | NOCREASE, .gap = -1, .outline = .92f,
               .paint = paint_blade},
    [PRINT] = {"print", .flags = ROUND | NOCREASE | NOEDGE, .gap = -1, .paint = paint_print},
    [MIST] = {"mist", .flags = ROUND | NOCREASE | NOEDGE, .along = {.985f, 0, -.17f},
              .across = {.17f, 0, .985f}, .nib = 14, .length = 9, .gap = -1, .paint = paint_mist},
    [BIRD] = {"bird", .flags = NEARSIZE | LOCAL | NOCREASE | NOEDGE, .gap = -1,
              .paint = paint_bird},
    SQUIRREL_MATERIALS,
};
