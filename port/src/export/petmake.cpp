// petmake: makes a separate program (EXE, ELF, APK) from a program of Peter, and a key for the applications.
//   petmake elf   program.exe -o out [--runtimes DIR]
//   petmake exe   program.exe -o out.exe [--runtimes DIR]
//   petmake apk   program.exe -o out.apk [--runtimes DIR] [--name "Title"] [--package io.example.game] --key keyfile
//   petmake key   keyfile ["Name of the author"]      makes the key (once; keep the file safe: it is needed for every update of the applications)
//   petmake extract program.exe out.bin               the data of the program alone
//   petmake sign in.apk out.apk keyfile               signs an APK (v1 and v2) with the key
#include "PetExport.h"
#include <stdio.h>
#include <string.h>

static int Usage()
{
	fprintf(stderr, "usage: petmake elf|exe|apk program -o out [--runtimes DIR] [--name TITLE] [--package ID] [--key FILE]\n"
					"       petmake key FILE [AUTHOR]\n       petmake extract program out\n");
	return 2;
}

int main(int argc, char** argv)
{
	if (argc < 3) return Usage();
	std::string cmd = argv[1], err;
	if (cmd == "key")
	{
		PetApkKey k;
		if (!PetApkKeyMake(argc > 3 ? argv[3] : "Peter author", &k)) { fprintf(stderr, "cannot make the key\n"); return 1; }
		Bytes t; std::string s = PetApkKeyToText(k); t.assign(s.begin(), s.end());
		if (!PetWriteFile(argv[2], t)) { fprintf(stderr, "cannot write %s\n", argv[2]); return 1; }
		printf("the key is in %s\n", argv[2]);
		return 0;
	}
	if (cmd == "sign")
	{
		Bytes in, kt; PetApkKey key; ZipFile zip; Bytes out;
		if (argc < 5 || !PetReadFile(argv[2], &in) || !ZipRead(in, &zip, &err)) { fprintf(stderr, "%s\n", err.empty() ? "usage: petmake sign in.apk out.apk keyfile" : err.c_str()); return 1; }
		if (!PetReadFile(argv[4], &kt) || !PetApkKeyFromText(std::string(kt.begin(), kt.end()), &key)) { fprintf(stderr, "the key file is missing or damaged\n"); return 1; }
		if (!PetApkSign(zip, key, &out, &err) || !PetWriteFile(argv[3], out)) { fprintf(stderr, "%s\n", err.c_str()); return 1; }
		return 0;
	}
	if (cmd == "extract")
	{
		Bytes d;
		if (argc < 4 || !PetReadProgram(argv[2], &d, &err)) { fprintf(stderr, "%s\n", err.c_str()); return 1; }
		return PetWriteFile(argv[3], d) ? 0 : 1;
	}
	std::string prog = argv[2], out, name, package, keyFile;
	PetRuntimes rt; rt.dir = ".";
	for (int i = 3; i + 1 < argc; i += 2)
	{
		std::string a = argv[i];
		if (a == "-o") out = argv[i + 1]; else if (a == "--runtimes") rt.dir = argv[i + 1]; else if (a == "--name") name = argv[i + 1];
		else if (a == "--package") package = argv[i + 1]; else if (a == "--key") keyFile = argv[i + 1]; else return Usage();
	}
	if (out.empty()) return Usage();
	Bytes data;
	if (!PetReadProgram(prog, &data, &err)) { fprintf(stderr, "%s\n", err.c_str()); return 1; }
	bool ok = false;
	if (cmd == "elf") ok = PetAttachProgram(rt.Linux(), data, out, &err);
	else if (cmd == "exe")
	{
		ok = PetAttachProgram(rt.Windows(), data, out, &err);
		Bytes dll;
		if (ok && PetReadFile(rt.WindowsDll(), &dll))
		{
			size_t s = out.find_last_of("/\\");
			PetWriteFile((s == std::string::npos ? std::string() : out.substr(0, s + 1)) + "SDL2.dll", dll);
		}
	}
	else if (cmd == "apk")
	{
		Bytes kt; PetApkKey key;
		if (keyFile.empty() || !PetReadFile(keyFile, &kt) || !PetApkKeyFromText(std::string(kt.begin(), kt.end()), &key)) { fprintf(stderr, "the key file is missing or damaged (make one with: petmake key FILE)\n"); return 1; }
		if (name.empty()) { size_t s = prog.find_last_of("/\\"); name = prog.substr(s == std::string::npos ? 0 : s + 1); size_t d = name.find_last_of('.'); if (d != std::string::npos) name.resize(d); }
		if (package.empty()) package = PetPackageName(name);
		ok = PetMakeApk(rt.AndroidApk(), data, name, package, NULL, 0, 0, key, out, &err);
	}
	else return Usage();
	if (!ok) { fprintf(stderr, "%s\n", err.c_str()); return 1; }
	printf("made %s\n", out.c_str());
	return 0;
}
