// good.c: for tests/bridge.sh: nothing here is drawn. It is C, though a text without its macros, or
// with them put in twice, may not look like it.
#pragma mark - don't stop here
#include "onda.h"
#include <errno.h>
#include <math.h>
#include <simd/simd.h>
#include <stdatomic.h>
#include <stdio.h>
#include <sys/stat.h>

static int sum(int a, int b) { return a + b; }
#define sum(x) sum(x, 1)
static int n = 3;
#define n (n + 1)
int good_macros(void) { return sum(n); }
#undef sum
int good_undef(void) { return sum(1, 2); }

#undef __weak // cc's own on a Mac
int __weak = 1;
#define __strong strong_one
int __strong = 2;

#pragma pack(push, 1)
typedef struct { char a; int b; } Packed;
#pragma pack(pop)
_Static_assert(sizeof(Packed) == 5, "packed");
_Pragma("pack(push, 2)") typedef struct { char a; int b; } Halves; _Pragma("pack(pop)")
_Static_assert(sizeof(Halves) == 6, "in halves");

#pragma GCC diagnostic push
#pragma GCC diagnostic error "-Wunused-variable"
#pragma GCC diagnostic pop
#pragma clang assume_nonnull begin
int *good_pointer(int *a) { return a; }
#pragma clang assume_nonnull end
#pragma clang attribute push(__attribute__((annotate("good"))), apply_to = function)
int good_loop(int most) {
  int all = 0;
#pragma clang loop unroll(full)
  for (int i = 0; i < 8; i++)
    all += i * most;
  return all ?: ({ int k = 2; k; });
}
#pragma clang attribute pop
#define OLD bad_name
int bad_name(void) { return 1; }
#pragma GCC poison bad_name
int good_poison(void) { return OLD(); }

#if __has_include(<Block.h>) && __has_feature(blocks)
static int with(int (^block)(int)) { return block(2); }
int good_block(void) { return with(^(int x) { return x + 1; }); }
#endif
_Atomic int good_atomic;
simd_float3 good_vector(simd_float3 a) { return simd_normalize(a); }
int good_file(const char *path) {
  struct stat s;
  errno = 0;
  return stat(path, &s) ? errno : (int)s.st_mtime + atomic_fetch_add(&good_atomic, 1);
}
#line 40 "good.h"
const char *good_text = "a\
#define b" "\"" u8"é", good_sign = '"', *good_name = __FILE__;
int good_asm(void) { __asm__("nop" : : : "memory"); return __LINE__; }
