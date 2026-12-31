// Files of the platform layer (POSIX, also Android; Windows gets its own branch when the Windows build is made).
#include "Main.h"
#ifdef _WIN32
#include "PlatWin.h"
#endif
#include <sys/stat.h>
#include <sys/time.h>
#include <unistd.h>
#include <dirent.h>
#include <errno.h>
#include <time.h>
#include <strings.h>
#include <string>

// Translates the name of the program to a real path: "\" -> "/", and when the exact name does not exist every part of
// it is searched in its directory ignoring the case (the programs were written on Windows).
static std::string Resolve(const char* name, bool forWrite)
{
	std::string path(name ? name : "");
	for (size_t i = 0; i < path.size(); i++)
		if (path[i] == '\\') path[i] = '/';
	// "C:" and the like: the drive letter means nothing here (but it does on Windows)
#ifndef _WIN32
	if ((path.size() >= 2) && (path[1] == ':') && (((path[0] | 0x20) >= 'a') && ((path[0] | 0x20) <= 'z')))
		path = path.substr(2);
#endif
	if (path.empty()) path = ".";
	struct stat st;
	if (stat(path.c_str(), &st) == 0) return path;

#ifdef _WIN32
	// the file system of Windows ignores the case itself
	return path;
#endif
	std::string res = (path[0] == '/') ? "/" : "";
	size_t pos = (path[0] == '/') ? 1 : 0;
	while (pos <= path.size())
	{
		size_t end = path.find('/', pos);
		if (end == std::string::npos) end = path.size();
		std::string part = path.substr(pos, end - pos);
		pos = end + 1;
		if (part.empty() || part == ".")
			continue;
		std::string dir = res.empty() ? "." : res;
		std::string cand = (res.empty() || res == "/") ? res + part : res + "/" + part;
		if (stat(cand.c_str(), &st) != 0)
		{
			DIR* d = opendir(dir.c_str());
			if (d != NULL)
			{
				struct dirent* e;
				while ((e = readdir(d)) != NULL)
					if (strcasecmp(e->d_name, part.c_str()) == 0)
					{
						cand = (res.empty() || res == "/") ? res + e->d_name : res + "/" + e->d_name;
						break;
					}
				closedir(d);
			}
		}
		res = cand;
	}
	return res.empty() ? path : res;
}

void* PlatFOpen(const char* name, const char* mode)
{
	return fopen(Resolve(name, mode[0] != 'r').c_str(), mode);
}

int PlatFileAttr(const char* name)
{
	struct stat st;
	if (stat(Resolve(name, false).c_str(), &st) != 0) return -1;
	int a = 0;
	if (S_ISDIR(st.st_mode)) a |= FILE_ATTRIBUTE_DIRECTORY;
	if (!(st.st_mode & S_IWUSR)) a |= FILE_ATTRIBUTE_READONLY;
	if (a == 0) a = FILE_ATTRIBUTE_ARCHIVE;
	return a;
}

BOOL PlatFileSetAttr(const char* name, int attr)
{
	struct stat st;
	std::string p = Resolve(name, false);
	if (stat(p.c_str(), &st) != 0) return FALSE;
	mode_t m = st.st_mode;
	if (attr & FILE_ATTRIBUTE_READONLY) m &= ~(S_IWUSR | S_IWGRP | S_IWOTH); else m |= S_IWUSR;
	return chmod(p.c_str(), m) == 0;
}

BOOL PlatFileDelete(const char* name)
{
	std::string p = Resolve(name, false);
	return (unlink(p.c_str()) == 0) || (rmdir(p.c_str()) == 0);
}

static void ToFileTime(time_t t, FILETIME* ft)
{
	QWORD v = ((QWORD)t + 11644473600ULL) * 10000000ULL;
	ft->dwLowDateTime = (DWORD)(v & 0xffffffff);
	ft->dwHighDateTime = (DWORD)(v >> 32);
}

BOOL PlatFileTime(const char* name, FILETIME* time, int which)
{
	struct stat st;
	if (stat(Resolve(name, false).c_str(), &st) != 0) return FALSE;
	ToFileTime(which == 1 ? st.st_atime : st.st_mtime, time);
	return TRUE;
}

BOOL PlatFileSetTime(const char* name, const FILETIME* time)
{
	QWORD v = ((QWORD)time->dwHighDateTime << 32) | time->dwLowDateTime;
	time_t t = (time_t)(v / 10000000ULL) - (time_t)11644473600ULL;
	struct timeval tv[2];
	tv[0].tv_sec = t; tv[0].tv_usec = 0;
	tv[1] = tv[0];
	return utimes(Resolve(name, false).c_str(), tv) == 0;
}

BOOL PlatFileSetTimes(const char* name, const FILETIME* create, const FILETIME* access, const FILETIME* write)
{
	std::string path = Resolve(name, false);
	struct stat st;
	if (stat(path.c_str(), &st) != 0) return FALSE;
	if ((access == NULL) && (write == NULL)) return TRUE;

	struct timeval tv[2];
	tv[0].tv_sec = st.st_atime; tv[0].tv_usec = 0;
	tv[1].tv_sec = st.st_mtime; tv[1].tv_usec = 0;
	for (int i = 0; i < 2; i++)
	{
		const FILETIME* ft = (i == 0) ? access : write;
		if (ft == NULL) continue;
		QWORD v = ((QWORD)ft->dwHighDateTime << 32) | ft->dwLowDateTime;
		tv[i].tv_sec = (time_t)(v / 10000000ULL) - (time_t)11644473600ULL;
	}
	return utimes(path.c_str(), tv) == 0;
}

BOOL PlatFileSetSize(void* file, int size)
{
	FILE* f = (FILE*)file;
	if (fflush(f) != 0) return FALSE;
	return ftruncate(fileno(f), size) == 0;
}

// the clock of the runtime in nanoseconds: the real one, or a virtual one for tests (it moves only when the program waits
// or asks for the time, so a test runs as fast as it can and always the same)
static bool VirtualClock = false;
static __int64 VirtualNs = 1000000000LL;

void PlatClockVirtual(BOOL virt) { VirtualClock = (virt != FALSE); }
BOOL PlatClockIsVirtual() { return VirtualClock; }

__int64 PlatClockNs()
{
	if (VirtualClock)
	{
		VirtualNs += 20000;				// asking for the time costs a little
		return VirtualNs;
	}
	struct timespec ts;
	clock_gettime(CLOCK_MONOTONIC, &ts);
	return (__int64)ts.tv_sec * 1000000000LL + ts.tv_nsec;
}

void PlatClockAdvanceTo(__int64 ns)
{
	if (VirtualClock && (ns > VirtualNs)) VirtualNs = ns;
}

DWORD PlatTicks()
{
	return (DWORD)(PlatClockNs() / 1000000LL);
}

#ifndef PET_BACKEND_MESSAGES			// a backend with a window (PlatSDL.cpp) shows the messages in a box
void PlatMessage(const char* title, const char* text)
{
	fprintf(stderr, "%s: %s\n", title, text);
}
#endif

// the built-in data (filled in when the runtime needs them, see PlatRes.cpp when it exists)


void PlatDestroyIcon(void* icon) {}
void PlatDestroyCursor(void* cursor) {}
void PlatSoundFree(void* buffer) {}

int PlatString(int id, char* buf, int size) { buf[0] = 0; return 0; }

void PlatTempName(char* buf, int size)
{
	snprintf(buf, size, "/tmp/PETXXXXXX");
	int fd = mkstemp(buf);
	if (fd >= 0) close(fd);
}

int PlatGetCwd(char* buf, int size)
{
	if (getcwd(buf, size) == NULL) { buf[0] = 0; return 0; }
	return (int)strlen(buf);
}

int PlatFileSize(void* file)
{
	FILE* f = (FILE*)file;
	if (f == NULL) return -1;
	long pos = ftell(f);
	if (fseek(f, 0, SEEK_END) != 0) return -1;
	long size = ftell(f);
	fseek(f, pos < 0 ? 0 : pos, SEEK_SET);
	return (int)size;
}

// --- music: no sound output yet (the SDL2/Android backends will play it); the music behaves as if it ended at once ---
#ifndef PET_BACKEND_ANDROID
BOOL PlatMusicOpen(const void*, int, int* length) { *length = 1000; return FALSE; }
void PlatMusicClose() {}
BOOL PlatMusicPlay() { return FALSE; }
void PlatMusicPause() {}
void PlatMusicSeek(int) {}
int PlatMusicPos() { return 0; }
BOOL PlatMusicEnded() { return FALSE; }
#endif


// =====================================================================================================================
// directories, file operations, INI files, the registry, time, system information (POSIX)
// =====================================================================================================================
#ifndef _WIN32
#include <sys/statvfs.h>
#include <fnmatch.h>
#endif
#include <fcntl.h>
#include <vector>
#include <algorithm>

static std::string PlatDataDirName;
static std::string PlatCmdLine;
static std::string PlatProgFile;

void PlatSetProgram(const char* exe, const char* commandLine)
{
	PlatProgFile = exe ? exe : "";
	PlatCmdLine = commandLine ? commandLine : "";
}
const char* PlatCommandLine() { return PlatCmdLine.c_str(); }
const char* PlatProgramFile() { return PlatProgFile.c_str(); }

void PlatSetDataDir(const char* dir) { PlatDataDirName = dir ? dir : ""; }

int PlatDataDir(char* buf, int size)
{
	if (PlatDataDirName.empty())
	{
		const char* e = getenv("PETER_DATA");
		if (e && *e) PlatDataDirName = e;
		else
		{
			const char* h = getenv("HOME");
			PlatDataDirName = std::string((h && *h) ? h : ".") + "/.peter";
		}
		mkdir(PlatDataDirName.c_str(), 0755);
	}
	snprintf(buf, size, "%s", PlatDataDirName.c_str());
	return (int)strlen(buf);
}

int PlatSystemDir(char* buf, int size) { return PlatDataDir(buf, size); }

BOOL PlatCreateDir(const char* name) { return mkdir(Resolve(name, true).c_str(), 0755) == 0; }
BOOL PlatRemoveDir(const char* name) { return rmdir(Resolve(name, false).c_str()) == 0; }
BOOL PlatSetCurrentDir(const char* name) { return chdir(Resolve(name, false).c_str()) == 0; }

BOOL PlatMoveFile(const char* from, const char* to)
{
	std::string t = Resolve(to, true);
	struct stat st;
	if (stat(t.c_str(), &st) == 0) return FALSE;					// MoveFile does not overwrite
	return rename(Resolve(from, false).c_str(), t.c_str()) == 0;
}

BOOL PlatCopyFile(const char* from, const char* to, BOOL failIfExists)
{
	std::string t = Resolve(to, true);
	struct stat st;
	if (failIfExists && (stat(t.c_str(), &st) == 0)) return FALSE;
	FILE* in = fopen(Resolve(from, false).c_str(), "rb");
	if (!in) return FALSE;
	FILE* out = fopen(t.c_str(), "wb");
	if (!out) { fclose(in); return FALSE; }
	char buf[65536];
	size_t n;
	BOOL ok = TRUE;
	while ((n = fread(buf, 1, sizeof(buf), in)) > 0)
		if (fwrite(buf, 1, n, out) != n) { ok = FALSE; break; }
	fclose(in);
	if (fclose(out) != 0) ok = FALSE;
	return ok;
}

int PlatFullPath(const char* name, char* buf, int size)
{
	std::string path = Resolve(name, true);
#ifdef _WIN32
	if (path.empty() || ((path[0] != '/') && ((path.size() < 2) || (path[1] != ':'))))
#else
	if (path.empty() || (path[0] != '/'))
#endif
	{
		char cwd[4096];
		if (!getcwd(cwd, sizeof(cwd))) return 0;
		path = std::string(cwd) + "/" + path;
	}
	snprintf(buf, size, "%s", path.c_str());
	return (int)strlen(buf);
}

BOOL PlatDiskFree(DWORD* spc, DWORD* bps, DWORD* freec, DWORD* totalc)
{
	struct statvfs sv;
	if (statvfs(".", &sv) != 0) return FALSE;
	*bps = 512;
	*spc = (DWORD)(sv.f_frsize / 512);
	if (*spc == 0) *spc = 1;
	*freec = (DWORD)(sv.f_bavail > 0xffffffffu ? 0xffffffffu : sv.f_bavail);
	*totalc = (DWORD)(sv.f_blocks > 0xffffffffu ? 0xffffffffu : sv.f_blocks);
	return TRUE;
}

int PlatDriveType(const char*) { return 3; }					// DRIVE_FIXED
int PlatLogicalDrives() { return 1 << 2; }						// only "C:"
int PlatVolumeLabel(char* buf, int size) { if (size > 0) buf[0] = 0; return 0; }

// ---------------------------------------------------------------------------------------------------------------------
// find files

struct PlatFind
{
	std::vector<PlatFindData> items;
	size_t pos;
};

static void ToFileTime2(time_t t, FILETIME* ft) { ToFileTime(t, ft); }

void* PlatFindFirst(const char* mask, PlatFindData* data)
{
	std::string m(mask ? mask : "");
	for (size_t i = 0; i < m.size(); i++) if (m[i] == '\\') m[i] = '/';
	std::string dir = ".", pat = m;
	size_t sl = m.rfind('/');
	if (sl != std::string::npos)
	{
		dir = m.substr(0, sl);
		if (dir.empty()) dir = "/";
		pat = m.substr(sl + 1);
	}
	if (pat == "*.*") pat = "*";
	std::string rdir = Resolve(dir.c_str(), false);

	PlatFind* f = new PlatFind;
	f->pos = 0;
	DIR* d = opendir(rdir.c_str());
	if (d)
	{
		struct dirent* e;
		while ((e = readdir(d)) != NULL)
		{
			if (fnmatch(pat.c_str(), e->d_name, FNM_CASEFOLD | FNM_PERIOD * 0) != 0) continue;
			PlatFindData fd;
			memset(&fd, 0, sizeof(fd));
			snprintf(fd.name, sizeof(fd.name), "%s", e->d_name);
			struct stat st;
			std::string full = (rdir == "/" ? "" : rdir) + "/" + e->d_name;
			if (stat(full.c_str(), &st) == 0)
			{
				fd.attr = S_ISDIR(st.st_mode) ? FILE_ATTRIBUTE_DIRECTORY : FILE_ATTRIBUTE_ARCHIVE;
				if (!(st.st_mode & S_IWUSR)) fd.attr |= FILE_ATTRIBUTE_READONLY;
				fd.sizeLow = (DWORD)((unsigned long long)st.st_size & 0xffffffffu);
				fd.sizeHigh = (DWORD)((unsigned long long)st.st_size >> 32);
				ToFileTime2(st.st_ctime, &fd.creation);
				ToFileTime2(st.st_atime, &fd.access);
				ToFileTime2(st.st_mtime, &fd.write);
			}
			f->items.push_back(fd);
		}
		closedir(d);
	}
	std::sort(f->items.begin(), f->items.end(), [](const PlatFindData& a, const PlatFindData& b) { return strcasecmp(a.name, b.name) < 0; });
	if (f->items.empty()) { delete f; return NULL; }
	*data = f->items[0];
	f->pos = 1;
	return f;
}

BOOL PlatFindNext(void* find, PlatFindData* data)
{
	PlatFind* f = (PlatFind*)find;
	if (!f || f->pos >= f->items.size()) return FALSE;
	*data = f->items[f->pos++];
	return TRUE;
}

void PlatFindClose(void* find) { delete (PlatFind*)find; }

// ---------------------------------------------------------------------------------------------------------------------
// INI files

typedef std::vector<std::string> IniLines;

static std::string Trim(const std::string& s)
{
	size_t a = 0, b = s.size();
	while (a < b && (s[a] == ' ' || s[a] == '\t' || s[a] == '\r')) a++;
	while (b > a && (s[b-1] == ' ' || s[b-1] == '\t' || s[b-1] == '\r' || s[b-1] == '\n')) b--;
	return s.substr(a, b - a);
}

static bool IniLoad(const std::string& path, IniLines& lines)
{
	FILE* f = fopen(path.c_str(), "rb");
	if (!f) return false;
	std::string cur;
	int c;
	while ((c = fgetc(f)) != EOF)
	{
		if (c == '\n') { lines.push_back(cur); cur.clear(); }
		else if (c != '\r') cur += (char)c;
	}
	if (!cur.empty()) lines.push_back(cur);
	fclose(f);
	return true;
}

static bool IniSave(const std::string& path, const IniLines& lines)
{
	FILE* f = fopen(path.c_str(), "wb");
	if (!f) return false;
	for (size_t i = 0; i < lines.size(); i++)
	{
		fwrite(lines[i].data(), 1, lines[i].size(), f);
		fputc('\r', f);
		fputc('\n', f);
	}
	return fclose(f) == 0;
}

// is the line a section header? gives its name
static bool IniIsSection(const std::string& line, std::string* name)
{
	std::string t = Trim(line);
	if (t.size() >= 2 && t[0] == '[')
	{
		size_t e = t.find(']');
		if (e != std::string::npos) { *name = Trim(t.substr(1, e - 1)); return true; }
	}
	return false;
}

// is the line "key=value"? gives both (not a comment)
static bool IniIsKey(const std::string& line, std::string* key, std::string* value)
{
	std::string t = Trim(line);
	if (t.empty() || t[0] == ';') return false;
	size_t e = t.find('=');
	if (e == std::string::npos) return false;
	*key = Trim(t.substr(0, e));
	*value = Trim(t.substr(e + 1));
	return true;
}

static bool SameName(const std::string& a, const char* b) { return strcasecmp(a.c_str(), b) == 0; }

int PlatIniGet(const char* file, const char* section, const char* key, const char* def, char* buf, int size)
{
	if (size <= 0) return 0;
	std::string out;
	bool list = false;
	IniLines lines;
	bool found = false;
	if (IniLoad(Resolve(file, false), lines))
	{
		if (section == NULL)
		{
			list = true;
			std::string nm;
			for (size_t i = 0; i < lines.size(); i++)
				if (IniIsSection(lines[i], &nm)) { out += nm; out += '\0'; found = true; }
		}
		else
		{
			bool in = false;
			std::string nm, k, v;
			for (size_t i = 0; i < lines.size(); i++)
			{
				if (IniIsSection(lines[i], &nm)) { in = SameName(nm, section); continue; }
				if (!in || !IniIsKey(lines[i], &k, &v)) continue;
				if (key == NULL)
				{
					list = true;
					out += k;
					out += '\0';
					found = true;
				}
				else if (SameName(k, key))
				{
					if (v.size() >= 2 && (v[0] == '"' || v[0] == '\'') && v[v.size()-1] == v[0]) v = v.substr(1, v.size() - 2);
					out = v;
					found = true;
					break;
				}
			}
		}
	}
	if (!found)
	{
		if (key == NULL || section == NULL) { list = true; out.clear(); }
		else out = def ? Trim(def) : "";
	}
	if (list)
	{
		out += '\0';
		int n = (int)out.size();
		if (n > size - 1) n = size - 1;
		memcpy(buf, out.data(), n);
		buf[n] = 0;
		if (n > 0) buf[n-1] = 0;
		return n > 1 ? n - 1 : 0;
	}
	int n = (int)out.size();
	if (n > size - 1) n = size - 1;
	memcpy(buf, out.data(), n);
	buf[n] = 0;
	return n;
}

BOOL PlatIniSet(const char* file, const char* section, const char* key, const char* value)
{
	if (!section) return FALSE;
	std::string path = Resolve(file, true);
	IniLines lines;
	IniLoad(path, lines);
	size_t secStart = (size_t)-1, secEnd = lines.size();
	std::string nm, k, v;
	for (size_t i = 0; i < lines.size(); i++)
	{
		if (IniIsSection(lines[i], &nm))
		{
			if (secStart != (size_t)-1) { secEnd = i; break; }
			if (SameName(nm, section)) secStart = i;
		}
	}
	if (key == NULL)
	{
		if (secStart != (size_t)-1) lines.erase(lines.begin() + secStart, lines.begin() + secEnd);
		return IniSave(path, lines);
	}
	if (secStart == (size_t)-1)
	{
		if (value == NULL) return TRUE;
		lines.push_back(std::string("[") + section + "]");
		lines.push_back(std::string(key) + "=" + value);
		return IniSave(path, lines);
	}
	for (size_t i = secStart + 1; i < secEnd; i++)
	{
		if (IniIsKey(lines[i], &k, &v) && SameName(k, key))
		{
			if (value == NULL) lines.erase(lines.begin() + i);
			else lines[i] = std::string(key) + "=" + value;
			return IniSave(path, lines);
		}
	}
	if (value != NULL)
	{
		size_t at = secEnd;
		while (at > secStart + 1 && Trim(lines[at-1]).empty()) at--;
		lines.insert(lines.begin() + at, std::string(key) + "=" + value);
	}
	return IniSave(path, lines);
}

// ---------------------------------------------------------------------------------------------------------------------
// registry: emulated in registry.ini of the data folder; the section is "<root>\<subkey>", the value "s:text" or "d:number"

static std::string RegFile()
{
	char dir[4096];
	PlatDataDir(dir, sizeof(dir));
	return std::string(dir) + "/registry.ini";
}

static std::string RegSection(DWORD root, const char* subkey)
{
	char b[16];
	snprintf(b, sizeof(b), "%08X", (unsigned)root);
	return std::string(b) + "\\" + (subkey ? subkey : "");
}

BOOL PlatRegGet(DWORD root, const char* subkey, const char* name, int* type, void* buf, int* size)
{
	char tmp[8192];
	std::string file = RegFile();
	// the caller must be able to tell "missing" from "empty": a missing value has a different default
	int n = PlatIniGet(file.c_str(), RegSection(root, subkey).c_str(), (name && *name) ? name : "@", "\x01", tmp, sizeof(tmp));
	if ((n == 1 && tmp[0] == 1) || n < 2) return FALSE;
	if (tmp[0] == 'd' && tmp[1] == ':')
	{
		DWORD d = (DWORD)strtoul(tmp + 2, NULL, 10);
		if (type) *type = 4;
		if (buf && size && *size >= 4) memcpy(buf, &d, 4);
		if (size) *size = 4;
		return TRUE;
	}
	if (tmp[0] == 's' && tmp[1] == ':')
	{
		int len = (int)strlen(tmp + 2) + 1;
		if (type) *type = 1;
		if (buf && size)
		{
			int c = len < *size ? len : *size;
			memcpy(buf, tmp + 2, c);
		}
		if (size) *size = len;
		return TRUE;
	}
	return FALSE;
}

BOOL PlatRegSet(DWORD root, const char* subkey, const char* name, int type, const void* data, int size)
{
	std::string v;
	if (type == 4)
	{
		DWORD d = 0;
		memcpy(&d, data, size < 4 ? size : 4);
		char b[32];
		snprintf(b, sizeof(b), "d:%u", (unsigned)d);
		v = b;
	}
	else
	{
		v = "s:" + std::string((const char*)data, strnlen((const char*)data, size));
	}
	return PlatIniSet(RegFile().c_str(), RegSection(root, subkey).c_str(), (name && *name) ? name : "@", v.c_str());
}

BOOL PlatRegDel(DWORD root, const char* subkey, const char* name)
{
	return PlatIniSet(RegFile().c_str(), RegSection(root, subkey).c_str(), (name && *name) ? name : "@", NULL);
}

// ---------------------------------------------------------------------------------------------------------------------
// time

// days from 1970-01-01 of a civil date (proleptic Gregorian)
static long long DaysFromCivil(long long y, unsigned m, unsigned d)
{
	y -= m <= 2;
	long long era = (y >= 0 ? y : y - 399) / 400;
	unsigned yoe = (unsigned)(y - era * 400);
	unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
	unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
	return era * 146097 + (long long)doe - 719468;
}

static void CivilFromDays(long long z, int* y, unsigned* m, unsigned* d)
{
	z += 719468;
	long long era = (z >= 0 ? z : z - 146096) / 146097;
	unsigned doe = (unsigned)(z - era * 146097);
	unsigned yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
	long long yy = (long long)yoe + era * 400;
	unsigned doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
	unsigned mp = (5 * doy + 2) / 153;
	*d = doy - (153 * mp + 2) / 5 + 1;
	*m = mp < 10 ? mp + 3 : mp - 9;
	*y = (int)(yy + (*m <= 2));
}

// the Windows epoch (1601) is 11644473600 seconds before the Unix one
static const long long EPOCH_DIFF = 11644473600LL;

BOOL PlatSystemTimeToFileTime(const SYSTEMTIME* st, FILETIME* ft)
{
	if (st->wYear < 1601 || st->wMonth < 1 || st->wMonth > 12 || st->wDay < 1 || st->wDay > 31 ||
		st->wHour > 23 || st->wMinute > 59 || st->wSecond > 59 || st->wMilliseconds > 999) return FALSE;
	static const int mdays[] = { 31,28,31,30,31,30,31,31,30,31,30,31 };
	int md = mdays[st->wMonth - 1];
	if (st->wMonth == 2 && ((st->wYear % 4 == 0 && st->wYear % 100 != 0) || st->wYear % 400 == 0)) md = 29;
	if (st->wDay > md) return FALSE;
	long long days = DaysFromCivil(st->wYear, st->wMonth, st->wDay);
	long long secs = days * 86400 + st->wHour * 3600 + st->wMinute * 60 + st->wSecond + EPOCH_DIFF;
	unsigned long long t = (unsigned long long)secs * 10000000ULL + (unsigned long long)st->wMilliseconds * 10000ULL;
	ft->dwLowDateTime = (DWORD)(t & 0xffffffffu);
	ft->dwHighDateTime = (DWORD)(t >> 32);
	return TRUE;
}

BOOL PlatFileTimeToSystemTime(const FILETIME* ft, SYSTEMTIME* st)
{
	unsigned long long t = ((unsigned long long)ft->dwHighDateTime << 32) | ft->dwLowDateTime;
	long long secs = (long long)(t / 10000000ULL) - EPOCH_DIFF;
	st->wMilliseconds = (WORD)((t / 10000ULL) % 1000);
	long long days = secs >= 0 ? secs / 86400 : -((-secs + 86399) / 86400);
	long long rest = secs - days * 86400;
	int y; unsigned m, d;
	CivilFromDays(days, &y, &m, &d);
	st->wYear = (WORD)y;
	st->wMonth = (WORD)m;
	st->wDay = (WORD)d;
	st->wHour = (WORD)(rest / 3600);
	st->wMinute = (WORD)((rest / 60) % 60);
	st->wSecond = (WORD)(rest % 60);
	long long wd = (days + 4) % 7;								// 1970-01-01 was a Thursday
	if (wd < 0) wd += 7;
	st->wDayOfWeek = (WORD)wd;
	return TRUE;
}

static long long LocalOffset(long long unixSecs)
{
	time_t t = (time_t)unixSecs;
	struct tm tmv;
	localtime_r(&t, &tmv);
#ifdef _WIN32
	struct tm g;
	gmtime_s(&g, &t);
	g.tm_isdst = tmv.tm_isdst;
	return (long long)(t - mktime(&g));
#else
	return tmv.tm_gmtoff;
#endif
}

BOOL PlatFileTimeToLocal(const FILETIME* in, FILETIME* out)
{
	unsigned long long t = ((unsigned long long)in->dwHighDateTime << 32) | in->dwLowDateTime;
	long long off = LocalOffset((long long)(t / 10000000ULL) - EPOCH_DIFF);
	t = (unsigned long long)((long long)t + off * 10000000LL);
	out->dwLowDateTime = (DWORD)(t & 0xffffffffu);
	out->dwHighDateTime = (DWORD)(t >> 32);
	return TRUE;
}

BOOL PlatLocalFileTimeToFile(const FILETIME* in, FILETIME* out)
{
	unsigned long long t = ((unsigned long long)in->dwHighDateTime << 32) | in->dwLowDateTime;
	long long secs = (long long)(t / 10000000ULL) - EPOCH_DIFF;
	long long off = LocalOffset(secs - LocalOffset(secs));
	t = (unsigned long long)((long long)t - off * 10000000LL);
	out->dwLowDateTime = (DWORD)(t & 0xffffffffu);
	out->dwHighDateTime = (DWORD)(t >> 32);
	return TRUE;
}

void PlatLocalTime(SYSTEMTIME* st)
{
	struct timespec ts;
	clock_gettime(CLOCK_REALTIME, &ts);
	// PETER_TIME=seconds since 1970: a fixed start of the clock (the tests are then repeatable); it goes on with the clock of the program
	static long long fixedStart = -2;
	static long long realStart = 0;
	if (fixedStart == -2)
	{
		const char* e = getenv("PETER_TIME");
		fixedStart = (e && *e) ? atoll(e) : -1;
		realStart = PlatClockNs();
	}
	if (fixedStart >= 0)
	{
		// the virtual clock starts at one second, so it is the same in every run
		long long ns = fixedStart * 1000000000LL + (PlatClockIsVirtual() ? PlatClockNs() - 1000000000LL : PlatClockNs() - realStart);
		ts.tv_sec = (time_t)(ns / 1000000000LL);
		ts.tv_nsec = (long)(ns % 1000000000LL);
	}
	time_t t = ts.tv_sec;
	struct tm tmv;
	localtime_r(&t, &tmv);
	st->wYear = (WORD)(tmv.tm_year + 1900);
	st->wMonth = (WORD)(tmv.tm_mon + 1);
	st->wDayOfWeek = (WORD)tmv.tm_wday;
	st->wDay = (WORD)tmv.tm_mday;
	st->wHour = (WORD)tmv.tm_hour;
	st->wMinute = (WORD)tmv.tm_min;
	st->wSecond = (WORD)tmv.tm_sec;
	st->wMilliseconds = (WORD)(ts.tv_nsec / 1000000);
}

BOOL PlatSetLocalTime(const SYSTEMTIME*) { return FALSE; }		// a program must not set the clock of the device

__int64 PlatCounter()
{
	return PlatClockNs();
}
__int64 PlatCounterFreq() { return 1000000000LL; }

// ---------------------------------------------------------------------------------------------------------------------
// other

// The dialog of a file (open / save) of a program.  There is no window of the system for it here, so the name is chosen without asking, which is enough for
// the programs that save and load their state (a game with files *.sav):
//   save: the name that the program proposes, or "SaveGame" with the extension of the first mask of the filter;
//   open: the proposed name when that file exists, otherwise the newest file of the first mask in the folder (FALSE when there is none).
// The folder is the one that the program gives, or the current one.  The filter is a list of pairs "text\0mask\0" ended with an empty text.
BOOL PlatFileDialog(BOOL save, const char*, const char* filter, const char* initialDir, char* name, int size)
{
	if (!name || size < 2) return FALSE;
	std::string mask = "*.*";
	if (filter && filter[0])
	{
		const char* m = filter + strlen(filter) + 1;			// the mask after the text
		std::string first(m);
		size_t semi = first.find(';');
		if (semi != std::string::npos) first = first.substr(0, semi);
		if (!first.empty()) mask = first;
	}
	std::string ext;
	{
		size_t dot = mask.rfind('.');
		if (dot != std::string::npos && mask.find('*', dot) == std::string::npos) ext = mask.substr(dot + 1);
	}

	std::string dir(initialDir ? initialDir : "");
	if (!dir.empty() && dir[dir.size() - 1] != '\\' && dir[dir.size() - 1] != '/') dir += '/';
	std::string proposed(name);
	bool absolute = !proposed.empty() && (proposed[0] == '/' || proposed[0] == '\\' || (proposed.size() > 1 && proposed[1] == ':'));
	std::string path = absolute ? proposed : dir + proposed;

	if (save)
	{
		if (proposed.empty()) path = dir + "SaveGame" + (ext.empty() ? "" : "." + ext);
	}
	else
	{
		if (proposed.empty() || PlatFileAttr(path.c_str()) < 0)
		{
			PlatFindData fd;
			void* f = PlatFindFirst((dir + mask).c_str(), &fd);
			std::string best;
			unsigned long long bestTime = 0;
			for (BOOL ok = (f != NULL); ok; ok = PlatFindNext(f, &fd))
			{
				if (fd.attr & FILE_ATTRIBUTE_DIRECTORY) continue;
				unsigned long long t = ((unsigned long long)fd.write.dwHighDateTime << 32) | fd.write.dwLowDateTime;
				if (best.empty() || t > bestTime) { best = fd.name; bestTime = t; }
			}
			if (f) PlatFindClose(f);
			if (best.empty()) return FALSE;
			path = dir + best;
		}
	}
	if ((int)path.size() + 1 > size) return FALSE;
	snprintf(name, size, "%s", path.c_str());
	return TRUE;
}

BOOL PlatRunProgram(const char* commandLine, BOOL wait, int* exitCode)
{
#ifdef __ANDROID__
	return FALSE;
#else
	std::string cmd = commandLine ? commandLine : "";
#ifdef _WIN32
	if (!wait) cmd = "start /b " + cmd;
#else
	if (!wait) cmd += " &";
#endif
	int r = system(cmd.c_str());
	if (r == -1) return FALSE;
	if (exitCode) *exitCode = wait ? WEXITSTATUS(r) : 0;
	return TRUE;
#endif
}

int PlatLanguage()
{
	const char* l = getenv("LC_ALL");
	if (!l || !*l) l = getenv("LANG");
	if (!l) return 9;
	if (!strncmp(l, "cs", 2)) return 5;
	if (!strncmp(l, "sk", 2)) return 0x1b;
	if (!strncmp(l, "de", 2)) return 7;
	if (!strncmp(l, "fr", 2)) return 12;
	if (!strncmp(l, "pl", 2)) return 0x15;
	if (!strncmp(l, "ru", 2)) return 0x19;
	if (!strncmp(l, "es", 2)) return 0x0a;
	if (!strncmp(l, "it", 2)) return 0x10;
	if (!strncmp(l, "hu", 2)) return 0x0e;
	return 9;
}

#ifndef PET_BACKEND_ANDROID
BOOL PlatTextDialog(const char*, const char*, const char*, const char*, const char*, char*, int) { return FALSE; }
#endif

void PlatEnumFonts(CString& list) { list.Empty(); }

#ifndef PET_BACKEND_MESSAGES
int PlatMessageBox(const char* text, const char* title, int flags)
{
	fprintf(stderr, "[%s] %s\n", title ? title : "", text ? text : "");
	switch (flags & 0xf)
	{
	case 2: return 3;		// abort, retry, ignore: abort
	case 3: return 6;		// yes, no, cancel: yes
	case 4: return 6;		// yes, no: yes
	case 5: return 4;		// retry, cancel: retry
	}
	return 1;
}
#endif

#ifndef PET_BACKEND_ANDROID				// Android: Java ends the process (PlatAndroid.cpp)
void PlatExit(int code)
{
	fflush(NULL);
	_exit(code);				// the global objects of the runtime are not destroyed: the program has released what it uses
}
#endif
