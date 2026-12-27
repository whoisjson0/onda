// more.c: of the odd film: a table, its enum and its type are called as in rows.c and are others.
#include "odd.h"

enum { SIZE = 3, OAK = 9 };
static const struct { short size; uint8_t kind; } rows[SIZE] = {{OAK, 1}, {SIZE, OAK}, {4, 5}};

int more_rows(int i) { return rows[i].size + rows[i].kind * 10 + SIZE * 1000; }
