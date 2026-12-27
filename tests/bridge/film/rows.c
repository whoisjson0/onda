// rows.c: of the odd film: tables of small structs whose values are written with names. onda
// repeats such a table in a text of its own and needs all that is named there, even what no
// function uses.
#include "odd.h"

enum { OAK = 3, FIR, SIZE = 2 }; // sums.c and two.c know no SIZE; more.c has another
typedef enum { ASH = 7, ELM } Tree;
static const double half_of = .5; // too fine for the chip, but not for a value in a table
static const int lengths[] = {4, 5, 6};

static const struct { uint8_t kind; short size; char n; } rows[] = {{OAK, 20, 1}, {FIR, 9, 2}};
static const struct { uint8_t kind; float x; } placed[] = {
  [SIZE] = {ELM, 1.5f}, [0] = {ASH, half_of}};
static const struct { uint8_t count, bytes; int cast; } counted[] = {
  {COUNT(lengths), sizeof lengths, (Tree)8},
  {sizeof(Tree), COUNT(rows), (int)(ELM * 1.5f)},
};
static const struct { enum { IVY = 5, YEW } kind; uint8_t next; } inner[] = {
  {YEW, IVY}, {IVY, YEW}};
static const struct { uint8_t a[SIZE]; V at; } deep[SIZE] = {
  {{SIZE, FIR}, {OAK, 2, 3}}, {{1, 2}, .at = {.z = ASH}}};
static const struct { uint8_t rows, SIZE; } by_row[] = {{.rows = 1, .SIZE = 2}, {.SIZE = SIZE}};
// small numbers only in a struct inside, and only by the name of a type
struct Two { uint8_t r, g, b; };
static const struct { struct Two c, d; } outer[] = {{{1, 2, 3}, {4, 5, 6}}, {{7, 8, 9}, {1, 3, 5}}};
typedef uint8_t Byte;
static const struct { Byte r, g, b; } bytes[] = {{11, 12, 13}, {14, 15, 16}, {17, 18, 19}};
static struct { enum { FEW = 2, MANY } much; uint8_t next; } tall, more[SIZE];
static struct { int low, high; } wide;
#define wide wide.high // the copy of this file must not take its address by this name

// Only C works these out: Metal gets the finished table, so here a double may be compared.
enum { LESS = .29 * 100 < 29 };
static const struct { uint8_t r, g, b; } worked_out[] = {{LESS, .29 * 100 < 29}, {2, 3, !LESS}};
enum { LESS_F = .29f * 100 < 29, MORE_F = .57f * 100 > 57 };
static const int by_float[] = {[LESS_F ? 0 : 1] = 5, [2] = .07f * 100 > 7};

void begin_rows(void) {
  tall.much = MANY;
  more[1].next = FEW;
  wide = 77;
}

int rows_by_name(int question, int i) {
  static const struct { uint8_t kind; int n; } here[] = {{FIR, SIZE}, {ASH, OAK}};
  i &= 1;
  switch (question) {
  case 0: return rows[i].kind + rows[i].size * 10 + rows[i].n * 1000;
  case 1: return placed[i * 2].kind + placed[i * 2].x * 100;
  case 2: return counted[i].count + counted[i].bytes * 10 + counted[i].cast * 1000 + lengths[i];
  case 3: return inner[i].kind + inner[i].next * 10;
  case 4: return deep[i].a[1] + deep[i].at.x * 10 + deep[i].at.z * 100;
  case 5: return by_row[i].rows + by_row[i].SIZE * 10;
  case 6: return tall.much + more[i].next * 10;
  case 7: return here[i].kind + here[i].n * 10;
  case 9: return outer[i].c.r + outer[i].c.b * 10 + outer[i].d.g * 100;
  case 10: return bytes[i + 1].r + bytes[i].b * 100;
  case 11: return (int)fmax(2.5, i) + (.3 < i - 1) * 10; // doubles that change nothing
  case 12: return wide;
  case 13: return worked_out[i].r + worked_out[i].g * 10 + worked_out[i].b * 100;
  case 14: return LESS_F + MORE_F * 10 + by_float[i] * 100 + by_float[2] * 1000;
  case 8:
    if (ELM + lengths[i] > 12 || !lengths[0]) { // no cast, though a name of a type begins it
      const int one = 1;
      return one;
    }
    return 2;
  }
  return more_rows(i);
}
