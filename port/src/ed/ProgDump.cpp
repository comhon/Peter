// The state of the program that is being edited, as a text file: the lessons of the application read it to check what the learner has done.
// New file of the port.  The editor writes it when the shell sends the command IDN_DUMPPROG (the shell gets the name of the file in the
// message "DUMP <file>").
//
//   PETERDUMP 1
//   mode <0|1>                          1 = a program is open in the editor
//   main <index>                        the main function (in BufObj)
//   edit <mode> <buf> <item>            what the editing window shows now (EditMode, EditBuf, EditItem)
//   <buf> <index> <depth> <func> <param> <refBuf> <refIndex> <datBuf> <datIndex> <colors> TAB <name>      one element of a tree
//   end
//
// <buf> is 0..5 (BufIntID..BufStrID), <func> the IDF_ number of the element (see resource.h), <param> its flags (PR_OFF = turned off ...),
// <colors> the number of different colors in an item (an icon): 1 = a plain square, nothing drawn; -1 when the element is not an icon.
#include "Main.h"
#include <string>
#include <stdio.h>
#include <stdlib.h>

namespace ProgFile { extern int MainFnc; }

// Windows-1250 to Unicode (the characters from 0x80)
static const unsigned short Cp1250[128] = {
#include "cp1250.inc"
};

static void PutUtf8(std::string& s, unsigned c)
{
	if (c < 0x80) s += (char)c;
	else if (c < 0x800) { s += (char)(0xC0 | (c >> 6)); s += (char)(0x80 | (c & 0x3F)); }
	else { s += (char)(0xE0 | (c >> 12)); s += (char)(0x80 | ((c >> 6) & 0x3F)); s += (char)(0x80 | (c & 0x3F)); }
}

// the name of an element (the text of the editor is in Windows-1250, the dump is UTF-8; tabs and line ends become spaces)
static std::string NameOf(CBufProg& buf, int index)
{
	std::string r;
	int ti = buf.GetText(index);
	if (!Text.IsValid(ti)) return r;
	const CText& t = Text.GetTxt(ti);
	for (int i = 0; i < t.Length(); i++)
	{
		unsigned char c = (unsigned char)(((LPCTSTR)t)[i]);
		if (c < 32) c = ' ';
		if (c >= 0x80) PutUtf8(r, Cp1250[c - 0x80]);
		else r += (char)c;
	}
	return r;
}

static int ItemColors(CBufProg& buf, int index)
{
	const PROGITEM& it = buf[index];
	if ((it.DatBlok != BufIcoID) || !Icon.IsValid(it.DatIndex)) return -1;
	CIcon ico = Icon.Get(it.DatIndex);
	const BYTE* d = ico.DataData();
	if (d == NULL) return -1;
	bool used[256] = { false };
	int n = 0;
	for (int i = 0; i < ICONSIZE; i++) if (!used[d[i]]) { used[d[i]] = true; n++; }
	return n;
}

static void DumpTree(FILE* f, int b, int index, int depth)
{
	CBufProg& buf = BufProg[b];
	int guard = 0;
	while (buf.IsValid(index) && guard++ < 100000)
	{
		const PROGITEM& it = buf[index];
		fprintf(f, "%d %d %d %d %d %d %d %d %d %d\t%s\n", b, index, depth, it.Func, it.Param, it.RefBlok, it.RefIndex, it.DatBlok, it.DatIndex,
			ItemColors(buf, index), NameOf(buf, index).c_str());
		if (buf.IsValid(it.Child) && (depth < 64)) DumpTree(f, b, it.Child, depth + 1);
		index = it.Next;
	}
}

// writes the file; 1 = done
extern "C" int PetDumpProgram(const char* path)
{
	FILE* f = fopen(path, "wb");
	if (f == NULL) return 0;
	fprintf(f, "PETERDUMP 1\nmode %d\n", ProgMode ? 1 : 0);
	if (ProgMode)
	{
		fprintf(f, "main %d\nedit %d %d %d\n", ProgFile::MainFnc, EditMode, EditBuf, EditItem);
		for (int b = 0; b < PROGBUFNUM; b++) DumpTree(f, b, BufProg[b].First(), 0);
	}
	fprintf(f, "end\n");
	fclose(f);
	return 1;
}

#ifdef __linux__
extern "C" void PetShellMessage(const char* tag, const char* text);		// the shim: a message to the application around the editor
#endif

// the command IDN_DUMPPROG: the file is named by PETER_ED_DUMP (default: peter-editor.dump in the folder of temporary files)
void ProgDumpOnCommand()
{
	std::string path;
	const char* e = getenv("PETER_ED_DUMP");
	if (e != NULL && e[0] != 0) path = e;
	else
	{
		const char* t = getenv("TMPDIR");
		path = std::string((t != NULL && t[0] != 0) ? t : "/tmp") + "/peter-editor.dump";
	}
	std::string tmp = path + ".part";
	if (PetDumpProgram(tmp.c_str()) && rename(tmp.c_str(), path.c_str()) == 0)
	{
#ifdef __linux__
		PetShellMessage("DUMP", path.c_str());
#endif
	}
}

// the command IDN_REFRESHLIST
void ProgRefreshOnCommand()
{
	if (!ProgMode) SelectLoad();
}
