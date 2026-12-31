// The part of the Windows API of the editor that has nothing to do with windows: memory, files, time, the version, the code pages,
// the configuration files (.ini), the registry (empty), processes.  It is written over POSIX.
#include "WinShim.h"

#include <unistd.h>
#include <fcntl.h>
#include <dirent.h>
#include <errno.h>
#include <fnmatch.h>
#include <pthread.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <sys/time.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <time.h>
#include <malloc.h>
#include <map>
#include <string>
#include <vector>

extern char** environ;

int PlatMultiToWide(int page, const char* src, int srcLen, WCHAR* dst, int dstLen);
int PlatWideToMulti(int page, const WCHAR* src, int srcLen, char* dst, int dstLen);
void PlatUpper(int page, char* txt);
void PlatLower(int page, char* txt);
int PlatCompare(int page, const char* a, int na, const char* b, int nb);
int PlatCodePage();

// --- errors ---
static DWORD LastError = 0;
static void SetErr(DWORD e) { LastError = e; }
static void SetErrno() { SetErr(errno == ENOENT ? 2 : errno == ENOTDIR ? 3 : (errno == EACCES || errno == EPERM) ? 5 : errno == EEXIST ? 183 : 31); }
DWORD GetLastError() { return LastError; }
UINT SetErrorMode(UINT mode) { return 0; }

// --- paths: Windows paths to POSIX paths ---
// The backslashes become slashes and a drive letter is dropped.  Windows does not mind the case of a name, so when the name as it is does
// not exist, each part of it is looked for without the case.
static std::string PosixPath(const char* win)
{
	std::string p = win ? win : "";
	for (size_t i = 0; i < p.size(); i++) if (p[i] == '\\') p[i] = '/';
	if (p.size() >= 2 && p[1] == ':' && ((p[0] >= 'A' && p[0] <= 'Z') || (p[0] >= 'a' && p[0] <= 'z'))) p.erase(0, 2);
	return p;
}

static std::string ResolveCase(const std::string& p)
{
	struct stat st;
	if (p.empty() || stat(p.c_str(), &st) == 0 || lstat(p.c_str(), &st) == 0) return p;
	std::string out;
	size_t pos = 0;
	if (p[0] == '/') { out = "/"; pos = 1; }
	while (pos <= p.size())
	{
		size_t e = p.find('/', pos);
		if (e == std::string::npos) e = p.size();
		std::string part = p.substr(pos, e - pos);
		if (!part.empty())
		{
			std::string tryp = out + part;
			if (stat(tryp.c_str(), &st) != 0)
			{
				DIR* d = opendir(out.empty() ? "." : out.c_str());
				bool found = false;
				if (d)
				{
					struct dirent* de;
					while ((de = readdir(d)) != NULL)
					{
						if (strcasecmp(de->d_name, part.c_str()) == 0) { part = de->d_name; found = true; break; }
					}
					closedir(d);
				}
				if (!found) { out += part; if (e < p.size()) out += p.substr(e); return out; }
			}
			out += part;
			if (e < p.size()) out += '/';
		}
		else if (e < p.size()) out += '/';
		pos = e + 1;
	}
	return out;
}

std::string PetWinToPosixPath(const char* win) { return ResolveCase(PosixPath(win)); }

// --- handles ---
struct PetHandle
{
	int kind;			// 1 file, 2 mapping, 3 directory search, 4 process, 5 standard handle
	int fd;
	size_t size;
	DIR* dir;
	std::string dirpath, mask;
	pid_t pid;
	DWORD exitcode;
	bool exited;
	PetHandle() : kind(0), fd(-1), size(0), dir(NULL), pid(0), exitcode(0), exited(false) {}
};
#define BADHANDLE ((HANDLE)(intptr_t)-1)

BOOL CloseHandle(HANDLE h)
{
	PetHandle* p = (PetHandle*)h;
	if (!p || p == (PetHandle*)BADHANDLE) return FALSE;
	if (p->kind == 5) return TRUE;
	if (p->fd >= 0) close(p->fd);
	if (p->dir) closedir(p->dir);
	delete p;
	return TRUE;
}

// --- memory ---
// The memory manager of the editor (Memory.cpp) keeps the addresses in 32 bits.  So everything that the editor gets from HeapAlloc, GlobalAlloc
// and VirtualAlloc comes from the low part of the address space (below 4 GB): an arena for the blocks of the size classes, and separate low
// mappings for the large blocks.  Where the low part is not available the ordinary malloc is used.
namespace
{
const unsigned long long LowArenaBase = 0x80000000ull, LowArenaSize = 0x40000000ull;		// 2 GB .. 3 GB
char* ArenaBase = NULL; size_t ArenaUsed = 0; bool ArenaTried = false;
std::map<unsigned, std::vector<void*> > ClassFree;
unsigned long long LowCursor = 0xC0000000ull;			// 3 GB .. 4 GB for the large blocks
struct Hdr { size_t size; size_t cls; size_t pad[2]; };	// 32 bytes: the size of the block, the class (0 = mapped on its own)

void* LowMmap(size_t size)
{
	size = (size + 4095) & ~(size_t)4095;
	for (int tries = 0; tries < 40; tries++)
	{
		unsigned long long hint = LowCursor;
		if (hint + size > 0xFFFF0000ull) { LowCursor = 0x10000000ull; continue; }
		void* p = mmap((void*)(uintptr_t)hint, size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
		if (p != MAP_FAILED)
		{
			if ((uintptr_t)p + size <= 0x100000000ull) { LowCursor = (uintptr_t)p + size; return p; }
			munmap(p, size);
		}
		LowCursor += size < 0x1000000 ? 0x1000000 : size;
	}
	return NULL;
}

void* LowAlloc(size_t n, bool zero)
{
	if (!ArenaTried)
	{
		ArenaTried = true;
		void* p = mmap((void*)(uintptr_t)LowArenaBase, LowArenaSize, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
		if (p != MAP_FAILED && (uintptr_t)p + LowArenaSize <= 0x100000000ull) ArenaBase = (char*)p;
		else if (p != MAP_FAILED) munmap(p, LowArenaSize);
	}
	size_t need = n + sizeof(Hdr);
	if (!ArenaBase || need > (1u << 22))
	{
		// a large block (or no arena): its own mapping
		void* m = LowMmap(need);
		if (!m) { void* q = zero ? calloc(1, n ? n : 1) : malloc(n ? n : 1); return q; }
		Hdr* h = (Hdr*)m;
		h->size = n; h->cls = 0;
		return h + 1;
	}
	size_t cls = 64;
	while (cls < need) cls <<= 1;
	std::vector<void*>& fl = ClassFree[(unsigned)cls];
	Hdr* h;
	if (!fl.empty()) { h = (Hdr*)fl.back(); fl.pop_back(); }
	else
	{
		if (ArenaUsed + cls > LowArenaSize)
		{
			void* m = LowMmap(need);
			if (!m) return NULL;
			h = (Hdr*)m; h->size = n; h->cls = 0;
			return h + 1;
		}
		h = (Hdr*)(ArenaBase + ArenaUsed);
		ArenaUsed += cls;
	}
	h->size = n; h->cls = cls;
	if (zero) memset(h + 1, 0, n);
	return h + 1;
}

bool InLow(const void* p) { return (uintptr_t)p < 0x100000000ull && (uintptr_t)p >= 0x10000000ull; }

void LowFree(void* p)
{
	if (!p) return;
	if (!InLow(p)) { free(p); return; }
	Hdr* h = (Hdr*)p - 1;
	if (h->cls == 0) { munmap(h, (h->size + sizeof(Hdr) + 4095) & ~(size_t)4095); return; }
	ClassFree[(unsigned)h->cls].push_back(h);
}

size_t LowSize(const void* p)
{
	if (!p) return (size_t)-1;
	if (!InLow(p)) return malloc_usable_size((void*)p);
	return ((const Hdr*)p - 1)->size;
}
}

HANDLE HeapCreate(DWORD, SIZE_T, SIZE_T) { return (HANDLE)new PetHandle(); }
BOOL HeapDestroy(HANDLE h) { delete (PetHandle*)h; return TRUE; }
LPVOID HeapAlloc(HANDLE, DWORD flags, SIZE_T n) { return LowAlloc(n, (flags & 8) != 0); }
LPVOID HeapReAlloc(HANDLE, DWORD flags, LPVOID mem, SIZE_T n)
{
	if (!mem) return LowAlloc(n, (flags & 8) != 0);
	size_t old = LowSize(mem);
	void* p = LowAlloc(n, false);
	if (!p) return NULL;
	memcpy(p, mem, old < n ? old : n);
	if ((flags & 8) && n > old) memset((char*)p + old, 0, n - old);
	LowFree(mem);
	return p;
}
BOOL HeapFree(HANDLE, DWORD, LPVOID mem) { LowFree(mem); return TRUE; }
SIZE_T HeapSize(HANDLE, DWORD, LPCVOID mem) { return LowSize(mem); }

HGLOBAL GlobalAlloc(UINT flags, SIZE_T n) { return LowAlloc(n, (flags & 0x40) != 0); }	// the handle is the address
LPVOID GlobalLock(HGLOBAL h) { return h; }
BOOL GlobalUnlock(HGLOBAL) { return FALSE; }
HGLOBAL GlobalFree(HGLOBAL h) { LowFree(h); return NULL; }
SIZE_T GlobalSize(HGLOBAL h) { return h ? LowSize(h) : 0; }

// VirtualAlloc: the reserved area is mapped as it is, the commit changes nothing (the system gives the pages when they are touched)
LPVOID VirtualAlloc(LPVOID addr, SIZE_T size, DWORD type, DWORD protect)
{
	if (addr && !(type & 0x2000))
	{
		return addr;	// commit in an area that was reserved
	}
	if (!addr)
	{
		void* m = LowMmap(size);
		if (m) return m;
	}
	void* p = mmap(addr, size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
	if (p != MAP_FAILED && addr && p != addr) { munmap(p, size); return NULL; }		// the area was taken: the editor asks for the next one
	return (p == MAP_FAILED) ? NULL : p;
}
BOOL VirtualFree(LPVOID addr, SIZE_T size, DWORD type)
{
	if (type & 0x8000) { if (size) munmap(addr, size); return TRUE; }		// MEM_RELEASE: the size is not known without a table
	if ((type & 0x4000) && addr && size) madvise(addr, size, MADV_DONTNEED);
	return TRUE;
}

// --- critical sections: one lock for all (the editor has one thread that matters) ---
static pthread_mutex_t CsMutex = PTHREAD_RECURSIVE_MUTEX_INITIALIZER_NP;
void InitializeCriticalSection(LPCRITICAL_SECTION) {}
void DeleteCriticalSection(LPCRITICAL_SECTION) {}
void EnterCriticalSection(LPCRITICAL_SECTION) { pthread_mutex_lock(&CsMutex); }
void LeaveCriticalSection(LPCRITICAL_SECTION) { pthread_mutex_unlock(&CsMutex); }

// --- files ---
HANDLE CreateFile(LPCSTR name, DWORD access, DWORD share, LPSECURITY_ATTRIBUTES sec, DWORD disp, DWORD attr, HANDLE templ)
{
	std::string p = PetWinToPosixPath(name);
	int flags = ((access & 0x40000000) ? ((access & 0x80000000) ? O_RDWR : O_WRONLY) : O_RDONLY);
	switch (disp)
	{
	case 1: flags |= O_CREAT | O_EXCL; break;			// CREATE_NEW
	case 2: flags |= O_CREAT | O_TRUNC; break;			// CREATE_ALWAYS
	case 4: flags |= O_CREAT; break;					// OPEN_ALWAYS
	case 5: flags |= O_TRUNC; break;					// TRUNCATE_EXISTING
	}
	struct stat st;
	if (stat(p.c_str(), &st) == 0 && S_ISDIR(st.st_mode)) { SetErr(5); return BADHANDLE; }
	bool existed = (stat(p.c_str(), &st) == 0);
	int fd = open(p.c_str(), flags, 0666);
	if (fd < 0) { SetErrno(); return BADHANDLE; }
	PetHandle* h = new PetHandle();
	h->kind = 1; h->fd = fd;
	SetErr((existed && (disp == 2 || disp == 4)) ? 183 : 0);
	return (HANDLE)h;
}

BOOL ReadFile(HANDLE h, LPVOID buf, DWORD n, LPDWORD got, LPOVERLAPPED)
{
	PetHandle* p = (PetHandle*)h;
	if (!p || p == (PetHandle*)BADHANDLE || p->fd < 0) { SetErr(6); return FALSE; }
	ssize_t r = read(p->fd, buf, n);
	if (r < 0) { SetErrno(); if (got) *got = 0; return FALSE; }
	if (got) *got = (DWORD)r;
	return TRUE;
}
BOOL WriteFile(HANDLE h, LPCVOID buf, DWORD n, LPDWORD put, LPOVERLAPPED)
{
	PetHandle* p = (PetHandle*)h;
	if (!p || p == (PetHandle*)BADHANDLE) { SetErr(6); return FALSE; }
	int fd = p->kind == 5 ? p->fd : p->fd;
	ssize_t r = write(fd, buf, n);
	if (r < 0) { SetErrno(); if (put) *put = 0; return FALSE; }
	if (put) *put = (DWORD)r;
	return TRUE;
}
DWORD SetFilePointer(HANDLE h, LONG lo, PLONG hi, DWORD method)
{
	PetHandle* p = (PetHandle*)h;
	if (!p || p == (PetHandle*)BADHANDLE) { SetErr(6); return 0xffffffff; }
	off_t off = lo;
	if (hi) off = (off_t)(((int64_t)*hi << 32) | (uint32_t)lo);
	off_t r = lseek(p->fd, off, method == 0 ? SEEK_SET : method == 1 ? SEEK_CUR : SEEK_END);
	if (r < 0) { SetErrno(); return 0xffffffff; }
	if (hi) *hi = (LONG)(r >> 32);
	SetErr(0);
	return (DWORD)r;
}
DWORD GetFileSize(HANDLE h, LPDWORD hi)
{
	PetHandle* p = (PetHandle*)h;
	struct stat st;
	if (!p || p == (PetHandle*)BADHANDLE || fstat(p->fd, &st) != 0) { SetErr(6); return 0xffffffff; }
	if (hi) *hi = (DWORD)((uint64_t)st.st_size >> 32);
	SetErr(0);
	return (DWORD)st.st_size;
}
DWORD GetFileType(HANDLE h)
{
	PetHandle* p = (PetHandle*)h;
	if (!p || p == (PetHandle*)BADHANDLE) return 0;
	return p->kind == 5 ? 2 : 1;		// FILE_TYPE_CHAR / FILE_TYPE_DISK
}
HANDLE GetStdHandle(DWORD id)
{
	static PetHandle std[3];
	int k = (id == (DWORD)-10) ? 0 : (id == (DWORD)-11) ? 1 : 2;
	std[k].kind = 5; std[k].fd = k;
	return (HANDLE)&std[k];
}

static void UnixToFileTime(time_t t, long nsec, FILETIME* ft)
{
	uint64_t v = ((uint64_t)t + 11644473600ULL) * 10000000ULL + (uint64_t)(nsec / 100);
	ft->dwLowDateTime = (DWORD)v; ft->dwHighDateTime = (DWORD)(v >> 32);
}
static bool FileTimeToUnix(const FILETIME* ft, struct timespec* ts)
{
	uint64_t v = ((uint64_t)ft->dwHighDateTime << 32) | ft->dwLowDateTime;
	if (v < 116444736000000000ULL) return false;
	v -= 116444736000000000ULL;
	ts->tv_sec = (time_t)(v / 10000000ULL); ts->tv_nsec = (long)((v % 10000000ULL) * 100);
	return true;
}
BOOL GetFileTime(HANDLE h, LPFILETIME c, LPFILETIME a, LPFILETIME w)
{
	PetHandle* p = (PetHandle*)h;
	struct stat st;
	if (!p || p == (PetHandle*)BADHANDLE || fstat(p->fd, &st) != 0) return FALSE;
	if (c) UnixToFileTime(st.st_ctim.tv_sec, st.st_ctim.tv_nsec, c);
	if (a) UnixToFileTime(st.st_atim.tv_sec, st.st_atim.tv_nsec, a);
	if (w) UnixToFileTime(st.st_mtim.tv_sec, st.st_mtim.tv_nsec, w);
	return TRUE;
}
BOOL SetFileTime(HANDLE h, const FILETIME* c, const FILETIME* a, const FILETIME* w)
{
	PetHandle* p = (PetHandle*)h;
	if (!p || p == (PetHandle*)BADHANDLE) return FALSE;
	struct timespec ts[2];
	ts[0].tv_sec = 0; ts[0].tv_nsec = UTIME_OMIT; ts[1] = ts[0];
	if (a) FileTimeToUnix(a, &ts[0]);
	if (w) FileTimeToUnix(w, &ts[1]);
	return futimens(p->fd, ts) == 0;
}
BOOL FileTimeToLocalFileTime(const FILETIME* in, LPFILETIME out)
{
	struct timespec ts;
	if (!FileTimeToUnix(in, &ts)) { *out = *in; return TRUE; }
	struct tm tmv; localtime_r(&ts.tv_sec, &tmv);
	uint64_t v = ((uint64_t)in->dwHighDateTime << 32) | in->dwLowDateTime;
	v += (uint64_t)((int64_t)tmv.tm_gmtoff * 10000000LL);
	out->dwLowDateTime = (DWORD)v; out->dwHighDateTime = (DWORD)(v >> 32);
	return TRUE;
}
BOOL FileTimeToSystemTime(const FILETIME* in, LPSYSTEMTIME st)
{
	struct timespec ts;
	if (!FileTimeToUnix(in, &ts)) return FALSE;
	struct tm t; gmtime_r(&ts.tv_sec, &t);
	st->wYear = (WORD)(t.tm_year + 1900); st->wMonth = (WORD)(t.tm_mon + 1); st->wDayOfWeek = (WORD)t.tm_wday; st->wDay = (WORD)t.tm_mday;
	st->wHour = (WORD)t.tm_hour; st->wMinute = (WORD)t.tm_min; st->wSecond = (WORD)t.tm_sec; st->wMilliseconds = (WORD)(ts.tv_nsec / 1000000);
	return TRUE;
}
void GetLocalTime(LPSYSTEMTIME st)
{
	struct timespec ts; clock_gettime(CLOCK_REALTIME, &ts);
	struct tm t; localtime_r(&ts.tv_sec, &t);
	st->wYear = (WORD)(t.tm_year + 1900); st->wMonth = (WORD)(t.tm_mon + 1); st->wDayOfWeek = (WORD)t.tm_wday; st->wDay = (WORD)t.tm_mday;
	st->wHour = (WORD)t.tm_hour; st->wMinute = (WORD)t.tm_min; st->wSecond = (WORD)t.tm_sec; st->wMilliseconds = (WORD)(ts.tv_nsec / 1000000);
}

// the mapping of a file: the whole file is read into memory when it is mapped for reading, written back when it is unmapped for writing
static std::map<const void*, std::pair<size_t, int> > Views;		// address -> (size, file)
HANDLE CreateFileMapping(HANDLE file, LPSECURITY_ATTRIBUTES, DWORD protect, DWORD hi, DWORD lo, LPCSTR)
{
	PetHandle* f = (PetHandle*)file;
	if (!f || f == (PetHandle*)BADHANDLE) { SetErr(6); return NULL; }
	PetHandle* m = new PetHandle();
	m->kind = 2; m->fd = dup(f->fd);
	m->size = ((size_t)hi << 32) | lo;
	if (m->size == 0) { struct stat st; if (fstat(f->fd, &st) == 0) m->size = (size_t)st.st_size; }
	return (HANDLE)m;
}
LPVOID MapViewOfFile(HANDLE mapping, DWORD access, DWORD offhi, DWORD offlo, SIZE_T n)
{
	PetHandle* m = (PetHandle*)mapping;
	if (!m || m->kind != 2) return NULL;
	size_t len = n ? n : m->size;
	int prot = PROT_READ | ((access & 2) ? PROT_WRITE : 0);
	void* p = mmap(NULL, len, prot, (access & 2) ? MAP_SHARED : MAP_PRIVATE, m->fd, (off_t)(((uint64_t)offhi << 32) | offlo));
	if (p == MAP_FAILED) { SetErrno(); return NULL; }
	Views[p] = std::make_pair(len, 0);
	return p;
}
BOOL UnmapViewOfFile(LPCVOID addr)
{
	std::map<const void*, std::pair<size_t, int> >::iterator it = Views.find(addr);
	if (it == Views.end()) return FALSE;
	munmap((void*)addr, it->second.first);
	Views.erase(it);
	return TRUE;
}

BOOL DeleteFile(LPCSTR name) { if (unlink(PetWinToPosixPath(name).c_str()) == 0) return TRUE; SetErrno(); return FALSE; }
BOOL MoveFile(LPCSTR a, LPCSTR b) { if (rename(PetWinToPosixPath(a).c_str(), PetWinToPosixPath(b).c_str()) == 0) return TRUE; SetErrno(); return FALSE; }
BOOL CopyFile(LPCSTR a, LPCSTR b, BOOL failIfExists)
{
	std::string pa = PetWinToPosixPath(a), pb = PetWinToPosixPath(b);
	struct stat st;
	if (failIfExists && stat(pb.c_str(), &st) == 0) { SetErr(80); return FALSE; }
	int in = open(pa.c_str(), O_RDONLY);
	if (in < 0) { SetErrno(); return FALSE; }
	int out = open(pb.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0666);
	if (out < 0) { SetErrno(); close(in); return FALSE; }
	char buf[65536]; ssize_t r; bool ok = true;
	while ((r = read(in, buf, sizeof(buf))) > 0) if (write(out, buf, r) != r) { ok = false; break; }
	close(in); close(out);
	if (!ok) SetErr(31);
	return ok;
}
BOOL CreateDirectory(LPCSTR name, LPSECURITY_ATTRIBUTES) { if (mkdir(PetWinToPosixPath(name).c_str(), 0777) == 0) return TRUE; SetErrno(); return FALSE; }
BOOL RemoveDirectory(LPCSTR name) { if (rmdir(PetWinToPosixPath(name).c_str()) == 0) return TRUE; SetErrno(); return FALSE; }
DWORD GetFileAttributes(LPCSTR name)
{
	struct stat st;
	if (stat(PetWinToPosixPath(name).c_str(), &st) != 0) { SetErrno(); return 0xffffffff; }
	DWORD a = S_ISDIR(st.st_mode) ? 0x10 : 0x80;
	if (!(st.st_mode & 0222)) a |= 1;
	return a;
}
BOOL SetFileAttributes(LPCSTR name, DWORD attr)
{
	std::string p = PetWinToPosixPath(name);
	struct stat st;
	if (stat(p.c_str(), &st) != 0) { SetErrno(); return FALSE; }
	mode_t m = st.st_mode & 07777;
	m = (attr & 1) ? (m & ~0222) : (m | 0200);
	return chmod(p.c_str(), m) == 0;
}
DWORD GetCurrentDirectory(DWORD n, LPSTR buf)
{
	char tmp[4096];
	if (!getcwd(tmp, sizeof(tmp))) return 0;
	DWORD len = (DWORD)strlen(tmp);
	if (len >= n) return len + 1;
	strcpy(buf, tmp);
	return len;
}
DWORD GetTempPath(DWORD n, LPSTR buf)
{
	const char* t = getenv("TMPDIR"); if (!t || !*t) t = "/tmp";
	std::string s = t; if (s.back() != '/') s += '/';
	if (s.size() >= n) return (DWORD)s.size() + 1;
	strcpy(buf, s.c_str());
	return (DWORD)s.size();
}
UINT GetTempFileName(LPCSTR path, LPCSTR prefix, UINT unique, LPSTR out)
{
	std::string base = PosixPath(path); if (base.empty() || base.back() != '/') base += '/';
	static unsigned counter = 1;
	for (int tries = 0; tries < 10000; tries++)
	{
		unsigned id = unique ? unique : ((unsigned)getpid() * 7 + counter++) & 0xffff;
		char name[64]; snprintf(name, sizeof(name), "%.3s%X.tmp", prefix ? prefix : "tmp", id);
		std::string full = base + name;
		struct stat st;
		if (unique || stat(full.c_str(), &st) != 0)
		{
			if (!unique) { int fd = open(full.c_str(), O_CREAT | O_WRONLY, 0666); if (fd >= 0) close(fd); }
			strcpy(out, full.c_str());
			return id;
		}
	}
	return 0;
}
DWORD GetModuleFileName(HMODULE, LPSTR buf, DWORD n)
{
	char tmp[4096];
	ssize_t r = readlink("/proc/self/exe", tmp, sizeof(tmp) - 1);
	if (r <= 0) { if (n) buf[0] = 0; return 0; }
	tmp[r] = 0;
	if ((DWORD)r >= n) { if (n) { memcpy(buf, tmp, n - 1); buf[n - 1] = 0; } return n; }
	strcpy(buf, tmp);
	return (DWORD)r;
}
HMODULE GetModuleHandle(LPCSTR) { static HINSTANCE__ module; return &module; }
HMODULE LoadLibrary(LPCSTR) { SetErr(126); return NULL; }
BOOL FreeLibrary(HMODULE) { return TRUE; }
FARPROC GetProcAddress(HMODULE, LPCSTR) { SetErr(127); return NULL; }
UINT GetDriveType(LPCSTR) { return 3; }	// DRIVE_FIXED
BOOL GetDiskFreeSpace(LPCSTR root, LPDWORD spc, LPDWORD bps, LPDWORD freec, LPDWORD totc)
{
	struct statvfs v;
	std::string p = PosixPath(root); if (p.empty()) p = "/";
	if (statvfs(p.c_str(), &v) != 0) { SetErrno(); return FALSE; }
	DWORD sector = 512, perc = (DWORD)(v.f_frsize / 512 ? v.f_frsize / 512 : 1);
	if (spc) *spc = perc; if (bps) *bps = sector;
	if (freec) *freec = (DWORD)(v.f_bavail > 0x7fffffff ? 0x7fffffff : v.f_bavail);
	if (totc) *totc = (DWORD)(v.f_blocks > 0x7fffffff ? 0x7fffffff : v.f_blocks);
	return TRUE;
}

// directory search: the last part of the name is a mask
static void FillFindData(PetHandle* h, const struct dirent* de, LPWIN32_FIND_DATAA fd)
{
	memset(fd, 0, sizeof(*fd));
	std::string full = h->dirpath + "/" + de->d_name;
	struct stat st;
	if (stat(full.c_str(), &st) == 0)
	{
		fd->dwFileAttributes = S_ISDIR(st.st_mode) ? 0x10 : 0x80;
		if (!(st.st_mode & 0222)) fd->dwFileAttributes |= 1;
		fd->nFileSizeLow = (DWORD)st.st_size; fd->nFileSizeHigh = (DWORD)((uint64_t)st.st_size >> 32);
		UnixToFileTime(st.st_ctim.tv_sec, st.st_ctim.tv_nsec, &fd->ftCreationTime);
		UnixToFileTime(st.st_atim.tv_sec, st.st_atim.tv_nsec, &fd->ftLastAccessTime);
		UnixToFileTime(st.st_mtim.tv_sec, st.st_mtim.tv_nsec, &fd->ftLastWriteTime);
	}
	strncpy(fd->cFileName, de->d_name, sizeof(fd->cFileName) - 1);
}
static bool NextEntry(PetHandle* h, LPWIN32_FIND_DATAA fd)
{
	struct dirent* de;
	while ((de = readdir(h->dir)) != NULL)
	{
		if (fnmatch(h->mask.c_str(), de->d_name, FNM_CASEFOLD) == 0)
		{
			FillFindData(h, de, fd);
			return true;
		}
	}
	return false;
}
HANDLE FindFirstFile(LPCSTR name, LPWIN32_FIND_DATAA fd)
{
	std::string p = PosixPath(name);
	size_t s = p.rfind('/');
	std::string dir = (s == std::string::npos) ? "." : (s == 0 ? "/" : p.substr(0, s));
	std::string mask = (s == std::string::npos) ? p : p.substr(s + 1);
	if (mask == "*.*" || mask.empty()) mask = "*";
	dir = ResolveCase(dir);
	DIR* d = opendir(dir.c_str());
	if (!d) { SetErrno(); return BADHANDLE; }
	PetHandle* h = new PetHandle();
	h->kind = 3; h->dir = d; h->dirpath = dir; h->mask = mask;
	if (!NextEntry(h, fd)) { SetErr(2); closedir(d); h->dir = NULL; delete h; return BADHANDLE; }
	return (HANDLE)h;
}
BOOL FindNextFile(HANDLE h, LPWIN32_FIND_DATAA fd)
{
	PetHandle* p = (PetHandle*)h;
	if (!p || p == (PetHandle*)BADHANDLE || p->kind != 3) return FALSE;
	if (NextEntry(p, fd)) return TRUE;
	SetErr(18);
	return FALSE;
}
BOOL FindClose(HANDLE h) { return CloseHandle(h); }
// changes of a directory are not watched
HANDLE FindFirstChangeNotification(LPCSTR, BOOL, DWORD) { return BADHANDLE; }
BOOL FindNextChangeNotification(HANDLE) { return FALSE; }
BOOL FindCloseChangeNotification(HANDLE) { return TRUE; }

// --- processes ---
// is the file a Windows program (the start of the file is MZ)
static bool PetIsWindowsProgram(const std::string& path)
{
	FILE* f = fopen(path.c_str(), "rb");
	if (!f) return false;
	unsigned char b[2] = { 0, 0 };
	size_t n = fread(b, 1, 2, f);
	fclose(f);
	return n == 2 && b[0] == 'M' && b[1] == 'Z';
}
bool PetRemoteActive();
void PetRemoteSend(const char* type, const std::string& arg);

// the program that plays the programs of Peter: PETER_PLAYER, or "peter" next to the editor, or "peter" in the path
static std::string PetPlayerPath()
{
	const char* e = getenv("PETER_PLAYER");
	if (e && *e) return e;
	char me[4096];
	ssize_t n = readlink("/proc/self/exe", me, sizeof(me) - 1);
	if (n > 0)
	{
		me[n] = 0;
		std::string d = me;
		d = d.substr(0, d.rfind('/') + 1);
		static const char* names[] = { "peter", "petplay" };
		for (int i = 0; i < 2; i++) { std::string c = d + names[i]; if (access(c.c_str(), X_OK) == 0) return c; }
	}
	return "peter";
}

BOOL CreateProcess(LPCSTR app, LPSTR cmd, LPSECURITY_ATTRIBUTES, LPSECURITY_ATTRIBUTES, BOOL, DWORD, LPVOID, LPCSTR dir, LPSTARTUPINFOA, LPPROCESS_INFORMATION pi)
{
	std::string line = cmd ? cmd : "";
	std::vector<std::string> args;
	for (size_t i = 0; i < line.size();)
	{
		while (i < line.size() && line[i] == ' ') i++;
		if (i >= line.size()) break;
		std::string a;
		if (line[i] == '"') { i++; while (i < line.size() && line[i] != '"') a += line[i++]; i++; }
		else while (i < line.size() && line[i] != ' ') a += line[i++];
		args.push_back(a);
	}
	if (args.empty() && app) args.push_back(app);
	if (args.empty()) { SetErr(2); return FALSE; }
	args[0] = PetWinToPosixPath(args[0].c_str());
	// a program of Peter (a Windows program with the data of the program) is not started as it is: the player of this system runs it
	if (PetIsWindowsProgram(args[0]) && PetRemoteActive())
	{
		// the application around the editor (Android) plays the program
		PetRemoteSend("RUN", PetWinToPosixPath(args[0].c_str()));
		PetHandle* h = new PetHandle(); h->kind = 4; h->pid = 0; h->exited = true; h->exitcode = 0;
		if (pi) { memset(pi, 0, sizeof(*pi)); pi->hProcess = (HANDLE)h; pi->hThread = BADHANDLE; pi->dwProcessId = 0; }
		return TRUE;
	}
	if (PetIsWindowsProgram(args[0]))
	{
		std::string player = PetPlayerPath();
		if (player.empty()) { SetErr(2); return FALSE; }
		args.insert(args.begin(), player);
	}
	std::vector<char*> av;
	for (size_t i = 0; i < args.size(); i++) av.push_back((char*)args[i].c_str());
	av.push_back(NULL);
	// fork and exec (posix_spawn does not exist in the old libraries of Android); a pipe with close-on-exec tells the parent that exec failed
	std::string wd = (dir && *dir) ? PetWinToPosixPath(dir) : std::string();
	int ep[2];
	if (pipe(ep) != 0) { SetErr(5); return FALSE; }
	fcntl(ep[1], F_SETFD, FD_CLOEXEC);
	pid_t pid = fork();
	if (pid < 0) { close(ep[0]); close(ep[1]); SetErr(5); return FALSE; }
	if (pid == 0)
	{
		close(ep[0]);
		if (!wd.empty() && chdir(wd.c_str()) != 0) { int e = errno; (void)!write(ep[1], &e, sizeof(e)); _exit(127); }
		execvp(av[0], &av[0]);
		int e = errno;
		(void)!write(ep[1], &e, sizeof(e));
		_exit(127);
	}
	close(ep[1]);
	int err = 0;
	ssize_t got = read(ep[0], &err, sizeof(err));
	close(ep[0]);
	if (got == (ssize_t)sizeof(err)) { waitpid(pid, NULL, 0); SetErr(err == ENOENT ? 2 : 5); return FALSE; }
	PetHandle* h = new PetHandle(); h->kind = 4; h->pid = pid;
	if (pi) { memset(pi, 0, sizeof(*pi)); pi->hProcess = (HANDLE)h; pi->hThread = BADHANDLE; pi->dwProcessId = (DWORD)pid; }
	return TRUE;
}
DWORD WaitForSingleObject(HANDLE h, DWORD ms)
{
	PetHandle* p = (PetHandle*)h;
	if (!p || p == (PetHandle*)BADHANDLE || p->kind != 4) return 0xffffffff;
	if (p->exited) return 0;
	int st = 0;
	pid_t r = waitpid(p->pid, &st, (ms == 0) ? WNOHANG : 0);
	if (r == 0) return 0x102;		// WAIT_TIMEOUT
	p->exited = true;
	p->exitcode = WIFEXITED(st) ? (DWORD)WEXITSTATUS(st) : 1;
	return 0;
}
BOOL GetExitCodeProcess(HANDLE h, LPDWORD code)
{
	PetHandle* p = (PetHandle*)h;
	if (!p || p->kind != 4) return FALSE;
	if (!p->exited) { int st = 0; if (waitpid(p->pid, &st, WNOHANG) == 0) { *code = 259; return TRUE; } p->exited = true; p->exitcode = WIFEXITED(st) ? (DWORD)WEXITSTATUS(st) : 1; }
	*code = p->exitcode;
	return TRUE;
}
void ExitProcess(UINT code) { exit((int)code); }

// --- the system ---
DWORD GetVersion() { return 0x0A280105; }		// Windows XP: 5.1, build 2600
BOOL GetVersionEx(LPOSVERSIONINFOA v)
{
	v->dwMajorVersion = 5; v->dwMinorVersion = 1; v->dwBuildNumber = 2600; v->dwPlatformId = 2; v->szCSDVersion[0] = 0;
	return TRUE;
}
UINT GetACP() { return (UINT)PlatCodePage(); }
LANGID GetUserDefaultLangID()
{
	const char* loc = getenv("LC_ALL");
	if (!loc || !*loc) loc = getenv("LANG");
	if (!loc || strlen(loc) < 2) return 0x0409;
	static const struct { const char* l; LANGID id; } tab[] = {
		{ "cs", 0x0405 }, { "sk", 0x041b }, { "de", 0x0407 }, { "en", 0x0409 }, { "fr", 0x040c }, { "es", 0x040a }, { "it", 0x0410 },
		{ "pl", 0x0415 }, { "ru", 0x0419 }, { "hu", 0x040e }, { "nl", 0x0413 }, { "pt", 0x0416 }, { "da", 0x0406 }, { "fi", 0x040b },
		{ "sv", 0x041d }, { "no", 0x0414 }, { "nb", 0x0414 }, { "bg", 0x0402 }, { "ro", 0x0418 }, { "tr", 0x041f }, { "he", 0x040d },
		{ "ar", 0x0401 }, { "is", 0x040f }, { "sr", 0x0c1a }, { "sq", 0x041c }, { "vi", 0x042a }, { "mk", 0x042f } };
	for (unsigned i = 0; i < sizeof(tab) / sizeof(tab[0]); i++) if (loc[0] == tab[i].l[0] && loc[1] == tab[i].l[1]) return tab[i].id;
	return 0x0409;
}
int lstrlenA(LPCSTR s) { return s ? (int)strlen(s) : 0; }
LPSTR CharLower(LPSTR s)
{
	if (((uintptr_t)s >> 16) == 0) { char c[2] = { (char)(uintptr_t)s, 0 }; PlatLower(PlatCodePage(), c); return (LPSTR)(uintptr_t)(BYTE)c[0]; }
	PlatLower(PlatCodePage(), s); return s;
}
LPSTR CharUpper(LPSTR s)
{
	if (((uintptr_t)s >> 16) == 0) { char c[2] = { (char)(uintptr_t)s, 0 }; PlatUpper(PlatCodePage(), c); return (LPSTR)(uintptr_t)(BYTE)c[0]; }
	PlatUpper(PlatCodePage(), s); return s;
}
int MultiByteToWideChar(UINT page, DWORD, LPCCH src, int n, LPWSTR dst, int dn)
{
	if (page == 0 || page == 1) page = (UINT)PlatCodePage();
	if (n < 0) n = (int)strlen(src) + 1;
	return PlatMultiToWide((int)page, src, n, dst, dn);
}
int WideCharToMultiByte(UINT page, DWORD, LPCWCH src, int n, LPSTR dst, int dn, LPCCH, LPBOOL used)
{
	if (page == 0 || page == 1) page = (UINT)PlatCodePage();
	if (n < 0) { n = 0; while (src[n]) n++; n++; }
	if (used) *used = FALSE;
	return PlatWideToMulti((int)page, src, n, dst, dn);
}
int CompareString(LCID locale, DWORD flags, PCNZCH a, int na, PCNZCH b, int nb)
{
	if (na < 0) na = (int)strlen(a);
	if (nb < 0) nb = (int)strlen(b);
	return PlatCompare(PlatCodePage(), a, na, b, nb);
}

// --- configuration files (.ini) ---
struct IniLine { std::string text; };
static bool IniEq(const std::string& a, const char* b) { return strcasecmp(a.c_str(), b) == 0; }
static std::string Trim(const std::string& s)
{
	size_t b = 0, e = s.size();
	while (b < e && (s[b] == ' ' || s[b] == '\t' || s[b] == '\r')) b++;
	while (e > b && (s[e - 1] == ' ' || s[e - 1] == '\t' || s[e - 1] == '\r')) e--;
	return s.substr(b, e - b);
}
static void IniRead(const char* file, std::vector<std::string>& lines)
{
	FILE* f = fopen(PetWinToPosixPath(file).c_str(), "rb");
	if (!f) return;
	std::string cur; int c;
	while ((c = fgetc(f)) != EOF) { if (c == '\n') { lines.push_back(cur); cur.clear(); } else cur += (char)c; }
	if (!cur.empty()) lines.push_back(cur);
	fclose(f);
}
// finds the line of a key in a section (-1 none); *secend is the index after the last line of the section (-1 no section)
static int IniFind(std::vector<std::string>& lines, const char* sec, const char* key, int* secend)
{
	bool in = false; *secend = -1;
	for (size_t i = 0; i < lines.size(); i++)
	{
		std::string t = Trim(lines[i]);
		if (!t.empty() && t[0] == '[')
		{
			if (in) { *secend = (int)i; return -1; }
			size_t e = t.find(']');
			in = (e != std::string::npos) && IniEq(t.substr(1, e - 1), sec);
			if (in) *secend = (int)lines.size();
			continue;
		}
		if (in && key)
		{
			size_t eq = t.find('=');
			if (eq != std::string::npos && IniEq(Trim(t.substr(0, eq)), key)) return (int)i;
		}
	}
	return -1;
}
DWORD GetPrivateProfileString(LPCSTR sec, LPCSTR key, LPCSTR def, LPSTR out, DWORD n, LPCSTR file)
{
	std::vector<std::string> lines; IniRead(file, lines);
	int se; int k = IniFind(lines, sec, key, &se);
	std::string v = def ? def : "";
	if (k >= 0)
	{
		std::string t = lines[k]; v = Trim(t.substr(t.find('=') + 1));
		// like Windows: a value in quotation marks is given without them
		if (v.size() >= 2 && (v[0] == '"' || v[0] == '\'') && v[v.size() - 1] == v[0]) v = v.substr(1, v.size() - 2);
	}
	if (n == 0) return 0;
	if (v.size() >= n) v.resize(n - 1);
	strcpy(out, v.c_str());
	return (DWORD)v.size();
}
UINT GetPrivateProfileInt(LPCSTR sec, LPCSTR key, INT def, LPCSTR file)
{
	char buf[64];
	GetPrivateProfileString(sec, key, "", buf, sizeof(buf), file);
	if (!buf[0]) return (UINT)def;
	return (UINT)strtol(buf, NULL, 10);
}
BOOL WritePrivateProfileString(LPCSTR sec, LPCSTR key, LPCSTR val, LPCSTR file)
{
	std::vector<std::string> lines; IniRead(file, lines);
	int se; int k = IniFind(lines, sec, key, &se);
	std::string line = std::string(key ? key : "") + "=" + (val ? val : "") + "\r";
	if (k >= 0) { if (val) lines[k] = line; else lines.erase(lines.begin() + k); }
	else if (val && key)
	{
		if (se < 0) { lines.push_back(std::string("[") + sec + "]\r"); lines.push_back(line); }
		else { int at = se; while (at > 0 && Trim(lines[at - 1]).empty()) at--; lines.insert(lines.begin() + at, line); }
	}
	FILE* f = fopen(PetWinToPosixPath(file).c_str(), "wb");
	if (!f) { SetErrno(); return FALSE; }
	for (size_t i = 0; i < lines.size(); i++) { fputs(lines[i].c_str(), f); fputc('\n', f); }
	fclose(f);
	return TRUE;
}

// --- the registry: empty (nothing is found, nothing is kept) ---
LONG RegOpenKeyEx(HKEY, LPCSTR, DWORD, REGSAM, PHKEY) { return 2; }
LONG RegCreateKeyEx(HKEY, LPCSTR, DWORD, LPSTR, DWORD, REGSAM, LPSECURITY_ATTRIBUTES, PHKEY k, LPDWORD disp) { if (k) *k = NULL; if (disp) *disp = 1; return 5; }
LONG RegQueryValueEx(HKEY, LPCSTR, LPDWORD, LPDWORD, LPBYTE, LPDWORD) { return 2; }
LONG RegSetValueEx(HKEY, LPCSTR, DWORD, DWORD, const BYTE*, DWORD) { return 5; }
LONG RegCloseKey(HKEY) { return 0; }
