// "Make a program": the program of the game as a separate EXE (Windows), APK (Android) or ELF (Linux).
// New file of the port; the work is done by the library of the exports (src/export, PetExportC.h).
#include "Main.h"
#include <string.h>
#include "../export/PetExportC.h"
#include <string>
#include <vector>

#ifdef __linux__
extern "C" void PetShellShare(const char* path);			// the shim: the application around the editor (Android) hands the file over
#endif
int ProgMainIndex();							// ProgDump.cpp: the index of the main function (the icon and the title of the program are its)
std::string ProgMainName();
std::string ProgMainNameIn(int lang);			// ... its name in a language of the program (UTF-8, empty = none)

// the languages of the program and the languages of the phone (the folders of resources of an APK: values-cs...; the same list as android/game-locales.txt)
static const struct { int Lang; const char* Locale; } MakeLocales[] =
{
	{ JAZYKARA, "ar" }, { JAZYKBUL, "bg" }, { JAZYKCZ, "cs" }, { JAZYKDAN, "da" }, { JAZYKGER, "de" }, { JAZYKREC, "el" }, { JAZYKSPA, "es" }, { JAZYKFIN, "fi" },
	{ JAZYKFRA, "fr" }, { JAZYKHEB, "he" }, { JAZYKHEB, "iw" }, { JAZYKMAD, "hu" }, { JAZYKISL, "is" }, { JAZYKITA, "it" }, { JAZYKHOL, "nl" }, { JAZYKNOR, "nb" },
	{ JAZYKNOR, "no" }, { JAZYKPOL, "pl" }, { JAZYKPOR, "pt" }, { JAZYKRUM, "ro" }, { JAZYKRUS, "ru" }, { JAZYKSRB, "sr" }, { JAZYKSRB, "hr" }, { JAZYKSLO, "sk" },
	{ JAZYKALB, "sq" }, { JAZYKSWE, "sv" }, { JAZYKTUR, "tr" }, { JAZYKVIE, "vi" },
};

/////////////////////////////////////////////////////////////////////////////
// texts (English, Czech; other languages show the English ones)

typedef struct MKTEXT_
{
	short		Id;
	const char*	Eng;
	const char*	Cz;
} MKTEXT;

#define MK(id, eng, cz) { id, eng, cz },
static const MKTEXT MakeTexts[] =
{
#include "TextMake.inc"
};
#undef MK

BOOL ProgMakeText(int id, CText* text)
{
	for (int i = 0; i < (int)(sizeof(MakeTexts)/sizeof(MakeTexts[0])); i++)
	{
		if (MakeTexts[i].Id == id)
		{
			text->Set((Jazyk == JAZYKCZ || Jazyk == JAZYKSLO) ? MakeTexts[i].Cz : MakeTexts[i].Eng);
			return TRUE;
		}
	}
	return FALSE;
}

static CText MakeText(int id)
{
	CText t;
	if (!ProgMakeText(id, &t)) t = _T("?");
	return t;
}

/////////////////////////////////////////////////////////////////////////////
// the dialog

enum { MK_EXE = 0, MK_APK = 1, MK_ELF = 2 };

static int			MakeTarget = MK_APK;		// the last target
static std::string	MakeProgram;				// the saved program (the file of the editor)
static std::string	MakeName;					// title
static std::string	MakePackage;				// package of the application
static std::string	MakeFile;					// the file to make
static std::string	MakeKey;					// the file with the key
static int			MakeAvail = 7;				// the targets that have a runtime
static BOOL			MakeFileEdited = FALSE;		// the user changed the name of the file
static BOOL			MakeSetting = FALSE;		// the dialog sets the fields itself
static std::string	MakeFileProposed;			// the file that the dialog proposed last

// the name of a file without the path and without the extension
static std::string BaseName(const std::string& file)
{
	size_t s = file.find_last_of("/\\");
	std::string n = file.substr(s == std::string::npos ? 0 : s + 1);
	size_t d = n.find_last_of('.');
	if ((d != std::string::npos) && (d > 0)) n.resize(d);
	return n;
}

// the folder for the programs: "Export" next to the folder of the programs (so the files do not mix with the programs)
static std::string ExportFolder()
{
	std::string p = (LPCTSTR)ProgramPath;
	while (!p.empty() && ((p[p.size() - 1] == '\\') || (p[p.size() - 1] == '/'))) p.resize(p.size() - 1);
#ifdef _WIN32
	const char* sep = "\\";
#else
	const char* sep = "/";
#endif
	size_t s = p.find_last_of("/\\");
	if (s == std::string::npos) return std::string("Export") + sep;
	std::string r = p.substr(0, s + 1) + "Export" + sep;
#ifndef _WIN32
	// the path of the programs is made by the original code with the Windows separator after the folder of the editor
	for (size_t i = 0; i < r.size(); i++) if (r[i] == '\\') r[i] = '/';
#endif
	return r;
}

static std::string DefaultFile(int target)
{
	static const char* ext[] = { ".exe", ".apk", ".elf" };
	std::string n = MakeName;
	for (size_t i = 0; i < n.size(); i++) if (strchr("\\/:*?\"<>|", n[i]) || (unsigned char)n[i] < 32) n[i] = '_';		// characters that a file name cannot have
	return ExportFolder() + n + ext[target];
}

// the fields of the dialog have the code page of the editor (its language), the name, the package and the paths of this file are UTF-8 (the application and
// the file system): the texts are converted at the border (without it a letter with an accent was shown as two wrong letters)
static std::string Utf8ToDialog(const std::string& u)
{
	if (u.empty()) return u;
	std::vector<WCHAR> w(u.size() + 1);
	int n = ::MultiByteToWideChar(65001, 0, u.c_str(), (int)u.size(), &w[0], (int)w.size());
	if (n <= 0) return std::string();
	std::vector<char> b((size_t)n * 4 + 1);
	int m = ::WideCharToMultiByte(0, 0, &w[0], n, &b[0], (int)b.size() - 1, NULL, NULL);
	return std::string(&b[0], m > 0 ? (size_t)m : 0);
}

static std::string DialogToUtf8(const std::string& a)
{
	if (a.empty()) return a;
	std::vector<WCHAR> w(a.size() + 1);
	int n = ::MultiByteToWideChar(0, 0, a.c_str(), (int)a.size(), &w[0], (int)w.size());
	if (n <= 0) return std::string();
	std::vector<char> b((size_t)n * 4 + 1);
	int m = ::WideCharToMultiByte(65001, 0, &w[0], n, &b[0], (int)b.size() - 1, NULL, NULL);
	return std::string(&b[0], m > 0 ? (size_t)m : 0);
}

// the text of a field that was not changed by the user keeps the original (characters that the code page of the dialog does not have were shown as ?)
static std::string Unchanged(const std::string& shown, const std::string& original)
{
	return (shown == DialogToUtf8(Utf8ToDialog(original))) ? original : shown;
}

static std::string ItemText(HWND wnd, int id)
{
	char buf[2048];
	buf[0] = 0;
	::GetWindowText(::GetDlgItem(wnd, id), buf, sizeof(buf) - 1);
	return DialogToUtf8(buf);
}

static void SetItem(HWND wnd, int id, const std::string& text)
{
	::SetWindowText(::GetDlgItem(wnd, id), Utf8ToDialog(text).c_str());
}

static void SetItemId(HWND wnd, int id, int textid)
{
	CText t = MakeText(textid);
	::SetWindowText(::GetDlgItem(wnd, id), (LPCTSTR)t);
}

// the target changed: the fields that belong to it
static void MakeUpdate(HWND wnd)
{
	MakeSetting = TRUE;
	int target = MK_APK;
	if (::SendMessage(::GetDlgItem(wnd, IDC_MP_EXE), BM_GETCHECK, 0, 0)) target = MK_EXE;
	if (::SendMessage(::GetDlgItem(wnd, IDC_MP_ELF), BM_GETCHECK, 0, 0)) target = MK_ELF;
	MakeTarget = target;

	BOOL apk = (target == MK_APK);
	::EnableWindow(::GetDlgItem(wnd, IDC_MP_NAME), apk);
	::EnableWindow(::GetDlgItem(wnd, IDC_MP_PKG), apk);
	::EnableWindow(::GetDlgItem(wnd, IDC_MP_KEY), apk);

	if (!MakeFileEdited) { MakeFileProposed = DefaultFile(target); SetItem(wnd, IDC_MP_FILE, MakeFileProposed); }

	CText info = MakeText((target == MK_APK) ? IDN_MAKE_INFOAPK : ((target == MK_EXE) ? IDN_MAKE_INFOEXE : IDN_MAKE_INFOELF));
	if (!(MakeAvail & (1 << ((target == MK_ELF) ? 0 : ((target == MK_EXE) ? 1 : 2)))))
	{
		info = MakeText(IDN_MAKE_NORUNTIME) + CText(_T(" ")) + CText(PetExportDefaultRuntimes());
	}
	::SetWindowText(::GetDlgItem(wnd, IDC_MP_INFO), (LPCTSTR)info);
	MakeSetting = FALSE;
}

static LRESULT CALLBACK MakeProc(HWND wnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
	switch (msg)
	{
	case WM_INITDIALOG:
		{
			CText t = MakeText(IDN_MAKE_TITLE);
			::SetWindowText(wnd, (LPCTSTR)t);
			SetItemId(wnd, IDC_MP_TARGET, IDN_MAKE_TARGET);
			SetItemId(wnd, IDC_MP_EXE, IDN_MAKE_EXE);
			SetItemId(wnd, IDC_MP_APK, IDN_MAKE_APK);
			SetItemId(wnd, IDC_MP_ELF, IDN_MAKE_ELF);
			SetItemId(wnd, IDC_MP_NAMEL, IDN_MAKE_NAME);
			SetItemId(wnd, IDC_MP_PKGL, IDN_MAKE_PACKAGE);
			SetItemId(wnd, IDC_MP_FILEL, IDN_MAKE_FILE);
			SetItemId(wnd, IDC_MP_KEYL, IDN_MAKE_KEY);
			SetItemId(wnd, IDOK, IDN_MAKE_OK);
			SetItemId(wnd, IDCANCEL, IDN_MAKE_CANCEL);
			SetItem(wnd, IDC_MP_NAME, MakeName);
			SetItem(wnd, IDC_MP_PKG, MakePackage);
			SetItem(wnd, IDC_MP_KEY, MakeKey);
			int id = (MakeTarget == MK_EXE) ? IDC_MP_EXE : ((MakeTarget == MK_ELF) ? IDC_MP_ELF : IDC_MP_APK);
			::SendMessage(::GetDlgItem(wnd, id), BM_SETCHECK, 1, 0);
			MakeFileEdited = FALSE;
			MakeUpdate(wnd);
			CenterWindow(wnd, MainFrame);
		}
		return TRUE;

	case WM_COMMAND:
		switch (LOWORD(wParam))
		{
		case IDC_MP_EXE:
		case IDC_MP_APK:
		case IDC_MP_ELF:
			if ((HIWORD(wParam) == BN_CLICKED) || (HIWORD(wParam) == 0))
			{
				MakeUpdate(wnd);
				return TRUE;
			}
			break;

		case IDC_MP_NAME:
			if ((HIWORD(wParam) == EN_CHANGE) && !MakeSetting)
			{
				std::string n = ItemText(wnd, IDC_MP_NAME);
				MakeSetting = TRUE;
				if (!n.empty()) SetItem(wnd, IDC_MP_PKG, std::string(PetExportPackageName(n.c_str())));
				MakeSetting = FALSE;
			}
			break;

		case IDC_MP_FILE:
			if ((HIWORD(wParam) == EN_CHANGE) && !MakeSetting) MakeFileEdited = TRUE;
			break;

		case IDOK:
			MakeName = Unchanged(ItemText(wnd, IDC_MP_NAME), MakeName);
			MakePackage = ItemText(wnd, IDC_MP_PKG);
			MakeFile = Unchanged(ItemText(wnd, IDC_MP_FILE), MakeFileProposed);
			MakeKey = ItemText(wnd, IDC_MP_KEY);
			MakeUpdate(wnd);
			::EndDialog(wnd, IDOK);
			return TRUE;

		case IDCANCEL:
			::EndDialog(wnd, IDCANCEL);
			return TRUE;
		}
		break;
	}
	return FALSE;
}

/////////////////////////////////////////////////////////////////////////////
// the icon of the program as pixels 0xAARRGGBB (the application gets it); FALSE = no icon

static BOOL MakeIcon(unsigned int* pixels)
{
	int mainIndex = ProgMainIndex();
	if (mainIndex < 0 || !Icon.IsValid(BufObj.GetIcon(mainIndex))) return FALSE;
	CIcon ico = Icon.Get(BufObj.GetIcon(mainIndex));
	if (!ico.CopyWrite() || !ico.DeComp()) return FALSE;
	const BYTE* src = ico.DataData();
	for (int y = 0; y < ICONHEIGHT; y++)
	{
		for (int x = 0; x < ICONWIDTH; x++)
		{
			BYTE c = src[(ICONHEIGHT - 1 - y)*ICONWIDTH + x];		// the icon is stored from the bottom
			unsigned int px = 0;
			if (c != BackCol)
			{
				const RGBQUAD& q = StdBitmapInfo->bmiColors[c];
				px = 0xff000000u | ((unsigned int)q.rgbRed << 16) | ((unsigned int)q.rgbGreen << 8) | q.rgbBlue;
			}
			pixels[y*ICONWIDTH + x] = px;
		}
	}
	return TRUE;
}

/////////////////////////////////////////////////////////////////////////////
// the command

void ProgMakeOnMake()
{
// the editor has to be in the mode of editing of a program
	if (!ProgMode) return;

	PreviewStop();

// the program has to be saved: the exported program is the saved one
	if (Modi) ProgFile::SaveMaxi();
	if (Modi) return;

	MakeProgram = (LPCTSTR)JmenoLoad;
	MakeName = ProgMainName();		// the title of the application: the name of the program as the window of the program has it ...
	if (MakeName.empty()) MakeName = BaseName(MakeProgram);		// ... or the name of the file
	std::string proposedName = MakeName;
	{	// the identification does not depend on the language of the editor: it is made of the English name of the program when it has one
		std::string en = ProgMainNameIn(JAZYKENG);
		MakePackage = PetExportPackageName(en.empty() ? MakeName.c_str() : en.c_str());
	}
	if (MakeKey.empty()) MakeKey = PetExportDefaultKeyFile();
	MakeAvail = PetExportAvailable(NULL);

	if (::DialogBoxParam(hInstance, MAKEINTRESOURCE(IDN_MAKEPROG), MainFrame, (DLGPROC)MakeProc, 0) != IDOK) return;

	static const char* targets[] = { "exe", "apk", "elf" };
	unsigned int icon[ICONWIDTH*ICONHEIGHT];
	PetExportJobC job;
	memset(&job, 0, sizeof(job));
	job.target = targets[MakeTarget];
	job.program = MakeProgram.c_str();
	job.out = MakeFile.c_str();
	job.name = MakeName.c_str();
	// the title of the application in the language of the phone: when the title was not changed in the dialog, every language that the name of the program
	// has a text in gives its own (an English phone shows "Ants", a Czech one "Mravenci"), the others show the English one
	std::string labels, en;			// (the job points into them: they live until the export is done)
	if (MakeName == proposedName)
	{
		en = ProgMainNameIn(JAZYKENG);
		if (!en.empty()) job.name = en.c_str();
		for (size_t i = 0; i < sizeof(MakeLocales) / sizeof(MakeLocales[0]); i++)
		{
			std::string n = ProgMainNameIn(MakeLocales[i].Lang);
			if (!n.empty()) { labels += MakeLocales[i].Locale; labels += '='; labels += n; labels += '\n'; }
		}
		if (!labels.empty()) job.labels = labels.c_str();
	}
	job.package = MakePackage.c_str();
	job.keyFile = MakeKey.c_str();
	job.author = "Peter author";
	if (MakeIcon(icon)) { job.icon = icon; job.iconW = ICONWIDTH; job.iconH = ICONHEIGHT; }

	char err[512];
	::SetCursor(CurWait);
	int ok = PetExportRun(&job, err, sizeof(err));
	::SetCursor(CurArrow);

#ifdef __linux__
	if (ok) PetShellShare(MakeFile.c_str());
#endif
	CText msg = MakeText(ok ? IDN_MAKE_DONE : IDN_MAKE_FAIL);
	msg += _T("\n");
	msg += ok ? MakeFile.c_str() : err;
	::MessageBox(MainFrame, (LPCTSTR)msg, (LPCTSTR)MakeText(IDN_MAKE_TITLE), MB_OK | (ok ? MB_ICONINFORMATION : MB_ICONERROR));
}
