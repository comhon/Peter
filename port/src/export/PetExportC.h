// The exports for programs that cannot use the C++ of the library (the editor is written for the compiler of the year 1998).
#ifndef PETEXPORTC_H
#define PETEXPORTC_H

#ifdef __cplusplus
extern "C" {
#endif

typedef struct PetExportJobC
{
	const char* target;			// "elf", "exe" or "apk"
	const char* program;		// the file of the editor
	const char* out;			// the file to make
	const char* name;			// title (APK), NULL = the name of the file
	const char* package;		// identification of the application (APK), NULL = from the name
	const unsigned int* icon;	// iconW x iconH pixels 0xAARRGGBB, or NULL
	int iconW, iconH;
	const char* runtimes;		// the folder of the runtimes, NULL = the default one
	const char* keyFile;		// the key of the author (APK), NULL = the default one; a missing file is made
	const char* author;			// name in a new key, NULL = "Peter author"
	const char* labels;			// the title in other languages (APK), UTF-8, lines "cs=Mravenci" (the language as the folders of resources have it); NULL = none
} PetExportJobC;

// 1 = made, 0 = failed (err = the reason)
int PetExportRun(const PetExportJobC* job, char* err, int errSize);

// a new key of the author in the file (1 = made); the file is not changed when the key cannot be made
int PetExportMakeKey(const char* file, const char* author);

// the defaults (the text stays valid until the next call)
const char* PetExportDefaultRuntimes(void);
const char* PetExportDefaultKeyFile(void);

// the identification of an application from a title ("io.github.peter.games.my_game"; the text stays valid until the next call)
const char* PetExportPackageName(const char* title);

// which targets can be made: bit 0 = ELF, bit 1 = EXE, bit 2 = APK (the runtime of the target exists)
int PetExportAvailable(const char* runtimes);

#ifdef __cplusplus
}
#endif
#endif
