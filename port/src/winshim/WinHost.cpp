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

extern "C" int PetExportMakeKey(const char* file, const char* author);

int main(int argc, char** argv)
{
	// libpetedit --make-key FILE [NAME]: a new key for the applications that the editor makes (the Android application asks for it in its settings)
	if (argc >= 3 && !strcmp(argv[1], "--make-key")) return PetExportMakeKey(argv[2], argc > 3 ? argv[3] : NULL) ? 0 : 1;
	PetCommandLine = "peteredit";
	for (int i = 1; i < argc; i++) { PetCommandLine += ' '; PetCommandLine += argv[i]; }
	return WinMain(NULL, NULL, (LPSTR)PetCommandLine.c_str(), 1);
}

__attribute__((weak)) HWND GetWindow(HWND, UINT) { PetShimMissing("GetWindow"); return NULL; }
