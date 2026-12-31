// The few POSIX calls of the file layer (PlatFile.cpp) that MinGW does not have, written with the Windows API.  (windows.h is not included:
// the runtime has its own definitions of the Windows types in PetBase.h.)
#ifndef PLATWIN_H
#define PLATWIN_H

#include <direct.h>
#include <io.h>
#include <sys/types.h>
#include <sys/time.h>
#include <sys/utime.h>
#include <string.h>
#include <ctype.h>
#include <time.h>

#define mkdir(p, m) _mkdir(p)
#define WEXITSTATUS(r) (r)
static inline struct tm* localtime_r(const time_t* t, struct tm* out) { return localtime_s(out, t) == 0 ? out : NULL; }

static inline int utimes(const char* path, const struct timeval tv[2])
{
	struct utimbuf u;
	u.actime = tv[0].tv_sec; u.modtime = tv[1].tv_sec;
	return utime(path, &u);
}

extern "C" __declspec(dllimport) int __stdcall GetDiskFreeSpaceExA(const char*, unsigned long long*, unsigned long long*, unsigned long long*);
struct statvfs { unsigned long long f_frsize, f_blocks, f_bavail; };
static inline int statvfs(const char* path, struct statvfs* sv)
{
	unsigned long long avail = 0, total = 0, freeb = 0;
	if (!GetDiskFreeSpaceExA(path, &avail, &total, &freeb)) return -1;
	sv->f_frsize = 512; sv->f_blocks = total / 512; sv->f_bavail = avail / 512;
	return 0;
}

#define FNM_CASEFOLD 16
#define FNM_PERIOD 4
// the patterns of file names: * ? and [..] (no escapes)
static inline int fnmatch_one(const char* p, const char* s, bool fold)
{
	for (; *p; p++, s++)
	{
		if (*p == '*')
		{
			while (p[1] == '*') p++;
			if (!p[1]) return 0;
			for (const char* t = s; ; t++) { if (fnmatch_one(p + 1, t, fold) == 0) return 0; if (!*t) break; }
			return 1;
		}
		if (!*s) return 1;
		if (*p == '?') continue;
		if (*p == '[')
		{
			const char* q = p + 1;
			bool neg = (*q == '!' || *q == '^'), ok = false;
			if (neg) q++;
			for (bool first = true; *q && (*q != ']' || first); q++, first = false)
			{
				int c = fold ? tolower((unsigned char)*s) : (unsigned char)*s, lo = fold ? tolower((unsigned char)*q) : (unsigned char)*q, hi = lo;
				if (q[1] == '-' && q[2] && q[2] != ']') { hi = fold ? tolower((unsigned char)q[2]) : (unsigned char)q[2]; q += 2; }
				if (c >= lo && c <= hi) ok = true;
			}
			if (ok == neg) return 1;
			p = *q ? q : q - 1;
			continue;
		}
		int a = (unsigned char)*p, b = (unsigned char)*s;
		if (fold) { a = tolower(a); b = tolower(b); }
		if (a != b) return 1;
	}
	return *s ? 1 : 0;
}
static inline int fnmatch(const char* pat, const char* name, int flags) { return fnmatch_one(pat, name, (flags & FNM_CASEFOLD) != 0); }

#endif
