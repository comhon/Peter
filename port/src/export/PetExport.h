// Making separate programs from a program of Peter: a program for Windows (EXE), Linux (ELF) or Android (APK).
// The runtime of every system is a file of its own ("the player"); the program is attached to the end of it (EXE, ELF), or goes into
// the assets of the template of the application (APK).  The runtime finds the program by itself (PetOpenProgram in rt/Main.cpp).
#ifndef PETEXPORT_H
#define PETEXPORT_H

#include "PetApk.h"

// the data of a program from a file of the editor (an exe with the section .petprg, the data of the program alone, a program made by this tool)
bool PetReadProgram(const std::string& file, Bytes* data, std::string* err);

// the player with the program attached: out = player + data + length (8 bytes) + "PetPrg\1\2"
bool PetAttachProgram(const std::string& playerFile, const Bytes& program, const std::string& outFile, std::string* err);

// an APK from the template of the game: name = the label under the icon, package = the identification of the application ("io.example.mygame"),
// icon = 32x32 pixels 0xAARRGGBB or NULL (the icon of the template stays); labels = the label in the languages of the phone (see PetExportJob), the others
// get name
bool PetMakeApk(const std::string& templateApk, const Bytes& program, const std::string& name, const std::string& package,
				const std::vector<std::pair<std::string, std::string> >& labels,
				const uint32_t* icon, int iconW, int iconH, const PetApkKey& key, const std::string& outFile, std::string* err);

std::string PetPackageName(const std::string& programName);		// "io.github.peter.games.<name>" from any name

bool PetReadFile(const std::string& file, Bytes* data);
bool PetWriteFile(const std::string& file, const Bytes& data, bool executable = false);

// where the runtimes are: dir/linux-x86_64/peter, dir/windows-x86/peter.exe (+ SDL2.dll), dir/android/peter-game.apk
struct PetRuntimes
{
	std::string dir;
	std::string Linux() const { return dir + "/linux-x86_64/peter"; }
	std::string Windows() const { return dir + "/windows-x86/peter.exe"; }
	std::string WindowsDll() const { return dir + "/windows-x86/SDL2.dll"; }
	std::string AndroidApk() const { return dir + "/android/peter-game.apk"; }
};


// a whole job, the way the editor and petmake do it: the target "elf", "exe" or "apk"
struct PetExportJob
{
	std::string target, program, out;		// the program is a file of the editor (see PetReadProgram)
	std::string name, package;				// the title and the identification of the application (APK); empty = from the name of the file
	std::vector<std::pair<std::string, std::string> > labels;	// the title in other languages (APK): the language of the phone as the folders of resources have it ("cs", "de"...) and the title
	std::vector<uint32_t> icon;				// the icon of the application, iconW x iconH pixels 0xAARRGGBB (APK); empty = the icon of the template
	int iconW = 0, iconH = 0;
	std::string runtimes;					// the folder of the runtimes (PetRuntimes); empty = PetDefaultRuntimes()
	std::string keyFile;					// the key of the author of the applications (APK); empty = PetDefaultKeyFile()
	std::string author;						// the name in a new key
	bool makeKey = true;					// make the key when the file does not exist
};
bool PetMakeProgram(const PetExportJob& job, std::string* err);

std::string PetDefaultKeyFile();			// $PETER_KEY, or .peter/android.key in the home folder of the user
std::string PetDefaultRuntimes();			// $PETER_RUNTIMES, or "runtimes" next to the program, or ../share/peter/runtimes
bool PetFileExists(const std::string& file);
bool PetMakeDirs(const std::string& dir);	// the folder and its parents

#endif
