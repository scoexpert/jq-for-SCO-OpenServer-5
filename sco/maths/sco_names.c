/* The corrected mathematics under its usual names. Linked into a program before -lm, these are the functions the program
 * calls; SCO's library is not changed and gives the rest. -DNAMES_ALL: all of them (jq); without it sin, cos, tan and pow.
 * Hidden: they are the program's own and nothing else's.
 * musl's code takes the x87 to work with 64 bits of precision, as it does when a program starts. jq sets it to 53, and then
 * sin(1000) has no right figure at all: each function here sets 64 bits and puts back what it found. */
extern int signgam;	/* the system's */
static inline unsigned short wide(void)
{
	unsigned short was, now;
	__asm__ volatile ("fnstcw %0" : "=m" (was));
	now = was | 0x300;
	__asm__ volatile ("fldcw %0" : : "m" (now));
	return was;
}
#define CALL(e) { volatile double r_; unsigned short cw_ = wide(); r_ = (e); __asm__ volatile ("fldcw %0" : : "m" (cw_)); return r_; }
#pragma GCC visibility push(hidden)
#define D1(f) extern double sco_##f(double); double f(double x) CALL(sco_##f(x))
#define D2(f) extern double sco_##f(double, double); double f(double x, double y) CALL(sco_##f(x, y))
D1(sin) D1(cos) D1(tan) D2(pow)
#ifdef NAMES_ALL
D1(tgamma) D1(j0) D1(j1) D1(y0) D1(y1) D1(logb) D2(nextafter)
extern double sco_jn(int, double), sco_yn(int, double), sco_fma(double, double, double), sco_nexttoward(double, long double),
	sco_modf(double, double *), sco_lgamma_r(double, int *), sco_ldexp(double, int);
double jn(int n, double x) CALL(sco_jn(n, x))
double yn(int n, double x) CALL(sco_yn(n, x))
double fma(double x, double y, double z) CALL(sco_fma(x, y, z))
double nexttoward(double x, long double y) CALL(sco_nexttoward(x, y))
double modf(double x, double *i) CALL(sco_modf(x, i))
double lgamma(double x) CALL(sco_lgamma_r(x, &signgam))
double gamma(double x) CALL(sco_lgamma_r(x, &signgam))
double ldexp(double x, int n) CALL(sco_ldexp(x, n))
#endif
#pragma GCC visibility pop
