// after.c: everything drawn over the strokes: travel blur, powder, lines, flares, paper grain.
#include "internal.h"
#include <string.h>

static V *pixel(int x, int y) { return &canvas.colour[(size_t)y * canvas.w + x]; }

static int8_t *cloud_layers; // of each point that shows powder; not kept while all of it is in layer 0
static int clouds_apart;     // is it kept for this picture?

float metres_ahead(size_t i) {
  int layer = 0;
  if (canvas.tri[i])
    layer = layer_of(canvas.scene, canvas.tri[i] - 1);
  else if (clouds_apart && canvas.mat[i] == POWDER)
    layer = cloud_layers[i];
  return 1 / (canvas.near[i] * lifted(-layer));
}

// ---- lines, discs, stars --------------------------------------------------------
static void to_picture(const Cam *cam, V q, float *x, float *y) { // q: relative to the camera
  *x = cam->cx + q.x * cam->f / q.z;
  *y = cam->cy - q.y * cam->f / q.z;
}

PenMarks pen_marks;
static V lamp; // of the star being drawn: x, y, and 1 / distance it is seen up to
static int pen_layer;      // in which what is being drawn lies
static float pen_own = 1;  // takes it out of canvas.near
static void take_pen_layer(int layer) {
  pen_layer = layer;
  pen_own = lifted(-layer);
}

static void note(PenMark m) {
  m.layer = pen_layer;
  m.lamp_x = lamp.x;
  m.lamp_y = lamp.y;
  m.lamp_near = lamp.z;
  pen_marks.list = grow(pen_marks.list, pen_marks.n, &pen_marks.max, 4096, sizeof m);
  pen_marks.list[pen_marks.n++] = m;
}

static void stroke(const Frame *f, V a, V b, float width, V colour, Pen pen, float solid) {
  const int W = canvas.w, H = canvas.h;
  const float unit = canvas.unit;
  const Cam cam = f->cam;
  V p = to_camera(f, a), q = to_camera(f, b);
  if (p.z < NEAR_PLANE && q.z < NEAR_PLANE)
    return;
  if (p.z < NEAR_PLANE)
    p = mix(p, q, (NEAR_PLANE - p.z) / (q.z - p.z));
  if (q.z < NEAR_PLANE)
    q = mix(q, p, (NEAR_PLANE - q.z) / (p.z - q.z));
  float x0, y0, x1, y1, near0 = 1 / p.z, near1 = 1 / q.z;
  to_picture(&cam, p, &x0, &y0);
  to_picture(&cam, q, &x1, &y1);
  float w0 = width * cam.f * near0, w1 = width * cam.f * near1;
  if (pen.most > 0) {
    w0 = fminf(w0, pen.most * unit);
    w1 = fminf(w1, pen.most * unit);
  }
  float margin = fminf(fmaxf(w0, w1) * .5f, 90 * unit) + 1.5f * unit;
  float left = fminf(x0, x1) - margin, right = fmaxf(x0, x1) + margin, top = fminf(y0, y1) - margin,
        bottom = fmaxf(y0, y1) + margin;
  if (right < 0 || bottom < 0 || left >= W || top >= H)
    return;
  int X0 = fmaxf(left, 0), X1 = fminf(right, W - 1), Y0 = fmaxf(top, 0), Y1 = fminf(bottom, H - 1);
  float dx = x1 - x0, dy = y1 - y0, l2 = dx * dx + dy * dy + 1e-6f, l = sqrtf(l2);
  const PenMark m = {.x = x0,
                      .y = y0,
                      .dx = dx,
                      .dy = dy,
                      .l2 = l2,
                      .l = l,
                      .inv = 1 / l,
                      .near0 = near0,
                      .near1 = near1,
                      .w0 = w0,
                      .w1 = w1,
                      .least = pen.min * unit,
                      .margin = margin,
                      .solid = solid,
                      .zoom = cam.f,
                      .taper = pen.taper,
                      .colour = colour};
  if (!canvas.colour) {
    note(m);
    return;
  }
  for (int y = Y0; y <= Y1; y++) {
    int from = X0, to = X1;
    if (fabsf(dy) > 1e-3f) { // only the part of the row near the line
      float middle = (y - y0) / dy * dx + x0, reach = margin * l / fabsf(dy);
      if (middle - reach > from)
        from = fminf(middle - reach, W); // which may lie too far away for an int
      if (middle + reach < to)
        to = fmaxf(middle + reach, -1);
    }
    for (int x = from; x <= to; x++) {
      float near, through;
      V c;
      float cover = line_cover(&m, x, y, unit, &near, &through, &c);
      size_t i = (size_t)y * W + x;
      if (cover > 0 && !line_hidden(near, canvas.near[i] * pen_own, through))
        canvas.colour[i] = mix(canvas.colour[i], c, cover);
    }
  }
}

static void pen_line(Frame *f, V a, V b, float width, V colour, Pen pen);
static void pen_disc(Frame *f, V p, float r, V colour, float min);
static void pen_star(Frame *f, V p, float size, V core, V glow);

// ---- what the film asks for in film.over ----------------------------------------
// It waits, or a thing in a lower layer that is drawn later would lie over one in a higher layer.
typedef struct {
  enum { A_LINE, A_DISC, A_STAR } what;
  int layer;
  V a, b, colour, glow;
  float size, min; // width, radius or size; Pen.min of a disc
  Pen pen;
  Cam cam; // the film may have changed it for this call
} Call;
static struct {
  Frame *f;     // 0: nothing waits
  Frame before; // as it was before film.over, for the powder
  Scene scene;
  int undrawn; // powder and lines of the scene wait, too
  Call *calls;
  int n, max;
} held;

static int waits(Frame *f, Call c) { // is it drawn later?
  c.layer = checked_layer(f);
  if (!held.f) {
    take_pen_layer(c.layer);
    return 0;
  }
  held.calls = grow(held.calls, held.n, &held.max, 1024, sizeof c);
  c.cam = f->cam;
  held.calls[held.n++] = c;
  return 1;
}

void draw_line(Frame *f, V a, V b, float width, V colour, Pen pen) {
  if (!waits(f, (Call){A_LINE, .a = a, .b = b, .size = width, .colour = colour, .pen = pen}))
    pen_line(f, a, b, width, colour, pen);
}
void draw_disc(Frame *f, V p, float r, V colour, float min) {
  if (!waits(f, (Call){A_DISC, .a = p, .size = r, .colour = colour, .min = min}))
    pen_disc(f, p, r, colour, min);
}
void draw_star(Frame *f, V p, float size, V core, V glow) {
  if (!waits(f, (Call){A_STAR, .a = p, .size = size, .colour = core, .glow = glow}))
    pen_star(f, p, size, core, glow);
}

static void pen_line(Frame *f, V a, V b, float width, V colour, Pen pen) {
  pen = pen_defaults(pen);
  if (pen.fade < 1 && len(sub(b, a)) > 0)
    stroke(f, a, b, width, colour, pen, 1 - pen.fade);
}

// A line the camera rushes past: many faint copies along its way across the picture.
static void draw_smeared(Frame *f, const Line *l) {
  const float unit = canvas.unit;
  V travel = mul(f->velocity, f->scene->shutter);
  float z = fmaxf(to_camera(f, l->a).z, 1.2f);
  float way = hypotf(dot(travel, f->cam.R), dot(travel, f->cam.U)) * f->cam.f / z,
        width = fmaxf(l->width * f->cam.f / z, l->pen.min * unit);
  if (l->pen.most > 0)
    width = fminf(width, l->pen.most * unit);
  int copies = (int)fminf(way / (width * .45f), 62) + 2;
  float overlap = fmaxf(1, copies * fminf(1, width / (way + .01f)));
  float solid =
      clamp(1 - powf(1 - fminf(.85f, 1.25f * width / (way + width)), 1.f / overlap), .012f, .9f);
  for (int i = 0; i < copies; i++) {
    V shift = mul(travel, (i + .5f) / copies - .5f);
    stroke(f, add(l->a, shift), add(l->b, shift), l->width, l->colour, (Pen){.min = l->pen.min, .most = l->pen.most},
           solid);
  }
}

static void lines_of(Frame *f, const Scene *s, int layer) { // MOST_LAYER + 1: of all
  int blurred = f->pass > 3 && s->shutter > 0;
  for (int i = 0; i < s->n_lines; i++) {
    const Line *l = &s->lines[i];
    if (layer <= MOST_LAYER && l->layer != layer)
      continue;
    take_pen_layer(l->layer);
    // a line along the way of travel only slides over itself
    if (blurred && l->pen.smear && fabsf(dot(norm(sub(l->b, l->a)), s->heading)) < .9f)
      draw_smeared(f, l);
    else
      pen_line(f, l->a, l->b, l->width, l->colour, l->pen);
  }
}
void draw_lines(Frame *f) { lines_of(f, f->scene, MOST_LAYER + 1); }

static void pen_disc(Frame *f, V p, float r, V colour, float min) {
  const int W = canvas.w, H = canvas.h;
  V q = to_camera(f, p);
  if (q.z < NEAR_PLANE)
    return;
  float x, y, R = fmaxf(r * f->cam.f / q.z, min * canvas.unit);
  to_picture(&f->cam, q, &x, &y);
  float left = fmaxf(0, x - R - 1), right = fminf(W - 1, x + R + 1), top = fmaxf(0, y - R - 1),
        bottom = fminf(H - 1, y + R + 1);
  if (left > right || top > bottom || (film.early && R > W))
    return;
  if (!canvas.colour) {
    note((PenMark){.x = x, .y = y, .w0 = R, .near0 = 1 / q.z, .disc = 1, .colour = colour});
    return;
  }
  for (int Y = top; Y <= bottom; Y++)
    for (int X = left; X <= right; X++) {
      float cover = disc_cover(X, Y, x, y, R);
      size_t i = (size_t)Y * W + X;
      if (cover > 0 && !disc_hidden(1 / q.z, canvas.near[i] * pen_own))
        canvas.colour[i] = mix(canvas.colour[i], colour, cover > 1 ? 1 : cover);
    }
}

static void pen_star(Frame *f, V p, float size, V core, V glow) {
  const Cam *cam = &f->cam;
  V q = to_camera(f, p);
  if (q.z < 1 || size <= 0)
    return;
  p = mad(p, norm(sub(cam->o, p)), fminf(2.2f, q.z * .03f)); // clear of the lamp it sits on
  q = to_camera(f, p);
  float x, y;
  to_picture(cam, q, &x, &y);
  if (x < 0 || y < 0 || x >= canvas.w || y >= canvas.h)
    return;
  float clear = 1 - fminf(.6f / q.z, .05f);
  if (canvas.colour) {
    if (1 / q.z < canvas.near[(size_t)y * canvas.w + (int)x] * pen_own * clear)
      return;
  } else // the chip finds out
    lamp = v3(x, y, 1 / q.z / clear);
  float r = fmaxf(.15f, q.z * .0042f) * size, arm = (.55f + q.z * .034f) * size;
  for (int k = 0; k < 2; k++) {
    V c = k ? core : glow;
    float m = k ? .6f : 1;
    pen_disc(f, p, r * m, c, k ? 1.3f : 2.0f);
    pen_line(f, mad(p, cam->R, -arm * m), mad(p, cam->R, arm * m), r * .62f * m, c,
              (Pen){.min = 1.4f, .taper = 1});
    pen_line(f, mad(p, cam->U, -arm * .62f * m), mad(p, cam->U, arm * .62f * m), r * .5f * m, c,
              (Pen){.min = 1.2f, .taper = 1});
  }
  lamp.z = 0;
}

void draw_streaks(Frame *f, Streaks s) {
  const float gap = 12; // metres of path between two bunches
  V o = f->cam.o, on_path = path_at(o.z, 0, 0);
  int here = floori(o.z / gap);
  for (int k = here - 3; k < here + 14; k++)
    for (int i = 0; i < s.count; i++) {
      float a = rnd(k, i, 200) * 6.2832f, r = s.radius * (.28f + .72f * rnd(k, i, 201));
      V bunch = path_at((k + .5f) * gap, 0, 0);
      V p = v3(bunch.x + (o.x - on_path.x) + cosf(a) * r * 1.5f,
               o.y + bunch.y - on_path.y + sinf(a) * r * .7f, (k + rnd(k, i, 202)) * gap);
      if (!f->inside) {
        if (film.ground.height && p.y < land(f, p.x, p.z) + .5f)
          continue;
        V way = path_at(p.z, 0, 0);
        if (fabsf(p.x - way.x) < s.keep_w && p.y < way.y + s.keep_h)
          continue;
      }
      draw_line(f, p, mad(p, path_dir(p.z), 16 + 26 * rnd(k, i, 203)),
                .016f + .022f * rnd(k, i, 204), s.c, (Pen){.fade = s.fade, .taper = 1});
    }
}

// ---- travel blur ----------------------------------------------------------------
static int rides_there(const Frame *f, size_t i) {
  return canvas.tri[i] && rides(&f->scene->tris[canvas.tri[i] - 1]);
}

static V blurred(int x, int y, Move m, Move own, const Move *moves) {
  const int W = canvas.w, H = canvas.h;
  size_t i = (size_t)y * W + x;
  float l = speed_of(&m), own_speed = speed_of(&own);
  int n = (int)(l / (1.6f * canvas.unit)) + 3;
  if (n > 26)
    n = 26;
  float shift = rnd(x, y, 310) - .5f, weight = 1;
  V sum = canvas.colour[i];
  for (int k = 0; k < n; k++) {
    float at = (k + .5f + shift) / n - .5f;
    int X = x + (int)(m.x * at), Y = y + (int)(m.y * at);
    if (X < 0 || Y < 0 || X >= W || Y >= H)
      continue;
    size_t o = (size_t)Y * W + X;
    if (materials[canvas.mat[o]].flags & UNSMEARED)
      continue;
    // a nearer thing reaches as far as it moves itself; the rest as far as this pixel does
    int nearer = canvas.near[o] > canvas.near[i] * 1.02f;
    float needed = fabsf(at) * l; // twice this, but halves and doubles are exact
    if (nearer ? as_fast_as(&moves[o], needed * 2) : own_speed * .5f >= needed) {
      sum = add(sum, canvas.colour[o]);
      weight += 1;
    }
  }
  return mul(sum, 1 / weight);
}

int blur_tile(void) {
  int tile = (int)(14 * canvas.unit);
  return tile < 6 ? 6 : tile;
}

typedef struct { // the fastest move in a tile and the two tiles on every side of it
  Move move;
  float speed;
} Fastest;

static Fastest fastest_near(const Move *tiles, int across, int down, int tx, int ty) {
  Fastest best = {{0, 0}, 0};
  for (int b = ty - 2; b <= ty + 2; b++)
    for (int a = tx - 2; a <= tx + 2; a++) {
      if (a < 0 || b < 0 || a >= across || b >= down)
        continue;
      Move m = tiles[b * across + a];
      float speed = speed_of(&m);
      if (speed > best.speed)
        best = (Fastest){m, speed};
    }
  return best;
}

void blur_travel(const Frame *f) {
  static V *result;
  static Move *moves, *tiles; // per pixel; and the fastest in each tile
  const int W = canvas.w, H = canvas.h;
  const Cam cam = f->cam;
  const int tile = blur_tile();
  int across = W / tile + 1, down = H / tile + 1;
  size_t n = (size_t)W * H, tiles_size = sizeof *tiles * across * down;
  if (!result) {
    result = buffer(sizeof *result * n);
    moves = buffer(sizeof *moves * n);
    tiles = buffer(tiles_size);
  }
  memset(tiles, 0, tiles_size);
  V v = f->velocity;
  v = v3(dot(v, cam.R), dot(v, cam.U), dot(v, cam.F));
  for (int y = 0; y < H; y++)
    for (int tx = 0; tx < across; tx++) {
      Move *fastest = &tiles[(y / tile) * across + tx];
      float most = speed_of(fastest);
      for (int x = tx * tile; x < (tx + 1) * tile && x < W; x++) {
        size_t i = (size_t)y * W + x;
        if (!canvas.tri[i] || rides_there(f, i)) {
          moves[i] = (Move){0, 0};
          continue;
        }
        float speed;
        float own = lifted(-layer_of(f->scene, canvas.tri[i] - 1));
        moves[i] = move_at(&cam, v, f->scene->shutter, x, y, 1 / (canvas.near[i] * own), &speed);
        if (speed > most) {
          *fastest = moves[i];
          most = speed_of(fastest);
        }
      }
    }
  memcpy(result, canvas.colour, sizeof *result * n);
  for (int ty = 0; ty < down; ty++)
    for (int tx = 0; tx < across; tx++) {
      Fastest most = fastest_near(tiles, across, down, tx, ty);
      if (most.speed < 2)
        continue;
      for (int y = ty * tile; y < (ty + 1) * tile && y < H; y++)
        for (int x = tx * tile; x < (tx + 1) * tile && x < W; x++) {
          size_t i = (size_t)y * W + x;
          if (rides_there(f, i))
            continue;
          Move own = moves[i];
          result[i] =
              blurred(x, y, speed_of(&own) > most.speed * .35f ? own : most.move, own, moves);
        }
    }
  memcpy(canvas.colour, result, sizeof *result * n);
}

// ---- powder ---------------------------------------------------------------------
// Puffs are soft balls with a rough edge. They are gathered at half size into one cloud with a
// common surface, which is then coloured in four flat tones.
int ball_of(const Frame *f, int number, Ball *b) {
  const Cam *cam = &f->cam;
  Puff *p = &f->scene->puffs[number];
  V q = to_camera(f, p->centre);
  float r = p->r, l = len(q);
  if (l < r * 1.2f) // the camera never gets inside
    r = l / 1.2f;
  if (q.z < r * .5f + .4f)
    return 0;
  *b = (Ball){
      .x = (cam->cx + q.x * cam->f / q.z) * .5f,
      .y = (cam->cy - q.y * cam->f / q.z) * .5f,
      .r = r * cam->f / q.z * .5f,
      .cos = cosf(p->turn),
      .sin = sinf(p->turn),
      .gx = (p->seed * 977u) & 4095,
      .gy = (p->seed * 1657u) & 4095,
      .z = q.z,
      .metres = r,
      .density = p->density,
      .number = number,
  };
  p->x = b->x * 2;
  p->y = b->y * 2;
  return b->r >= .4f;
}

static void add_ball(const Ball *b, int finding_front, float *front, Cloud *cloud) {
  const int hw = canvas.w / 2, hh = canvas.h / 2;
  if (finding_front && !makes_front(b))
    return;
  float reach = ball_reach(b);
  int x0 = fmaxf(0, b->x - reach), x1 = fminf(hw - 1, b->x + reach), y0 = fmaxf(0, b->y - reach),
      y1 = fminf(hh - 1, b->y + reach);
  for (int y = y0; y <= y1; y++)
    for (int x = x0; x <= x1; x++) {
      Bulge a;
      if (!bulge_at(b, x, y, &a))
        continue;
      size_t o = (size_t)y * hw + x;
      if (!finding_front)
        gather(b, &a, front[o], &cloud[o]);
      else if (a.z < front[o])
        front[o] = a.z;
    }
}

static void colour_cloud(const Frame *f, const Cloud *cloud, int layer) {
  const float lift = lifted(layer), own = lifted(-layer);
  const int W = canvas.w, H = canvas.h, hw = W / 2, hh = H / 2;
  const Tones tones = powder_tones(f);
  for (int y = 0; y < H; y++)
    for (int x = 0; x < W; x++) {
      int X, Y;
      float fx = among_points(x, hw, &X), fy = among_points(y, hh, &Y);
      size_t i = (size_t)y * W + x;
      const Cloud *a = &cloud[(size_t)Y * hw + X], *b = a + hw; // two points in each row
      float near = cloud_over(f, &tones, a, a + 1, b, b + 1, fx, fy, x, y,
                              canvas.near[i] * own, &canvas.colour[i]);
      if (near > 0) {
        canvas.near[i] = near * lift;
        if (clouds_apart)
          cloud_layers[i] = layer;
        canvas.mat[i] = POWDER;
        canvas.tri[i] = 0;
      }
    }
}

static void powder_of(const Frame *f, int layer) {
  static Cloud *cloud;
  static float *front; // distance of the frontmost puff
  const Scene *s = f->scene;
  size_t n = (size_t)(canvas.w / 2) * (canvas.h / 2);
  clouds_apart = (s->puff_layers & ~(1 << MOST_LAYER)) != 0;
  if (!(s->puff_layers >> (layer + MOST_LAYER) & 1))
    return;
  if (clouds_apart && !cloud_layers)
    cloud_layers = buffer((size_t)canvas.w * canvas.h);
  if (!cloud) {
    cloud = buffer(sizeof *cloud * n);
    front = buffer(sizeof *front * n);
  }
  memset(cloud, 0, sizeof *cloud * n);
  for (size_t i = 0; i < n; i++)
    front[i] = 1e9;
  for (int finding_front = 1; finding_front >= 0; finding_front--)
    for (int i = 0; i < s->n_puffs; i++) {
      Ball b;
      if (s->puffs[i].layer == layer && ball_of(f, i, &b))
        add_ball(&b, finding_front, front, cloud);
    }
  colour_cloud(f, cloud, layer);
}
void draw_powder(const Frame *f) {
  for (int layer = -MOST_LAYER; layer <= MOST_LAYER; layer++)
    powder_of(f, layer);
}

// ---- layer by layer -------------------------------------------------------------
void hold_over(Frame *f) {
  held.f = f;
  held.scene = *f->scene;
  held.before = *f;
  held.before.scene = &held.scene;
  held.undrawn = 1;
  held.n = 0;
}

static void draw_call(Frame *f, const Call *c) {
  const Cam now = f->cam;
  f->cam = c->cam;
  take_pen_layer(c->layer);
  if (c->what == A_LINE)
    pen_line(f, c->a, c->b, c->size, c->colour, c->pen);
  else if (c->what == A_DISC)
    pen_disc(f, c->a, c->size, c->colour, c->min);
  else
    pen_star(f, c->a, c->size, c->colour, c->glow);
  f->cam = now;
}

void draw_held(void) {
  if (!held.f)
    return;
  held.scene.lines = held.f->scene->lines; // line() in film.over may have moved the list
  held.scene.puffs = held.f->scene->puffs;
  for (int layer = -MOST_LAYER; layer <= MOST_LAYER; layer++) {
    if (held.undrawn) {
      powder_of(&held.before, layer);
      lines_of(&held.before, &held.scene, layer);
    }
    for (int i = 0; i < held.n; i++)
      if (held.calls[i].layer == layer)
        draw_call(held.f, &held.calls[i]);
  }
  held.undrawn = held.n = 0;
}
void end_over(void) {
  draw_held();
  held.f = 0;
}

// ---- whole-picture effects ------------------------------------------------------
void draw_flash(const Frame *f) {
  if (!f->flash.on)
    return;
  for (size_t i = 0; i < (size_t)canvas.w * canvas.h; i++)
    canvas.colour[i] = flash_at(f, canvas.colour[i]);
}

void draw_focus(const Frame *f) {
  if (f->focus.amount <= 0)
    return;
  for (int y = 0; y < canvas.h; y++)
    for (int x = 0; x < canvas.w; x++)
      *pixel(x, y) = focus_at(f, *pixel(x, y), x, y);
}

int flare_place(const Frame *f, float *x, float *y) {
  V at = to_camera(f, f->flare.at);
  if (f->flare.size <= 0 || at.z < NEAR_PLANE)
    return 0;
  to_picture(&f->cam, at, x, y);
  return 1;
}

void draw_flare(const Frame *f) {
  float cx, cy;
  if (!flare_place(f, &cx, &cy))
    return;
  for (int y = 0; y < canvas.h; y++)
    for (int x = 0; x < canvas.w; x++) {
      int mat = canvas.mat[(size_t)y * canvas.w + x];
      *pixel(x, y) = flare_at(f, *pixel(x, y), mat, x, y, cx, cy);
    }
}

// ---- paper ----------------------------------------------------------------------
void draw_paper(const Frame *f, uint8_t *out) {
  for (int y = 0; y < canvas.h; y++)
    for (int x = 0; x < canvas.w; x++) {
      float g = paper_at(f, x, y);
      V c = *pixel(x, y);
      *out++ = clamp(c.x * g, 0, 1) * 255 + .5f;
      *out++ = clamp(c.y * g, 0, 1) * 255 + .5f;
      *out++ = clamp(c.z * g, 0, 1) * 255 + .5f;
    }
}
