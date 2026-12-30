// What the generated headers do not have: names that are strings or macros of the Windows headers, written by hand.
#ifndef WINEXTRA_H
#define WINEXTRA_H

typedef struct tagPOINTS { SHORT x; SHORT y; } POINTS;

#define MAKELCID(lgid, srtid)	((DWORD)((((DWORD)((WORD)(srtid))) << 16) | ((DWORD)((WORD)(lgid)))))

#define IDC_STATIC				(-1)
#define STATUSCLASSNAME			"msctls_statusbar32"
#define TOOLBARCLASSNAME		"ToolbarWindow32"
#define WC_LISTVIEW				"SysListView32"
#define WC_TREEVIEW				"SysTreeView32"
#define TM_PLAINTEXT			2

#define CreateWindow(cls, name, style, x, y, w, h, parent, menu, inst, par) \
	CreateWindowEx(0, cls, name, style, x, y, w, h, parent, menu, inst, par)

HWND GetWindow(HWND wnd, UINT cmd);
int lstrlenA(LPCSTR text);
int lstrlenW(const WCHAR* text);
#define lstrlen lstrlenA

// the editor has its own random number generator called rand; the one of the C library has another declaration
#define rand PetEditorRand

inline LONG InterlockedIncrement(LONG volatile* p) { return __sync_add_and_fetch(p, 1); }
inline LONG InterlockedDecrement(LONG volatile* p) { return __sync_sub_and_fetch(p, 1); }
#define DebugBreak() __builtin_trap()

#endif
