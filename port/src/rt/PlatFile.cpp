// Files of the platform layer (POSIX, also Android; Windows gets its own branch when the Windows build is made).
#include "Main.h"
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
	// "C:" and the like: the drive letter means nothing here
	if ((path.size() >= 2) && (path[1] == ':') && (((path[0] | 0x20) >= 'a') && ((path[0] | 0x20) <= 'z')))
		path = path.substr(2);
	if (path.empty()) path = ".";
	struct stat st;
	if (stat(path.c_str(), &st) == 0) return path;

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

DWORD PlatTicks()
{
	struct timespec ts;
	clock_gettime(CLOCK_MONOTONIC, &ts);
	return (DWORD)(ts.tv_sec * 1000ULL + ts.tv_nsec / 1000000ULL);
}

void PlatMessage(const char* title, const char* text)
{
	fprintf(stderr, "%s: %s\n", title, text);
}

// the built-in data (filled in when the runtime needs them, see PlatRes.cpp when it exists)
BOOL PlatResource(int id, const char* type, const BYTE** data, int* size)
{
	return FALSE;
}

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

// TODO: MS ADPCM, IMA ADPCM and MP3 (the original asked the Windows codecs for it)
BOOL PlatAudioDecode(int format, const BYTE* data, int size, int sizeHead, BYTE** out, int* outSize, int* rate, int* channels, int* bits)
{
	return FALSE;
}
