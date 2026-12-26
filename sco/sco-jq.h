/* read before each of jq's files. builtin.c and others ask for a bare _XOPEN_SOURCE, for which SCO's
 * headers hide timegm, gmtime_r, isinf and most of C99's mathematics, all of which are there. Read first, in SCO's
 * default environment, the headers show them. */
#ifndef SCO_JQ_H
#define SCO_JQ_H
/* configure finds that __thread compiles, but nothing on OpenServer sets thread-local storage up */
#undef HAVE___THREAD
/* SCO's strptime() does not read "20261225" with "%Y%m%d", nor %F, %s, %z or %Z: jq's own (util.c, from NetBSD) does */
#undef HAVE_STRPTIME
#ifndef __ASSEMBLER__
#include <sys/types.h>
#include <sys/time.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <math.h>
#include <time.h>
#include <sys/utsname.h>
#include <sys/console.h>
extern int ioctl(int, int, ...);

/* The x87 starts with 64 bits of precision. jq's conversion between numbers and text (jv_dtoa.c, David Gay's) needs
 * the 53 of a double: without this 0.1+0.2, which is 0.30000000000000004, was printed as 0.3. */
static inline void sco_double_precision(void)
{
	unsigned short cw;
	__asm__ __volatile__ ("fnstcw %0" : "=m" (cw));
	cw = (cw & ~0x300) | 0x200;
	__asm__ __volatile__ ("fldcw %0" : : "m" (cw));
}

/* The console of 5.0.5 does not go back to its own colours for ESC [ 0 m or ESC [ 39 m: numbers were dark blue on black,
 * and the shell stayed green afterwards. There jq prints plainly unless it is given -C. */
static inline int sco_console_keeps_colour(int fd)
{
	struct utsname u;
	return ioctl(fd, CONS_CURRENT, 0) >= 0 && uname(&u) >= 0 && strcmp(u.version, "5.0.5") == 0;
}

/* four functions of glibc's that SCO's mathematics library lacks, so that jq has the filters it has on Linux */
static inline double exp10(double x) { return pow(10.0, x); }
static inline double significand(double x)
{
	int e;
	return x == 0 || x - x != 0 ? x : 2 * frexp(x, &e);
}
static inline double drem(double x, double y) { return remainder(x, y); }
static inline double lgamma_r(double x, int *sign) { double r = lgamma(x); *sign = signgam; return r; }
#define HAVE_EXP10 1
#define HAVE_SIGNIFICAND 1
#define HAVE_DREM 1
#define HAVE_LGAMMA_R 1
#endif
#endif
