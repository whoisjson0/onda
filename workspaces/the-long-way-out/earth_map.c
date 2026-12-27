// earth_map.c: coasts, islands, lakes and pale banks, from the pad to the ends of the Earth. The
// outlines stand here in degrees; draw_map() turns them into tables of distances to the shore.
#include "earth_map.h"
#include "flight.h"

typedef struct { float north, east; } Place; // degrees

// Written down by hand, from memory, as latitude and longitude; no map was copied.
// ---- outlines -------------------------------------------------------------------
static const Place north_america[] = {
    // the Atlantic side of Florida, from north to south
    {30.70f, -81.43f}, {30.40f, -81.40f}, {30.00f, -81.32f}, {29.70f, -81.23f}, {29.40f, -81.10f},
    {29.21f, -81.00f}, {29.07f, -80.910f}, {28.93f, -80.805f}, {28.80f, -80.690f},
    {28.71f, -80.606f}, {28.655f, -80.589f}, {28.608f, -80.590f}, {28.56f, -80.577f},
    {28.51f, -80.540f}, {28.475f, -80.528f}, {28.456f, -80.524f}, {28.445f, -80.538f},
    {28.425f, -80.566f}, {28.41f, -80.588f}, {28.36f, -80.602f}, {28.30f, -80.606f},
    {28.22f, -80.597f}, {28.13f, -80.576f}, {28.07f, -80.557f}, {27.98f, -80.515f},
    {27.86f, -80.448f}, {27.75f, -80.390f}, {27.64f, -80.350f}, {27.47f, -80.285f},
    {27.30f, -80.215f}, {27.17f, -80.155f}, {26.94f, -80.070f}, {26.70f, -80.032f},
    {26.40f, -80.065f}, {26.10f, -80.105f}, {25.77f, -80.130f}, {25.50f, -80.31f},
    {25.24f, -80.43f}, {25.14f, -80.75f}, {25.12f, -81.09f}, {25.35f, -81.14f}, {25.80f, -81.45f},
    {26.14f, -81.81f}, {26.45f, -82.05f}, {26.75f, -82.27f}, {27.10f, -82.46f}, {27.35f, -82.60f},
    {27.62f, -82.74f}, {28.00f, -82.83f}, {28.45f, -82.66f}, {28.90f, -82.70f}, {29.12f, -83.05f},
    {29.60f, -83.42f}, {30.07f, -84.05f}, {30.05f, -84.35f}, {29.70f, -84.90f}, {29.67f, -85.36f},
    {29.95f, -85.55f}, {30.30f, -86.20f}, {30.36f, -87.00f}, {30.23f, -87.90f}, {30.68f, -87.98f},
    {30.36f, -88.40f}, {30.35f, -89.20f}, {30.05f, -89.50f}, {29.55f, -89.55f}, {29.02f, -89.15f},
    {29.25f, -89.90f}, {29.07f, -90.60f}, {29.45f, -91.40f}, {29.58f, -92.30f}, {29.72f, -93.80f},
    {29.32f, -94.75f}, {28.60f, -95.90f}, {27.80f, -97.10f}, {26.00f, -97.15f}, {24.00f, -97.70f},
    {22.30f, -97.80f}, {20.50f, -97.00f}, {19.20f, -96.10f}, {18.20f, -94.50f}, {18.70f, -92.50f},
    {19.30f, -90.70f}, {21.00f, -90.35f}, {21.55f, -88.50f}, {21.50f, -87.00f}, {20.20f, -87.40f},
    {18.50f, -88.20f}, {16.00f, -88.70f}, {15.90f, -86.00f}, {15.90f, -84.20f}, {15.00f, -83.20f},
    {12.00f, -83.60f}, {11.00f, -83.70f}, {9.60f, -82.60f}, {9.00f, -81.00f}, {9.50f, -79.70f},
    // over to the Pacific side and back north
    {8.90f, -79.50f}, {7.30f, -80.90f}, {8.20f, -83.00f}, {9.90f, -85.50f}, {11.20f, -86.00f},
    {13.00f, -87.50f}, {14.00f, -91.50f}, {16.00f, -94.50f}, {15.80f, -96.50f}, {17.00f, -100.5f},
    {19.00f, -104.8f}, {20.50f, -105.5f}, {23.00f, -106.5f}, {27.00f, -110.f}, {31.00f, -113.5f},
    {31.50f, -114.8f}, {27.00f, -112.f}, {23.00f, -109.7f}, {25.00f, -112.2f}, {28.00f, -115.f},
    {32.50f, -117.1f}, {34.50f, -120.6f}, {37.80f, -122.5f}, {40.40f, -124.4f}, {46.00f, -124.f},
    {48.40f, -124.7f}, {50.00f, -125.5f}, {54.00f, -130.f}, {58.00f, -136.f}, {60.00f, -145.f},
    {59.00f, -152.f}, {55.00f, -162.f}, {58.50f, -158.f}, {60.00f, -165.f}, {64.50f, -166.f},
    {66.50f, -164.f}, {71.00f, -156.5f}, {70.00f, -141.f}, {69.50f, -128.f}, {68.00f, -115.f},
    {68.00f, -108.f}, {68.50f, -98.0f}, {72.00f, -95.0f}, {69.50f, -85.0f}, {66.00f, -86.0f},
    {63.00f, -91.0f}, {59.00f, -94.5f}, {57.00f, -92.0f}, {55.00f, -83.0f}, {52.00f, -80.0f},
    {53.00f, -79.0f}, {55.00f, -77.5f}, {59.00f, -78.0f}, {62.50f, -77.0f}, {62.40f, -74.0f},
    {60.00f, -69.5f}, {58.50f, -66.0f}, {60.30f, -64.8f}, {57.00f, -61.7f}, {53.50f, -56.0f},
    {51.50f, -56.5f}, {50.20f, -60.0f}, {50.30f, -66.0f}, {48.60f, -69.0f}, {47.00f, -70.8f},
    {48.80f, -65.0f}, {47.50f, -65.0f}, {46.00f, -64.5f}, {46.20f, -61.0f}, {45.30f, -61.0f},
    {44.40f, -64.0f}, {43.50f, -66.0f}, {45.00f, -66.5f}, {44.50f, -68.0f}, {43.60f, -70.3f},
    {42.00f, -70.7f}, {41.70f, -70.0f}, {41.50f, -71.2f}, {41.00f, -73.5f}, {40.50f, -74.0f},
    {39.00f, -74.8f}, {39.30f, -75.5f}, {38.00f, -75.2f}, {37.00f, -76.0f}, {36.00f, -75.7f},
    {35.23f, -75.55f}, {34.90f, -76.3f}, {34.60f, -76.6f}, {34.30f, -77.7f}, {33.85f, -78.0f},
    {33.70f, -78.9f}, {33.00f, -79.3f}, {32.55f, -80.2f}, {32.00f, -80.9f}, {31.30f, -81.3f}};
static const Place south_america[] = {
    {8.70f, -77.4f}, {8.00f, -76.8f}, {10.4f, -75.5f}, {11.2f, -74.2f}, {12.4f, -71.7f},
    {11.0f, -71.6f}, {12.1f, -70.0f}, {11.4f, -69.5f}, {10.5f, -68.0f}, {10.1f, -65.0f},
    {10.7f, -62.0f}, {8.60f, -60.5f}, {7.00f, -58.5f}, {6.00f, -57.0f}, {5.90f, -54.0f},
    {4.50f, -51.6f}, {2.00f, -50.0f}, {0.00f, -49.5f}, {-1.f, -47.0f}, {-2.5f, -44.0f},
    {-3.f, -41.0f}, {-4.f, -38.0f}, {-5.1f, -35.5f}, {-7.f, -34.8f}, {-9.5f, -35.6f},
    {-13.f, -38.5f}, {-18.f, -39.2f}, {-22.f, -41.0f}, {-23.f, -43.5f}, {-25.5f, -48.3f},
    {-28.5f, -48.7f}, {-32.f, -52.0f}, {-34.9f, -55.0f}, {-34.5f, -58.3f}, {-38.f, -57.5f},
    {-39.f, -62.0f}, {-41.f, -65.0f}, {-45.f, -66.0f}, {-48.f, -65.8f}, {-52.5f, -69.0f},
    {-55.f, -67.0f}, {-53.f, -74.0f}, {-46.f, -75.5f}, {-41.f, -74.0f}, {-37.f, -73.5f},
    {-30.f, -71.5f}, {-18.4f, -70.4f}, {-14.f, -76.2f}, {-6.f, -81.1f}, {-4.f, -81.2f},
    {-2.2f, -80.9f}, {1.f, -80.0f}, {4.f, -77.4f}, {7.f, -77.9f}};
static const Place cuba[] = {
    {21.87f, -84.95f}, {22.60f, -84.20f}, {23.00f, -83.00f}, {23.16f, -82.30f}, {23.20f, -81.20f},
    {23.02f, -80.50f}, {22.60f, -79.50f}, {22.20f, -78.40f}, {21.60f, -77.30f}, {21.20f, -76.20f},
    {21.08f, -75.65f}, {20.68f, -75.00f}, {20.25f, -74.15f}, {19.93f, -75.20f}, {19.95f, -76.50f},
    {19.85f, -77.70f}, {20.35f, -77.15f}, {20.70f, -77.90f}, {21.15f, -78.45f}, {21.60f, -78.90f},
    {21.75f, -79.90f}, {22.05f, -80.60f}, {22.05f, -81.80f}, {22.35f, -82.10f}, {22.68f, -82.40f},
    {22.50f, -83.20f}, {22.15f, -83.95f}};
static const Place hispaniola[] = {
    {19.90f, -73.20f}, {19.75f, -72.20f}, {19.90f, -71.60f}, {19.60f, -70.50f}, {19.30f, -69.30f},
    {18.95f, -68.80f}, {18.60f, -68.35f}, {18.20f, -68.70f}, {18.45f, -69.90f}, {18.20f, -70.60f},
    {17.65f, -71.50f}, {18.15f, -72.40f}, {18.10f, -73.60f}, {18.40f, -74.40f}, {18.62f, -73.80f},
    {18.55f, -72.50f}, {19.10f, -72.75f}, {19.55f, -72.80f}};
static const Place andros[] = {{25.20f, -78.02f}, {24.90f, -77.88f}, {24.30f, -77.70f},
                               {23.80f, -77.52f}, {23.78f, -77.85f}, {24.20f, -78.25f},
                               {24.70f, -78.35f}, {25.05f, -78.20f}};
static const Place grand_bahama[] = {{26.68f, -78.98f}, {26.70f, -78.50f}, {26.72f, -77.95f},
                                     {26.58f, -77.90f}, {26.50f, -78.55f}, {26.55f, -78.90f}};
static const Place abaco[] = {{26.93f, -77.62f}, {26.72f, -77.20f}, {26.45f, -77.02f},
                              {26.05f, -77.18f}, {25.95f, -77.38f}, {26.30f, -77.24f},
                              {26.55f, -77.30f}, {26.75f, -77.50f}};
static const Place eleuthera[] = {{25.55f, -76.75f}, {25.30f, -76.22f}, {24.85f, -76.10f},
                                  {24.68f, -76.22f}, {25.20f, -76.32f}, {25.42f, -76.70f}};
static const Place cat_island[] = {{24.70f, -75.78f}, {24.35f, -75.40f}, {24.13f, -75.30f},
                                   {24.30f, -75.52f}, {24.60f, -75.85f}};
static const Place long_island[] = {{23.68f, -75.38f}, {23.10f, -74.95f}, {22.85f, -74.83f},
                                    {23.05f, -75.10f}, {23.60f, -75.45f}};
// Africa, Asia and Europe are one ring round the Mediterranean, open at Gibraltar: where two
// outlines met there would be a shore. What lies east of Aden is never seen, so it is rough.
static const Place old_world[] = {
    // Africa from the strait down the Atlantic and up again to the Red Sea
    {35.80f, -5.90f}, {33.60f, -7.60f}, {31.50f, -9.80f}, {29.20f, -10.2f}, {27.90f, -12.9f},
    {26.00f, -14.5f}, {23.70f, -16.0f}, {21.00f, -17.0f}, {19.00f, -16.3f}, {16.00f, -16.5f},
    {14.70f, -17.5f}, {12.40f, -16.7f}, {11.00f, -15.0f}, {9.50f, -13.5f}, {8.40f, -13.2f},
    {6.80f, -11.3f}, {4.40f, -7.60f}, {5.00f, -4.00f}, {4.80f, -2.00f}, {5.80f, 1.00f},
    {6.40f, 3.00f}, {6.20f, 4.50f}, {4.30f, 6.00f}, {4.50f, 8.80f}, {2.50f, 9.80f}, {-.70f, 8.80f},
    {-3.0f, 10.0f}, {-6.0f, 12.2f}, {-9.0f, 13.1f}, {-12.5f, 13.4f}, {-17.f, 11.8f}, {-23.f, 14.4f},
    {-28.6f, 16.4f}, {-32.f, 18.3f}, {-34.4f, 18.5f}, {-34.8f, 20.0f}, {-34.f, 25.7f},
    {-28.f, 32.5f}, {-20.f, 35.0f}, {-10.f, 40.3f}, {2.f, 46.f}, {11.f, 51.f}, {12.f, 43.f},
    {20.f, 37.f},
    // round Sinai and Arabia, and east to where the map ends
    {24.f, 35.5f}, {27.3f, 33.8f}, {29.9f, 32.5f}, {27.7f, 34.2f}, {29.5f, 35.f}, {28.f, 34.7f},
    {26.2f, 36.5f}, {24.1f, 38.f}, {21.5f, 39.1f}, {19.1f, 41.1f}, {16.9f, 42.5f}, {12.7f, 43.5f},
    {12.8f, 45.f}, {14.5f, 49.1f}, {17.f, 54.1f}, {22.5f, 59.8f}, {26.3f, 56.4f}, {24.2f, 54.f},
    {26.1f, 51.3f}, {29.4f, 48.f}, {30.f, 49.f}, {27.1f, 56.3f}, {25.3f, 60.f}, {35.f, 60.f},
    {45.f, 60.f},
    // the north, and down the Atlantic to the strait
    {68.f, 60.f}, {67.f, 41.f}, {71.f, 25.f}, {68.f, 14.5f}, {64.f, 10.f}, {61.f, 5.f}, {58.f, 7.f},
    {59.f, 10.5f}, {55.5f, 13.f}, {56.f, 16.f}, {60.5f, 17.5f}, {63.f, 19.f}, {65.5f, 25.f},
    {63.f, 21.f}, {60.5f, 21.5f}, {59.5f, 25.f}, {54.4f, 18.f}, {54.5f, 11.f}, {57.6f, 10.5f},
    {55.5f, 8.10f}, {53.5f, 7.00f}, {52.0f, 4.00f}, {50.9f, 1.60f}, {49.4f, 0.00f}, {49.7f, -1.90f},
    {48.6f, -1.50f}, {48.7f, -3.00f}, {48.4f, -4.80f}, {47.3f, -2.50f}, {46.0f, -1.20f},
    {44.5f, -1.20f}, {43.4f, -2.00f}, {43.7f, -7.90f}, {43.0f, -9.30f}, {41.0f, -8.70f},
    {38.7f, -9.50f}, {37.0f, -8.90f}, {36.0f, -5.60f},
    // the Mediterranean from Spain to Turkey, the Levant, and back along Africa
    {36.7f, -3.f}, {38.7f, 0.f}, {41.5f, 2.3f}, {43.3f, 4.5f}, {44.3f, 8.8f}, {42.f, 12.f},
    {38.f, 16.f}, {40.f, 18.4f}, {45.5f, 13.f}, {41.f, 19.5f}, {36.5f, 22.5f}, {40.f, 26.f},
    {36.5f, 28.f}, {36.5f, 36.f}, {35.6f, 35.8f}, {33.9f, 35.5f}, {32.8f, 35.f}, {31.6f, 34.5f},
    {31.1f, 33.5f}, {31.3f, 32.3f}, {31.6f, 31.f}, {31.2f, 29.8f}, {30.9f, 28.9f}, {31.4f, 27.2f},
    {31.6f, 25.1f}, {32.1f, 24.f}, {32.9f, 22.2f}, {32.1f, 20.f}, {30.7f, 20.1f}, {30.3f, 19.f},
    {31.2f, 16.6f}, {32.4f, 15.2f}, {32.9f, 13.2f}, {33.1f, 11.5f}, {37.2f, 10.f}, {36.8f, 3.f},
    {35.2f, -2.f}};
static const Place britain[] = {
    {50.1f, -5.70f}, {50.7f, -1.50f}, {51.2f, 1.40f}, {52.8f, 1.70f}, {53.5f, 0.f}, {55.f, -1.5f},
    {57.5f, -1.8f}, {58.6f, -3.1f}, {58.5f, -5.0f}, {56.5f, -5.8f}, {54.8f, -5.0f}, {53.3f, -4.5f},
    {51.7f, -5.2f}, {51.5f, -3.f}};
static const Place greenland[] = {
    {60.0f, -44.f}, {61.0f, -48.f}, {64.0f, -52.f}, {67.0f, -53.8f}, {69.5f, -51.f}, {72.0f, -55.f},
    {75.5f, -59.f}, {76.5f, -69.f}, {78.5f, -73.f}, {81.0f, -63.f}, {82.5f, -50.f}, {83.5f, -33.f},
    {81.5f, -17.f}, {78.0f, -19.f}, {74.0f, -20.f}, {70.5f, -22.f}, {68.5f, -26.f}, {66.0f, -36.f},
    {62.5f, -42.f}};
static const Place baffin[] = {{62.0f, -66.f}, {64.5f, -78.f}, {70.0f, -88.f}, {73.5f, -84.f},
                               {71.0f, -72.f}, {66.5f, -61.5f}};
static const Place newfoundland[] = {{47.6f, -59.3f}, {51.5f, -55.6f}, {49.5f, -54.f},
                                     {48.5f, -53.f}, {46.7f, -53.f}, {47.f, -55.8f}};
// Small ones: middle, half length and half width in km, and the way they lie.
typedef struct { float north, east, half, wide, bearing; } Island;
static const Island islands[] = {
    {25.05f, -77.40f, 17, 6, 90}, {25.75f, -79.27f, 4, 1.5f, 170}, {24.75f, -77.85f, 5, 4, 0},
    {24.05f, -74.50f, 10, 5, 0}, {23.62f, -75.92f, 26, 5, 125}, {22.40f, -73.95f, 30, 9, 40},
    {22.45f, -73.0f, 25, 6, 80}, {21.05f, -73.30f, 38, 16, 70}, {21.80f, -72.0f, 40, 10, 95},
    {21.65f, -82.85f, 28, 26, 0}, {18.22f, -66.45f, 88, 28, 92}, {18.12f, -77.30f, 115, 34, 100},
    {19.32f, -81.25f, 17, 5, 80}, {17.25f, -62.7f, 14, 6, 140},
    {17.08f, -61.8f, 11, 10, 0}, {16.20f, -61.5f, 26, 18, 60}, {15.42f, -61.34f, 22, 11, 170},
    {14.65f, -61.0f, 30, 13, 150}, {13.90f, -60.97f, 20, 10, 10}, {13.18f, -59.55f, 15, 11, 0},
    {13.25f, -61.2f, 14, 8, 0}, {12.12f, -61.68f, 15, 8, 30}, {10.42f, -61.25f, 40, 34, 0},
    {12.20f, -69.0f, 30, 6, 130}, {32.30f, -64.78f, 11, 2, 55}, {37.80f, -25.5f, 32, 8, 100},
    {38.60f, -28.0f, 45, 9, 115}, {28.30f, -16.6f, 38, 20, 60}, {28.2f, -14.0f, 48, 14, 30},
    {32.75f, -17.0f, 28, 11, 100}, {15.1f, -23.6f, 24, 14, 150}, {16.6f, -24.2f, 30, 12, 90},
    {53.3f, -7.9f, 175, 118, 15}, {64.9f, -18.6f, 235, 140, 85}, {-51.7f, -59.f, 120, 60, 80},
    {49.4f, -63.f, 110, 24, 110}, {24.66f, -81.45f, 32, 2, 78}, {24.80f, -80.8f, 30, 1.5f, 62},
    {25.08f, -80.45f, 24, 2, 45}, {26.72f, -80.04f, 1, 1, 0}};
// Water that lies in the land: the lagoons behind the pad's coast, lakes and rivers.
static const Place mosquito_lagoon[] = {
    {29.05f, -80.920f}, {28.92f, -80.820f}, {28.80f, -80.708f}, {28.715f, -80.630f},
    {28.655f, -80.607f}, {28.595f, -80.606f}, {28.595f, -80.648f}, {28.65f, -80.652f},
    {28.70f, -80.672f}, {28.76f, -80.725f}, {28.84f, -80.795f}, {28.94f, -80.868f}};
static const Place indian_river[] = {
    {28.815f, -80.846f}, {28.785f, -80.822f}, {28.745f, -80.796f}, {28.70f, -80.768f},
    {28.64f, -80.752f},
    {28.55f, -80.735f}, {28.45f, -80.718f}, {28.35f, -80.690f}, {28.25f, -80.668f},
    {28.15f, -80.622f}, {28.10f, -80.590f}, {28.00f, -80.545f}, {27.86f, -80.468f},
    {27.72f, -80.392f}, {27.50f, -80.310f}, {27.30f, -80.240f}, {27.18f, -80.180f},
    {27.18f, -80.205f}, {27.30f, -80.262f}, {27.50f, -80.335f}, {27.72f, -80.420f},
    {27.86f, -80.498f}, {28.00f, -80.580f}, {28.10f, -80.622f}, {28.18f, -80.655f},
    {28.27f, -80.690f}, {28.36f, -80.726f}, {28.46f, -80.764f}, {28.56f, -80.800f},
    {28.64f, -80.820f}, {28.70f, -80.846f}, {28.76f, -80.858f}};
static const Place banana_river[] = {
    {28.60f, -80.606f}, {28.56f, -80.603f}, {28.52f, -80.592f}, {28.47f, -80.588f},
    {28.42f, -80.612f}, {28.33f, -80.622f}, {28.23f, -80.612f}, {28.15f, -80.598f},
    {28.145f, -80.622f}, {28.22f, -80.650f}, {28.32f, -80.672f}, {28.42f, -80.665f},
    {28.50f, -80.650f}, {28.56f, -80.647f}, {28.60f, -80.648f}};
static const Place okeechobee[] = {{27.20f, -80.80f}, {27.02f, -80.62f}, {26.82f, -80.62f},
                                   {26.68f, -80.78f}, {26.80f, -81.02f}, {27.02f, -81.10f},
                                   {27.16f, -80.95f}};
static const Place tampa_bay[] = {{27.62f, -82.72f}, {27.95f, -82.47f}, {27.98f, -82.68f},
                                  {27.75f, -82.68f}, {27.65f, -82.60f}, {27.55f, -82.68f}};
static const Place great_lakes[] = {
    {46.7f, -92.f}, {48.8f, -88.f}, {47.9f, -85.f}, {46.5f, -84.6f}, {46.f, -80.8f},
    {44.5f, -80.2f},
    {43.1f, -82.4f}, {42.7f, -79.f}, {43.6f, -76.3f}, {44.1f, -76.5f}, {43.4f, -79.6f},
    {41.6f, -83.2f}, {44.f, -83.4f}, {45.6f, -84.8f}, {41.7f, -87.f}, {45.f, -87.4f},
    {46.4f, -87.4f}};
static const Place black_sea[] = {
    {41.2f, 29.1f}, {42.5f, 27.5f}, {43.4f, 28.5f}, {45.2f, 29.7f}, {46.5f, 30.8f}, {46.1f, 33.3f},
    {45.3f, 32.5f}, {44.5f, 33.5f}, {45.f, 35.4f}, {45.1f, 36.6f}, {44.7f, 37.7f}, {43.5f, 39.8f},
    {42.2f, 41.6f}, {41.f, 39.7f}, {41.3f, 36.4f}, {42.f, 35.1f}, {41.8f, 32.6f}, {41.2f, 31.3f}};
static const Island lakes[] = {
    {29.28f, -81.60f, 10, 6, 165}, {28.62f, -81.62f, 8, 6, 120}, {28.82f, -81.80f, 9, 4, 60},
    {28.90f, -81.92f, 9, 4, 120}, {29.00f, -81.76f, 6, 5, 0}, {28.75f, -81.06f, 5, 3, 0},
    {28.73f, -81.23f, 8, 2, 140}, {28.84f, -81.28f, 7, 3, 80}, {28.34f, -80.83f, 4, 2.4f, 10},
    {28.25f, -80.80f, 4, 1.2f, 170}, {28.15f, -80.74f, 4, 1.6f, 170}, {28.20f, -81.39f, 8, 4, 150},
    {28.30f, -81.28f, 4, 4, 0}, {27.92f, -81.27f, 10, 6, 150}, {28.02f, -81.42f, 6, 3.6f, 140},
    {27.80f, -81.22f, 5, 4, 0}, {27.47f, -81.35f, 6, 5, 90}, {28.03f, -81.85f, 3, 2, 0},
    {28.10f, -81.68f, 3, 2.4f, 0}, {27.90f, -81.55f, 3.5f, 2.2f, 90}, {28.55f, -81.30f, 2, 1.6f, 0},
    {27.33f, -81.08f, 3, 1, 160}};
// The river that runs north behind the coast, and others.
typedef struct { float north, east, north_to, east_to, wide; } River; // wide: half of it, km
static const River rivers[] = {
    {29.36f, -81.64f, 29.65f, -81.62f, .8f}, {29.65f, -81.62f, 29.90f, -81.63f, 1.5f},
    {29.90f, -81.63f, 30.25f, -81.67f, 2.2f}, {30.25f, -81.67f, 30.40f, -81.55f, 1.2f},
    {30.40f, -81.55f, 30.40f, -81.38f, .8f}, {28.86f, -81.36f, 29.20f, -81.56f, .6f},
    {28.36f, -80.85f, 28.72f, -81.02f, .45f}, {27.05f, -80.62f, 27.18f, -80.22f, .5f},
    {26.75f, -82.0f, 26.95f, -82.15f, 4}, {26.55f, -81.95f, 26.72f, -81.75f, 1.2f},
    {39.4f, -76.2f, 37.1f, -76.2f, 12}, {35.9f, -76.f, 35.1f, -76.4f, 14}};
// Banks of sand under shallow water, pale by day.
static const Place little_bank[] = {
    {27.35f, -79.15f}, {27.62f, -78.65f}, {27.55f, -78.10f}, {27.32f, -77.45f}, {26.95f, -77.02f},
    {26.50f, -76.96f}, {26.32f, -77.20f}, {26.52f, -77.62f}, {26.52f, -78.40f}, {26.50f, -78.98f},
    {26.85f, -79.12f}};
static const Place great_bank[] = {
    {25.95f, -79.22f}, {25.72f, -78.65f}, {25.42f, -78.20f}, {25.20f, -77.95f}, {24.75f, -77.72f},
    {24.10f, -77.50f}, {23.55f, -77.30f}, {23.30f, -77.02f}, {23.40f, -76.75f}, {23.85f, -76.75f},
    {24.40f, -77.00f}, {24.90f, -77.30f}, {25.15f, -77.05f}, {25.42f, -76.85f}, {25.35f, -76.55f},
    {24.85f, -76.42f}, {24.25f, -76.28f}, {23.65f, -75.68f}, {23.25f, -75.20f}, {22.72f, -75.05f},
    {22.18f, -75.75f}, {22.05f, -76.60f}, {22.32f, -77.55f}, {22.72f, -78.45f}, {23.05f, -79.25f},
    {23.70f, -79.55f}, {24.45f, -79.22f}, {25.10f, -79.15f}, {25.60f, -79.32f}};
static const Place cay_sal[] = {{23.98f, -80.40f}, {23.95f, -79.90f}, {23.62f, -79.75f},
                                {23.60f, -80.20f}, {23.78f, -80.45f}};
static const Place florida_bay[] = {{25.25f, -80.42f}, {24.98f, -80.55f}, {24.72f, -80.98f},
                                    {24.62f, -81.60f}, {24.50f, -82.00f}, {24.72f, -82.10f},
                                    {24.95f, -81.55f}, {25.12f, -81.10f}, {25.20f, -80.70f}};
static const Place batabano[] = {{22.62f, -82.30f}, {22.20f, -81.90f}, {21.75f, -82.30f},
                                 {21.60f, -83.00f}, {21.85f, -83.75f}, {22.40f, -83.20f}};
static const Place crooked_bank[] = {{22.90f, -74.40f}, {22.75f, -73.85f}, {22.20f, -73.90f},
                                     {22.10f, -74.35f}, {22.50f, -74.45f}};
static const Place caicos_bank[] = {{21.92f, -72.35f}, {21.90f, -71.60f}, {21.35f, -71.50f},
                                    {21.20f, -71.85f}, {21.45f, -72.35f}};

// ---- distances ------------------------------------------------------------------
typedef struct { const Place *p; int n; } Outline;
#define OUTLINE(name) {name, COUNT(name)}
static const Outline lands[] = {
    OUTLINE(north_america), OUTLINE(south_america), OUTLINE(cuba), OUTLINE(hispaniola),
    OUTLINE(andros), OUTLINE(grand_bahama), OUTLINE(abaco), OUTLINE(eleuthera),
    OUTLINE(cat_island), OUTLINE(long_island), OUTLINE(old_world), OUTLINE(britain),
    OUTLINE(greenland), OUTLINE(baffin), OUTLINE(newfoundland)};
static const Outline waters[] = {OUTLINE(mosquito_lagoon), OUTLINE(indian_river),
                                 OUTLINE(banana_river), OUTLINE(okeechobee), OUTLINE(tampa_bay),
                                 OUTLINE(great_lakes), OUTLINE(black_sea)};
static const Outline banks[] = {OUTLINE(little_bank), OUTLINE(great_bank), OUTLINE(cay_sal),
                                OUTLINE(florida_bay), OUTLINE(batabano), OUTLINE(crooked_bank),
                                OUTLINE(caicos_bank)};

// ---- from the globe to the chart --------------------------------------------------
#define PAD_NORTH 28.6f // degrees
#define PAD_EAST -80.6f
#define HEADING 100.f   // of the flight, clockwise from north
#define RADIANS .0174533f
#define A_DEGREE 111.2e3f // metres

static Chart chart_of(float latitude, float longitude) { // degrees
  float a = PAD_NORTH * RADIANS, b = PAD_EAST * RADIANS, h = HEADING * RADIANS;
  V up = v3(cosf(a) * cosf(b), cosf(a) * sinf(b), sinf(a)), east = v3(-sinf(b), cosf(b), 0);
  V north = v3(-sinf(a) * cosf(b), -sinf(a) * sinf(b), cosf(a));
  V ahead = add(mul(north, cosf(h)), mul(east, sinf(h)));
  V right = sub(mul(east, cosf(h)), mul(north, sinf(h)));
  a = latitude * RADIANS, b = longitude * RADIANS;
  V g = v3(cosf(a) * cosf(b), cosf(a) * sinf(b), sinf(a));
  return (Chart){EARTH_RADIUS * atan2f(dot(g, ahead), dot(g, up)),
                 EARTH_RADIUS * asinf(clamp(dot(g, right), -1, 1))};
}

// ---- the tables -----------------------------------------------------------------
// Each sheet is a square with SIDE x SIDE corners; the first lies at along, aside. Where they
// overlap the finest one counts. They hold metres to the nearest shore, above 0 on land; farther
// than REACH cells they say only that it is far.
enum { SHEETS = 5, SIDE = 256, REACH = 12, FINE = 2048 }; // stored in cells / FINE
static const struct { float along, aside, cell; } sheet[SHEETS] = {
    {-51e3f, -44e3f, 400},      {-170e3f, -230e3f, 2000},   {-900e3f, -900e3f, 8000},
    {-2600e3f, -4000e3f, 32e3f}, {-20015e3f, -20015e3f, 157e3f}};
enum { LAND, BANK, TABLES };
static short table[TABLES][SHEETS][SIDE][SIDE];

// Works on one sheet at a time: what lies inside of an outline, and the squared distance to the
// nearest line, in cells.
static struct { char in[SIDE][SIDE]; float near[SIDE][SIDE]; } work;

static void draw_edge(Chart a, Chart b) { // in cells
  float dx = b.along - a.along, dy = b.aside - a.aside, l = 1 / (dx * dx + dy * dy + 1e-9f);
  int j0 = fmaxf(0, fminf(a.aside, b.aside) - REACH);
  int i0 = fmaxf(0, fminf(a.along, b.along) - REACH);
  for (int j = j0; j < SIDE && j < fmaxf(a.aside, b.aside) + REACH; j++)
    for (int i = i0; i < SIDE && i < fmaxf(a.along, b.along) + REACH; i++) {
      float x = i - a.along, y = j - a.aside, k = clamp((x * dx + y * dy) * l, 0, 1);
      x -= k * dx, y -= k * dy;
      work.near[j][i] = fminf(work.near[j][i], x * x + y * y);
    }
}

static void draw_shape(int k, const Chart *corner, int n, int fill) { // corners in metres
  enum { MOST = 300 };
  static Chart p[MOST];
  static float cut[MOST];
  for (int i = 0; i < n; i++)
    p[i] = (Chart){(corner[i].along - sheet[k].along) / sheet[k].cell,
                   (corner[i].aside - sheet[k].aside) / sheet[k].cell};
  for (int i = 0; i < n; i++)
    draw_edge(p[i], p[(i + 1) % n]);
  for (int j = 0; j < SIDE; j++) {
    int cuts = 0;
    for (int i = 0; i < n; i++) {
      Chart a = p[i], b = p[(i + 1) % n];
      if ((a.aside > j) == (b.aside > j))
        continue;
      float x = a.along + (j - a.aside) / (b.aside - a.aside) * (b.along - a.along);
      int at = cuts++;
      for (; at > 0 && cut[at - 1] > x; at--)
        cut[at] = cut[at - 1];
      cut[at] = x;
    }
    for (int c = 0; c + 1 < cuts; c += 2)
      for (int i = fmaxf(0, ceilf(cut[c])); i < SIDE && i <= cut[c + 1]; i++)
        work.in[j][i] = fill;
  }
}

static void draw_outline(int k, const Outline *o, int fill) {
  static Chart p[300];
  for (int i = 0; i < o->n; i++)
    p[i] = chart_of(o->p[i].north, o->p[i].east);
  draw_shape(k, p, o->n, fill);
}

static void draw_oval(int k, const Island *o, int fill) {
  Chart p[24];
  float c = cosf(o->bearing * RADIANS), s = sinf(o->bearing * RADIANS);
  for (int i = 0; i < COUNT(p); i++) {
    float a = i * 6.28319f / COUNT(p); // no two alike, and none a plain oval
    float r = 1000 * (1 + .20f * sinf(2 * a + 40 * o->north) + .16f * sinf(3 * a + 90 * o->east));
    float u = r * o->half * cosf(a), v = r * o->wide * sinf(a);
    p[i] = chart_of(o->north + (u * c - v * s) / A_DEGREE,
                    o->east + (u * s + v * c) / A_DEGREE / cosf(o->north * RADIANS));
  }
  draw_shape(k, p, COUNT(p), fill);
}

static void draw_river(int k, const River *o) { // it winds, but its ends are where they should be
  enum { BENDS = 12 };
  Chart a = chart_of(o->north, o->east), b = chart_of(o->north_to, o->east_to), p[2 * BENDS + 2];
  float x = b.along - a.along, y = b.aside - a.aside, l = hypotf(x, y), wide = 1000 * o->wide;
  for (int i = 0; i <= BENDS; i++) {
    float u = i / (float)BENDS, half = wide * (1 + .35f * sinf(17 * u + o->east));
    float off = fminf(3 * wide, .1f * l) * 4 * u * (1 - u) * sinf(9 * u + 40 * o->north);
    for (int side = 0; side < 2; side++) {
      float d = (off + (side ? -half : half)) / l;
      p[side ? 2 * BENDS + 1 - i : i] = (Chart){a.along + u * x - d * y, a.aside + u * y + d * x};
    }
  }
  draw_shape(k, p, COUNT(p), 0);
}

static void begin_sheet(void) {
  for (int j = 0; j < SIDE; j++)
    for (int i = 0; i < SIDE; i++) {
      work.in[j][i] = 0;
      work.near[j][i] = REACH * REACH;
    }
}

static void keep_sheet(int which, int k) {
  for (int j = 0; j < SIDE; j++)
    for (int i = 0; i < SIDE; i++)
      table[which][k][j][i] = (work.in[j][i] ? FINE : -FINE) * sqrtf(work.near[j][i]);
}

void draw_map(void) {
  static int drawn;
  if (drawn)
    return;
  drawn = 1;
  for (int k = 0; k < SHEETS; k++) {
    begin_sheet();
    for (int i = 0; i < COUNT(lands); i++)
      draw_outline(k, &lands[i], 1);
    for (int i = 0; i < COUNT(islands); i++)
      draw_oval(k, &islands[i], 1);
    for (int i = 0; i < COUNT(waters); i++)
      draw_outline(k, &waters[i], 0);
    for (int i = 0; i < COUNT(lakes); i++)
      draw_oval(k, &lakes[i], 0);
    for (int i = 0; i < COUNT(rivers); i++)
      draw_river(k, &rivers[i]);
    keep_sheet(LAND, k);
    begin_sheet();
    for (int i = 0; i < COUNT(banks); i++)
      draw_outline(k, &banks[i], 1);
    keep_sheet(BANK, k);
  }
}

// The value between four corners of a sheet, and how far inside of the sheet the place lies: 0 at
// its border, 1 a little further in.
typedef struct { float in, metres; } Reading;

static Reading read_sheet(int which, int k, Chart p) {
  float x = clamp((p.along - sheet[k].along) / sheet[k].cell, 0, SIDE - 1.01f);
  float y = clamp((p.aside - sheet[k].aside) / sheet[k].cell, 0, SIDE - 1.01f);
  float in = fminf(fminf(x, y), SIDE - 1.01f - fmaxf(x, y)) / 24;
  int i = x, j = y;
  float a = lerp(table[which][k][j][i], table[which][k][j][i + 1], x - i);
  float b = lerp(table[which][k][j + 1][i], table[which][k][j + 1][i + 1], x - i);
  return (Reading){fminf(in, 1), lerp(a, b, y - j) * sheet[k].cell / FINE};
}

// One sheet goes over into the next without a seam. k: the finest one to look at.
static float look_up(int which, int k, Chart p) {
  for (; k < SHEETS - 1; k++) {
    Reading a = read_sheet(which, k, p);
    if (a.in >= 1)
      return a.metres;
    if (a.in > 0)
      return lerp(read_sheet(which, k + 1, p).metres, a.metres, a.in);
  }
  return read_sheet(which, k, p).metres;
}

float coast_at(Chart p) { return look_up(LAND, 0, p); }
float shoal_at(Chart p) { return look_up(BANK, 1, p); } // near the pad there are none

// ---- towns ----------------------------------------------------------------------
// Those of 1977 that lie in the night while we leave. How bright: 1 to 4, or 5 where gas burns over
// an oil field; and whether a thread of small lights runs on to the next one of the list.
static const struct { float north, east; int bright, thread; } towns[] = {
    // Brazil, down the coast
    {-5.79f, -35.21f, 2, 1}, {-7.12f, -34.86f, 1, 1}, {-8.05f, -34.9f, 3, 1},
    {-9.65f, -35.72f, 1, 1}, {-10.91f, -37.07f, 1, 1}, {-12.97f, -38.48f, 3, 1},
    {-14.79f, -39.05f, 1, 0}, {-7.23f, -35.88f, 1, 0}, {-8.28f, -35.98f, 1, 0},
    {-12.27f, -38.97f, 1, 0}, {-3.73f, -38.52f, 3, 0}, {-5.09f, -42.8f, 1, 0},
    {-2.53f, -44.3f, 1, 0}, {-1.46f, -48.49f, 2, 0}, {-2.44f, -54.71f, 1, 0},
    {-3.12f, -60.02f, 2, 0}, {-15.79f, -47.88f, 2, 1}, {-16.68f, -49.25f, 2, 0},
    {-16.73f, -43.86f, 1, 0}, {-18.85f, -41.95f, 1, 0}, {-18.92f, -48.28f, 1, 0},
    {-20.32f, -40.34f, 2, 1}, {-21.75f, -41.33f, 1, 1}, {-22.9f, -43.25f, 4, 1},
    {-22.52f, -44.1f, 1, 1}, {-23.18f, -45.88f, 1, 1}, {-23.55f, -46.63f, 4, 1},
    {-22.91f, -47.06f, 2, 1}, {-21.18f, -47.81f, 1, 0}, {-23.95f, -46.33f, 2, 0},
    {-19.92f, -43.94f, 3, 1}, {-21.76f, -43.35f, 1, 0}, {-25.43f, -49.27f, 3, 1},
    {-26.3f, -48.85f, 1, 1}, {-27.6f, -48.55f, 1, 0}, {-20.44f, -54.65f, 1, 0},
    {-15.6f, -56.1f, 1, 0},
    // the south
    {-26.82f, -65.22f, 2, 0}, {-23.65f, -70.4f, 1, 0},
    // the Andes and the north
    {-17.78f, -63.18f, 1, 0}, {-17.39f, -66.16f, 1, 0}, {-16.5f, -68.15f, 2, 0},
    {-16.4f, -71.54f, 1, 0}, {-13.53f, -71.97f, 1, 0}, {-12.05f, -77.04f, 3, 0},
    {-8.11f, -79.03f, 1, 0}, {-3.75f, -73.25f, 1, 0}, {-2.19f, -79.89f, 2, 0},
    {-.18f, -78.47f, 2, 0}, {3.45f, -76.53f, 2, 0}, {4.71f, -74.07f, 3, 0}, {6.25f, -75.56f, 2, 0},
    {7.12f, -73.12f, 1, 0}, {10.65f, -71.64f, 2, 1}, {10.07f, -69.32f, 1, 1},
    {10.17f, -68.f, 2, 1}, {10.49f, -66.88f, 3, 0}, {8.35f, -62.65f, 1, 0},
    {10.66f, -61.51f, 1, 0}, {6.8f, -58.16f, 1, 0}, {5.85f, -55.2f, 1, 0}, {4.93f, -52.33f, 1, 0},
    // West Africa, along the coast
    {20.93f, -17.03f, 1, 0}, {18.08f, -15.97f, 1, 0}, {16.02f, -16.5f, 1, 1},
    {14.79f, -16.93f, 1, 1}, {14.7f, -17.45f, 3, 0}, {13.45f, -16.58f, 1, 0},
    {11.86f, -15.6f, 1, 0}, {9.54f, -13.68f, 2, 0}, {8.48f, -13.23f, 2, 0}, {6.3f, -10.8f, 1, 0},
    {12.65f, -8.f, 2, 0}, {12.37f, -1.52f, 1, 0}, {13.51f, 2.11f, 1, 0}, {7.69f, -5.03f, 1, 1},
    {5.34f, -4.03f, 3, 1}, {4.9f, -1.76f, 1, 1}, {5.56f, -.2f, 3, 1}, {6.13f, 1.22f, 1, 1},
    {6.37f, 2.43f, 1, 1}, {6.45f, 3.39f, 4, 1}, {7.38f, 3.9f, 3, 1}, {8.5f, 4.55f, 1, 0},
    {6.69f, -1.62f, 2, 0}, {6.34f, 5.62f, 1, 1}, {6.15f, 6.79f, 1, 1}, {6.44f, 7.5f, 1, 0},
    {10.52f, 7.44f, 1, 1}, {12.f, 8.52f, 2, 0}, {9.9f, 8.86f, 1, 0}, {11.83f, 13.15f, 1, 0},
    {12.11f, 15.04f, 1, 0}, {4.78f, 7.01f, 2, 0}, {4.05f, 9.7f, 2, 1}, {3.87f, 11.52f, 1, 0},
    {.39f, 9.45f, 1, 0}, {-.72f, 8.78f, 1, 0}, {4.36f, 18.56f, 1, 0}, {-4.78f, 11.86f, 1, 0},
    {-4.32f, 15.31f, 3, 1}, {-5.82f, 13.45f, 1, 0}, {-8.84f, 13.23f, 2, 0},
    {-12.35f, 13.55f, 1, 0}, {-12.78f, 15.74f, 1, 0}, {-5.9f, 22.42f, 1, 0},
    {-6.14f, 23.59f, 1, 0}, {.52f, 25.2f, 1, 0},
    // the south of Africa
    {-11.66f, 27.48f, 2, 1}, {-12.82f, 28.21f, 2, 1}, {-15.42f, 28.28f, 1, 0},
    {-17.83f, 31.05f, 2, 0}, {-20.15f, 28.58f, 1, 0}, {-22.56f, 17.08f, 1, 0},
    {-22.96f, 14.51f, 1, 0}, {-25.75f, 28.19f, 2, 1}, {-26.2f, 28.05f, 4, 0},
    {-28.74f, 24.77f, 1, 0}, {-29.12f, 26.21f, 1, 0}, {-33.96f, 25.6f, 2, 0},
    {-33.92f, 18.42f, 3, 0},
    // the east
    {.35f, 32.58f, 1, 0}, {-1.29f, 36.82f, 2, 0}, {-4.04f, 39.67f, 1, 0}, {-6.8f, 39.28f, 2, 0},
    {9.01f, 38.75f, 2, 0}, {15.32f, 38.93f, 1, 0}, {14.4f, 33.52f, 1, 1}, {15.5f, 32.56f, 2, 1},
    {17.7f, 33.98f, 1, 0}, {19.62f, 37.22f, 1, 0},
    // down the Nile, and its delta
    {24.09f, 32.9f, 1, 1}, {25.69f, 32.64f, 1, 1}, {26.16f, 32.72f, 1, 1}, {26.56f, 31.69f, 1, 1},
    {27.18f, 31.18f, 1, 1}, {28.11f, 30.75f, 1, 1}, {29.07f, 31.1f, 1, 1}, {30.04f, 31.24f, 4, 1},
    {30.79f, 31.f, 1, 1}, {31.2f, 29.92f, 3, 0}, {31.04f, 31.38f, 1, 0}, {31.26f, 32.3f, 1, 1},
    {29.97f, 32.55f, 1, 0},
    // the north coast
    {30.42f, -9.6f, 1, 0}, {31.63f, -8.f, 1, 0}, {33.57f, -7.59f, 3, 1}, {34.02f, -6.84f, 2, 0},
    {35.7f, -.64f, 2, 1}, {36.75f, 3.06f, 3, 1}, {36.37f, 6.61f, 2, 1}, {36.81f, 10.18f, 2, 1},
    {35.83f, 10.64f, 1, 1}, {34.74f, 10.76f, 1, 1}, {32.89f, 13.19f, 2, 1}, {32.38f, 15.09f, 1, 0},
    {32.12f, 20.07f, 2, 0}, {32.08f, 23.96f, 1, 0},
    // gas burning over the oil fields
    {31.7f, 6.05f, 5, 0}, {32.93f, 3.27f, 5, 0}, {28.04f, 9.55f, 5, 0}, {28.92f, 19.75f, 5, 0},
    {27.6f, 22.5f, 5, 0}, {5.5f, 5.2f, 5, 0}, {5.05f, 6.45f, 5, 0},
    // beyond
    {32.07f, 34.78f, 2, 0}, {33.89f, 35.5f, 2, 0}, {33.51f, 36.29f, 2, 0}, {21.49f, 39.19f, 2, 0},
    {24.71f, 46.68f, 2, 0}, {37.98f, 23.73f, 3, 0}, {38.42f, 27.14f, 2, 0}, {41.01f, 28.98f, 3, 0},
    {40.85f, 14.27f, 3, 0}, {41.9f, 12.5f, 3, 0}};

Town town_at(int i) {
  if (i >= COUNT(towns))
    return (Town){.bright = 0};
  return (Town){chart_of(towns[i].north, towns[i].east), towns[i].bright, towns[i].thread};
}
