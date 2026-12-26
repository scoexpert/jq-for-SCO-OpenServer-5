/* 64-bit times for jq's builtin.c on SCO OpenServer 5, read after its other headers. time_t is a
 * 32-bit number here: a date after 19 January 2038 was given as one in 1901, and "2040-01-01T00:00:00Z"|fromdate was
 * an error. UTC is arithmetic. Local time outside the years the C library knows is taken from a year in 2010-2037
 * with the same calendar, so the machine's present daylight saving rule is what applies. */
#ifndef SCO_JQ_TIME_H
#define SCO_JQ_TIME_H
#include <limits.h>
#include <stdio.h>
#include <errno.h>

typedef long long sco_time64;

static long long sco_floordiv(long long a, long long b) { long long q = a / b; return a % b < 0 ? q - 1 : q; }
static int sco_leap(long long y) { return (y % 4 == 0 && y % 100 != 0) || y % 400 == 0; }

/* days from 1970-01-01 to the first of January of year y */
static long long sco_year_days(long long y)
{
	y--;
	return 365 * (y - 1969) + sco_floordiv(y, 4) - sco_floordiv(y, 100) + sco_floordiv(y, 400) - 477;
}

static struct tm *sco_gmtime64_r(const sco_time64 *t, struct tm *tm)
{
	static const int len[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
	long long days = sco_floordiv(*t, 86400), y;
	int secs = (int)(*t - days * 86400), d, m;
	if (days > 780000000000LL || days < -780000000000LL) { errno = EOVERFLOW; return NULL; }
	y = 1970 + sco_floordiv(days, 366);
	while (sco_year_days(y + 1) <= days) y += 1 + (days - sco_year_days(y + 1)) / 366;
	while (sco_year_days(y) > days) y--;
	if (y - 1900 > INT_MAX || y - 1900 < INT_MIN) { errno = EOVERFLOW; return NULL; }
	d = (int)(days - sco_year_days(y));
	memset(tm, 0, sizeof *tm);
	tm->tm_year = (int)(y - 1900);
	tm->tm_yday = d;
	for (m = 0; d >= len[m] + (m == 1 && sco_leap(y)); m++) d -= len[m] + (m == 1 && sco_leap(y));
	tm->tm_mon = m;
	tm->tm_mday = d + 1;
	tm->tm_hour = secs / 3600;
	tm->tm_min = secs / 60 % 60;
	tm->tm_sec = secs % 60;
	tm->tm_wday = (int)(((days + 4) % 7 + 7) % 7);
	return tm;
}

static sco_time64 sco_timegm64(struct tm *tm)
{
	static const int before[12] = { 0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334 };
	long long months = tm->tm_mon, y = 1900LL + tm->tm_year + sco_floordiv(months, 12);
	int m = (int)(months - sco_floordiv(months, 12) * 12);
	sco_time64 t = (sco_year_days(y) + before[m] + (m > 1 && sco_leap(y)) + tm->tm_mday - 1LL) * 86400
		+ tm->tm_hour * 3600LL + tm->tm_min * 60LL + tm->tm_sec;
	return sco_gmtime64_r(&t, tm) ? t : -1;
}

/* a year whose calendar is that of y and whose times fit 32 bits */
static int sco_same_year(long long y)
{
	int e;
	if (y >= 1971 && y <= 2036) return (int)y;
	for (e = 2010; e < 2037; e++)
		if (sco_leap(e) == sco_leap(y) && (sco_year_days(y) - sco_year_days(e)) % 7 == 0) break;
	return e;
}

static struct tm *sco_localtime64_r(const sco_time64 *t, struct tm *tm)
{
	struct tm g;
	long long y;
	int e;
	time_t s;
	if (!sco_gmtime64_r(t, &g)) return NULL;
	y = 1900LL + g.tm_year;
	e = sco_same_year(y);
	s = (time_t)(*t - (sco_year_days(y) - sco_year_days(e)) * 86400);
	if (!localtime_r(&s, tm)) return NULL;
	if (e != y) {
		int dst = tm->tm_isdst;
		tm->tm_year = (int)(tm->tm_year + (y - e));
		sco_timegm64(tm);	/* the day of the year, when the zone has moved it into the next or the last one */
		tm->tm_isdst = dst;
	}
	return tm;
}

static sco_time64 sco_mktime64(struct tm *tm)
{
	struct tm g = *tm;
	long long y;
	int e;
	sco_time64 t;
	time_t s;
	if (sco_timegm64(&g) == -1 && g.tm_year != 69) return -1;
	g.tm_isdst = tm->tm_isdst;
	y = 1900LL + g.tm_year;
	e = sco_same_year(y);
	g.tm_year = e - 1900;
	s = mktime(&g);
	if (s == (time_t)-1) return -1;
	t = s + (sco_year_days(y) - sco_year_days(e)) * 86400;
	sco_localtime64_r(&t, tm);
	return t;
}

/* strftime() with the conversions SCO's does wrongly (%z without its plus sign, the ISO week and its year at the turn
 * of the year) or does not know (%k %l %P) */
static size_t sco_strftime(char *buf, size_t max, const char *fmt, const struct tm *tm)
{
	size_t room = 6 * strlen(fmt) + 16, n;	/* 2 characters become 12 at most */
	char *f = malloc(room), *o = f;
	if (!f) return 0;
	while (*fmt) {
		int c = fmt[0] == '%' ? fmt[1] : 0;
		int h = tm->tm_hour, h12 = h % 12 ? h % 12 : 12;
		if (c == 'z') {
			struct tm a = *tm, b = *tm;
			long off = (long)((sco_timegm64(&a) - sco_mktime64(&b)) / 60);
			int m = (int)(off < 0 ? -off : off);
			o += sprintf(o, "%c%02d%02d", off < 0 ? '-' : '+', m / 60 % 100, m % 60);
		} else if (c == 'G' || c == 'g' || c == 'V') {
			/* the week belongs to the year its Thursday is in */
			long long y = 1900LL + tm->tm_year;
			int thu = tm->tm_yday + 3 - (tm->tm_wday + 6) % 7;
			if (thu < 0) { y--; thu += 365 + sco_leap(y); }
			else if (thu >= 365 + sco_leap(y)) { thu -= 365 + sco_leap(y); y++; }
			if (c == 'V') o += sprintf(o, "%02d", (thu / 7 + 1) % 100);
			else if (c == 'g') o += sprintf(o, "%02d", (int)((y % 100 + 100) % 100));
			else o += sprintf(o, "%d", (int)y);
		} else if (c == 'k') o += sprintf(o, "%2d", h % 100);
		else if (c == 'l') o += sprintf(o, "%2d", h12 % 100);
		else if (c == 'P') o += sprintf(o, "%s", h < 12 ? "am" : "pm");
		else {
			*o++ = *fmt++;
			if (c) *o++ = *fmt++;
			continue;
		}
		fmt += 2;
	}
	*o = 0;
	n = strftime(buf, max, f, tm);
	free(f);
	return n;
}

#define strftime sco_strftime
#define time_t sco_time64
#define gmtime_r sco_gmtime64_r
#define localtime_r sco_localtime64_r
#define timegm sco_timegm64
#define mktime sco_mktime64
#endif
