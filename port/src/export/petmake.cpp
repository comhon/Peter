// petmake: makes a separate program (EXE, ELF, APK) from a program of Peter, and a key for the applications.
//   petmake elf   program.exe -o out [--runtimes DIR]
//   petmake exe   program.exe -o out.exe [--runtimes DIR]
//   petmake apk   program.exe -o out.apk [--runtimes DIR] [--name "Title"] [--label cs="Název"]... [--package io.example.game] --key keyfile
//   petmake key   keyfile ["Name of the author"]      makes the key (once; keep the file safe: it is needed for every update of the applications)
//   petmake extract program.exe out.bin               the data of the program alone
//   petmake sign in.apk out.apk keyfile               signs an APK (v1 and v2) with the key
#include "PetExport.h"
#include <stdio.h>
#include <string.h>

static int Usage()
{
	fprintf(stderr, "usage: petmake elf|exe|apk program -o out [--runtimes DIR] [--name TITLE] [--label LANG=TITLE]... [--package ID] [--key FILE]\n"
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
	PetExportJob job;
	job.target = cmd; job.program = argv[2]; job.makeKey = false;
	job.runtimes = ".";
	for (int i = 3; i + 1 < argc; i += 2)
	{
		std::string a = argv[i];
		if (a == "-o") job.out = argv[i + 1]; else if (a == "--runtimes") job.runtimes = argv[i + 1]; else if (a == "--name") job.name = argv[i + 1];
		else if (a == "--package") job.package = argv[i + 1]; else if (a == "--key") job.keyFile = argv[i + 1];
		else if (a == "--label") { std::string l = argv[i + 1]; size_t eq = l.find('='); if (eq == std::string::npos || eq == 0) return Usage(); job.labels.push_back(std::make_pair(l.substr(0, eq), l.substr(eq + 1))); }
		else return Usage();
	}
	if (job.out.empty() || (cmd != "elf" && cmd != "exe" && cmd != "apk")) return Usage();
	if (cmd == "apk" && job.keyFile.empty()) { fprintf(stderr, "the key file is missing (make one with: petmake key FILE)\n"); return 1; }
	if (!PetMakeProgram(job, &err)) { fprintf(stderr, "%s\n", err.c_str()); return 1; }
	printf("made %s\n", job.out.c_str());
	return 0;
}
