// careful.h: put before every file of the engine by engine.sh. C does not define memcpy() with a null
// pointer, not even for 0 bytes; Apple's headers do not say so, and the sanitizer needs to be told.
#include <string.h>
#undef memcpy
__attribute__((nonnull)) static inline void *careful_memcpy(void *to, const void *from, size_t n) {
  return __builtin_memcpy(to, from, n);
}
#define memcpy careful_memcpy
