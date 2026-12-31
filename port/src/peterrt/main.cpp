// peterrt: runs a Peter program (an exe made by the editor of Peter, or the data of a program) on the portable runtime.
// This is the headless runner (no window): it is meant for tests.  Environment:
//   PETER_FRAMES=n     ends the program after n timer ticks
//   PETER_DUMP=prefix  writes the display into prefix-NNNN.ppm every PETER_DUMP_EVERY ticks (default 1)
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <string>
#ifdef _WIN32
#include <windows.h>
#endif

int PeterMain(const char* programFile, const char* commandLine);

// the path of this executable, when it carries a program at its end (a program made by the editor: the runtime, the data of the
// program, the length of the data (8 bytes), "PetPrg\1\2"); an empty string when it does not
static std::string SelfProgram(const char* argv0)
{
	std::string self;
#ifdef _WIN32
	char b[4096];
	DWORD n = GetModuleFileNameA(NULL, b, sizeof(b));
	if (n > 0 && n < sizeof(b)) self.assign(b, n);
#else
	char b[4096];
	ssize_t n = readlink("/proc/self/exe", b, sizeof(b) - 1);
	if (n > 0) self.assign(b, (size_t)n);
#endif
	if (self.empty()) self = argv0 ? argv0 : "";
	FILE* f = self.empty() ? NULL : fopen(self.c_str(), "rb");
	if (!f) return "";
	unsigned char t[16];
	bool ok = fseek(f, -16, SEEK_END) == 0 && fread(t, 1, 16, f) == 16 && memcmp(t + 8, "PetPrg\1\2", 8) == 0;
	fclose(f);
	return ok ? self : "";
}

int main(int argc, char** argv)
{
	// a program made by the editor carries its program: all the arguments are then parameters of it
	std::string own = SelfProgram(argc > 0 ? argv[0] : NULL);
	int first = own.empty() ? 2 : 1;
	if (own.empty() && argc < 2)
	{
		fprintf(stderr, "usage: peterrt program [parameters]\n");
		return 2;
	}

	char cmd[1024] = "";
	for (int i = first; i < argc; i++)
	{
		if (i > first) strncat(cmd, " ", sizeof(cmd) - strlen(cmd) - 1);
		strncat(cmd, argv[i], sizeof(cmd) - strlen(cmd) - 1);
	}

	int code = PeterMain(own.empty() ? argv[1] : own.c_str(), cmd);
	fflush(NULL);
	_exit(code);				// the global objects of the runtime are not destroyed (the program has released what it uses)
}
