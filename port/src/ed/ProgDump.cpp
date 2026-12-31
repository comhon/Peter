// The state of the program that is being edited, as a text file: the lessons of the application read it to check what the learner has done.
// New file of the port.  The editor writes it when the shell sends the command IDN_DUMPPROG (the shell gets the name of the file in the
// message "DUMP <file>").
//
//   PETERDUMP 1
//   mode <0|1>                          1 = a program is open in the editor
//   main <index>                        the main function (in BufObj)
//   edit <mode> <buf> <item>            what the editing window shows now (EditMode, EditBuf, EditItem)
//   <buf> <index> <depth> <func> <param> <refBuf> <refIndex> <datBuf> <datIndex> <changed> TAB <name>      one element of a tree
//   end
//
// <buf> is 0..5 (BufIntID..BufStrID), <func> the IDF_ number of the element (see resource.h), <param> its flags (PR_OFF = turned off ...),
// <changed> the number of the pixels of an item (an icon) that differ from the empty square (the icon 0): 0 = nothing drawn; -1 when the element is not an icon.
#include "Main.h"
#include <string>
#include <vector>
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

// the index of the main function (in BufObj): the one that owns the item 0 of the local buffer.  The editor itself computes it only when it saves
// (ProgFile::MainFnc), so it can be out of date: this is computed anew.  -1 when there is none.
int ProgMainIndex()
{
	int m = BufObj.SrcDat(BufLocID, 0);
	return BufObj.IsValid(m) ? m : -1;
}

// the title of the program: the name of its main function (the title of the window of the program); empty when it has none
std::string ProgMainName()
{
	return NameOf(BufObj, ProgMainIndex());
}

// the name of the main function in one language of the program (the texts of a language are in the code page of that language), UTF-8; empty when the
// program has no name in this language (there is no fall back to another language: the label of an exported application has its own default)
std::string ProgMainNameIn(int lang)
{
	std::string r;
	int mi = ProgMainIndex();
	if (mi < 0 || lang < 0 || lang >= JAZYKNUM) return r;
	int ti = BufObj.GetText(mi);
	if (!Text.IsValid(ti)) return r;
	const CText& t = Text.Get(ti).MultiText(lang);
	int n = t.Length();
	if (n <= 0) return r;
	std::vector<WCHAR> w(n + 1);
	int m = ::MultiByteToWideChar(JazykInfo[lang].CodePage, 0, (LPCTSTR)t, n, &w[0], n);
	for (int i = 0; i < m; i++) PutUtf8(r, w[i] < 32 ? ' ' : w[i]);
	return r;
}

// for the tests of the icons: the pixels of an icon (0xAARRGGBB, the icon is stored from the bottom)
static void DumpIconPixels(FILE* f, int index)
{
	if (!Icon.IsValid(index)) { fprintf(f, "iconpix %d none\n", index); return; }
	CIcon ico = Icon.Get(index);
	const BYTE* src = ico.DataData();
	fprintf(f, "iconpix %d\n", index);
	for (int y = 0; y < ICONHEIGHT; y++)
	{
		for (int x = 0; x < ICONWIDTH; x++)
		{
			BYTE c = src[(ICONHEIGHT - 1 - y)*ICONWIDTH + x];
			unsigned int px = 0;
			if (c != BackCol) { const RGBQUAD& q = StdBitmapInfo->bmiColors[c]; px = 0xff000000u | ((unsigned)q.rgbRed << 16) | ((unsigned)q.rgbGreen << 8) | q.rgbBlue; }
			fprintf(f, "%08x ", px);
		}
		fprintf(f, "\n");
	}
}

static int ItemChanged(CBufProg& buf, int index)
{
	const PROGITEM& it = buf[index];
	if ((it.DatBlok != BufIcoID) || !Icon.IsValid(it.DatIndex) || !Icon.IsValid(0)) return -1;
	CIcon ico = Icon.Get(it.DatIndex);
	CIcon empty = Icon.Get(0);
	const BYTE* d = ico.DataData();
	const BYTE* e = empty.DataData();
	if (d == NULL || e == NULL) return -1;
	int n = 0;
	for (int i = 0; i < ICONSIZE; i++) if (d[i] != e[i]) n++;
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
			ItemChanged(buf, index), NameOf(buf, index).c_str());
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
		fprintf(f, "main %d\nedit %d %d %d\n", ProgMainIndex(), EditMode, EditBuf, EditItem);
		if (getenv("PETER_ED_DUMP_ICONS"))
		{
			int mi = BufObj.GetIcon(ProgMainIndex());
			fprintf(f, "icons count %d resolved %d own %d title %s\n", Icon.Num(), mi, (int)BufObj[ProgMainIndex()].Icon, ProgMainName().c_str());
			for (int l = 0; l < JAZYKNUM; l++) if (!ProgMainNameIn(l).empty()) fprintf(f, "label %s %s\n", JazykInfo[l].Name, ProgMainNameIn(l).c_str());
			DumpIconPixels(f, 0);
			if (mi > 0) DumpIconPixels(f, mi);
		}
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
