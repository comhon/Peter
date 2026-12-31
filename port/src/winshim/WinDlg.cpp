// Dialogs of the Windows API: DialogBoxParam from the templates of the resources, the keyboard of a dialog (Tab, Enter, Esc), MessageBox,
// and the dialog of the selection of a file (GetOpenFileName, GetSaveFileName) made of the controls of the shim.
#include "WinCtlBase.h"
#include <string.h>
#include <stdio.h>
#include <algorithm>
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>
#include <limits.h>

using namespace petctl;

PetFont* PetDialogFont() { return (PetFont*)GetStockObject(17); }

// the dialog units: 4 units to the width of a character, 8 to the height
static int BaseX() { return 6; }
static int BaseY() { return 13; }
static int DuX(int v) { return (v * BaseX() + 2) / 4; }
static int DuY(int v) { return (v * BaseY() + 4) / 8; }

namespace
{
const char* DialogClass = "#32770";

bool IsDescendant(PetWnd* w, PetWnd* anc) { for (; w; w = w->parent) if (w == anc) return true; return false; }

std::vector<PetWnd*> TabList(PetWnd* dlg)
{
	std::vector<PetWnd*> v;
	for (size_t i = 0; i < dlg->kids.size(); i++)
	{
		PetWnd* k = dlg->kids[i];
		if (k->visible && k->enabled && (k->style & WS_TABSTOP)) v.push_back(k);
	}
	return v;
}

PetWnd* ChildOf(PetWnd* dlg, PetWnd* w) { while (w && w->parent != dlg) w = w->parent; return w; }

bool IsPushButton(PetWnd* w)
{
	if (strcasecmp(w->cls.c_str(), "BUTTON") != 0) return false;
	int t = (int)(w->style & 0xF);
	return t == BS_PUSHBUTTON || t == BS_DEFPUSHBUTTON || t == BS_OWNERDRAW;
}

void SetDefault(PetWnd* dlg, int id)
{
	dlg->dlgDefault = (HWND)(UINT_PTR)id;
	for (size_t i = 0; i < dlg->kids.size(); i++)
	{
		PetWnd* k = dlg->kids[i];
		if (strcasecmp(k->cls.c_str(), "BUTTON") != 0) continue;
		int t = (int)(k->style & 0xF);
		if (t == BS_PUSHBUTTON || t == BS_DEFPUSHBUTTON)
			SendMessage((HWND)k, BM_SETSTYLE, (k->id == (UINT_PTR)id) ? BS_DEFPUSHBUTTON : BS_PUSHBUTTON, TRUE);
	}
}

int DefaultId(PetWnd* dlg)
{
	if (dlg->dlgDefault) return (int)(UINT_PTR)dlg->dlgDefault;
	for (size_t i = 0; i < dlg->kids.size(); i++)
		if (strcasecmp(dlg->kids[i]->cls.c_str(), "BUTTON") == 0 && (dlg->kids[i]->style & 0xF) == BS_DEFPUSHBUTTON) return (int)dlg->kids[i]->id;
	return IDOK;
}

// the keyboard of a dialog: gives true when the message is used
bool DialogKey(PetWnd* dlg, const MSG* msg)
{
	PetWnd* t = W(msg->hwnd);
	if (!t || !IsDescendant(t, dlg) || t == dlg) { if (t != dlg) return false; }
	if (msg->message != WM_KEYDOWN && msg->message != WM_CHAR && msg->message != WM_KEYUP) return false;
	LRESULT code = t == dlg ? 0 : SendMessage((HWND)t, WM_GETDLGCODE, msg->wParam, (LPARAM)msg);
	if (msg->message == WM_CHAR)
	{
		// the characters of the control keys are used by the dialog
		if ((msg->wParam == 9 && !(code & DLGC_WANTTAB)) || (msg->wParam == 27 && !(code & DLGC_WANTALLKEYS)) || (msg->wParam == 13 && !(code & (DLGC_WANTALLKEYS | DLGC_WANTMESSAGE)) && !IsPushButton(t))) return true;
		return false;
	}
	if (msg->message == WM_KEYUP) return false;
	int vk = (int)msg->wParam;
	if (vk == VK_TAB && !(code & (DLGC_WANTTAB | DLGC_WANTALLKEYS)))
	{
		std::vector<PetWnd*> v = TabList(dlg);
		if (v.empty()) return true;
		PetWnd* cur = ChildOf(dlg, PetFocus);
		size_t i = 0;
		bool found = false;
		for (; i < v.size(); i++) if (v[i] == cur) { found = true; break; }
		bool back = PetKeyDown(VK_SHIFT);
		size_t n = found ? (back ? (i + v.size() - 1) % v.size() : (i + 1) % v.size()) : 0;
		PetWnd* target = v[n];
		SetFocus((HWND)target);
		if (strcasecmp(target->cls.c_str(), "EDIT") == 0) SendMessage((HWND)target, EM_SETSEL, 0, -1);
		return true;
	}
	if (vk == VK_ESCAPE && !(code & DLGC_WANTALLKEYS))
	{
		SendMessage((HWND)dlg, WM_COMMAND, MAKEWPARAM(IDCANCEL, BN_CLICKED), (LPARAM)GetDlgItem((HWND)dlg, IDCANCEL));
		return true;
	}
	if (vk == VK_RETURN && !(code & (DLGC_WANTALLKEYS | DLGC_WANTMESSAGE)))
	{
		if (t != dlg && IsPushButton(t)) { SendMessage((HWND)t, BM_CLICK, 0, 0); return true; }
		int id = DefaultId(dlg);
		HWND b = GetDlgItem((HWND)dlg, id);
		if (b && W(b)->enabled) SendMessage(b, BM_CLICK, 0, 0);
		else SendMessage((HWND)dlg, WM_COMMAND, MAKEWPARAM(id, BN_CLICKED), (LPARAM)b);
		return true;
	}
	// the arrows move in the group of the radio buttons
	if ((vk == VK_LEFT || vk == VK_RIGHT || vk == VK_UP || vk == VK_DOWN) && t != dlg && (code & DLGC_RADIOBUTTON))
	{
		bool fwd = vk == VK_RIGHT || vk == VK_DOWN;
		std::vector<PetWnd*>& kids = dlg->kids;
		size_t me = 0;
		for (size_t i = 0; i < kids.size(); i++) if (kids[i] == t) me = i;
		size_t from = me;
		while (from > 0 && !(kids[from]->style & WS_GROUP)) from--;
		size_t to = me + 1;
		while (to < kids.size() && !(kids[to]->style & WS_GROUP)) to++;
		int n = (int)(to - from);
		for (int k = 1; k < n; k++)
		{
			size_t j = from + ((me - from) + (fwd ? k : n - k)) % n;
			PetWnd* c = kids[j];
			if (c->visible && c->enabled && (SendMessage((HWND)c, WM_GETDLGCODE, 0, 0) & DLGC_RADIOBUTTON))
			{
				SetFocus((HWND)c);
				SendMessage((HWND)c, BM_CLICK, 0, 0);
				break;
			}
		}
		return true;
	}
	return false;
}

LRESULT CALLBACK DlgWndProc(HWND h, UINT m, WPARAM wp, LPARAM lp)
{
	PetWnd* w = W(h);
	if (w->dlgProc)
	{
		INT_PTR r = w->dlgProc(h, m, wp, lp);
		if (r)
		{
			switch (m)
			{
			case WM_CTLCOLORMSGBOX: case WM_CTLCOLOREDIT: case WM_CTLCOLORLISTBOX: case WM_CTLCOLORBTN: case WM_CTLCOLORDLG: case WM_CTLCOLORSCROLLBAR: case WM_CTLCOLORSTATIC:
			case WM_COMPAREITEM: case WM_VKEYTOITEM: case WM_CHARTOITEM: case WM_QUERYDRAGICON: case WM_INITDIALOG:
				return r;
			}
			return w->dlgResult ? w->dlgResult : r;
		}
	}
	switch (m)
	{
	case DM_SETDEFID: SetDefault(w, (int)wp); return TRUE;
	case DM_GETDEFID: return MAKELONG(DefaultId(w), DC_HASDEFID);
	case WM_ERASEBKGND:
	{
		PetDC* dc = (PetDC*)wp;
		if (dc) { int cw, ch; PetClientSize(w, &cw, &ch); PetFill(dc, 0, 0, cw, ch, PetSysColor(15)); }
		return 1;
	}
	case WM_CLOSE:
		SendMessage(h, WM_COMMAND, MAKEWPARAM(IDCANCEL, BN_CLICKED), (LPARAM)GetDlgItem(h, IDCANCEL));
		return 0;
	case WM_SETFOCUS:
	{
		std::vector<PetWnd*> v = TabList(w);
		if (!v.empty()) SetFocus((HWND)v[0]);
		return 0;
	}
	case WM_COMMAND:
		// the default behaviour of IDCANCEL without a handler: close
		return 0;
	}
	return DefWindowProc(h, m, wp, lp);
}

void EnsureClass()
{
	static bool done = false;
	if (done) return;
	done = true;
	WNDCLASSA wc;
	memset(&wc, 0, sizeof(wc));
	wc.lpfnWndProc = DlgWndProc; wc.lpszClassName = DialogClass; wc.style = CS_DBLCLKS;
	RegisterClass(&wc);
}

PetWnd* BuildDialog(const PetDlgTemplate* t, PetWnd* owner, DLGPROC proc, LPARAM param, bool* initOk)
{
	EnsureClass();
	int cw = DuX(t->w), ch = DuY(t->h);
	DWORD style = (t->style | WS_POPUP | WS_CAPTION | WS_SYSMENU) & ~WS_VISIBLE;
	int b = 3, cap = 20;
	int ow = cw + 2 * b, oh = ch + cap + 2 * b;
	int sw, sh;
	PetScreenSize(&sw, &sh);
	int x = (sw - ow) / 2, y = (sh - oh) / 2;
	if (owner)
	{
		PetWnd* top = PetTop(owner);
		x = top->rc.left + (top->rc.right - top->rc.left - ow) / 2;
		y = top->rc.top + (top->rc.bottom - top->rc.top - oh) / 3;
	}
	if (x < 0) x = 0;
	if (y < 0) y = 0;
	if (x + ow > sw && sw > ow) x = sw - ow;
	if (y + oh > sh && sh > oh) y = sh - oh;
	HWND h = CreateWindowEx(WS_EX_DLGMODALFRAME, DialogClass, t->caption ? t->caption : "", style, x, y, ow, oh, owner ? (HWND)owner : NULL, NULL, NULL, NULL);
	PetWnd* d = W(h);
	if (!d) return NULL;
	d->dialog = true;
	d->dlgProc = proc;
	d->owner = owner;
	d->font = PetDialogFont();
	for (const PetDlgControl* c = t->ctl; c->cls; c++)
	{
		DWORD cs = c->style | WS_CHILD;
		HWND cwnd = CreateWindowEx(c->exstyle, c->cls, c->text ? c->text : "", cs, DuX(c->x), DuY(c->y), DuX(c->w), DuY(c->h), h, (HMENU)(UINT_PTR)c->id, NULL, NULL);
		PetWnd* cc = W(cwnd);
		if (!cc) continue;
		cc->font = PetDialogFont();
		if (c->textId >= 0 && !c->text)
		{
			// a picture: a bitmap or an icon of the resources
			if ((c->style & SS_TYPEMASK) == SS_BITMAP)
			{
				HBITMAP bm = LoadBitmap(NULL, MAKEINTRESOURCE(c->textId));
				if (bm) SendMessage(cwnd, STM_SETIMAGE, IMAGE_BITMAP, (LPARAM)bm);
			}
			else if ((c->style & SS_TYPEMASK) == SS_ICON)
			{
				HICON ic = LoadIcon(NULL, MAKEINTRESOURCE(c->textId));
				if (ic) SendMessage(cwnd, STM_SETICON, (WPARAM)ic, 0);
			}
		}
	}
	// the first control with the tab stop gets the focus
	std::vector<PetWnd*> v = TabList(d);
	HWND first = v.empty() ? NULL : (HWND)v[0];
	for (size_t i = 0; i < d->kids.size(); i++)
		if (strcasecmp(d->kids[i]->cls.c_str(), "BUTTON") == 0 && (d->kids[i]->style & 0xF) == BS_DEFPUSHBUTTON) d->dlgDefault = (HWND)(UINT_PTR)d->kids[i]->id;
	d->dlgDefault = d->dlgDefault;
	INT_PTR r = proc ? proc(h, WM_INITDIALOG, (WPARAM)first, param) : TRUE;
	*initOk = true;
	if (r && first && !PetFocus) SetFocus(first);
	else if (r && first && !IsDescendant(PetFocus, d)) SetFocus(first);
	// the dialog manager of Windows selects the text of an edit field that it gives the focus to
	if (r && first && PetFocus == (PetWnd*)first && strcasecmp(((PetWnd*)first)->cls.c_str(), "EDIT") == 0) SendMessage((HWND)first, EM_SETSEL, 0, -1);
	return d;
}

void ModalLoop(PetWnd* d, bool (*extra)(PetWnd*, const MSG*))
{
	MSG msg;
	while (!d->dlgEnded && PetWndValid(d))
	{
		if (!GetMessage(&msg, NULL, 0, 0)) { PostQuitMessage(0); break; }
		if (DialogKey(d, &msg)) continue;
		if (extra && extra(d, &msg)) continue;
		TranslateMessage(&msg);
		DispatchMessage(&msg);
	}
}

INT_PTR RunDialog(PetWnd* d, PetWnd* owner)
{
	PetWnd* ownerTop = owner ? PetTop(owner) : NULL;
	bool ownerWasEnabled = ownerTop ? ownerTop->enabled : false;
	if (ownerTop) EnableWindow((HWND)ownerTop, FALSE);
	ShowWindow((HWND)d, SW_SHOW);
	SetForegroundWindow((HWND)d);
	ModalLoop(d, NULL);
	INT_PTR r = d->dlgResult;
	if (ownerTop && PetWndValid(ownerTop)) EnableWindow((HWND)ownerTop, ownerWasEnabled);
	if (PetWndValid(d)) DestroyWindow((HWND)d);
	if (ownerTop && PetWndValid(ownerTop)) { SetForegroundWindow((HWND)ownerTop); }
	return r;
}
}	// anonymous

INT_PTR DialogBoxParam(HINSTANCE, LPCSTR name, HWND parent, DLGPROC proc, LPARAM param)
{
	if ((uintptr_t)name > 0xFFFF) return -1;
	const PetDlgTemplate* t = PetFindDialog((int)(uintptr_t)name);
	if (!t) return -1;
	bool ok;
	PetWnd* d = BuildDialog(t, PetWndValid(W(parent)) ? W(parent) : NULL, proc, param, &ok);
	if (!d) return -1;
	return RunDialog(d, PetWndValid(W(parent)) ? W(parent) : NULL);
}

BOOL EndDialog(HWND h, INT_PTR result)
{
	PetWnd* w = W(h);
	if (!PetWndValid(w)) return FALSE;
	w->dlgResult = result;
	w->dlgEnded = true;
	return TRUE;
}

// ---------------------------------------------------------------------------------------------------------------------- MessageBox

namespace
{
struct MsgBoxState { int result; };

LRESULT CALLBACK MsgBoxProc(HWND h, UINT m, WPARAM wp, LPARAM lp)
{
	PetWnd* w = W(h);
	switch (m)
	{
	case WM_COMMAND:
	{
		int id = LOWORD(wp);
		if (id == IDOK || id == IDCANCEL || id == IDYES || id == IDNO || id == IDABORT || id == IDRETRY || id == IDIGNORE)
		{
			// the escape key and the close button give cancel; without a cancel button it is OK
			if (id == IDCANCEL && !GetDlgItem(h, IDCANCEL) && !(wp >> 16 == BN_CLICKED && lp)) {}
			w->dlgResult = id; w->dlgEnded = true;
		}
		return 0;
	}
	case WM_CLOSE:
	{
		int id = GetDlgItem(h, IDCANCEL) ? IDCANCEL : GetDlgItem(h, IDNO) ? IDNO : GetDlgItem(h, IDOK) ? IDOK : 0;
		if (id) { w->dlgResult = id; w->dlgEnded = true; }
		return 0;
	}
	case WM_ERASEBKGND:
	{
		PetDC* dc = (PetDC*)wp;
		int cw, ch;
		PetClientSize(w, &cw, &ch);
		PetFill(dc, 0, 0, cw, ch, PetSysColor(15));
		return 1;
	}
	}
	return DefWindowProc(h, m, wp, lp);
}

void DrawGlyph(PetDC* dc, int x, int y, int kind)
{
	// an icon of 32 x 32 made of the shapes: 0 none, 1 information, 2 warning, 3 error, 4 question
	COLORREF fill = kind == 3 ? RGB(204, 0, 0) : kind == 2 ? RGB(255, 204, 0) : RGB(0, 64, 192);
	if (kind == 2)
	{
		for (int r = 0; r < 28; r++) { int hw = r / 2 + 1; PetFill(dc, x + 16 - hw, y + 2 + r, hw * 2, 1, fill); }
		PetFill(dc, x + 15, y + 12, 2, 9, 0); PetFill(dc, x + 15, y + 23, 2, 2, 0);
		return;
	}
	for (int r = 0; r < 30; r++)
	{
		double dy = r - 14.5, rad = 15.0;
		int hw = (int)(0 + (rad * rad - dy * dy > 0 ? __builtin_sqrt(rad * rad - dy * dy) : 0));
		PetFill(dc, x + 16 - hw, y + 1 + r, hw * 2, 1, fill);
	}
	if (kind == 1) { PetFill(dc, x + 14, y + 8, 4, 3, 0xffffff); PetFill(dc, x + 14, y + 13, 4, 11, 0xffffff); }
	else if (kind == 3) { for (int d = -6; d <= 6; d++) { PetFill(dc, x + 16 + d - 1, y + 15 + d - 1, 3, 3, 0xffffff); PetFill(dc, x + 16 + d - 1, y + 15 - d - 1, 3, 3, 0xffffff); } }
	else if (kind == 4)
	{
		PetFill(dc, x + 12, y + 7, 8, 3, 0xffffff); PetFill(dc, x + 19, y + 9, 3, 6, 0xffffff); PetFill(dc, x + 15, y + 14, 6, 3, 0xffffff);
		PetFill(dc, x + 14, y + 16, 3, 4, 0xffffff); PetFill(dc, x + 14, y + 22, 3, 3, 0xffffff); PetFill(dc, x + 10, y + 9, 3, 4, 0xffffff);
	}
}

LRESULT CALLBACK MsgBoxIcon(HWND h, UINT m, WPARAM wp, LPARAM lp)
{
	PetWnd* w = W(h);
	if (m == WM_PAINT)
	{
		PAINTSTRUCT ps;
		HDC dc = BeginPaint(h, &ps);
		int cw, ch;
		PetClientSize(w, &cw, &ch);
		PetFill((PetDC*)dc, 0, 0, cw, ch, PetSysColor(15));
		DrawGlyph((PetDC*)dc, 0, 0, (int)w->user);
		EndPaint(h, &ps);
		return 0;
	}
	if (m == WM_ERASEBKGND) return 1;
	return DefWindowProc(h, m, wp, lp);
}
}	// anonymous

// the keys of the buttons (Y = Yes, N = No ...)
static bool MsgBoxKey(PetWnd* d, const MSG* msg)
{
	if (msg->message != WM_KEYDOWN || PetKeyDown(VK_CONTROL) || PetKeyDown(VK_MENU)) return false;
	int id = 0;
	switch (msg->wParam) { case 'Y': id = IDYES; break; case 'N': id = IDNO; break; case 'O': id = IDOK; break; case 'C': id = IDCANCEL; break; case 'R': id = IDRETRY; break; case 'I': id = IDIGNORE; break; case 'A': id = IDABORT; break; }
	if (!id || !GetDlgItem((HWND)d, id)) return false;
	d->dlgResult = id; d->dlgEnded = true;
	return true;
}

int MessageBox(HWND hOwner, LPCSTR text, LPCSTR caption, UINT type)
{
	static bool reg = false;
	if (!reg) { reg = true; PetAddClass("PetMsgBox", MsgBoxProc, 0, NULL); PetAddClass("PetMsgIcon", MsgBoxIcon, 0, NULL); }
	PetWnd* owner = PetWndValid(W(hOwner)) ? W(hOwner) : NULL;
	PetFont* f = PetDialogFont();
	// the buttons
	struct B { const char* t; int id; };
	std::vector<B> bs;
	switch (type & 0xF)
	{
	case MB_OKCANCEL: { B a = { "OK", IDOK }, b = { "Cancel", IDCANCEL }; bs.push_back(a); bs.push_back(b); break; }
	case MB_ABORTRETRYIGNORE: { B a = { "Abort", IDABORT }, b = { "Retry", IDRETRY }, c = { "Ignore", IDIGNORE }; bs.push_back(a); bs.push_back(b); bs.push_back(c); break; }
	case MB_YESNOCANCEL: { B a = { "Yes", IDYES }, b = { "No", IDNO }, c = { "Cancel", IDCANCEL }; bs.push_back(a); bs.push_back(b); bs.push_back(c); break; }
	case MB_YESNO: { B a = { "Yes", IDYES }, b = { "No", IDNO }; bs.push_back(a); bs.push_back(b); break; }
	case MB_RETRYCANCEL: { B a = { "Retry", IDRETRY }, b = { "Cancel", IDCANCEL }; bs.push_back(a); bs.push_back(b); break; }
	default: { B a = { "OK", IDOK }; bs.push_back(a); break; }
	}
	int icon = 0;
	switch (type & 0xF0) { case MB_ICONHAND: icon = 3; break; case MB_ICONQUESTION: icon = 4; break; case MB_ICONEXCLAMATION: icon = 2; break; case MB_ICONINFORMATION: icon = 1; break; }
	// the text wrapped to the width
	std::string t = text ? text : "";
	std::vector<std::string> lines;
	int maxw = 320;
	std::string cur;
	for (size_t i = 0; i <= t.size(); i++)
	{
		if (i == t.size() || t[i] == '\n')
		{
			lines.push_back(cur); cur.clear();
			continue;
		}
		if (t[i] == '\r') continue;
		if (PetTextWidthRaw(f, (cur + t[i]).c_str(), (int)cur.size() + 1) > maxw && !cur.empty())
		{
			size_t sp = cur.rfind(' ');
			if (sp != std::string::npos && t[i] != ' ') { std::string rest = cur.substr(sp + 1); lines.push_back(cur.substr(0, sp)); cur = rest; }
			else { lines.push_back(cur); cur.clear(); }
		}
		cur += t[i];
	}
	std::string wrapped;
	int tw = 0;
	for (size_t i = 0; i < lines.size(); i++) { wrapped += lines[i]; if (i + 1 < lines.size()) wrapped += "\n"; tw = std::max(tw, PetTextWidthRaw(f, lines[i].c_str(), (int)lines[i].size())); }
	int th = (int)lines.size() * (TextH(f)) ;
	int bw = 75, bh = 23, gap = 6;
	int btnsW = (int)bs.size() * bw + ((int)bs.size() - 1) * gap;
	int iconW = icon ? 32 + 14 : 0;
	int cw = std::max(btnsW, iconW + tw) + 28;
	if (cw < 160) cw = 160;
	int ctop = 14;
	int bodyH = std::max(th, icon ? 32 : 0);
	int ch = ctop + bodyH + 16 + bh + 12;
	int sw, sh;
	PetScreenSize(&sw, &sh);
	int ow = cw + 6, oh = ch + 20 + 6;
	int x = (sw - ow) / 2, y = (sh - oh) / 3;
	if (owner) { PetWnd* top = PetTop(owner); x = top->rc.left + (top->rc.right - top->rc.left - ow) / 2; y = top->rc.top + (top->rc.bottom - top->rc.top - oh) / 3; if (x < 0) x = 0; if (y < 0) y = 0; }
	HWND h = CreateWindowEx(WS_EX_DLGMODALFRAME, "PetMsgBox", caption ? caption : "", WS_POPUP | WS_CAPTION | WS_SYSMENU, x, y, ow, oh, owner ? (HWND)owner : NULL, NULL, NULL, NULL);
	PetWnd* d = W(h);
	if (!d) return 0;
	d->dialog = true;
	d->font = f;
	d->dlgProc = NULL;
	if (icon)
	{
		HWND ic = CreateWindowEx(0, "PetMsgIcon", "", WS_CHILD | WS_VISIBLE, 14, ctop, 32, 32, h, NULL, NULL, NULL);
		if (W(ic)) W(ic)->user = icon;
	}
	HWND st = CreateWindowEx(0, "STATIC", wrapped.c_str(), WS_CHILD | WS_VISIBLE | SS_LEFT | SS_NOPREFIX, 14 + iconW, ctop + (bodyH - th) / 2, tw + 8, th + 2, h, (HMENU)0xFFFF, NULL, NULL);
	if (W(st)) W(st)->font = f;
	int defIdx = (type & 0xF00) == MB_DEFBUTTON2 ? 1 : (type & 0xF00) == MB_DEFBUTTON3 ? 2 : 0;
	if (defIdx >= (int)bs.size()) defIdx = 0;
	int bx = (cw - btnsW) / 2;
	HWND first = NULL;
	for (size_t i = 0; i < bs.size(); i++)
	{
		HWND b = CreateWindowEx(0, "BUTTON", bs[i].t, WS_CHILD | WS_VISIBLE | WS_TABSTOP | ((int)i == defIdx ? BS_DEFPUSHBUTTON : BS_PUSHBUTTON), bx + (int)i * (bw + gap), ch - bh - 12, bw, bh, h, (HMENU)(UINT_PTR)bs[i].id, NULL, NULL);
		if (W(b)) W(b)->font = f;
		if ((int)i == defIdx) first = b;
	}
	d->dlgDefault = (HWND)(UINT_PTR)bs[defIdx].id;
	PetWnd* ownerTop = owner ? PetTop(owner) : NULL;
	bool was = ownerTop ? ownerTop->enabled : false;
	if (ownerTop) EnableWindow((HWND)ownerTop, FALSE);
	ShowWindow(h, SW_SHOW);
	SetForegroundWindow(h);
	if (first) SetFocus(first);
	ModalLoop(d, MsgBoxKey);
	int r = (int)d->dlgResult;
	if (ownerTop && PetWndValid(ownerTop)) EnableWindow((HWND)ownerTop, was);
	DestroyWindow(h);
	if (ownerTop && PetWndValid(ownerTop)) SetForegroundWindow((HWND)ownerTop);
	return r;
}

// ---------------------------------------------------------------------------------------------------------------------- the files

namespace
{
struct FileDlg
{
	OPENFILENAMEA* ofn;
	bool save;
	std::string dir;
	std::vector<std::pair<std::string, std::string> > filters;		// the name and the patterns
	int filter;
	std::vector<std::string> names;
	int result;
	PetWnd* dlg;
	HWND list, edit, combo, pathLbl;
};
FileDlg* FD = NULL;

bool Match(const std::string& pat, const std::string& name)
{
	// the pattern * and ? (the groups are separated by ;)
	size_t p = 0;
	while (p <= pat.size())
	{
		size_t e = pat.find(';', p);
		if (e == std::string::npos) e = pat.size();
		std::string one = pat.substr(p, e - p);
		const char* s = name.c_str();
		const char* q = one.c_str();
		const char *star = NULL, *back = NULL;
		bool ok = true;
		while (*s)
		{
			if (*q == '*') { star = q++; back = s; }
			else if (*q == '?' || tolower((unsigned char)*q) == tolower((unsigned char)*s)) { q++; s++; }
			else if (star) { q = star + 1; s = ++back; }
			else { ok = false; break; }
		}
		if (ok) { while (*q == '*') q++; if (!*q) return true; }
		p = e + 1;
	}
	return false;
}

void Fill(FileDlg* f)
{
	SendMessage(f->list, LB_RESETCONTENT, 0, 0);
	f->names.clear();
	SetWindowText(f->pathLbl, f->dir.c_str());
	std::vector<std::string> dirs, files;
	DIR* d = opendir(f->dir.c_str());
	if (d)
	{
		struct dirent* e;
		while ((e = readdir(d)) != NULL)
		{
			std::string n = e->d_name;
			if (n == ".") continue;
			std::string full = f->dir + "/" + n;
			struct stat st;
			if (stat(full.c_str(), &st) != 0) continue;
			if (S_ISDIR(st.st_mode)) { if (n == ".." || n[0] != '.') dirs.push_back(n); }
			else if (n[0] != '.' && Match(f->filters.empty() ? "*" : f->filters[f->filter].second, n)) files.push_back(n);
		}
		closedir(d);
	}
	std::sort(dirs.begin(), dirs.end());
	std::sort(files.begin(), files.end());
	for (size_t i = 0; i < dirs.size(); i++) { f->names.push_back("D" + dirs[i]); SendMessage(f->list, LB_ADDSTRING, 0, (LPARAM)("[" + dirs[i] + "]").c_str()); }
	for (size_t i = 0; i < files.size(); i++) { f->names.push_back("F" + files[i]); SendMessage(f->list, LB_ADDSTRING, 0, (LPARAM)files[i].c_str()); }
}

// the list is not sorted by the control: the order is that of the names
LRESULT CALLBACK FileDlgProc(HWND h, UINT m, WPARAM wp, LPARAM lp)
{
	PetWnd* w = W(h);
	FileDlg* f = FD;
	switch (m)
	{
	case WM_COMMAND:
	{
		int id = LOWORD(wp), code = HIWORD(wp);
		if (id == 101 && code == LBN_SELCHANGE)
		{
			int i = (int)SendMessage(f->list, LB_GETCURSEL, 0, 0);
			if (i >= 0 && i < (int)f->names.size() && f->names[i][0] == 'F') SetWindowText(f->edit, f->names[i].c_str() + 1);
		}
		else if (id == 101 && code == LBN_DBLCLK)
		{
			int i = (int)SendMessage(f->list, LB_GETCURSEL, 0, 0);
			if (i < 0 || i >= (int)f->names.size()) return 0;
			if (f->names[i][0] == 'D')
			{
				std::string n = f->names[i].substr(1);
				char rp[PATH_MAX];
				std::string np = f->dir + "/" + n;
				if (realpath(np.c_str(), rp)) f->dir = rp;
				Fill(f);
			}
			else SendMessage(h, WM_COMMAND, MAKEWPARAM(IDOK, BN_CLICKED), 0);
		}
		else if (id == 103 && code == CBN_SELCHANGE)
		{
			f->filter = (int)SendMessage(f->combo, CB_GETCURSEL, 0, 0);
			Fill(f);
		}
		else if (id == IDOK)
		{
			char buf[PATH_MAX];
			GetWindowText(f->edit, buf, sizeof(buf));
			std::string n = buf;
			if (n.empty()) return 0;
			std::string full = n[0] == '/' ? n : f->dir + "/" + n;
			struct stat st;
			if (stat(full.c_str(), &st) == 0 && S_ISDIR(st.st_mode))
			{
				char rp[PATH_MAX];
				if (realpath(full.c_str(), rp)) f->dir = rp;
				SetWindowText(f->edit, "");
				Fill(f);
				return 0;
			}
			if (!f->save && stat(full.c_str(), &st) != 0) { MessageBox(h, "The file does not exist.", "Open", MB_OK | MB_ICONEXCLAMATION); return 0; }
			if (f->save && stat(full.c_str(), &st) == 0 && (f->ofn->Flags & OFN_OVERWRITEPROMPT))
			{
				if (MessageBox(h, (n + " already exists.\nDo you want to replace it?").c_str(), "Save", MB_YESNO | MB_ICONQUESTION) != IDYES) return 0;
			}
			if (f->save && f->ofn->lpstrDefExt && full.find('.', full.rfind('/') + 1) == std::string::npos) full += std::string(".") + f->ofn->lpstrDefExt;
			if ((int)full.size() >= (int)f->ofn->nMaxFile) return 0;
			strcpy(f->ofn->lpstrFile, full.c_str());
			f->ofn->nFileOffset = (WORD)(full.rfind('/') + 1);
			size_t dot = full.rfind('.');
			f->ofn->nFileExtension = (dot == std::string::npos || dot < full.rfind('/')) ? 0 : (WORD)(dot + 1);
			f->ofn->nFilterIndex = (DWORD)(f->filter + 1);
			f->result = 1;
			w->dlgResult = IDOK; w->dlgEnded = true;
		}
		else if (id == IDCANCEL) { f->result = 0; w->dlgResult = IDCANCEL; w->dlgEnded = true; }
		return 0;
	}
	case WM_CLOSE: f->result = 0; w->dlgEnded = true; return 0;
	case WM_ERASEBKGND: { PetDC* dc = (PetDC*)wp; int cw, ch; PetClientSize(w, &cw, &ch); PetFill(dc, 0, 0, cw, ch, PetSysColor(15)); return 1; }
	}
	return DefWindowProc(h, m, wp, lp);
}

BOOL FileDialog(OPENFILENAMEA* ofn, bool save)
{
	static bool reg = false;
	if (!reg) { reg = true; PetAddClass("PetFileDlg", FileDlgProc, CS_DBLCLKS, NULL); }
	FileDlg f;
	f.ofn = ofn; f.save = save; f.filter = 0; f.result = 0;
	if (ofn->nFilterIndex > 0) f.filter = (int)ofn->nFilterIndex - 1;
	// the filters: pairs of strings, the end is an empty string
	if (ofn->lpstrFilter)
	{
		const char* p = ofn->lpstrFilter;
		while (*p)
		{
			std::string a = p; p += a.size() + 1;
			std::string b = p; p += b.size() + 1;
			f.filters.push_back(std::make_pair(a, b));
		}
	}
	if (f.filter >= (int)f.filters.size()) f.filter = 0;
	char cwd[PATH_MAX];
	f.dir = ofn->lpstrInitialDir && *ofn->lpstrInitialDir ? ofn->lpstrInitialDir : (getcwd(cwd, sizeof(cwd)) ? cwd : "/");
	std::string initName = ofn->lpstrFile ? ofn->lpstrFile : "";
	if (!initName.empty() && initName.find('/') != std::string::npos) { f.dir = initName.substr(0, initName.rfind('/')); initName = initName.substr(initName.rfind('/') + 1); }
	{ char rp[PATH_MAX]; if (realpath(f.dir.c_str(), rp)) f.dir = rp; }
	FD = &f;
	PetWnd* owner = PetWndValid(W(ofn->hwndOwner)) ? W(ofn->hwndOwner) : NULL;
	int cw = 360, ch = 280, ow = cw + 6, oh = ch + 26;
	int sw, sh;
	PetScreenSize(&sw, &sh);
	int x = (sw - ow) / 2, y = (sh - oh) / 3;
	HWND h = CreateWindowEx(WS_EX_DLGMODALFRAME, "PetFileDlg", ofn->lpstrTitle ? ofn->lpstrTitle : (save ? "Save as" : "Open"), WS_POPUP | WS_CAPTION | WS_SYSMENU, x, y, ow, oh, owner ? (HWND)owner : NULL, NULL, NULL, NULL);
	PetWnd* d = W(h);
	if (!d) return FALSE;
	d->dialog = true;
	d->font = PetDialogFont();
	f.dlg = d;
	f.pathLbl = CreateWindowEx(0, "STATIC", "", WS_CHILD | WS_VISIBLE | SS_LEFT | SS_NOPREFIX, 10, 8, cw - 20, 16, h, (HMENU)100, NULL, NULL);
	f.list = CreateWindowEx(0, "LISTBOX", "", WS_CHILD | WS_VISIBLE | WS_BORDER | WS_VSCROLL | LBS_NOTIFY | WS_TABSTOP, 10, 28, cw - 20, 150, h, (HMENU)101, NULL, NULL);
	CreateWindowEx(0, "STATIC", "File name:", WS_CHILD | WS_VISIBLE | SS_LEFT, 10, 190, 70, 16, h, (HMENU)0xFFFF, NULL, NULL);
	f.edit = CreateWindowEx(0, "EDIT", initName.c_str(), WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL | WS_TABSTOP, 84, 187, cw - 94, 20, h, (HMENU)102, NULL, NULL);
	CreateWindowEx(0, "STATIC", "Type:", WS_CHILD | WS_VISIBLE | SS_LEFT, 10, 218, 70, 16, h, (HMENU)0xFFFF, NULL, NULL);
	f.combo = CreateWindowEx(0, "COMBOBOX", "", WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST | WS_TABSTOP, 84, 215, cw - 94, 150, h, (HMENU)103, NULL, NULL);
	for (size_t i = 0; i < f.filters.size(); i++) SendMessage(f.combo, CB_ADDSTRING, 0, (LPARAM)f.filters[i].first.c_str());
	if (!f.filters.empty()) SendMessage(f.combo, CB_SETCURSEL, f.filter, 0);
	HWND ok = CreateWindowEx(0, "BUTTON", save ? "Save" : "Open", WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON | WS_TABSTOP, cw - 170, ch - 34, 75, 23, h, (HMENU)IDOK, NULL, NULL);
	HWND cancel = CreateWindowEx(0, "BUTTON", "Cancel", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON | WS_TABSTOP, cw - 87, ch - 34, 75, 23, h, (HMENU)IDCANCEL, NULL, NULL);
	HWND kids[] = { f.pathLbl, f.list, f.edit, f.combo, ok, cancel };
	for (size_t i = 0; i < sizeof(kids) / sizeof(kids[0]); i++) if (W(kids[i])) W(kids[i])->font = PetDialogFont();
	Fill(&f);
	d->dlgDefault = (HWND)(UINT_PTR)IDOK;
	PetWnd* ownerTop = owner ? PetTop(owner) : NULL;
	bool was = ownerTop ? ownerTop->enabled : false;
	if (ownerTop) EnableWindow((HWND)ownerTop, FALSE);
	ShowWindow(h, SW_SHOW);
	SetForegroundWindow(h);
	SetFocus(f.edit);
	SendMessage(f.edit, EM_SETSEL, 0, -1);
	ModalLoop(d, NULL);
	if (ownerTop && PetWndValid(ownerTop)) EnableWindow((HWND)ownerTop, was);
	DestroyWindow(h);
	if (ownerTop && PetWndValid(ownerTop)) SetForegroundWindow((HWND)ownerTop);
	FD = NULL;
	return f.result ? TRUE : FALSE;
}
}	// anonymous

BOOL GetOpenFileName(LPOPENFILENAMEA ofn) { return FileDialog(ofn, false); }
BOOL GetSaveFileName(LPOPENFILENAMEA ofn) { return FileDialog(ofn, true); }
BOOL ChooseFont(LPCHOOSEFONTA) { return FALSE; }
HWND FindText(LPFINDREPLACEA) { return NULL; }
