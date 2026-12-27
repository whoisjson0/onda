// each.h: of the odd film: own.c and sums.c define `tone`, `BASE` and `Row` before they include
// this, each its own. So one text means something else in each file.
static float hits[COUNT(BASE)];
typedef struct {
  Row row;
  float x;
} Boxed;
static float look(int k) { return tone(BASE[0]) + hits[k]; }
static float open_box(Boxed b) { return b.row.b * 10 + b.x; }
