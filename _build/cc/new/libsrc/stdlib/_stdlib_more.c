#include "stdlib.h"
#include "stdio.h"

// system("pause") and system("cls") belong to Windows; here they do nothing.
int system(const char *command) { (void)command; return 0; }
_Noreturn void abort(void) { fprintf(stderr, "Aborted\n"); exit(134); }
div_t div(int a, int b) { div_t r; r.quot = a / b; r.rem = a % b; return r; }
ldiv_t ldiv(long a, long b) { ldiv_t r; r.quot = a / b; r.rem = a % b; return r; }
