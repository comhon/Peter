// LISTBOX and COMBOBOX of the Windows API.  The list is the same in both (ListCore); the drop-down part of a combo box is a modal
// loop that draws the list as an overlay over the desktop.
#include "WinCtlBase.h"
#include <string.h>
#include <algorithm>
#include <ctype.h>

using namespace petctl;

namespace
{
struct ListItem { std::string text; LPARAM data; };

struct ListCore
{
	std::vector<ListItem> it;
	int cur;							// the selected item (-1 = none)
	int top;
	int itemH;
	bool owner, sorted, hasV, noInt, hasStrings;
	std::vector<char> multiSel;
	ScrollPart vs;
	ListCore() : cur(-1), top(0), itemH(14), owner(false), sorted(false), hasV(false), noInt(false), hasStrings(true), vs(true) {}
	int Visible(int ch) const { int n = ch / (itemH > 0 ? itemH : 1); return n < 1 ? 1 : n; }
};

int Find(ListCore& c, int from, const char* s, bool exact)
{
	int n = (int)c.it.size();
	size_t len = strlen(s);
	for (int k = 0; k < n; k++)
	{
		int i = (from + 1 + k) % n;
		if (exact ? strcasecmp(c.it[i].text.c_str(), s) == 0 : strncasecmp(c.it[i].text.c_str(), s, len) == 0) return i;
	}
	return -1;
}

int AddItem(ListCore& c, int pos, const char* s, bool sortedInsert)
{
	ListItem li; li.text = s ? s : ""; li.data = 0;
	if (sortedInsert && c.sorted)
	{
		int i = 0;
		while (i < (int)c.it.size() && strcasecmp(c.it[i].text.c_str(), li.text.c_str()) < 0) i++;
		pos = i;
	}
	if (pos < 0 || pos > (int)c.it.size()) pos = (int)c.it.size();
	c.it.insert(c.it.begin() + pos, li);
	if (c.cur >= pos && c.cur >= 0) c.cur++;
	return pos;
}

void Scroll(ListCore& c, int ch, int d)
{
	int vis = c.Visible(ch);
	int max = (int)c.it.size() - vis;
	if (max < 0) max = 0;
	c.top = std::max(0, std::min(max, c.top + d));
}

void EnsureVisible(ListCore& c, int ch, int i)
{
	if (i < 0) return;
	int vis = c.Visible(ch);
	if (i < c.top) c.top = i;
	if (i >= c.top + vis) c.top = i - vis + 1;
	Scroll(c, ch, 0);
}

void SyncBar(ListCore& c, int cw, int ch)
{
	c.vs.r.left = cw - 16; c.vs.r.right = cw; c.vs.r.top = 0; c.vs.r.bottom = ch;
	c.vs.min = 0; c.vs.max = (int)c.it.size() - 1; c.vs.page = c.Visible(ch); c.vs.pos = c.top;
}

// draws the items into the area (0, 0, w, h) of the device context
void DrawItems(PetDC* dc, PetWnd* ctl, ListCore& c, int w, int h, bool focus, UINT ctlType, bool combo)
{
	PetFont* f = FontOf(ctl);
	int tw = w - (c.hasV ? 16 : 0);
	COLORREF back = PetSysColor(5), txt = PetSysColor(8);
	bool dis = !ctl->enabled;
	RECT all = { 0, 0, tw, h };
	Rect(dc, all, back);
	int vis = h / c.itemH + 1;
	for (int k = 0; k < vis && c.top + k < (int)c.it.size(); k++)
	{
		int i = c.top + k;
		RECT r = { 0, k * c.itemH, tw, (k + 1) * c.itemH };
		bool sel = i == c.cur;
		if (c.owner)
		{
			DRAWITEMSTRUCT di;
			memset(&di, 0, sizeof(di));
			di.CtlType = ctlType; di.CtlID = (UINT)ctl->id; di.itemID = i; di.itemAction = ODA_DRAWENTIRE;
			di.itemState = (sel ? ODS_SELECTED : 0) | (sel && focus ? ODS_FOCUS : 0) | (dis ? ODS_DISABLED : 0);
			di.hwndItem = (HWND)ctl; di.hDC = (HDC)dc; di.rcItem = r; di.itemData = (ULONG_PTR)c.it[i].data;
			SendMessage((HWND)ctl->parent, WM_DRAWITEM, (WPARAM)ctl->id, (LPARAM)&di);
		}
		else
		{
			if (PetSkinOn())
			{
				Rect(dc, r, back);
				if (sel) PetRoundFill(dc, r.left + 1, r.top, r.right - r.left - 2, r.bottom - r.top, 6, PetSysColor(13));
			}
			else Rect(dc, r, sel ? PetSysColor(13) : back);
			RECT clip = r;
			DrawStrClip(dc, f, r.left + 2, r.top + (c.itemH - TextH(f)) / 2, c.it[i].text, dis ? PetSysColor(17) : sel ? PetSysColor(14) : txt, clip);
			if (sel && focus && !combo && !PetSkinOn()) Dotted(dc, r);
		}
	}
	if (c.hasV) { SyncBar(c, w, h); c.vs.enabled = ctl->enabled; c.vs.Draw(dc); }
}

// ---------------------------------------------------------------------------------------------------------------------- the common messages

int MapCb(UINT m)
{
	switch (m)
	{
	case CB_ADDSTRING: return LB_ADDSTRING; case CB_INSERTSTRING: return LB_INSERTSTRING; case CB_DELETESTRING: return LB_DELETESTRING;
	case CB_RESETCONTENT: return LB_RESETCONTENT; case CB_GETCOUNT: return LB_GETCOUNT; case CB_GETCURSEL: return LB_GETCURSEL;
	case CB_SETCURSEL: return LB_SETCURSEL; case CB_GETLBTEXT: return LB_GETTEXT; case CB_GETLBTEXTLEN: return LB_GETTEXTLEN;
	case CB_SETITEMDATA: return LB_SETITEMDATA; case CB_GETITEMDATA: return LB_GETITEMDATA; case CB_FINDSTRING: return LB_FINDSTRING;
	case CB_FINDSTRINGEXACT: return LB_FINDSTRINGEXACT; case CB_SELECTSTRING: return LB_SELECTSTRING; case CB_GETTOPINDEX: return LB_GETTOPINDEX;
	case CB_SETTOPINDEX: return LB_SETTOPINDEX; case CB_GETITEMHEIGHT: return LB_GETITEMHEIGHT; case CB_SETITEMHEIGHT: return LB_SETITEMHEIGHT;
	}
	return -1;
}

// the messages of the list; handled = true when the message was one of them
LRESULT ListMessage(PetWnd* w, ListCore& c, int chH, UINT m, WPARAM wp, LPARAM lp, bool* handled)
{
	*handled = true;
	switch (m)
	{
	case LB_ADDSTRING: { int r = AddItem(c, -1, (const char*)lp, true); Scroll(c, chH, 0); PetInvalidate(w, NULL, true); return r; }
	case LB_INSERTSTRING: { int r = AddItem(c, (int)wp, (const char*)lp, false); PetInvalidate(w, NULL, true); return r; }
	case LB_DELETESTRING:
		if ((int)wp < 0 || (int)wp >= (int)c.it.size()) return LB_ERR;
		c.it.erase(c.it.begin() + wp);
		if (c.cur == (int)wp) c.cur = -1; else if (c.cur > (int)wp) c.cur--;
		Scroll(c, chH, 0);
		PetInvalidate(w, NULL, true);
		return (LRESULT)c.it.size();
	case LB_RESETCONTENT: c.it.clear(); c.cur = -1; c.top = 0; PetInvalidate(w, NULL, true); return 0;
	case LB_GETCOUNT: return (LRESULT)c.it.size();
	case LB_GETCURSEL: return c.cur;
	case LB_SETCURSEL:
		if ((int)wp < 0 || (int)wp >= (int)c.it.size()) { c.cur = -1; }
		else { c.cur = (int)wp; EnsureVisible(c, chH, c.cur); }
		PetInvalidate(w, NULL, true);
		return c.cur < 0 ? LB_ERR : c.cur;
	case LB_GETTEXT:
		if ((int)wp < 0 || (int)wp >= (int)c.it.size()) return LB_ERR;
		if (lp) strcpy((char*)lp, c.it[wp].text.c_str());
		return (LRESULT)c.it[wp].text.size();
	case LB_GETTEXTLEN: return ((int)wp < 0 || (int)wp >= (int)c.it.size()) ? LB_ERR : (LRESULT)c.it[wp].text.size();
	case LB_SETITEMDATA: if ((int)wp < 0 || (int)wp >= (int)c.it.size()) return LB_ERR; c.it[wp].data = lp; return 0;
	case LB_GETITEMDATA: return ((int)wp < 0 || (int)wp >= (int)c.it.size()) ? LB_ERR : (LRESULT)c.it[wp].data;
	case LB_FINDSTRING: { int r = Find(c, (int)wp, (const char*)lp, false); return r < 0 ? LB_ERR : r; }
	case LB_FINDSTRINGEXACT: { int r = Find(c, (int)wp, (const char*)lp, true); return r < 0 ? LB_ERR : r; }
	case LB_SELECTSTRING:
	{
		int r = Find(c, (int)wp, (const char*)lp, false);
		if (r < 0) return LB_ERR;
		c.cur = r; EnsureVisible(c, chH, r); PetInvalidate(w, NULL, true);
		return r;
	}
	case LB_GETTOPINDEX: return c.top;
	case LB_SETTOPINDEX: c.top = (int)wp; Scroll(c, chH, 0); PetInvalidate(w, NULL, true); return 0;
	case LB_GETITEMHEIGHT: return c.itemH;
	case LB_SETITEMHEIGHT: c.itemH = LOWORD(lp) > 0 ? LOWORD(lp) : 1; PetInvalidate(w, NULL, true); return 0;
	case LB_GETSEL: return (int)wp == c.cur;
	case LB_SETSEL: return 0;
	case LB_GETITEMRECT:
	{
		RECT* r = (RECT*)lp;
		int i = (int)wp - c.top;
		int cw, ch;
		PetClientSize(w, &cw, &ch);
		r->left = 0; r->right = cw; r->top = i * c.itemH; r->bottom = r->top + c.itemH;
		return 0;
	}
	case LB_ITEMFROMPOINT:
	{
		int y = (short)HIWORD(lp);
		int i = c.top + y / c.itemH;
		return MAKELONG(i < (int)c.it.size() && y >= 0 ? i : (int)c.it.size() - 1, i >= (int)c.it.size() ? 1 : 0);
	}
	}
	*handled = false;
	return 0;
}

// ---------------------------------------------------------------------------------------------------------------------- LISTBOX

struct ListBox : Ctl
{
	ListCore c;
	bool tracking;
	int lastX, lastY;
	ListBox() : tracking(false), lastX(0), lastY(0) {}
};

void LbMeasure(PetWnd* w, ListBox* l)
{
	PetFont* f = FontOf(w);
	l->c.itemH = TextH(f) + 1;
	if (l->c.owner)
	{
		MEASUREITEMSTRUCT mi;
		memset(&mi, 0, sizeof(mi));
		mi.CtlType = ODT_LISTBOX; mi.CtlID = (UINT)w->id; mi.itemID = 0; mi.itemHeight = l->c.itemH;
		if (w->parent) SendMessage((HWND)w->parent, WM_MEASUREITEM, (WPARAM)w->id, (LPARAM)&mi);
		if (mi.itemHeight > 0) l->c.itemH = mi.itemHeight;
	}
}

void LbSelect(PetWnd* w, ListBox* l, int i, bool notify)
{
	if (i < 0 || i >= (int)l->c.it.size() || i == l->c.cur) return;
	int ch, cw;
	PetClientSize(w, &cw, &ch);
	l->c.cur = i;
	EnsureVisible(l->c, ch, i);
	PetInvalidate(w, NULL, true);
	if (notify && (w->style & LBS_NOTIFY)) Cmd(w, LBN_SELCHANGE);
}

LRESULT CALLBACK ListBoxProc(HWND h, UINT m, WPARAM wp, LPARAM lp)
{
	PetWnd* w = W(h);
	ListBox* l = State<ListBox>(w);
	if (!l && m != WM_NCCREATE) return DefWindowProc(h, m, wp, lp);
	int cw = 0, ch = 0;
	if (l) PetClientSize(w, &cw, &ch);
	switch (m)
	{
	case WM_NCCREATE:
	{
		ListBox* n = new ListBox();
		n->c.owner = (w->style & (LBS_OWNERDRAWFIXED | LBS_OWNERDRAWVARIABLE)) != 0;
		n->c.sorted = (w->style & LBS_SORT) != 0;
		n->c.hasV = (w->style & WS_VSCROLL) != 0;
		w->ctl = n;
		return 1;
	}
	case WM_CREATE: LbMeasure(w, l); return 0;
	case WM_SETFONT: w->font = (PetFont*)wp; LbMeasure(w, l); PetInvalidate(w, NULL, true); return 0;
	case WM_ERASEBKGND: return 1;
	case WM_ENABLE: case WM_SETFOCUS: case WM_KILLFOCUS: PetInvalidate(w, NULL, true); return 0;
	case WM_SIZE: Scroll(l->c, ch, 0); return 0;
	case WM_GETDLGCODE: return DLGC_WANTARROWS | DLGC_WANTCHARS;
	case WM_PAINT:
	{
		PAINTSTRUCT ps;
		HDC hdc = BeginPaint(h, &ps);
		DrawItems((PetDC*)hdc, w, l->c, cw, ch, PetFocus == w, ODT_LISTBOX, false);
		EndPaint(h, &ps);
		return 0;
	}
	case WM_LBUTTONDOWN: case WM_LBUTTONDBLCLK:
	{
		SetFocus(h);
		int x = (short)LOWORD(lp), y = (short)HIWORD(lp);
		l->lastX = x; l->lastY = y;
		if (l->c.hasV && In(l->c.vs.r, x, y))
		{
			SyncBar(l->c, cw, ch);
			int code;
			SetCapture(h);
			if (l->c.vs.Down(x, y, &code)) { l->c.top = l->c.vs.pos; PetInvalidate(w, NULL, false); }
			if (l->c.vs.part && l->c.vs.part != 3) SetTimer(h, PETTM_REPEAT, 400, NULL);
			PetInvalidate(w, NULL, false);
			return 0;
		}
		int i = l->c.top + y / l->c.itemH;
		if (i < (int)l->c.it.size() && i >= 0)
		{
			LbSelect(w, l, i, true);
			if (m == WM_LBUTTONDBLCLK && (w->style & LBS_NOTIFY)) Cmd(w, LBN_DBLCLK);
			l->tracking = true;
			SetCapture(h);
		}
		return 0;
	}
	case WM_MOUSEMOVE:
	{
		int x = (short)LOWORD(lp), y = (short)HIWORD(lp);
		l->lastX = x; l->lastY = y;
		if (l->c.vs.part == 3) { int code; if (l->c.vs.Move(x, y, &code)) { l->c.top = l->c.vs.pos; PetInvalidate(w, NULL, false); } return 0; }
		if (l->tracking && (wp & MK_LBUTTON))
		{
			int i = l->c.top + y / l->c.itemH;
			if (y < 0) { Scroll(l->c, ch, -1); i = l->c.top; }
			if (y >= ch) { Scroll(l->c, ch, 1); i = l->c.top + l->c.Visible(ch) - 1; }
			if (i >= (int)l->c.it.size()) i = (int)l->c.it.size() - 1;
			LbSelect(w, l, i, true);
		}
		return 0;
	}
	case WM_TIMER:
		if (wp == PETTM_REPEAT && l->c.vs.part)
		{
			int code;
			SetTimer(h, PETTM_REPEAT, 60, NULL);
			if (l->c.vs.Repeat(l->lastX, l->lastY, &code)) { l->c.top = l->c.vs.pos; PetInvalidate(w, NULL, false); }
		}
		return 0;
	case WM_LBUTTONUP:
		if (l->c.vs.part) { l->c.vs.Up(); KillTimer(h, PETTM_REPEAT); }
		l->tracking = false;
		ReleaseCapture();
		PetInvalidate(w, NULL, false);
		return 0;
	case WM_CAPTURECHANGED: l->tracking = false; l->c.vs.Up(); KillTimer(h, PETTM_REPEAT); return 0;
	case WM_MOUSEWHEEL: Scroll(l->c, ch, (short)HIWORD(wp) > 0 ? -3 : 3); PetInvalidate(w, NULL, false); return 0;
	case WM_KEYDOWN:
	{
		int n = (int)l->c.it.size();
		int cur = l->c.cur, vis = l->c.Visible(ch);
		int t = cur;
		switch (wp)
		{
		case VK_UP: t = cur <= 0 ? 0 : cur - 1; break;
		case VK_DOWN: t = cur < 0 ? 0 : std::min(n - 1, cur + 1); break;
		case VK_PRIOR: t = std::max(0, cur - vis + 1); break;
		case VK_NEXT: t = std::min(n - 1, cur + vis - 1); break;
		case VK_HOME: t = 0; break;
		case VK_END: t = n - 1; break;
		default: return 0;
		}
		LbSelect(w, l, t, true);
		return 0;
	}
	case WM_CHAR:
		if (wp >= 32)
		{
			char s[2] = { (char)wp, 0 };
			int i = Find(l->c, l->c.cur, s, false);
			if (i >= 0) LbSelect(w, l, i, true);
		}
		return 0;
	case WM_NCDESTROY: delete l; w->ctl = NULL; return 0;
	}
	bool handled;
	LRESULT r = ListMessage(w, l->c, ch, m, wp, lp, &handled);
	if (handled) return r;
	return DefWindowProc(h, m, wp, lp);
}

// ---------------------------------------------------------------------------------------------------------------------- COMBOBOX

enum { CB_KIND_SIMPLE = 1, CB_KIND_DROPDOWN = 2, CB_KIND_LIST = 3 };

struct Combo : Ctl
{
	ListCore c;
	int kind;
	PetWnd* edit;
	int selH;
	bool pressed, inEdit;
	int dropH;
	int lastX, lastY;
	Combo() : kind(CB_KIND_LIST), edit(NULL), selH(18), pressed(false), inEdit(false), dropH(100), lastX(0), lastY(0) {}
};

int ComboSelH(PetWnd* w, Combo* c)
{
	PetFont* f = FontOf(w);
	int h = TextH(f) + 6;
	if (c->c.owner)
	{
		MEASUREITEMSTRUCT mi;
		memset(&mi, 0, sizeof(mi));
		mi.CtlType = ODT_COMBOBOX; mi.CtlID = (UINT)w->id; mi.itemID = (UINT)-1; mi.itemHeight = h;
		if (w->parent) SendMessage((HWND)w->parent, WM_MEASUREITEM, (WPARAM)w->id, (LPARAM)&mi);
		if (mi.itemHeight > 0) h = mi.itemHeight + 2;
	}
	return h;
}

void ComboMeasureItems(PetWnd* w, Combo* c)
{
	PetFont* f = FontOf(w);
	c->c.itemH = TextH(f) + 1;
	if (c->c.owner)
	{
		MEASUREITEMSTRUCT mi;
		memset(&mi, 0, sizeof(mi));
		mi.CtlType = ODT_COMBOBOX; mi.CtlID = (UINT)w->id; mi.itemID = 0; mi.itemHeight = c->c.itemH;
		if (w->parent) SendMessage((HWND)w->parent, WM_MEASUREITEM, (WPARAM)w->id, (LPARAM)&mi);
		if (mi.itemHeight > 0) c->c.itemH = mi.itemHeight;
	}
	c->selH = ComboSelH(w, c);
}

void ComboLayout(PetWnd* w, Combo* c)
{
	int cw, ch;
	PetClientSize(w, &cw, &ch);
	if (c->edit)
	{
		int ew = c->kind == CB_KIND_SIMPLE ? cw : cw - 16;
		MoveWindow((HWND)c->edit, 0, 0, ew, c->selH, TRUE);
	}
}

void ComboSetEditText(PetWnd* w, Combo* c)
{
	if (c->edit && c->c.cur >= 0) SendMessage((HWND)c->edit, WM_SETTEXT, 0, (LPARAM)c->c.it[c->c.cur].text.c_str());
}

void ComboSelect(PetWnd* w, Combo* c, int i)
{
	if (i < 0 || i >= (int)c->c.it.size()) return;
	c->c.cur = i;
	ComboSetEditText(w, c);
	PetInvalidate(w, NULL, true);
}

// the drop-down list: gives the chosen index or -1
int DropDown(PetWnd* w, Combo* c)
{
	int cw, ch;
	PetClientSize(w, &cw, &ch);
	int ax, ay;
	{
		POINT p = { 0, 0 };
		ClientToScreen((HWND)w, &p);
		ax = p.x; ay = p.y;
	}
	int n = (int)c->c.it.size();
	if (n == 0) return -1;
	int rows = std::min(n, 8);
	int lw = cw, lh = rows * c->c.itemH + 2;
	int sw, sh;
	PetScreenSize(&sw, &sh);
	int x = ax, y = ay + c->selH;
	if (y + lh > sh) y = ay - lh;
	ListCore lc = c->c;
	lc.hasV = n > rows;
	lc.top = std::min(std::max(0, lc.cur - rows / 2), std::max(0, n - rows));
	int hot = lc.cur;
	int result = -1;
	bool armed = false;
	int downX = -1;
	auto render = [&]()
	{
		PetBitmap* b = new PetBitmap(lw, lh, 32);
		PetDC dc;
		dc.bmp = b;
		dc.clip.left = 0; dc.clip.top = 0; dc.clip.right = lw; dc.clip.bottom = lh;
		dc.font = FontOf(w);
		PetFill(&dc, 0, 0, lw, lh, PetSysColor(21));
		PetDC inner = dc;
		inner.ox = 1; inner.oy = 1;
		inner.clip.left = 1; inner.clip.top = 1; inner.clip.right = lw - 1; inner.clip.bottom = lh - 1;
		lc.cur = hot;
		DrawItems(&inner, w, lc, lw - 2, lh - 2, false, ODT_COMBOBOX, true);
		PetOverlaySet(8, x, y, b);
		PetPresentScreen();
	};
	render();
	for (;;)
	{
		PetUiEvent ev;
		if (!PetUiWaitEvent(&ev, -1)) break;
		if (ev.type == PUE_TIMEOUT) continue;
		if (ev.type == PUE_QUIT) break;
		bool in = ev.x >= x && ev.x < x + lw && ev.y >= y && ev.y < y + lh;
		int idx = in ? lc.top + (ev.y - y - 1) / lc.itemH : -1;
		if (idx >= n) idx = -1;
		if (ev.type == PUE_MOUSEMOVE)
		{
			if (downX < 0) downX = ev.x;
			if (idx >= 0 && idx != hot) { hot = idx; armed = true; render(); }
		}
		else if (ev.type == PUE_WHEEL)
		{
			Scroll(lc, lh - 2, ev.button > 0 ? -3 : 3);
			render();
		}
		else if (ev.type == PUE_MOUSEDOWN)
		{
			if (!in) break;
			if (lc.hasV && ev.x >= x + lw - 17)
			{
				// the scroll bar: clicks move the list
				int rel = ev.y - y - 1;
				if (rel < 16) Scroll(lc, lh - 2, -1); else if (rel > lh - 2 - 16) Scroll(lc, lh - 2, 1); else Scroll(lc, lh - 2, rel < (lh - 2) / 2 ? -rows : rows);
				render();
				continue;
			}
			if (idx >= 0) { result = idx; break; }
		}
		else if (ev.type == PUE_MOUSEUP)
		{
			if (in && armed && idx >= 0 && !(lc.hasV && ev.x >= x + lw - 17)) { result = idx; break; }
		}
		else if (ev.type == PUE_KEYDOWN)
		{
			if (ev.key == VK_ESCAPE) break;
			if (ev.key == VK_RETURN) { result = hot; break; }
			int vis = rows;
			if (ev.key == VK_DOWN) hot = std::min(n - 1, hot + 1);
			else if (ev.key == VK_UP) hot = std::max(0, hot - 1);
			else if (ev.key == VK_HOME) hot = 0;
			else if (ev.key == VK_END) hot = n - 1;
			else if (ev.key == VK_NEXT) hot = std::min(n - 1, hot + vis - 1);
			else if (ev.key == VK_PRIOR) hot = std::max(0, hot - vis + 1);
			else continue;
			EnsureVisible(lc, lh - 2, hot);
			render();
		}
	}
	PetOverlaySet(8, 0, 0, NULL);
	PetPresentScreen();
	return result;
}

LRESULT CALLBACK ComboProc(HWND h, UINT m, WPARAM wp, LPARAM lp)
{
	PetWnd* w = W(h);
	Combo* c = State<Combo>(w);
	if (!c && m != WM_NCCREATE) return DefWindowProc(h, m, wp, lp);
	int cw = 0, ch = 0;
	if (c) PetClientSize(w, &cw, &ch);
	switch (m)
	{
	case WM_NCCREATE:
	{
		Combo* n = new Combo();
		DWORD t = w->style & 3;
		n->kind = t == CBS_SIMPLE ? CB_KIND_SIMPLE : t == CBS_DROPDOWN ? CB_KIND_DROPDOWN : CB_KIND_LIST;
		n->c.owner = (w->style & (CBS_OWNERDRAWFIXED | CBS_OWNERDRAWVARIABLE)) != 0;
		n->c.sorted = (w->style & CBS_SORT) != 0;
		w->ctl = n;
		return 1;
	}
	case WM_CREATE:
	{
		ComboMeasureItems(w, c);
		if (c->kind != CB_KIND_LIST)
		{
			c->edit = W(CreateWindowEx(0, "EDIT", "", WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL, 0, 0, 10, c->selH, h, (HMENU)1001, NULL, NULL));
			if (c->edit) { SendMessage((HWND)c->edit, WM_SETFONT, (WPARAM)w->font, 0); }
		}
		ComboLayout(w, c);
		if (c->kind == CB_KIND_SIMPLE) c->c.hasV = (w->style & WS_VSCROLL) != 0;
		return 0;
	}
	case WM_SETFONT: w->font = (PetFont*)wp; ComboMeasureItems(w, c); if (c->edit) SendMessage((HWND)c->edit, WM_SETFONT, wp, lp); ComboLayout(w, c); PetInvalidate(w, NULL, true); return 0;
	case WM_SIZE: ComboLayout(w, c); return 0;
	case WM_ERASEBKGND: return 1;
	case WM_ENABLE: if (c->edit) EnableWindow((HWND)c->edit, wp != 0); PetInvalidate(w, NULL, true); return 0;
	case WM_SETFOCUS: if (c->edit) SetFocus((HWND)c->edit); PetInvalidate(w, NULL, true); Cmd(w, CBN_SETFOCUS); return 0;
	case WM_KILLFOCUS: PetInvalidate(w, NULL, true); Cmd(w, CBN_KILLFOCUS); return 0;
	case WM_GETDLGCODE: return DLGC_WANTARROWS | DLGC_WANTCHARS;
	case WM_COMMAND:
		if ((HWND)lp == (HWND)c->edit && c->edit)
		{
			if (HIWORD(wp) == EN_CHANGE) Cmd(w, CBN_EDITCHANGE);
			else if (HIWORD(wp) == EN_SETFOCUS) Cmd(w, CBN_SETFOCUS);
			else if (HIWORD(wp) == EN_KILLFOCUS) Cmd(w, CBN_KILLFOCUS);
		}
		return 0;
	case WM_GETTEXTLENGTH: if (c->edit) return SendMessage((HWND)c->edit, m, wp, lp); return c->c.cur >= 0 ? (LRESULT)c->c.it[c->c.cur].text.size() : 0;
	case WM_GETTEXT:
		if (c->edit) return SendMessage((HWND)c->edit, m, wp, lp);
		if (c->c.cur >= 0 && lp && wp) { strncpy((char*)lp, c->c.it[c->c.cur].text.c_str(), wp - 1); ((char*)lp)[wp - 1] = 0; return (LRESULT)strlen((char*)lp); }
		return 0;
	case WM_SETTEXT: if (c->edit) return SendMessage((HWND)c->edit, m, wp, lp); return DefWindowProc(h, m, wp, lp);
	case CB_SETEDITSEL: if (c->edit) SendMessage((HWND)c->edit, EM_SETSEL, LOWORD(lp), HIWORD(lp)); return TRUE;
	case CB_LIMITTEXT: if (c->edit) SendMessage((HWND)c->edit, EM_LIMITTEXT, wp, 0); return TRUE;
	case CB_GETEDITSEL: if (c->edit) return SendMessage((HWND)c->edit, EM_GETSEL, wp, lp); return 0;
	case CB_SHOWDROPDOWN: return TRUE;
	case CB_GETDROPPEDSTATE: return FALSE;
	case CB_SETEXTENDEDUI: case CB_GETEXTENDEDUI: return 0;
	case WM_PAINT:
	{
		PAINTSTRUCT ps;
		HDC hdc = BeginPaint(h, &ps);
		PetDC* dc = (PetDC*)hdc;
		COLORREF face = PetSysColor(15);
		Rect(dc, (RECT){ 0, 0, cw, ch }, face);
		bool focus = PetFocus == w || (c->edit && PetFocus == c->edit);
		if (c->kind == CB_KIND_SIMPLE)
		{
			RECT lr = { 0, c->selH, cw, ch };
			Rect(dc, lr, PetSysColor(5));
			PetDC sub = *dc;
			sub.oy += c->selH; sub.ox += 0;
			sub.clip.top += c->selH;
			ListCore lc = c->c;
			DrawItems(&sub, w, lc, cw, ch - c->selH, false, ODT_COMBOBOX, true);
			c->c.vs = lc.vs;
			RECT fr = lr; Frame1(dc, fr, PetSysColor(16));
		}
		else
		{
			RECT sel = { 0, 0, cw - 16, c->selH };
			RECT btn = { cw - 16, 0, cw, c->selH };
			// the selection field and the button
			if (c->kind == CB_KIND_LIST)
			{
				bool dis = !w->enabled;
				Rect(dc, sel, dis ? face : PetSysColor(5));
				Sunken(dc, (RECT){ 0, 0, cw, c->selH });
				RECT in = { 2, 2, cw - 18, c->selH - 2 };
				if (c->c.cur >= 0)
				{
					if (c->c.owner)
					{
						PetDC sub = *dc;
						DRAWITEMSTRUCT di;
						memset(&di, 0, sizeof(di));
						di.CtlType = ODT_COMBOBOX; di.CtlID = (UINT)w->id; di.itemID = c->c.cur; di.itemAction = ODA_DRAWENTIRE;
						di.itemState = (focus ? ODS_FOCUS | ODS_SELECTED : 0) | 0x1000 | (dis ? ODS_DISABLED : 0);
						di.hwndItem = h; di.hDC = (HDC)&sub; di.rcItem = in; di.itemData = (ULONG_PTR)c->c.it[c->c.cur].data;
						sub.clip.left = dc->ox + in.left; sub.clip.top = dc->oy + in.top; sub.clip.right = dc->ox + in.right; sub.clip.bottom = dc->oy + in.bottom;
						if (focus) Rect(&sub, in, PetSysColor(13));
						SendMessage((HWND)w->parent, WM_DRAWITEM, (WPARAM)w->id, (LPARAM)&di);
					}
					else
					{
						if (focus) Rect(dc, in, PetSysColor(13));
						PetFont* f = FontOf(w);
						DrawStrClip(dc, f, in.left + 1, in.top + (in.bottom - in.top - TextH(f)) / 2, c->c.it[c->c.cur].text, dis ? PetSysColor(17) : focus ? PetSysColor(14) : PetSysColor(8), in);
					}
				}
			}
			bool down = c->pressed;
			if (PetSkinOn())
			{
				// the Material look: no button, only the arrow
				Rect(dc, btn, PetSysColor(5));
				Sunken(dc, (RECT){ 0, 0, cw, c->selH });
				PetChevron(dc, (btn.left + btn.right) / 2, (btn.top + btn.bottom) / 2, 3, 1, w->enabled ? PetSkinColor(SK_ONVAR) : PetSysColor(17));
				EndPaint(h, &ps);
				return 0;
			}
			Rect(dc, btn, face);
			RECT b2 = btn;
			if (down) Frame1(dc, b2, PetSysColor(16)); else Raised(dc, b2);
			Triangle(dc, (btn.left + btn.right) / 2 + (down ? 1 : 0), (btn.top + btn.bottom) / 2 + (down ? 1 : 0), 1, 3, w->enabled ? PetSysColor(18) : PetSysColor(17));
		}
		EndPaint(h, &ps);
		return 0;
	}
	case WM_LBUTTONDOWN: case WM_LBUTTONDBLCLK:
	{
		int x = (short)LOWORD(lp), y = (short)HIWORD(lp);
		c->lastX = x; c->lastY = y;
		if (!w->enabled) return 0;
		SetFocus(h);
		if (c->kind == CB_KIND_SIMPLE)
		{
			if (y >= c->selH)
			{
				ListCore& lc = c->c;
				int lh = ch - c->selH;
				if (lc.hasV && x >= cw - 16)
				{
					SyncBar(lc, cw, lh);
					lc.vs.r.top = 0; lc.vs.r.bottom = lh;
					int code;
					SetCapture(h);
					if (lc.vs.Down(x, y - c->selH, &code)) { lc.top = lc.vs.pos; PetInvalidate(w, NULL, false); }
					if (lc.vs.part && lc.vs.part != 3) SetTimer(h, PETTM_REPEAT, 400, NULL);
					return 0;
				}
				int i = lc.top + (y - c->selH) / lc.itemH;
				if (i >= 0 && i < (int)lc.it.size()) { ComboSelect(w, c, i); Cmd(w, CBN_SELCHANGE); Cmd(w, CBN_SELENDOK); }
			}
			return 0;
		}
		if (c->kind == CB_KIND_LIST || x >= cw - 16)
		{
			c->pressed = true;
			PetInvalidate(w, NULL, true);
			Cmd(w, CBN_DROPDOWN);
			int r = DropDown(w, c);
			c->pressed = false;
			if (r >= 0) { ComboSelect(w, c, r); Cmd(w, CBN_SELCHANGE); Cmd(w, CBN_SELENDOK); }
			else Cmd(w, CBN_SELENDCANCEL);
			PetInvalidate(w, NULL, true);
		}
		return 0;
	}
	case WM_MOUSEMOVE:
	{
		int x = (short)LOWORD(lp), y = (short)HIWORD(lp);
		c->lastX = x; c->lastY = y;
		if (c->c.vs.part == 3) { int code; if (c->c.vs.Move(x, y - c->selH, &code)) { c->c.top = c->c.vs.pos; PetInvalidate(w, NULL, false); } }
		return 0;
	}
	case WM_TIMER:
		if (wp == PETTM_REPEAT && c->c.vs.part)
		{
			int code;
			SetTimer(h, PETTM_REPEAT, 60, NULL);
			if (c->c.vs.Repeat(c->lastX, c->lastY - c->selH, &code)) { c->c.top = c->c.vs.pos; PetInvalidate(w, NULL, false); }
		}
		return 0;
	case WM_LBUTTONUP: if (c->c.vs.part) { c->c.vs.Up(); KillTimer(h, PETTM_REPEAT); ReleaseCapture(); } return 0;
	case WM_KEYDOWN:
	{
		if (c->kind == CB_KIND_SIMPLE && false) return 0;
		int n = (int)c->c.it.size();
		int cur = c->c.cur, t = cur;
		if (wp == VK_DOWN) t = cur < 0 ? 0 : std::min(n - 1, cur + 1);
		else if (wp == VK_UP) t = cur <= 0 ? 0 : cur - 1;
		else if (wp == VK_HOME) t = 0;
		else if (wp == VK_END) t = n - 1;
		else if (wp == VK_F4 && c->kind != CB_KIND_SIMPLE) { SendMessage(h, WM_LBUTTONDOWN, 0, MAKELPARAM(cw - 8, 4)); return 0; }
		else return 0;
		if (t != cur && t >= 0 && t < n) { ComboSelect(w, c, t); Cmd(w, CBN_SELCHANGE); Cmd(w, CBN_SELENDOK); }
		return 0;
	}
	case WM_CHAR:
		if (c->kind == CB_KIND_LIST && wp >= 32)
		{
			char s[2] = { (char)wp, 0 };
			int i = Find(c->c, c->c.cur, s, false);
			if (i >= 0) { ComboSelect(w, c, i); Cmd(w, CBN_SELCHANGE); Cmd(w, CBN_SELENDOK); }
		}
		return 0;
	case WM_NCDESTROY: delete c; w->ctl = NULL; return 0;
	case CB_SETCURSEL:
	{
		int i = (int)wp;
		if (i < 0 || i >= (int)c->c.it.size()) { c->c.cur = -1; if (c->edit && i < 0) {} PetInvalidate(w, NULL, true); return CB_ERR; }
		ComboSelect(w, c, i);
		return i;
	}
	case CB_SELECTSTRING:
	{
		int r = Find(c->c, (int)wp, (const char*)lp, false);
		if (r < 0) return CB_ERR;
		ComboSelect(w, c, r);
		return r;
	}
	case CB_RESETCONTENT: c->c.it.clear(); c->c.cur = -1; c->c.top = 0; if (c->edit) SendMessage((HWND)c->edit, WM_SETTEXT, 0, (LPARAM)""); PetInvalidate(w, NULL, true); return 0;
	}
	int lm = MapCb(m);
	if (lm >= 0)
	{
		bool handled;
		int lh = c->kind == CB_KIND_SIMPLE ? ch - c->selH : c->c.itemH * 8;
		LRESULT r = ListMessage(w, c->c, lh, (UINT)lm, wp, lp, &handled);
		if (c->kind == CB_KIND_SIMPLE) c->c.hasV = (w->style & WS_VSCROLL) != 0;
		return r;
	}
	return DefWindowProc(h, m, wp, lp);
}
}	// anonymous

void PetRegisterLists()
{
	PetAddClass("LISTBOX", ListBoxProc, CS_DBLCLKS, NULL);
	PetAddClass("COMBOBOX", ComboProc, CS_DBLCLKS, NULL);
}
