// never.h: what C has for never.onda
#include "onda-run.h"
_Noreturn void quit(Str last);
void comes_back(int n);
Str words_of(int n);
void in_trouble(void (*tell)(int), int n);
_Noreturn void ended(int n); // what Onda exports
