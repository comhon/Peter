// peterrt: runs a Peter program (an exe made by the editor of Peter, or the data of a program) on the portable runtime.
// This is the headless runner (no window): it is meant for tests.  Environment:
//   PETER_FRAMES=n     ends the program after n timer ticks
//   PETER_DUMP=prefix  writes the display into prefix-NNNN.ppm every PETER_DUMP_EVERY ticks (default 1)
#include <stdio.h>
#include <string.h>
#include <unistd.h>

int PeterMain(const char* programFile, const char* commandLine);

int main(int argc, char** argv)
{
	if (argc < 2)
	{
		fprintf(stderr, "usage: peterrt program [parameters]\n");
		return 2;
	}

	char cmd[1024] = "";
	for (int i = 2; i < argc; i++)
	{
		if (i > 2) strncat(cmd, " ", sizeof(cmd) - strlen(cmd) - 1);
		strncat(cmd, argv[i], sizeof(cmd) - strlen(cmd) - 1);
	}

	int code = PeterMain(argv[1], cmd);
	fflush(NULL);
	_exit(code);				// the global objects of the runtime are not destroyed (the program has released what it uses)
}
