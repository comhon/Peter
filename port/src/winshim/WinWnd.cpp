// Windows of the Windows API on the plain interface of the platform (WinCore.h): the window classes, the tree of windows with the
// pictures they draw into, the messages (posted, sent), the timers, the keyboard focus, the capture of the mouse, the painting, DefWindowProc.
// The editor draws most of its screen itself (WM_PAINT of its main window); the controls of the system are in WinCtl.cpp.
#include "WinCore.h"
#include "WinSkin.h"
#include <set>
#include <algorithm>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int PlatWideToMulti(int page, const WCHAR* src, int srcLen, char* dst, int dstLen);
int PlatCodePage();
void PetShimMissing(const char* name);

struct PetCreateStruct
{
	LPVOID lpCreateParams; HINSTANCE hInstance; HMENU hMenu; HWND hwndParent; int cy, cx, y, x; LONG style; LPCSTR lpszName; LPCSTR lpszClass; DWORD dwExStyle;
};

PetWnd* PetFocus = NULL;
PetWnd* PetCapture = NULL;
PetWnd* PetActive = NULL;

namespace
{
	std::set<PetWnd*>		Live;
	std::vector<PetWnd*>	Tops;						// the top-level windows, the back one first
	std::deque<MSG>			Queue;
	bool					QuitPosted = false;
	int						QuitCode = 0;
	bool					ScreenOpen = false;
	int						DeskW = 1280, DeskH = 800;
	std::vector<uint32_t>	Desktop;
	bool					ScreenDirty = true;
	bool					Keys[256];
	int						MouseX = 0, MouseY = 0, MouseButtons = 0;
	unsigned				LastClickTime = 0;
	int						LastClickX = -100, LastClickY = -100, LastClickButton = 0;
	PetWnd*					DragWnd = NULL;				// the window the user moves by its caption
	int						DragDX = 0, DragDY = 0;
	HCURSOR					CurrentCursor = NULL;
	UINT					NextAtom = 0xC000;

	struct ClassInfo { WNDCLASSA wc; std::string name; UINT atom; };
	std::map<std::string, ClassInfo> Classes;

	struct TimerInfo { PetWnd* w; UINT_PTR id; unsigned interval; unsigned next; TIMERPROC proc; };
	std::vector<TimerInfo> Timers;
	UINT_PTR				NextTimer = 0x1000;

	std::string Lower(const std::string& s) { std::string r = s; for (size_t i = 0; i < r.size(); i++) r[i] = (char)tolower((unsigned char)r[i]); return r; }

	void InitScreen()
	{
		if (ScreenOpen) return;
		ScreenOpen = true;
		memset(Keys, 0, sizeof(Keys));
		PetRegisterBuiltinClasses();
		int w = 0, h = 0;
		if (PetUiOpen(DeskW, DeskH, "Peter")) PetUiScreenSize(&w, &h);
		if (w > 0 && h > 0) { DeskW = w; DeskH = h; }
		Desktop.assign((size_t)DeskW * DeskH, 0x00808080u);
	}

	unsigned Now() { return PetUiTicks(); }
}

bool PetWndValid(PetWnd* w) { return w && Live.count(w) != 0 && !w->dead; }
PetWnd* PetTop(PetWnd* w) { while (w && w->parent) w = w->parent; return w; }
PetFont* PetDefaultFont() { return (PetFont*)GetStockObject(17); }

// ---------------------------------------------------------------------------------------------------------------------- geometry

static bool IsChild(PetWnd* w) { return (w->style & WS_CHILD) != 0 && w->parent != NULL; }

static void FrameSizes(PetWnd* w, int* border, int* caption, int* menu)
{
	int b = 0, c = 0, m = 0;
	if (!IsChild(w))
	{
		if ((w->style & WS_THICKFRAME) && !(w->style & WS_POPUP && !(w->style & WS_CAPTION))) b = 4;
		else if ((w->style & WS_CAPTION) == WS_CAPTION || (w->style & WS_DLGFRAME)) b = 3;
		else if (w->style & WS_BORDER) b = 1;
		if ((w->style & WS_CAPTION) == WS_CAPTION) c = (w->exstyle & WS_EX_TOOLWINDOW) ? 16 : 20;
		if (w->menu && !w->menu->popup) m = 20;
		if (w->zoomed && PetUiFullscreenFrames()) { b = 0; c = 0; }
	}
	*border = b; *caption = c; *menu = m;
}

void PetFrameSizes(PetWnd* w, int* b, int* c, int* m) { FrameSizes(w, b, c, m); }

void PetClientOffset(PetWnd* w, int* l, int* t)
{
	if (!IsChild(w))
	{
		int b, c, m;
		FrameSizes(w, &b, &c, &m);
		*l = b; *t = b + c + m;
		return;
	}
	int e = (w->exstyle & WS_EX_CLIENTEDGE) ? 2 : (w->style & WS_BORDER) ? 1 : 0;
	*l = e; *t = e;
}

void PetClientSize(PetWnd* w, int* cw, int* ch)
{
	int l, t;
	PetClientOffset(w, &l, &t);
	int ww = w->rc.right - w->rc.left, hh = w->rc.bottom - w->rc.top;
	if (!IsChild(w)) { int b, c, m; FrameSizes(w, &b, &c, &m); *cw = ww - 2 * b; *ch = hh - t - b; }
	else { *cw = ww - 2 * l; *ch = hh - 2 * t; }
	if (*cw < 0) *cw = 0;
	if (*ch < 0) *ch = 0;
}

// the position of the top-left corner of a window in the picture of its top-level window
static void AbsOrigin(PetWnd* w, int* x, int* y)
{
	int ax = 0, ay = 0;
	for (PetWnd* p = w; p && p->parent; p = p->parent)
	{
		int l, t;
		PetClientOffset(p->parent, &l, &t);
		ax += p->rc.left + l; ay += p->rc.top + t;
	}
	*x = ax; *y = ay;
}

void PetAbsClient(PetWnd* w, int* x, int* y)
{
	int l, t;
	AbsOrigin(w, x, y);
	PetClientOffset(w, &l, &t);
	*x += l; *y += t;
}

static void ScreenOrigin(PetWnd* w, int* x, int* y)		// the window (not the client area) in the desktop
{
	PetWnd* top = PetTop(w);
	int ax, ay;
	AbsOrigin(w, &ax, &ay);
	*x = top->rc.left + ax; *y = top->rc.top + ay;
}

BOOL GetClientRect(HWND h, LPRECT r)
{
	if (!PetWndValid(W(h))) return FALSE;
	int cw, ch;
	PetClientSize(W(h), &cw, &ch);
	r->left = r->top = 0; r->right = cw; r->bottom = ch;
	return TRUE;
}
BOOL GetWindowRect(HWND h, LPRECT r)
{
	if (!PetWndValid(W(h))) return FALSE;
	int x, y;
	ScreenOrigin(W(h), &x, &y);
	r->left = x; r->top = y; r->right = x + (W(h)->rc.right - W(h)->rc.left); r->bottom = y + (W(h)->rc.bottom - W(h)->rc.top);
	return TRUE;
}
BOOL ClientToScreen(HWND h, LPPOINT p)
{
	if (!PetWndValid(W(h))) return FALSE;
	int x, y, l, t;
	ScreenOrigin(W(h), &x, &y);
	PetClientOffset(W(h), &l, &t);
	p->x += x + l; p->y += y + t;
	return TRUE;
}
BOOL ScreenToClient(HWND h, LPPOINT p)
{
	if (!PetWndValid(W(h))) return FALSE;
	int x, y, l, t;
	ScreenOrigin(W(h), &x, &y);
	PetClientOffset(W(h), &l, &t);
	p->x -= x + l; p->y -= y + t;
	return TRUE;
}
BOOL SetRect(LPRECT r, int a, int b, int c, int d) { r->left = a; r->top = b; r->right = c; r->bottom = d; return TRUE; }
BOOL PtInRect(const RECT* r, POINT p) { return p.x >= r->left && p.x < r->right && p.y >= r->top && p.y < r->bottom; }

// ---------------------------------------------------------------------------------------------------------------------- classes and windows

ATOM RegisterClass(const WNDCLASSA* wc)
{
	ClassInfo ci;
	ci.wc = *wc;
	ci.name = wc->lpszClassName ? wc->lpszClassName : "";
	ci.atom = NextAtom++;
	Classes[Lower(ci.name)] = ci;
	return (ATOM)ci.atom;
}

// for WinCtl.cpp
bool PetAddClass(const char* name, WNDPROC proc, UINT style, HBRUSH bg)
{
	WNDCLASSA wc;
	memset(&wc, 0, sizeof(wc));
	wc.style = style; wc.lpfnWndProc = proc; wc.hbrBackground = bg; wc.lpszClassName = name;
	RegisterClass(&wc);
	return true;
}

static void Invalidate(PetWnd* w, const RECT* r, bool erase)
{
	if (!PetWndValid(w)) return;
	int cw, ch;
	PetClientSize(w, &cw, &ch);
	RECT n;
	if (r) { n = *r; if (n.left < 0) n.left = 0; if (n.top < 0) n.top = 0; if (n.right > cw) n.right = cw; if (n.bottom > ch) n.bottom = ch; }
	else { n.left = n.top = 0; n.right = cw; n.bottom = ch; }
	if (n.right <= n.left || n.bottom <= n.top) { if (!(erase && !r)) return; }
	if (w->hasInval)
	{
		if (n.left < w->inval.left) w->inval.left = n.left;
		if (n.top < w->inval.top) w->inval.top = n.top;
		if (n.right > w->inval.right) w->inval.right = n.right;
		if (n.bottom > w->inval.bottom) w->inval.bottom = n.bottom;
	}
	else { w->inval = n; w->hasInval = true; }
	if (erase) w->erase = true;
	ScreenDirty = true;
}
void PetInvalidate(PetWnd* w, const RECT* r, bool erase) { Invalidate(w, r, erase); }
BOOL InvalidateRect(HWND h, const RECT* r, BOOL erase)
{
	if (!h) { for (size_t i = 0; i < Tops.size(); i++) Invalidate(Tops[i], NULL, true); return TRUE; }
	Invalidate(W(h), r, erase != 0);
	return TRUE;
}

static void NcInvalidate(PetWnd* w)		// the frame, the caption or the menu of a top-level window changed
{
	if (!PetWndValid(w)) return;
	PetWnd* top = PetTop(w);
	if (top) { if (!top->hasInval) { top->inval.left = top->inval.top = top->inval.right = top->inval.bottom = 0; top->hasInval = true; } ScreenDirty = true; }
}

static void SurfaceFor(PetWnd* w)
{
	if (IsChild(w)) return;
	int ww = w->rc.right - w->rc.left, hh = w->rc.bottom - w->rc.top;
	if (ww < 1) ww = 1;
	if (hh < 1) hh = 1;
	if (w->surf && w->surf->w == ww && w->surf->h == hh) return;
	delete w->surf;
	w->surf = new PetBitmap(ww, hh, 32);
	for (size_t i = 0; i < w->surf->px.size(); i++) w->surf->px[i] = 0xff000000u | PetSysColorRGB(15);
}

PetDC* PetNewWindowDC(PetWnd* w, bool clientOnly)
{
	PetDC* dc = new PetDC();
	dc->wnd = w;
	int x, y;
	if (clientOnly)
	{
		PetAbsClient(w, &x, &y);
		int cw, ch;
		PetClientSize(w, &cw, &ch);
		dc->ox = x; dc->oy = y;
		RECT c = { x, y, x + cw, y + ch };
		// the part of the ancestors
		for (PetWnd* p = w->parent; p; p = p->parent)
		{
			int px, py, pw, ph;
			PetAbsClient(p, &px, &py);
			PetClientSize(p, &pw, &ph);
			if (c.left < px) c.left = px;
			if (c.top < py) c.top = py;
			if (c.right > px + pw) c.right = px + pw;
			if (c.bottom > py + ph) c.bottom = py + ph;
		}
		dc->clip = c;
	}
	else
	{
		AbsOrigin(w, &x, &y);
		dc->ox = x; dc->oy = y;
		dc->clip.left = x; dc->clip.top = y; dc->clip.right = x + (w->rc.right - w->rc.left); dc->clip.bottom = y + (w->rc.bottom - w->rc.top);
	}
	dc->font = w->font ? w->font : PetDefaultFont();
	dc->textColor = 0; dc->bkColor = PetSysColorRGB(15);
	dc->brush = (PetBrush*)GetStockObject(0);
	dc->pen = (PetPen*)GetStockObject(7);
	return dc;
}
void PetFreeDC(PetDC* dc) { delete dc; }

PetTarget PetWindowTarget(PetDC* dc)
{
	PetTarget t = { NULL, 0, 0 };
	if (!dc->wnd) return t;
	PetWnd* top = PetTop(dc->wnd);
	if (!top || !top->surf) return t;
	ScreenDirty = true;
	t.px = top->surf->px.data(); t.w = top->surf->w; t.h = top->surf->h;
	return t;
}

HDC GetDC(HWND h)
{
	if (!h) { PetDC* dc = new PetDC(); return (HDC)dc; }
	if (!PetWndValid(W(h))) return NULL;
	return (HDC)PetNewWindowDC(W(h), true);
}
int ReleaseDC(HWND, HDC h) { delete (PetDC*)h; return 1; }

// ---------------------------------------------------------------------------------------------------------------------- messages

LRESULT PetCallProc(PetWnd* w, UINT msg, WPARAM wp, LPARAM lp)
{
	if (!PetWndValid(w) || !w->proc) return 0;
	return w->proc((HWND)w, msg, wp, lp);
}

LRESULT SendMessage(HWND h, UINT msg, WPARAM wp, LPARAM lp)
{
	if (!h) return 0;
	PetWnd* w = W(h);
	if (!Live.count(w)) return 0;
	if (!w->proc) return 0;
	return w->proc(h, msg, wp, lp);
}

static void PostMsg(PetWnd* w, UINT msg, WPARAM wp, LPARAM lp)
{
	MSG m;
	memset(&m, 0, sizeof(m));
	m.hwnd = (HWND)w; m.message = msg; m.wParam = wp; m.lParam = lp; m.time = Now(); m.pt.x = MouseX; m.pt.y = MouseY;
	Queue.push_back(m);
}
BOOL PostMessage(HWND h, UINT msg, WPARAM wp, LPARAM lp) { PostMsg(W(h), msg, wp, lp); return TRUE; }
void PostQuitMessage(int code) { QuitPosted = true; QuitCode = code; }

// ---------------------------------------------------------------------------------------------------------------------- creating

static void SetupDefaults(PetWnd* w)
{
	// the dialog font of the system is the default one
	w->font = NULL;
}

HWND CreateWindowEx(DWORD exstyle, LPCSTR cls, LPCSTR title, DWORD style, int x, int y, int cw, int ch, HWND parent, HMENU menu, HINSTANCE inst, LPVOID param)
{
	InitScreen();
	std::string cname;
	if ((uintptr_t)cls < 0x10000) { PetShimMissing("CreateWindowEx(class atom)"); return NULL; }
	cname = cls;
	std::map<std::string, ClassInfo>::iterator it = Classes.find(Lower(cname));
	if (it == Classes.end()) { fprintf(stderr, "peter shim: window class %s is not registered\n", cname.c_str()); return NULL; }

	PetWnd* w = new PetWnd();
	w->cls = it->second.name;
	w->proc = it->second.wc.lpfnWndProc;
	w->style = style; w->exstyle = exstyle;
	w->inst = inst;
	w->text = ((uintptr_t)title > 0x10000 && title) ? title : "";
	w->extra.assign((size_t)(it->second.wc.cbWndExtra > 0 ? it->second.wc.cbWndExtra : 0), 0);
	bool child = (style & WS_CHILD) != 0 && parent != NULL;
	if (child) { w->parent = W(parent); w->id = (UINT_PTR)menu; }
	else { w->owner = W(parent); if (menu) w->menu = (PetMenu*)menu; }
	if ((int)x == (int)0x80000000) x = 40 + (int)Tops.size() * 24;
	if ((int)y == (int)0x80000000) y = 30 + (int)Tops.size() * 24;
	if ((int)cw == (int)0x80000000) cw = DeskW * 2 / 3;
	if ((int)ch == (int)0x80000000) ch = DeskH * 2 / 3;
	w->rc.left = x; w->rc.top = y; w->rc.right = x + cw; w->rc.bottom = y + ch;
	if (it->second.wc.lpszMenuName && !w->menu && (uintptr_t)it->second.wc.lpszMenuName > 0x10000) { }
	Live.insert(w);
	if (child) w->parent->kids.push_back(w);
	else Tops.push_back(w);
	SurfaceFor(w);

	PetCreateStruct cs;
	memset(&cs, 0, sizeof(cs));
	cs.lpCreateParams = param; cs.hInstance = inst; cs.hMenu = menu; cs.hwndParent = parent; cs.cy = ch; cs.cx = cw; cs.y = y; cs.x = x;
	cs.style = (LONG)style; cs.lpszName = title; cs.lpszClass = cls; cs.dwExStyle = exstyle;
	SendMessage((HWND)w, WM_NCCREATE, 0, (LPARAM)&cs);
	LRESULT r = SendMessage((HWND)w, WM_CREATE, 0, (LPARAM)&cs);
	if (r == -1)
	{
		DestroyWindow((HWND)w);
		return NULL;
	}
	w->created = true;
	SendMessage((HWND)w, WM_SIZE, 0, MAKELPARAM(cw, ch));
	SendMessage((HWND)w, WM_MOVE, 0, MAKELPARAM(x, y));
	if (style & WS_VISIBLE) { w->style &= ~WS_VISIBLE; ShowWindow((HWND)w, 1); }
	return (HWND)w;
}

static void RemoveFromLists(PetWnd* w)
{
	if (w->parent) { std::vector<PetWnd*>& k = w->parent->kids; k.erase(std::remove(k.begin(), k.end(), w), k.end()); }
	else Tops.erase(std::remove(Tops.begin(), Tops.end(), w), Tops.end());
	for (size_t i = 0; i < Timers.size(); )
		if (Timers[i].w == w) Timers.erase(Timers.begin() + i); else i++;
	for (size_t i = 0; i < Queue.size(); )
		if (Queue[i].hwnd == (HWND)w) Queue.erase(Queue.begin() + i); else i++;
}

BOOL DestroyWindow(HWND h)
{
	PetWnd* w = W(h);
	if (!PetWndValid(w)) return FALSE;
	// the children first
	std::vector<PetWnd*> kids = w->kids;
	for (size_t i = kids.size(); i > 0; i--) DestroyWindow((HWND)kids[i - 1]);
	if (PetFocus == w || (PetFocus && PetTop(PetFocus) == w)) { SendMessage(h, WM_KILLFOCUS, 0, 0); PetFocus = NULL; }
	if (PetCapture == w) PetCapture = NULL;
	SendMessage(h, WM_DESTROY, 0, 0);
	SendMessage(h, WM_NCDESTROY, 0, 0);
	w->dead = true;
	PetWnd* parentTop = w->parent ? PetTop(w->parent) : NULL;
	bool wasTop = !w->parent;
	bool wasActive = PetActive == w;
	PetCtlDestroy(w);
	RemoveFromLists(w);
	Live.erase(w);
	delete w->surf;
	w->surf = NULL;
	ScreenDirty = true;
	if (w->parent) Invalidate(w->parent, NULL, true);
	if (wasActive || (wasTop && PetActive == NULL))
	{
		PetActive = NULL;
		PetWnd* n = NULL;
		for (size_t i = Tops.size(); i > 0; i--) if (Tops[i - 1]->visible && Tops[i - 1]->enabled) { n = Tops[i - 1]; break; }
		if (!n) for (size_t i = Tops.size(); i > 0; i--) if (Tops[i - 1]->visible) { n = Tops[i - 1]; break; }
		if (n) { PetActive = n; SendMessage((HWND)n, WM_ACTIVATE, 1, 0); if (!PetFocus) SetFocus((HWND)n); }
	}
	(void)parentTop;
	// the memory is kept until the end (a handle that is still used must not crash)
	return TRUE;
}

BOOL IsWindow(HWND h) { return h && Live.count(W(h)) && !W(h)->dead; }

static void BringToFront(PetWnd* w)
{
	if (w->parent) return;
	Tops.erase(std::remove(Tops.begin(), Tops.end(), w), Tops.end());
	Tops.push_back(w);
	Invalidate(w, NULL, true);
	NcInvalidate(w);
	ScreenDirty = true;
}

static void Activate(PetWnd* w)
{
	w = PetTop(w);
	if (!w || w == PetActive || !w->visible) return;
	PetWnd* old = PetActive;
	PetActive = w;
	BringToFront(w);
	if (old && Live.count(old)) { SendMessage((HWND)old, WM_ACTIVATE, 0, (LPARAM)w); NcInvalidate(old); }
	SendMessage((HWND)w, WM_ACTIVATE, 1, 0);
	NcInvalidate(w);
}

BOOL ShowWindow(HWND h, int cmd)
{
	PetWnd* w = W(h);
	if (!PetWndValid(w)) return FALSE;
	bool was = w->visible;
	if (cmd == SW_HIDE) { if (was) { w->visible = false; SendMessage(h, WM_SHOWWINDOW, 0, 0); if (w->parent) Invalidate(w->parent, NULL, true); ScreenDirty = true;
			if (PetActive == w) { PetActive = NULL; for (size_t i = Tops.size(); i > 0; i--) if (Tops[i - 1] != w && Tops[i - 1]->visible) { Activate(Tops[i - 1]); break; } } }
		return was; }
	// without the frame of a window (see PetUiFullscreenFrames) the main window of the editor always fills the screen
	if (!w->parent && !w->zoomed && (cmd == SW_SHOW || cmd == SW_SHOWNORMAL) && (w->style & WS_MAXIMIZEBOX) && (w->style & WS_THICKFRAME) && PetUiFullscreenFrames())
		cmd = SW_SHOWMAXIMIZED;
	if (cmd == SW_SHOWMAXIMIZED && !w->parent)
	{
		w->zoomed = true;
		SetWindowPos(h, NULL, 0, 0, DeskW, DeskH, 4);
	}
	else if ((cmd == SW_RESTORE || cmd == SW_SHOWNORMAL) && w->zoomed && !w->parent && cmd == SW_RESTORE) { w->zoomed = false; }
	w->visible = true;
	if (!was)
	{
		SendMessage(h, WM_SHOWWINDOW, 1, 0);
		Invalidate(w, NULL, true);
		NcInvalidate(w);
		if (w->parent) Invalidate(w->parent, &w->rc, false);
		if (!w->parent && cmd != 8 && cmd != 4 && !(w->exstyle & WS_EX_TOOLWINDOW) && w->enabled) { Activate(w); if (!PetFocus || PetTop(PetFocus) != w) { PetWnd* f = w; SetFocus((HWND)f); } }
	}
	return was;
}

BOOL IsZoomed(HWND h) { return PetWndValid(W(h)) && W(h)->zoomed; }

BOOL EnableWindow(HWND h, BOOL enable)
{
	PetWnd* w = W(h);
	if (!PetWndValid(w)) return FALSE;
	bool was = !w->enabled;
	w->enabled = enable != 0;
	SendMessage(h, WM_ENABLE, enable != 0, 0);
	Invalidate(w, NULL, true);
	return was;
}

static void MoveSize(PetWnd* w, int x, int y, int cw, int ch, bool moved, bool sized)
{
	RECT old = w->rc;
	w->rc.left = x; w->rc.top = y; w->rc.right = x + cw; w->rc.bottom = y + ch;
	if (sized) { SurfaceFor(w); }
	if (w->parent) { Invalidate(w->parent, &old, true); Invalidate(w->parent, &w->rc, false); }
	if (sized || !w->parent) Invalidate(w, NULL, true);
	if (!w->parent) NcInvalidate(w);
	if (sized)
	{
		int cw2, ch2;
		PetClientSize(w, &cw2, &ch2);
		SendMessage((HWND)w, WM_SIZE, w->zoomed ? 2 : 0, MAKELPARAM(cw2, ch2));
	}
	if (moved) SendMessage((HWND)w, WM_MOVE, 0, MAKELPARAM(x, y));
	ScreenDirty = true;
}

BOOL SetWindowPos(HWND h, HWND after, int x, int y, int cx, int cy, UINT flags)
{
	PetWnd* w = W(h);
	if (!PetWndValid(w)) return FALSE;
	int nx = w->rc.left, ny = w->rc.top, nw = w->rc.right - w->rc.left, nh = w->rc.bottom - w->rc.top;
	bool moved = !(flags & SWP_NOMOVE), sized = !(flags & SWP_NOSIZE);
	if (moved) { nx = x; ny = y; }
	if (sized) { nw = cx; nh = cy; }
	if (moved || sized)
	{
		bool realSize = nw != w->rc.right - w->rc.left || nh != w->rc.bottom - w->rc.top;
		bool realMove = nx != w->rc.left || ny != w->rc.top;
		if (realSize || realMove) MoveSize(w, nx, ny, nw, nh, realMove, realSize);
	}
	if (flags & SWP_SHOWWINDOW) ShowWindow(h, 5);
	if (flags & SWP_HIDEWINDOW) ShowWindow(h, 0);
	if (!w->parent && !(flags & SWP_NOZORDER) && after == HWND_TOP) BringToFront(w);
	return TRUE;
}
BOOL MoveWindow(HWND h, int x, int y, int cw, int ch, BOOL repaint)
{
	PetWnd* w = W(h);
	if (!PetWndValid(w)) return FALSE;
	bool realSize = cw != w->rc.right - w->rc.left || ch != w->rc.bottom - w->rc.top;
	bool realMove = x != w->rc.left || y != w->rc.top;
	if (realSize || realMove) MoveSize(w, x, y, cw, ch, realMove, realSize);
	if (repaint) Invalidate(w, NULL, true);
	return TRUE;
}

struct PetDefer { std::vector<std::pair<HWND, RECT> > items; std::vector<UINT> flags; };
HDWP BeginDeferWindowPos(int) { return (HDWP)new PetDefer(); }
HDWP DeferWindowPos(HDWP d, HWND h, HWND, int x, int y, int cx, int cy, UINT flags)
{
	PetDefer* p = (PetDefer*)d;
	RECT r = { x, y, cx, cy };
	p->items.push_back(std::make_pair(h, r)); p->flags.push_back(flags);
	return d;
}
BOOL EndDeferWindowPos(HDWP d)
{
	PetDefer* p = (PetDefer*)d;
	for (size_t i = 0; i < p->items.size(); i++)
		SetWindowPos(p->items[i].first, NULL, p->items[i].second.left, p->items[i].second.top, p->items[i].second.right, p->items[i].second.bottom, p->flags[i]);
	delete p;
	return TRUE;
}

BOOL GetWindowPlacement(HWND h, WINDOWPLACEMENT* wp)
{
	PetWnd* w = W(h);
	if (!PetWndValid(w)) return FALSE;
	memset(wp, 0, sizeof(*wp));
	wp->length = sizeof(*wp);
	wp->showCmd = w->zoomed ? SW_SHOWMAXIMIZED : SW_SHOWNORMAL;
	wp->rcNormalPosition = w->rc;
	return TRUE;
}

BOOL SetWindowText(HWND h, LPCSTR s) { return SendMessage(h, WM_SETTEXT, 0, (LPARAM)(s ? s : "")) != 0; }
int GetWindowTextLength(HWND h) { return (int)SendMessage(h, WM_GETTEXTLENGTH, 0, 0); }
int GetWindowText(HWND h, LPSTR buf, int n) { return (int)SendMessage(h, WM_GETTEXT, (WPARAM)n, (LPARAM)buf); }
int GetClassName(HWND h, LPSTR buf, int n)
{
	PetWnd* w = W(h);
	if (!PetWndValid(w) || n <= 0) return 0;
	strncpy(buf, w->cls.c_str(), n - 1); buf[n - 1] = 0;
	return (int)strlen(buf);
}

LONG GetWindowLong(HWND h, int idx)
{
	PetWnd* w = W(h);
	if (!PetWndValid(w)) return 0;
	switch (idx)
	{
	case -16: return (LONG)w->style;
	case -20: return (LONG)w->exstyle;
	case -21: return (LONG)w->user;
	case -12: return (LONG)w->id;
	case -4: return (LONG)(intptr_t)w->proc;
	case -6: return (LONG)(intptr_t)w->inst;
	case -8: return (LONG)(intptr_t)(w->parent ? w->parent : w->owner);
	}
	if (idx >= 0 && (size_t)idx + 4 <= w->extra.size()) { LONG v; memcpy(&v, &w->extra[idx], 4); return v; }
	return 0;
}
LONG SetWindowLong(HWND h, int idx, LONG v)
{
	PetWnd* w = W(h);
	if (!PetWndValid(w)) return 0;
	LONG old = GetWindowLong(h, idx);
	switch (idx)
	{
	case -16:
	{
		DWORD ns = (DWORD)v;
		SendMessage(h, WM_STYLECHANGED, (WPARAM)-16, 0);
		w->style = ns;
		if (!w->parent) NcInvalidate(w);
		Invalidate(w, NULL, true);
		break;
	}
	case -20: w->exstyle = (DWORD)v; Invalidate(w, NULL, true); break;
	case -21: w->user = v; break;
	case -12: w->id = (UINT_PTR)(DWORD)v; break;
	case -4: w->proc = (WNDPROC)(intptr_t)v; break;
	default: if (idx >= 0 && (size_t)idx + 4 <= w->extra.size()) memcpy(&w->extra[idx], &v, 4);
	}
	return old;
}

HWND GetDlgItem(HWND dlg, int id)
{
	PetWnd* w = W(dlg);
	if (!PetWndValid(w)) return NULL;
	for (size_t i = 0; i < w->kids.size(); i++) if ((int)w->kids[i]->id == id) return (HWND)w->kids[i];
	return NULL;
}
HWND GetWindow(HWND h, UINT cmd)
{
	PetWnd* w = W(h);
	if (!PetWndValid(w)) return NULL;
	std::vector<PetWnd*>& sib = w->parent ? w->parent->kids : Tops;
	size_t i = std::find(sib.begin(), sib.end(), w) - sib.begin();
	switch (cmd)
	{
	case 0: return sib.empty() ? NULL : (HWND)sib[sib.size() - 1];			// GW_HWNDFIRST
	case 1: return sib.empty() ? NULL : (HWND)sib[0];						// GW_HWNDLAST
	case 2: return i > 0 ? (HWND)sib[i - 1] : NULL;							// GW_HWNDNEXT (lower in the order)
	case 3: return i + 1 < sib.size() ? (HWND)sib[i + 1] : NULL;			// GW_HWNDPREV
	case 4: return (HWND)w->owner;											// GW_OWNER
	case 5: return w->kids.empty() ? NULL : (HWND)w->kids[w->kids.size() - 1];	// GW_CHILD
	}
	return NULL;
}

// the window under a point of the desktop (its client area), lx, ly = the point in the client area; the NC area gives lx = ly = -0x8000
static PetWnd* HitChild(PetWnd* w, int ax, int ay, int px, int py, int* lx, int* ly)
{
	// ax, ay = the client origin of w in the surface, px, py = the point in the surface
	for (size_t i = w->kids.size(); i > 0; i--)
	{
		PetWnd* k = w->kids[i - 1];
		if (!k->visible) continue;
		int kl, kt;
		PetClientOffset(k, &kl, &kt);
		int x0 = ax + k->rc.left, y0 = ay + k->rc.top, x1 = x0 + (k->rc.right - k->rc.left), y1 = y0 + (k->rc.bottom - k->rc.top);
		if (px < x0 || py < y0 || px >= x1 || py >= y1) continue;
		int cw, ch;
		PetClientSize(k, &cw, &ch);
		if (px >= x0 + kl && py >= y0 + kt && px < x0 + kl + cw && py < y0 + kt + ch)
		{
			PetWnd* r = HitChild(k, x0 + kl, y0 + kt, px, py, lx, ly);
			if (r) return r;
			*lx = px - (x0 + kl); *ly = py - (y0 + kt);
			return k;
		}
		*lx = *ly = -0x8000;
		return k;
	}
	return NULL;
}

PetWnd* PetWindowAt(int sx, int sy, int* lx, int* ly)
{
	for (size_t i = Tops.size(); i > 0; i--)
	{
		PetWnd* t = Tops[i - 1];
		if (!t->visible) continue;
		int px = sx - t->rc.left, py = sy - t->rc.top;
		if (px < 0 || py < 0 || px >= t->rc.right - t->rc.left || py >= t->rc.bottom - t->rc.top) continue;
		int l, tt, cw, ch;
		PetClientOffset(t, &l, &tt);
		PetClientSize(t, &cw, &ch);
		if (px >= l && py >= tt && px < l + cw && py < tt + ch)
		{
			PetWnd* r = HitChild(t, l, tt, px, py, lx, ly);
			if (r) return r;
			*lx = px - l; *ly = py - tt;
			return t;
		}
		*lx = *ly = -0x8000;
		return t;
	}
	return NULL;
}

HWND ChildWindowFromPointEx(HWND h, POINT pt, UINT)
{
	PetWnd* w = W(h);
	if (!PetWndValid(w)) return NULL;
	for (size_t i = w->kids.size(); i > 0; i--)
	{
		PetWnd* k = w->kids[i - 1];
		if (k->visible && pt.x >= k->rc.left && pt.y >= k->rc.top && pt.x < k->rc.right && pt.y < k->rc.bottom) return (HWND)k;
	}
	return h;
}

// ---------------------------------------------------------------------------------------------------------------------- focus, capture, keyboard

HWND SetFocus(HWND h)
{
	PetWnd* n = W(h);
	PetWnd* old = PetFocus;
	if (n && !PetWndValid(n)) return (HWND)old;
	if (n == old) return (HWND)old;
	if (n && !n->enabled) return (HWND)old;
	PetFocus = n;
	if (PetRemoteActive())
	{
		// the keyboard of the system for the windows that edit a text
		std::string c = n ? Lower(n->cls) : std::string();
		PetRemoteKeyboard(c.compare(0, 4, "edit") == 0 || c.compare(0, 8, "richedit") == 0);
	}
	if (old && Live.count(old)) SendMessage((HWND)old, WM_KILLFOCUS, (WPARAM)n, 0);
	if (n) SendMessage((HWND)n, WM_SETFOCUS, (WPARAM)old, 0);
	return (HWND)old;
}
HWND GetFocus(void) { return (HWND)PetFocus; }
HWND GetForegroundWindow(void) { return (HWND)PetActive; }
BOOL SetForegroundWindow(HWND h) { if (PetWndValid(W(h))) Activate(W(h)); return TRUE; }
HWND SetCapture(HWND h) { PetWnd* o = PetCapture; PetCapture = PetWndValid(W(h)) ? W(h) : NULL; return (HWND)o; }
BOOL ReleaseCapture(void)
{
	PetWnd* o = PetCapture;
	PetCapture = NULL;
	if (o && Live.count(o)) SendMessage((HWND)o, WM_CAPTURECHANGED, 0, 0);
	return TRUE;
}
bool PetKeyDown(int vk) { return vk >= 0 && vk < 256 && Keys[vk]; }
SHORT GetKeyState(int vk)
{
	if (vk < 0 || vk > 255) return 0;
	SHORT r = Keys[vk] ? (SHORT)0x8000 : 0;
	if (vk == VK_LBUTTON) r = (MouseButtons & 1) ? (SHORT)0x8000 : 0;
	if (vk == VK_RBUTTON) r = (MouseButtons & 2) ? (SHORT)0x8000 : 0;
	if (vk == VK_MBUTTON) r = (MouseButtons & 4) ? (SHORT)0x8000 : 0;
	return r;
}
BOOL GetCursorPos(LPPOINT p) { p->x = MouseX; p->y = MouseY; return TRUE; }
HCURSOR SetCursor(HCURSOR c)
{
	HCURSOR o = CurrentCursor;
	CurrentCursor = c;
	PetCursor* pc = (PetCursor*)c;
	if (pc && pc->kind == GDI_CURSOR) PetUiSetCursor(pc->image ? -1 : pc->hx);
	return o;
}
HCURSOR GetCursor(void) { return CurrentCursor; }

// ---------------------------------------------------------------------------------------------------------------------- timers

UINT_PTR SetTimer(HWND h, UINT_PTR id, UINT ms, TIMERPROC proc)
{
	InitScreen();
	PetWnd* w = W(h);
	if (!h) id = NextTimer++;
	for (size_t i = 0; i < Timers.size(); i++)
		if (Timers[i].w == w && Timers[i].id == id) { Timers[i].interval = ms; Timers[i].next = Now() + ms; Timers[i].proc = proc; return id; }
	TimerInfo t;
	t.w = w; t.id = id; t.interval = ms ? ms : 1; t.next = Now() + t.interval; t.proc = proc;
	Timers.push_back(t);
	return id;
}
BOOL KillTimer(HWND h, UINT_PTR id)
{
	for (size_t i = 0; i < Timers.size(); i++)
		if (Timers[i].w == W(h) && Timers[i].id == id) { Timers.erase(Timers.begin() + i); return TRUE; }
	return FALSE;
}

static void FireTimers()
{
	unsigned now = Now();
	for (size_t i = 0; i < Timers.size(); i++)
	{
		TimerInfo t = Timers[i];
		if ((int)(now - t.next) < 0) continue;
		Timers[i].next = now + t.interval;
		if (t.proc) t.proc((HWND)t.w, WM_TIMER, t.id, now);
		else
		{
			// a WM_TIMER already waiting is not queued again
			bool waiting = false;
			for (size_t k = 0; k < Queue.size(); k++) if (Queue[k].message == WM_TIMER && Queue[k].hwnd == (HWND)t.w && Queue[k].wParam == t.id) waiting = true;
			if (!waiting) PostMsg(t.w, WM_TIMER, t.id, 0);
		}
	}
}

static int NextTimerMs()
{
	if (Timers.empty()) return -1;
	unsigned now = Now();
	int best = 1 << 30;
	for (size_t i = 0; i < Timers.size(); i++)
	{
		int d = (int)(Timers[i].next - now);
		if (d < best) best = d;
	}
	return best < 0 ? 0 : best;
}

// ---------------------------------------------------------------------------------------------------------------------- the screen

static void Compose()
{
	if (!ScreenOpen) return;
	uint32_t bg = 0x00808080u;
	for (size_t i = 0; i < Desktop.size(); i++) Desktop[i] = bg;
	for (size_t k = 0; k < Tops.size(); k++)
	{
		PetWnd* t = Tops[k];
		if (!t->visible || !t->surf) continue;
		int ww = t->surf->w, hh = t->surf->h;
		for (int y = 0; y < hh; y++)
		{
			int dy = t->rc.top + y;
			if (dy < 0 || dy >= DeskH) continue;
			int x0 = t->rc.left < 0 ? -t->rc.left : 0, x1 = t->rc.left + ww > DeskW ? DeskW - t->rc.left : ww;
			if (x1 <= x0) continue;
			memcpy(&Desktop[(size_t)dy * DeskW + t->rc.left + x0], &t->surf->px[(size_t)y * ww + x0], (size_t)(x1 - x0) * 4);
		}
	}
}

void PetScreenSize(int* w, int* h) { InitScreen(); *w = DeskW; *h = DeskH; }
const uint32_t* PetScreenPixels(int* w, int* h) { *w = DeskW; *h = DeskH; return Desktop.data(); }

void PetPresentScreen()
{
	if (!ScreenOpen) return;
	Compose();
	extern void PetDrawOverlays(uint32_t* px, int w, int h);
	PetDrawOverlays(Desktop.data(), DeskW, DeskH);
	PetUiPresent(Desktop.data(), DeskW, DeskH);
}

// the painting: the windows with something to draw, the parent first, then its children
static void PaintNc(PetWnd* w);

static void PaintTree(PetWnd* w, int depth)
{
	if (!PetWndValid(w) || !w->visible || depth > 40) return;
	if (w->hasInval)
	{
		RECT r = w->inval;
		bool erase = w->erase;
		w->hasInval = false; w->erase = false;
		if (!w->parent) PaintNc(w);
		else if ((w->exstyle & WS_EX_CLIENTEDGE) || (w->style & WS_BORDER)) SendMessage((HWND)w, WM_NCPAINT, 1, 0);
		if (r.right > r.left && r.bottom > r.top)
		{
			int cw, ch;
			PetClientSize(w, &cw, &ch);
			w->inval = r;												// BeginPaint reports it
			w->hasInval = false;
			if (erase)
			{
				PetDC* dc = PetNewWindowDC(w, true);
				// the part to draw
				int ax, ay;
				PetAbsClient(w, &ax, &ay);
				RECT c = { ax + r.left, ay + r.top, ax + r.right, ay + r.bottom };
				if (c.left > dc->clip.left) dc->clip.left = c.left;
				if (c.top > dc->clip.top) dc->clip.top = c.top;
				if (c.right < dc->clip.right) dc->clip.right = c.right;
				if (c.bottom < dc->clip.bottom) dc->clip.bottom = c.bottom;
				SendMessage((HWND)w, WM_ERASEBKGND, (WPARAM)dc, 0);
				delete dc;
			}
			SendMessage((HWND)w, WM_PAINT, 0, 0);
			// the children over the painted part must draw themselves again
			for (size_t i = 0; i < w->kids.size(); i++)
			{
				PetWnd* k = w->kids[i];
				if (!k->visible) continue;
				int kl, kt;
				PetClientOffset(w, &kl, &kt);
				RECT kr = k->rc;
				if (kr.right <= r.left || kr.left >= r.right || kr.bottom <= r.top || kr.top >= r.bottom) continue;
				RECT own = { 0, 0, kr.right - kr.left, kr.bottom - kr.top };
				int l2, t2;
				PetClientOffset(k, &l2, &t2);
				RECT inner = { own.left - l2, own.top - t2, own.right - l2, own.bottom - t2 };
				Invalidate(k, &inner, false);
				if (!k->hasInval) { }
				else { k->inval = inner; }
				// the frame of a child (the edge) belongs to it
				k->hasInval = true;
				int kcw, kch;
				PetClientSize(k, &kcw, &kch);
				k->inval.left = 0; k->inval.top = 0; k->inval.right = kcw; k->inval.bottom = kch;
			}
		}
	}
	std::vector<PetWnd*> kids = w->kids;
	for (size_t i = 0; i < kids.size(); i++) PaintTree(kids[i], depth + 1);
}

void PetFlushPaint()
{
	if (!ScreenOpen) return;
	for (int round = 0; round < 3; round++)
	{
		std::vector<PetWnd*> tops = Tops;
		for (size_t i = 0; i < tops.size(); i++) PaintTree(tops[i], 0);
		bool more = false;
		for (size_t i = 0; i < Tops.size(); i++)
		{
			std::vector<PetWnd*> st; st.push_back(Tops[i]);
			while (!st.empty()) { PetWnd* p = st.back(); st.pop_back(); if (p->visible && p->hasInval) more = true; for (size_t k = 0; k < p->kids.size(); k++) st.push_back(p->kids[k]); }
		}
		if (!more) break;
	}
	if (ScreenDirty) { ScreenDirty = false; PetPresentScreen(); }
}

BOOL UpdateWindow(HWND h)
{
	PetWnd* w = W(h);
	if (!PetWndValid(w)) return FALSE;
	std::vector<PetWnd*> tops(1, PetTop(w));
	PaintTree(tops[0], 0);
	return TRUE;
}

HDC BeginPaint(HWND h, LPPAINTSTRUCT ps)
{
	PetWnd* w = W(h);
	memset(ps, 0, sizeof(*ps));
	if (!PetWndValid(w)) return NULL;
	PetDC* dc = PetNewWindowDC(w, true);
	ps->hdc = (HDC)dc;
	ps->rcPaint = w->inval;
	int cw, ch;
	PetClientSize(w, &cw, &ch);
	if (ps->rcPaint.right <= ps->rcPaint.left || ps->rcPaint.bottom <= ps->rcPaint.top) { ps->rcPaint.left = ps->rcPaint.top = 0; ps->rcPaint.right = cw; ps->rcPaint.bottom = ch; }
	int ax, ay;
	PetAbsClient(w, &ax, &ay);
	RECT c = { ax + ps->rcPaint.left, ay + ps->rcPaint.top, ax + ps->rcPaint.right, ay + ps->rcPaint.bottom };
	if (c.left > dc->clip.left) dc->clip.left = c.left;
	if (c.top > dc->clip.top) dc->clip.top = c.top;
	if (c.right < dc->clip.right) dc->clip.right = c.right;
	if (c.bottom < dc->clip.bottom) dc->clip.bottom = c.bottom;
	ps->fErase = FALSE;
	return (HDC)dc;
}
BOOL EndPaint(HWND, const PAINTSTRUCT* ps) { delete (PetDC*)ps->hdc; return TRUE; }

// ---------------------------------------------------------------------------------------------------------------------- the frame of a window

DWORD PetSysColor(int i);
COLORREF PetSysColorRGB(int i) { return PetSysColor(i); }

static void PaintNc(PetWnd* w)
{
	PetDC* dc = PetNewWindowDC(w, false);
	int ww = w->rc.right - w->rc.left, hh = w->rc.bottom - w->rc.top;
	int b, cap, menu;
	FrameSizes(w, &b, &cap, &menu);
	bool active = (PetTop(w) == PetActive);
	if (b > 0)
	{
		// only the frame, the caption and the menu: the client area belongs to the program (it may draw there itself)
		{
			int cl, ct, cw0, ch0;
			PetClientOffset(w, &cl, &ct);
			PetClientSize(w, &cw0, &ch0);
			COLORREF face = PetSysColor(15);
			PetFill(dc, 0, 0, ww, ct, face);
			PetFill(dc, 0, ct + ch0, ww, hh - ct - ch0, face);
			PetFill(dc, 0, ct, cl, ch0, face);
			PetFill(dc, cl + cw0, ct, ww - cl - cw0, ch0, face);
		}
		if (b >= 3)
		{
			RECT r = { 0, 0, ww, hh };
			DrawEdge((HDC)dc, &r, 5 /*EDGE_RAISED*/, 0xF);
			if (!PetSkinOn()) { PetFill(dc, 1, 1, 1, hh - 2, PetSysColor(22)); PetFill(dc, 1, 1, ww - 2, 1, PetSysColor(22)); }
		}
		else
		{
			COLORREF fc = PetSkinOn() ? PetSkinColor(SK_OUTLINEVAR) : 0;
			PetFill(dc, 0, 0, ww, 1, fc); PetFill(dc, 0, hh - 1, ww, 1, fc); PetFill(dc, 0, 0, 1, hh, fc); PetFill(dc, ww - 1, 0, 1, hh, fc);
		}
	}
	if (cap > 0)
	{
		int cx = b, cy = b, cw = ww - 2 * b;
		COLORREF a = active ? PetSysColor(2) : PetSysColor(3);
		PetFill(dc, cx, cy, cw, cap - 1, a);
		PetFont* f = (PetFont*)GetStockObject(13);
		PetDC tdc = *dc;
		tdc.font = f;
		tdc.clip.left = dc->ox + cx + 2; tdc.clip.right = dc->ox + cx + cw - 3 * (cap - 2) - 2; tdc.clip.top = dc->oy + cy; tdc.clip.bottom = dc->oy + cy + cap;
		int asc, desc, hg, avg;
		PetFontMetrics(f, &asc, &desc, &hg, &avg);
		PetDrawTextRaw(&tdc, cx + 4, cy + (cap - 1 - hg) / 2, w->text.c_str(), (int)w->text.size(), PetSkinOn() ? PetSysColor(active ? 9 : 19) : 0xffffff, false);
		// the buttons: minimize, maximize, close
		int bs = cap - 5, bx = cx + cw - 2 - bs;
		for (int k = 0; k < 3; k++)
		{
			if (k == 0 && !(w->style & WS_SYSMENU)) break;
			if (k == 1 && !(w->style & WS_MAXIMIZEBOX)) { bx -= bs + 2; continue; }
			if (k == 2 && !(w->style & WS_MINIMIZEBOX)) break;
			RECT r = { bx, cy + 2, bx + bs, cy + 2 + bs };
			int mx = bx + bs / 2, my = cy + 2 + bs / 2;
			if (PetSkinOn())
			{
				// flat glyphs without a button
				COLORREF ink = PetSysColor(active ? 9 : 19);
				if (k == 0) { PetLineAA(dc, mx - 4.0f, my - 4.0f, mx + 4.0f, my + 4.0f, 1.6f, ink); PetLineAA(dc, mx - 4.0f, my + 4.0f, mx + 4.0f, my - 4.0f, 1.6f, ink); }
				else if (k == 1) PetRoundFrame(dc, mx - 4, my - 4, 9, 9, 1, 1, ink);
				else PetFill(dc, mx - 4, my + 3, 9, 1, ink);
				bx -= bs + (k == 0 ? 2 : 0);
				if (k == 0) bx -= 2;
				continue;
			}
			PetFill(dc, r.left, r.top, bs, bs, PetSysColor(15));
			DrawEdge((HDC)dc, &r, 5, 0xF);
			if (k == 0) { for (int d = -3; d <= 3; d++) { PetFill(dc, mx + d, my + d, 2, 1, 0); PetFill(dc, mx + d, my - d, 2, 1, 0); } }
			else if (k == 1) { PetFill(dc, mx - 4, my - 4, 9, 1, 0); PetFill(dc, mx - 4, my + 4, 9, 1, 0); PetFill(dc, mx - 4, my - 4, 1, 9, 0); PetFill(dc, mx + 4, my - 4, 1, 9, 0); PetFill(dc, mx - 4, my - 3, 9, 1, 0); }
			else { PetFill(dc, mx - 3, my + 3, 6, 2, 0); }
			bx -= bs + (k == 0 ? 2 : 0);
			if (k == 0) bx -= 2;
		}
	}
	if (menu > 0) PetDrawMenuBar(w);
	delete dc;
}

void PetPaintNc(PetWnd* w) { PaintNc(w); }

// ---------------------------------------------------------------------------------------------------------------------- DefWindowProc

static int HitTestNc(PetWnd* w, int sx, int sy)
{
	if (IsChild(w)) return HTCLIENT;
	int px = sx - w->rc.left, py = sy - w->rc.top;
	int ww = w->rc.right - w->rc.left, hh = w->rc.bottom - w->rc.top;
	int b, cap, menu, l, t, cw, ch;
	FrameSizes(w, &b, &cap, &menu);
	PetClientOffset(w, &l, &t);
	PetClientSize(w, &cw, &ch);
	if (px < 0 || py < 0 || px >= ww || py >= hh) return HTNOWHERE;
	if (px >= l && py >= t && px < l + cw && py < t + ch) return HTCLIENT;
	if (cap > 0 && py >= b && py < b + cap)
	{
		int bs = cap - 5, bx = ww - b - 2 - bs;
		if ((w->style & WS_SYSMENU) && px >= bx && px < bx + bs) return HTCLOSE;
		return HTCAPTION;
	}
	if (menu > 0 && py >= b + cap && py < b + cap + menu) return HTMENU;
	if ((w->style & WS_THICKFRAME) && !w->zoomed)
	{
		bool left = px < b, right = px >= ww - b, top = py < b, bottom = py >= hh - b;
		if (left && top) return HTTOPLEFT; if (right && top) return HTTOPRIGHT; if (left && bottom) return HTBOTTOMLEFT; if (right && bottom) return HTBOTTOMRIGHT;
		if (left) return HTLEFT; if (right) return HTRIGHT; if (top) return HTTOP; if (bottom) return HTBOTTOM;
	}
	return HTBORDER;
}

LRESULT DefWindowProc(HWND h, UINT msg, WPARAM wp, LPARAM lp)
{
	PetWnd* w = W(h);
	if (!PetWndValid(w)) return 0;
	switch (msg)
	{
	case WM_NCCREATE: return 1;
	case WM_NCPAINT:
		if (!IsChild(w)) PaintNc(w);
		else
		{
			PetDC* dc = PetNewWindowDC(w, false);
			int ww = w->rc.right - w->rc.left, hh = w->rc.bottom - w->rc.top;
			if (w->exstyle & WS_EX_CLIENTEDGE) { RECT r = { 0, 0, ww, hh }; DrawEdge((HDC)dc, &r, 2 /*EDGE_SUNKEN*/ | 8, 0xF); }
			else if (w->style & WS_BORDER) { PetFill(dc, 0, 0, ww, 1, 0); PetFill(dc, 0, hh - 1, ww, 1, 0); PetFill(dc, 0, 0, 1, hh, 0); PetFill(dc, ww - 1, 0, 1, hh, 0); }
			delete dc;
		}
		return 0;
	case WM_ERASEBKGND:
	{
		PetDC* dc = (PetDC*)wp;
		if (!dc) return 0;
		std::map<std::string, ClassInfo>::iterator it = Classes.find(Lower(w->cls));
		HBRUSH br = it != Classes.end() ? it->second.wc.hbrBackground : NULL;
		int cw, ch;
		PetClientSize(w, &cw, &ch);
		RECT r = { 0, 0, cw, ch };
		if (br)
		{
			if ((uintptr_t)br < 40) { PetBrush tmp; tmp.color = PetSysColor((int)(uintptr_t)br - 1); FillRect((HDC)dc, &r, (HBRUSH)&tmp); }
			else FillRect((HDC)dc, &r, br);
		}
		return 1;
	}
	case WM_PAINT: { PAINTSTRUCT ps; BeginPaint(h, &ps); EndPaint(h, &ps); return 0; }
	case WM_CLOSE: DestroyWindow(h); return 0;
	case WM_SETTEXT:
		w->text = lp ? (const char*)lp : "";
		if (!IsChild(w)) NcInvalidate(w); else Invalidate(w, NULL, true);
		return 1;
	case WM_GETTEXT:
	{
		if (wp == 0 || !lp) return 0;
		size_t n = w->text.size() < wp - 1 ? w->text.size() : wp - 1;
		memcpy((void*)lp, w->text.data(), n);
		((char*)lp)[n] = 0;
		return (LRESULT)n;
	}
	case WM_GETTEXTLENGTH: return (LRESULT)w->text.size();
	case WM_SETFONT: w->font = (PetFont*)wp; if (lp) Invalidate(w, NULL, true); return 0;
	case WM_GETFONT: return (LRESULT)w->font;
	case WM_NCHITTEST: return HitTestNc(w, (short)LOWORD(lp), (short)HIWORD(lp));
	case WM_NCACTIVATE: NcInvalidate(w); return 1;
	case WM_SETCURSOR: return 0;
	case WM_MOUSEACTIVATE: return 1;
	case WM_SYSCOMMAND:
		switch (wp & 0xFFF0)
		{
		case SC_CLOSE: SendMessage(h, WM_CLOSE, 0, 0); break;
		case SC_MAXIMIZE: ShowWindow(h, SW_SHOWMAXIMIZED); break;
		case SC_RESTORE: if (w->zoomed) { w->zoomed = false; NcInvalidate(w); } break;
		}
		return 0;
	case WM_NCLBUTTONDOWN:
		if (wp == HTCAPTION && !w->zoomed) { DragWnd = w; DragDX = MouseX - w->rc.left; DragDY = MouseY - w->rc.top; PetCapture = NULL; }
		else if (wp == HTCLOSE) SendMessage(h, WM_SYSCOMMAND, SC_CLOSE, lp);
		else if (wp == HTMENU) { int b, c, m; FrameSizes(w, &b, &c, &m); PetTrackMenu(w, w->menu, MouseX - w->rc.left, MouseY - w->rc.top, 1); }
		Activate(w);
		return 0;
	case WM_NCLBUTTONDBLCLK:
		if (wp == HTCAPTION && (w->style & WS_MAXIMIZEBOX)) SendMessage(h, WM_SYSCOMMAND, w->zoomed ? SC_RESTORE : SC_MAXIMIZE, lp);
		return 0;
	case WM_GETDLGCODE: return 0;
	case WM_CTLCOLORSTATIC: case WM_CTLCOLORBTN: case WM_CTLCOLORDLG: case WM_CTLCOLORMSGBOX: case WM_CTLCOLORSCROLLBAR:
		return 0;
	case WM_CTLCOLOREDIT: case WM_CTLCOLORLISTBOX: return 0;
	}
	return 0;
}

LRESULT CallWindowProc(WNDPROC p, HWND h, UINT m, WPARAM wp, LPARAM lp) { return p ? p(h, m, wp, lp) : 0; }

// ---------------------------------------------------------------------------------------------------------------------- input -> messages

static int KeyMods() { return (Keys[VK_SHIFT] ? 1 : 0) | (Keys[VK_CONTROL] ? 2 : 0) | (Keys[VK_MENU] ? 4 : 0); }
static WPARAM MouseKeys() { return (MouseButtons & 1 ? MK_LBUTTON : 0) | (MouseButtons & 2 ? MK_RBUTTON : 0) | (MouseButtons & 4 ? MK_MBUTTON : 0) | (Keys[VK_SHIFT] ? MK_SHIFT : 0) | (Keys[VK_CONTROL] ? MK_CONTROL : 0); }

static bool EnabledChain(PetWnd* w) { for (; w; w = w->parent) if (!w->enabled) return false; return true; }

static void MouseEvent(int type, int x, int y, int button)
{
	MouseX = x; MouseY = y;
	if (DragWnd)
	{
		if (type == PUE_MOUSEUP) { DragWnd = NULL; }
		else if (type == PUE_MOUSEMOVE && Live.count(DragWnd)) { MoveWindow((HWND)DragWnd, x - DragDX, y - DragDY, DragWnd->rc.right - DragWnd->rc.left, DragWnd->rc.bottom - DragWnd->rc.top, FALSE); }
		return;
	}
	int lx = 0, ly = 0;
	PetWnd* target = PetCapture;
	bool nc = false;
	if (target)
	{
		int ox, oy, l, t;
		ScreenOrigin(target, &ox, &oy);
		PetClientOffset(target, &l, &t);
		lx = x - ox - l; ly = y - oy - t;
	}
	else
	{
		target = PetWindowAt(x, y, &lx, &ly);
		if (target && lx == -0x8000) nc = true;
	}
	if (!target) return;
	// a window that is not enabled (the owner of a modal dialog) takes no clicks
	if (!EnabledChain(target))
	{
		if (type == PUE_MOUSEDOWN) { PetWnd* top = PetTop(target); (void)top; }
		return;
	}
	LPARAM lp = MAKELPARAM((short)lx, (short)ly);
	LPARAM slp = MAKELPARAM((short)x, (short)y);
	if (nc)
	{
		PetWnd* t = PetTop(target);
		int hit = (int)SendMessage((HWND)t, WM_NCHITTEST, 0, slp);
		UINT base = button == 1 ? WM_NCLBUTTONDOWN : button == 2 ? WM_NCRBUTTONDOWN : WM_NCMBUTTONDOWN;
		if (type == PUE_MOUSEDOWN) PostMsg(t, base, (WPARAM)hit, slp);
		else if (type == PUE_MOUSEUP) PostMsg(t, base + 1, (WPARAM)hit, slp);
		else PostMsg(t, WM_NCMOUSEMOVE, (WPARAM)hit, slp);
		return;
	}
	if (type == PUE_MOUSEMOVE) { PetHover(target, lx, ly, x, y); PostMsg(target, WM_MOUSEMOVE, MouseKeys(), lp); return; }
	if (type == PUE_MOUSEDOWN || type == PUE_WHEEL) PetHoverCancel();
	if (type == PUE_WHEEL) { PostMsg(target, WM_MOUSEWHEEL, MAKELONG(MouseKeys(), (short)(button * 120)), slp); return; }
	if (type == PUE_MOUSEDOWN)
	{
		MouseButtons |= (1 << (button - 1));
		PetWnd* top = PetTop(target);
		if (top != PetActive) Activate(top);
		unsigned now = Now();
		bool dbl = (now - LastClickTime < 600) && abs(x - LastClickX) < 16 && abs(y - LastClickY) < 16 && LastClickButton == button;		// (touch: a finger moves and is slower than a mouse)
		std::map<std::string, ClassInfo>::iterator it = Classes.find(Lower(target->cls));
		bool wantsDbl = it != Classes.end() && ((it->second.wc.style & CS_DBLCLKS) != 0);
		if (dbl && wantsDbl) { PostMsg(target, button == 1 ? WM_LBUTTONDBLCLK : button == 2 ? WM_RBUTTONDBLCLK : WM_MBUTTONDBLCLK, MouseKeys(), lp); LastClickTime = 0; }
		else { PostMsg(target, button == 1 ? WM_LBUTTONDOWN : button == 2 ? WM_RBUTTONDOWN : WM_MBUTTONDOWN, MouseKeys(), lp); LastClickTime = now; LastClickX = x; LastClickY = y; LastClickButton = button; }
	}
	else if (type == PUE_MOUSEUP)
	{
		MouseButtons &= ~(1 << (button - 1));
		PostMsg(target, button == 1 ? WM_LBUTTONUP : button == 2 ? WM_RBUTTONUP : WM_MBUTTONUP, MouseKeys(), lp);
	}
}

static void KeyEvent(int type, int vk, int mods)
{
	if (vk < 0 || vk > 255) return;
	bool down = type == PUE_KEYDOWN;
	bool repeat = down && Keys[vk];
	Keys[vk] = down;
	Keys[VK_SHIFT] = (mods & 1) != 0; Keys[VK_CONTROL] = (mods & 2) != 0; Keys[VK_MENU] = (mods & 4) != 0;
	if (vk == VK_SHIFT) Keys[VK_SHIFT] = down;
	if (vk == VK_CONTROL) Keys[VK_CONTROL] = down;
	if (vk == VK_MENU) Keys[VK_MENU] = down;
	PetWnd* target = PetFocus && PetWndValid(PetFocus) ? PetFocus : PetActive;
	if (!target) return;
	bool sys = (Keys[VK_MENU] && !Keys[VK_CONTROL]) || vk == VK_F10;
	UINT m = down ? (sys ? WM_SYSKEYDOWN : WM_KEYDOWN) : (sys ? WM_SYSKEYUP : WM_KEYUP);
	LPARAM lp = 1 | (repeat ? 0x40000000 : 0) | (down ? 0 : 0xC0000000u) | (sys ? 0x20000000 : 0);
	PostMsg(target, m, (WPARAM)vk, lp);
	// what TranslateMessage does for the keys that give characters without the text input of the platform
	if (down && !sys && !Keys[VK_CONTROL] && (vk == VK_BACK || vk == VK_TAB || vk == VK_RETURN || vk == VK_ESCAPE))
		PostMsg(target, WM_CHAR, (WPARAM)(vk == VK_BACK ? 8 : vk == VK_TAB ? 9 : vk == VK_RETURN ? 13 : 27), lp);
}

static void HandleEvent(const PetUiEvent& ev)
{
	switch (ev.type)
	{
	case PUE_QUIT:
		if (PetActive) PostMsg(PetActive, WM_CLOSE, 0, 0); else QuitPosted = true;
		break;
	case PUE_MOUSEMOVE: MouseEvent(PUE_MOUSEMOVE, ev.x, ev.y, 0); break;
	case PUE_MOUSEDOWN: MouseEvent(PUE_MOUSEDOWN, ev.x, ev.y, ev.button); break;
	case PUE_MOUSEUP: MouseEvent(PUE_MOUSEUP, ev.x, ev.y, ev.button); break;
	case PUE_WHEEL: MouseEvent(PUE_WHEEL, ev.x, ev.y, ev.button); break;
	case PUE_KEYDOWN: case PUE_KEYUP: KeyEvent(ev.type, ev.key, ev.mods); break;
	case PUE_CHAR:
	{
		PetWnd* target = PetFocus && PetWndValid(PetFocus) ? PetFocus : PetActive;
		if (!target) break;
		unsigned ch = ev.ch;
		if (ch >= 128)
		{
			WCHAR wc[2] = { (WCHAR)ch, 0 };
			char mb[8];
			int n = PlatWideToMulti(PlatCodePage(), wc, 1, mb, 8);
			ch = n > 0 ? (unsigned char)mb[0] : '?';
		}
		PostMsg(target, Keys[VK_MENU] && !Keys[VK_CONTROL] ? WM_SYSCHAR : WM_CHAR, (WPARAM)ch, 1);
		break;
	}
	case PUE_COMMAND:
	{
		// a command of the application around the editor (the menu or the buttons of Android): as the menu item of the main window
		PetWnd* main = Tops.empty() ? NULL : Tops[0];
		if (main && PetWndValid(main)) PostMsg(main, WM_COMMAND, MAKEWPARAM(ev.key, 0), 0);
		break;
	}
	case PUE_RESIZE:
	{
		if (ev.x > 0 && ev.y > 0 && (ev.x != DeskW || ev.y != DeskH))
		{
			DeskW = ev.x; DeskH = ev.y;
			Desktop.assign((size_t)DeskW * DeskH, 0x00808080u);
			for (size_t i = 0; i < Tops.size(); i++)
				if (Tops[i]->zoomed) MoveWindow((HWND)Tops[i], 0, 0, DeskW, DeskH, TRUE);
			ScreenDirty = true;
		}
		break;
	}
	}
}

void PetPump(bool wait)
{
	InitScreen();
	PetFlushPaint();
	int timeout = wait ? NextTimerMs() : 0;
	if (wait && !Queue.empty()) timeout = 0;
	PetUiEvent ev;
	for (;;)
	{
		bool got = PetUiWaitEvent(&ev, timeout);
		if (!got || ev.type == PUE_TIMEOUT) break;
		HandleEvent(ev);
		timeout = 0;
	}
	FireTimers();
}

BOOL GetMessage(LPMSG msg, HWND, UINT, UINT)
{
	for (;;)
	{
		if (!Queue.empty())
		{
			*msg = Queue.front();
			Queue.pop_front();
			return TRUE;
		}
		if (QuitPosted)
		{
			memset(msg, 0, sizeof(*msg));
			msg->message = WM_QUIT; msg->wParam = (WPARAM)QuitCode;
			return FALSE;
		}
		PetPump(true);
	}
}
BOOL PeekMessage(LPMSG msg, HWND, UINT, UINT, UINT flags)
{
	if (Queue.empty()) PetPump(false);
	if (Queue.empty()) return FALSE;
	*msg = Queue.front();
	if (flags & 1) Queue.pop_front();			// PM_REMOVE
	return TRUE;
}
BOOL TranslateMessage(const MSG*) { return FALSE; }
LRESULT DispatchMessage(const MSG* m)
{
	if (m->message == WM_TIMER && !m->hwnd) return 0;
	PetWnd* w = W(m->hwnd);
	if (!PetWndValid(w)) return 0;
	return SendMessage(m->hwnd, m->message, m->wParam, m->lParam);
}

// ---------------------------------------------------------------------------------------------------------------------- accelerators

struct PetAccelTable { int id; };
HACCEL LoadAccelerators(HINSTANCE, LPCSTR name)
{
	PetAccelTable* t = new PetAccelTable();
	t->id = (int)(uintptr_t)name;
	return (HACCEL)t;
}
const PetAccel* PetAccelList();

int TranslateAccelerator(HWND h, HACCEL acc, LPMSG m)
{
	if (!acc || (m->message != WM_KEYDOWN && m->message != WM_SYSKEYDOWN)) return 0;
	PetAccelTable* t = (PetAccelTable*)acc;
	int mods = (Keys[VK_SHIFT] ? FSHIFT : 0) | (Keys[VK_CONTROL] ? FCONTROL : 0) | (Keys[VK_MENU] ? FALT : 0);
	for (const PetAccel* ap = PetAccelList(); ap->tableId; ap++)
	{
		const PetAccel& a = *ap;
		if (a.tableId != t->id) continue;
		int need = a.flags & (FSHIFT | FCONTROL | FALT);
		if (a.flags & FVIRTKEY) { if ((int)m->wParam != a.key || need != mods) continue; }
		else { if (need != 0 || toupper((int)m->wParam) != toupper(a.key)) continue; }
		SendMessage(h, WM_COMMAND, MAKEWPARAM(a.cmd, 1), 0);
		return 1;
	}
	return 0;
}

// ---------------------------------------------------------------------------------------------------------------------- notifications of the controls

void PetSendNotify(PetWnd* from, UINT code, void* hdr)
{
	PetWnd* p = from->parent;
	if (!p) return;
	NMHDR nm;
	if (!hdr) { hdr = &nm; }
	NMHDR* n = (NMHDR*)hdr;
	n->hwndFrom = (HWND)from; n->idFrom = from->id; n->code = code;
	SendMessage((HWND)p, WM_NOTIFY, (WPARAM)from->id, (LPARAM)hdr);
}

// ---------------------------------------------------------------------------------------------------------------------- the system

DWORD PetSysColor(int i)
{
	DWORD skin;
	if (PetSkinSysColor(i, &skin)) return skin;
	static const DWORD tab[] =
	{
		0xC8D0D4, 0xA56E3A, 0x6A240A, 0x808080, 0xC8D0D4, 0xFFFFFF, 0x000000, 0x000000, 0x000000, 0xFFFFFF, 0xC8D0D4, 0xC8D0D4, 0x808080, 0x6A240A, 0xFFFFFF,
		0xC8D0D4, 0x808080, 0x808080, 0x000000, 0xC8D0D4, 0xFFFFFF, 0x404040, 0xC8D0D4, 0x000000, 0xE1FFFF, 0xC8D0D4, 0xC8D0D4, 0x000000, 0x000000
	};
	if (i < 0 || i >= (int)(sizeof(tab) / sizeof(tab[0]))) return 0xC8D0D4;
	return tab[i];
}
DWORD GetSysColor(int i) { return PetSysColor(i); }

int GetSystemMetrics(int i)
{
	InitScreen();
	switch (i)
	{
	case SM_CXSCREEN: case SM_CXFULLSCREEN: case SM_CXMAXIMIZED: return DeskW;
	case SM_CYSCREEN: case SM_CYFULLSCREEN: case SM_CYMAXIMIZED: return DeskH;
	case SM_CXVSCROLL: case SM_CYHSCROLL: return 16;
	case SM_CYVSCROLL: case SM_CXHSCROLL: return 16;
	case SM_CYCAPTION: return 20;
	case SM_CXBORDER: case SM_CYBORDER: return 1;
	case SM_CXFRAME: case SM_CYFRAME: return 4;
	case SM_CXDLGFRAME: case SM_CYDLGFRAME: return 3;
	case SM_CYMENU: return 20;
	case SM_CXICON: case SM_CYICON: case SM_CXCURSOR: case SM_CYCURSOR: return 32;
	case SM_CXSMICON: case SM_CYSMICON: return 16;
	case SM_CXMIN: return 112;
	case SM_CYMIN: return 27;
	case SM_CXMINTRACK: return 112;
	case SM_CYMINTRACK: return 27;
	case SM_CXDOUBLECLK: case SM_CYDOUBLECLK: return 4;
	case SM_CXEDGE: case SM_CYEDGE: return 2;
	case SM_MOUSEPRESENT: return 1;
	case SM_CMOUSEBUTTONS: return 3;
	case SM_CXHTHUMB: case SM_CYVTHUMB: return 16;
	case SM_CXSIZE: case SM_CYSIZE: return 18;
	case SM_CXDRAG: case SM_CYDRAG: return 4;
	}
	return 0;
}

BOOL SystemParametersInfo(UINT action, UINT param, PVOID pv, UINT)
{
	InitScreen();
	switch (action)
	{
	case 48: // SPI_GETWORKAREA
		if (pv) { RECT* r = (RECT*)pv; r->left = r->top = 0; r->right = DeskW; r->bottom = DeskH; }
		return TRUE;
	case 104: // SPI_GETWHEELSCROLLLINES
		if (pv) *(UINT*)pv = 3;
		return TRUE;
	}
	return FALSE;
}

BOOL SetScrollInfoDummy();

// clipboard (text only)
static std::string ClipText;
static bool ClipOpen = false;
BOOL OpenClipboard(HWND) { ClipOpen = true; return TRUE; }
BOOL CloseClipboard(void) { ClipOpen = false; return TRUE; }
BOOL EmptyClipboard(void) { ClipText.clear(); return TRUE; }
UINT RegisterClipboardFormat(LPCSTR) { static UINT n = 0xC100; return n++; }
BOOL IsClipboardFormatAvailable(UINT fmt)
{
	if (fmt != 1) return FALSE;
	std::string t;
	return !ClipText.empty() || (PetUiGetClipboard(&t) && !t.empty());
}
HANDLE SetClipboardData(UINT fmt, HANDLE h)
{
	if (fmt == 1 && h) { ClipText = (const char*)GlobalLock((HGLOBAL)h); GlobalUnlock((HGLOBAL)h); PetUiSetClipboard(ClipText); }
	return h;
}
HANDLE GetClipboardData(UINT fmt)
{
	if (fmt != 1) return NULL;
	std::string t = ClipText;
	if (t.empty()) PetUiGetClipboard(&t);
	HGLOBAL g = GlobalAlloc(0x42, t.size() + 1);
	if (!g) return NULL;
	char* p = (char*)GlobalLock(g);
	memcpy(p, t.c_str(), t.size() + 1);
	GlobalUnlock(g);
	return (HANDLE)g;
}
void PetClipboardSet(const std::string& s) { ClipText = s; PetUiSetClipboard(s); }
std::string PetClipboardGet() { std::string t = ClipText; if (t.empty()) PetUiGetClipboard(&t); return t; }

BOOL WinHelp(HWND, LPCSTR, UINT, ULONG_PTR) { return FALSE; }
BOOL PlaySound(LPCSTR, HMODULE, DWORD) { return FALSE; }
