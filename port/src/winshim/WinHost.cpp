// The start of the editor on systems without Windows: main() calls the WinMain of the editor, and the functions of the shim that are not
// written yet report their names.
#include "WinShim.h"
#include <set>
#include <string>

void PetShimMissing(const char* name)
{
	static std::set<std::string> seen;
	if (seen.insert(name).second) fprintf(stderr, "winshim: %s is not implemented\n", name);
}

int WinMain(HINSTANCE, HINSTANCE, LPSTR, int);

static std::string PetCommandLine;
LPSTR GetCommandLine() { return (LPSTR)PetCommandLine.c_str(); }

int main(int argc, char** argv)
{
	PetCommandLine = "peteredit";
	for (int i = 1; i < argc; i++) { PetCommandLine += ' '; PetCommandLine += argv[i]; }
	return WinMain(NULL, NULL, (LPSTR)PetCommandLine.c_str(), 1);
}

__attribute__((weak)) HWND GetWindow(HWND, UINT) { PetShimMissing("GetWindow"); return NULL; }
