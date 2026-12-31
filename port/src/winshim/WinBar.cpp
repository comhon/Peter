// The toolbar, the status bar and the tooltips of the Windows API.
#include "WinCtlBase.h"
#include "WinIcons.h"
#include <string.h>
#include <algorithm>

using namespace petctl;

namespace
{
// ---------------------------------------------------------------------------------------------------------------------- the tooltips

struct Tool { PetWnd* tip; PetWnd* owner; UINT_PTR id; UINT flags; RECT rc; };
std::vector<Tool> Tools;
struct TipState { PetWnd* tipWnd; bool active; };

struct TipCtl : Ctl { bool active; TipCtl() : active(true) {} };

LRESULT CALLBACK TipProc(HWND h, UINT m, WPARAM wp, LPARAM lp)
{
	PetWnd* w = W(h);
	TipCtl* t = State<TipCtl>(w);
	switch (m)
	{
	case WM_NCCREATE: w->ctl = new TipCtl(); return 1;
	case TTM_ACTIVATE: if (t) t->active = wp != 0; return 0;
	case TTM_ADDTOOL:
	{
		const TOOLINFO* ti = (const TOOLINFO*)lp;
		Tool tl = { w, W(ti->hwnd), ti->uId, ti->uFlags, ti->rect };
		Tools.push_back(tl);
		return TRUE;
	}
	case TTM_DELTOOL:
	{
		const TOOLINFO* ti = (const TOOLINFO*)lp;
		for (size_t i = 0; i < Tools.size(); i++) if (Tools[i].tip == w && Tools[i].id == ti->uId && Tools[i].owner == W(ti->hwnd)) { Tools.erase(Tools.begin() + i); break; }
		return 0;
	}
	case TTM_SETDELAYTIME: case TTM_SETMAXTIPWIDTH: case TTM_SETTOOLINFO: case TTM_NEWTOOLRECT: case TTM_RELAYEVENT: case TTM_UPDATE: return 0;
	case WM_NCHITTEST: return HTTRANSPARENT;
	case WM_NCDESTROY:
		for (size_t i = Tools.size(); i > 0; i--) if (Tools[i - 1].tip == w) Tools.erase(Tools.begin() + i - 1);
		delete t; w->ctl = NULL; return 0;
	}
	return DefWindowProc(h, m, wp, lp);
}

PetWnd* TipWnd = NULL;				// a hidden window with the timer of the hover
PetWnd* HoverTarget = NULL;
int HoverX = 0, HoverY = 0, HoverSX = 0, HoverSY = 0;
bool TipShown = false;
PetWnd* TipFor = NULL;				// the window whose tip is on the screen
PetWnd* TipTipWnd = NULL;

void HideTip()
{
	if (TipShown)
	{
		TipShown = false;
		PetOverlaySet(9, 0, 0, NULL);
		PetPresentScreen();
		if (TipFor && PetWndValid(TipFor) && TipTipWnd && PetWndValid(TipTipWnd))
		{
			NMHDR nm;
			memset(&nm, 0, sizeof(nm));
			nm.hwndFrom = (HWND)TipTipWnd; nm.idFrom = 0; nm.code = TTN_POP;
			if (TipFor->parent) SendMessage((HWND)TipFor->parent, WM_NOTIFY, 0, (LPARAM)&nm);
		}
	}
	TipFor = NULL;
}

void ShowTip(const std::string& text, int sx, int sy)
{
	PetFont* f = PetDefaultFont();
	int w = TextW(f, text) + 8, h = TextH(f) + 6;
	PetBitmap* b = new PetBitmap(w, h, 32);
	PetDC dc;
	dc.bmp = b;
	dc.clip.left = 0; dc.clip.top = 0; dc.clip.right = w; dc.clip.bottom = h;
	dc.font = f;
	PetFill(&dc, 0, 0, w, h, PetSysColor(24));
	RECT r = { 0, 0, w, h };
	Frame1(&dc, r, PetSkinOn() ? PetSkinColor(SK_OUTLINEVAR) : 0);
	DrawStr(&dc, f, 4, 3, text, PetSysColor(23));
	int scw, sch;
	PetScreenSize(&scw, &sch);
	int x = sx + 8, y = sy + 20;
	if (x + w > scw) x = scw - w;
	if (y + h > sch) y = sy - h - 4;
	PetOverlaySet(9, x, y, b);
	TipShown = true;
	PetPresentScreen();
}

struct ToolbarCtl;
struct TbButton { int bitmap; int cmd; BYTE state, style; LPARAM data; int width; };
struct Toolbar : Ctl
{
	std::vector<TbButton> b;
	PetBitmap* strip;
	int nImg;
	int bw, bh, iw, ih;
	int pressed;
	bool inside;
	PetWnd* tips;
	Toolbar() : strip(NULL), nImg(0), bw(24), bh(22), iw(16), ih(15), pressed(-1), inside(false), tips(NULL) {}
};

int BtnX(Toolbar* t, int idx)
{
	int x = 0;
	for (int i = 0; i < idx; i++) x += (t->b[i].style & TBSTYLE_SEP) ? (t->b[i].width > 0 ? t->b[i].width : 8) : t->bw;
	return x;
}
int BtnW(Toolbar* t, int i) { return (t->b[i].style & TBSTYLE_SEP) ? (t->b[i].width > 0 ? t->b[i].width : 8) : t->bw; }
int BtnAt(Toolbar* t, int x, int y)
{
	if (y < 2 || y >= 2 + t->bh) return -1;
	for (size_t i = 0; i < t->b.size(); i++)
	{
		int bx = BtnX(t, (int)i);
		if (!(t->b[i].style & TBSTYLE_SEP) && x >= bx && x < bx + t->bw) return (int)i;
	}
	return -1;
}

void ToolbarSize(PetWnd* w, Toolbar* t)
{
	if (!w->parent) return;
	int pw, ph;
	PetClientSize(w->parent, &pw, &ph);
	int h = t->bh + 4;
	MoveWindow((HWND)w, 0, 0, pw, h, TRUE);
}

LRESULT CALLBACK ToolbarProc(HWND hw, UINT m, WPARAM wp, LPARAM lp)
{
	PetWnd* w = W(hw);
	Toolbar* t = State<Toolbar>(w);
	if (!t && m != WM_NCCREATE) return DefWindowProc(hw, m, wp, lp);
	switch (m)
	{
	case WM_NCCREATE: w->ctl = new Toolbar(); return 1;
	case WM_ERASEBKGND: return 1;
	case WM_SIZE: ToolbarSize(w, t); return 0;
	case WM_NCHITTEST: return HTCLIENT;
	case WM_PAINT:
	{
		PAINTSTRUCT ps;
		HDC h = BeginPaint(hw, &ps);
		PetDC* dc = (PetDC*)h;
		int cw, ch;
		PetClientSize(w, &cw, &ch);
		COLORREF face = PetSysColor(15);
		RECT all = { 0, 0, cw, ch };
		Rect(dc, all, face);
		bool skin = PetSkinOn();
		if (!(w->style & 0x40) && !skin)
		{
			PetFill(dc, 0, 0, cw, 1, PetSysColor(16));
			PetFill(dc, 0, 1, cw, 1, PetSysColor(20));
		}
		for (size_t i = 0; i < t->b.size(); i++)
		{
			TbButton& b = t->b[i];
			int x = BtnX(t, (int)i);
			if (b.style & TBSTYLE_SEP)
			{
				if (skin) { if (b.width <= 0 || b.width >= 8) PetFill(dc, x + 3, 6, 1, t->bh - 8, PetSkinColor(SK_OUTLINEVAR)); }
				else if (b.width <= 0 || b.width >= 8) { PetFill(dc, x + 3, 4, 1, t->bh - 4, PetSysColor(16)); PetFill(dc, x + 4, 4, 1, t->bh - 4, PetSysColor(20)); }
				continue;
			}
			RECT r = { x, 2, x + t->bw, 2 + t->bh };
			bool enabled = (b.state & TBSTATE_ENABLED) != 0;
			bool checked = (b.state & TBSTATE_CHECKED) != 0;
			bool down = (t->pressed == (int)i && t->inside && enabled);
			bool vec = skin && b.bitmap >= 0 && PetIconHas(b.bitmap);			// a vector icon (the Material set) instead of the pixel picture
			if (vec)
			{
				// the vector icon has no tile: a pressed button and a button that is on have a patch of their own
				int tw = r.right - r.left, th = r.bottom - r.top;
				if (checked) PetRoundFill(dc, r.left + 1, r.top + 1, tw - 2, th - 2, 8, PetSkinColor(SK_SECCONT));
				if (down) PetRoundFill(dc, r.left + 1, r.top + 1, tw - 2, th - 2, 8, PetSkinColor(SK_HIGHEST));
				PetIconDraw(dc, b.bitmap, x + (t->bw - 18) / 2, 2 + (t->bh - 18) / 2, 18, enabled ? 255 : 90);
				continue;
			}
			if (skin)
			{
				// the pictures are drawn for a light face: a light tile (rounded) under each of them; a pressed button is darker, a button that is on has a ring
				int tw = r.right - r.left, th = r.bottom - r.top;
				PetRoundFill(dc, r.left + 1, r.top + 1, tw - 2, th - 2, 7, PetSkinColor(SK_TILE), enabled ? 255 : 46);
				if (down) PetRoundFill(dc, r.left + 1, r.top + 1, tw - 2, th - 2, 7, PetSkinColor(SK_SURFACE), 90);
				if (checked) PetRoundFrame(dc, r.left, r.top, tw, th, 8, 2, PetSkinColor(SK_PRIMARY));
			}
			else if (checked && !down) { Dither(dc, r); Sunken(dc, r); }
			else if (down) { Rect(dc, r, face); Sunken(dc, r); }
			else { Rect(dc, r, face); Raised(dc, r); }
			int off = (!skin && (down || checked)) ? 1 : 0;
			// the picture
			if (t->strip && b.bitmap >= 0 && b.bitmap < t->nImg)
			{
				int ix = x + (t->bw - t->iw) / 2 + off, iy = 2 + (t->bh - t->ih) / 2 + off;
				for (int yy = 0; yy < t->ih && yy < t->strip->h; yy++)
					for (int xx = 0; xx < t->iw; xx++)
					{
						uint32_t c = t->strip->px[(size_t)yy * t->strip->w + b.bitmap * t->iw + xx];
						if ((c & 0xffffff) == 0xc0c0c0) continue;
						COLORREF col = RGB((c >> 16) & 255, (c >> 8) & 255, c & 255);
						if (!enabled && skin) { PetBlendPixel(dc, ix + xx, iy + yy, col, 90); continue; }
						if (!enabled)
						{
							// the grayed picture: white shadow, dark gray body for the dark pixels
							int lum = ((c >> 16) & 255) * 30 / 100 + ((c >> 8) & 255) * 59 / 100 + (c & 255) * 11 / 100;
							if (lum < 140) { PetFill(dc, ix + xx + 1, iy + yy + 1, 1, 1, PetSysColor(20)); PetFill(dc, ix + xx, iy + yy, 1, 1, PetSysColor(17)); }
							continue;
						}
						PetFill(dc, ix + xx, iy + yy, 1, 1, col);
					}
			}
		}
		EndPaint(hw, &ps);
		return 0;
	}
	case WM_LBUTTONDOWN: case WM_LBUTTONDBLCLK:
	{
		int i = BtnAt(t, (short)LOWORD(lp), (short)HIWORD(lp));
		if (i >= 0 && (t->b[i].state & TBSTATE_ENABLED))
		{
			t->pressed = i; t->inside = true;
			SetCapture(hw);
			PetInvalidate(w, NULL, true);
		}
		return 0;
	}
	case WM_MOUSEMOVE:
		if (t->pressed >= 0) { bool in = BtnAt(t, (short)LOWORD(lp), (short)HIWORD(lp)) == t->pressed; if (in != t->inside) { t->inside = in; PetInvalidate(w, NULL, true); } }
		return 0;
	case WM_LBUTTONUP:
		if (t->pressed >= 0)
		{
			int i = t->pressed;
			bool fire = t->inside;
			t->pressed = -1;
			ReleaseCapture();
			PetInvalidate(w, NULL, true);
			if (fire && i < (int)t->b.size())
			{
				if ((t->b[i].style & TBSTYLE_CHECK) && !(t->b[i].style & TBSTYLE_GROUP)) t->b[i].state ^= TBSTATE_CHECKED;
				if (w->parent) PostMessage((HWND)w->parent, WM_COMMAND, MAKEWPARAM(t->b[i].cmd, 0), (LPARAM)w);
			}
		}
		return 0;
	case WM_CAPTURECHANGED: t->pressed = -1; PetInvalidate(w, NULL, true); return 0;
	case TB_BUTTONSTRUCTSIZE: return 0;
	case TB_SETBITMAPSIZE: t->iw = LOWORD(lp); t->ih = HIWORD(lp); return TRUE;
	case TB_SETBUTTONSIZE: t->bw = LOWORD(lp); t->bh = HIWORD(lp); ToolbarSize(w, t); return TRUE;
	case TB_ADDBITMAP:
	{
		const TBADDBITMAP* ab = (const TBADDBITMAP*)lp;
		PetBitmap* bmp = NULL;
		if (ab->hInst == (HINSTANCE)-1) return -1;
		bmp = (PetBitmap*)LoadBitmap(ab->hInst, MAKEINTRESOURCE(ab->nID));
		if (!bmp) return -1;
		delete t->strip;
		t->strip = bmp;
		t->nImg = (int)wp;
		if (t->nImg <= 0 || t->nImg * t->iw > bmp->w) t->nImg = bmp->w / t->iw;
		PetInvalidate(w, NULL, true);
		return 0;
	}
	case TB_ADDBUTTONS:
	{
		const TBBUTTON* tb = (const TBBUTTON*)lp;
		for (int i = 0; i < (int)wp; i++)
		{
			TbButton b = { tb[i].iBitmap, tb[i].idCommand, tb[i].fsState, tb[i].fsStyle, (LPARAM)tb[i].dwData, 0 };
			if (b.style & TBSTYLE_SEP) b.width = tb[i].iBitmap;
			t->b.push_back(b);
		}
		PetInvalidate(w, NULL, true);
		return TRUE;
	}
	case TB_BUTTONCOUNT: return (LRESULT)t->b.size();
	case TB_DELETEBUTTON: if ((size_t)wp < t->b.size()) { t->b.erase(t->b.begin() + wp); PetInvalidate(w, NULL, true); return TRUE; } return FALSE;
	case TB_AUTOSIZE: ToolbarSize(w, t); return 0;
	case TB_GETITEMRECT:
	{
		if ((size_t)wp >= t->b.size()) return FALSE;
		RECT* r = (RECT*)lp;
		int x = BtnX(t, (int)wp);
		r->left = x; r->right = x + BtnW(t, (int)wp); r->top = 2; r->bottom = 2 + t->bh;
		return TRUE;
	}
	case TB_CHANGEBITMAP: for (size_t i = 0; i < t->b.size(); i++) if (t->b[i].cmd == (int)wp) { t->b[i].bitmap = LOWORD(lp); PetInvalidate(w, NULL, true); return TRUE; } return FALSE;
	case TB_ENABLEBUTTON: for (size_t i = 0; i < t->b.size(); i++) if (t->b[i].cmd == (int)wp) { if (LOWORD(lp)) t->b[i].state |= TBSTATE_ENABLED; else t->b[i].state &= ~TBSTATE_ENABLED; PetInvalidate(w, NULL, true); return TRUE; } return FALSE;
	case TB_CHECKBUTTON: for (size_t i = 0; i < t->b.size(); i++) if (t->b[i].cmd == (int)wp) { if (LOWORD(lp)) t->b[i].state |= TBSTATE_CHECKED; else t->b[i].state &= ~TBSTATE_CHECKED; PetInvalidate(w, NULL, true); return TRUE; } return FALSE;
	case TB_ISBUTTONCHECKED: for (size_t i = 0; i < t->b.size(); i++) if (t->b[i].cmd == (int)wp) return (t->b[i].state & TBSTATE_CHECKED) != 0; return 0;
	case TB_ISBUTTONENABLED: for (size_t i = 0; i < t->b.size(); i++) if (t->b[i].cmd == (int)wp) return (t->b[i].state & TBSTATE_ENABLED) != 0; return 0;
	case TB_GETTOOLTIPS:
	{
		if (!t->tips)
		{
			HWND tw = CreateWindowEx(0, "tooltips_class32", "", WS_CHILD, 0, 0, 1, 1, hw, NULL, NULL, NULL);
			t->tips = W(tw);
		}
		return (LRESULT)t->tips;
	}
	case TB_SETTOOLTIPS: t->tips = (PetWnd*)wp; return 0;
	case WM_NCDESTROY: delete t->strip; delete t; w->ctl = NULL; return 0;
	}
	return DefWindowProc(hw, m, wp, lp);
}

// the button of a toolbar under the pointer
int ToolbarHit(PetWnd* w, int lx, int ly, int* cmd)
{
	Toolbar* t = State<Toolbar>(w);
	if (!t) return -1;
	int i = BtnAt(t, lx, ly);
	if (i < 0) return -1;
	*cmd = t->b[i].cmd;
	return i;
}

// ---------------------------------------------------------------------------------------------------------------------- the status bar

struct StatusPart { std::string text; UINT type; LPARAM data; };
struct Status : Ctl
{
	std::vector<int> right;			// the right edges (-1 = to the end)
	std::vector<StatusPart> parts;
	int minH;
	Status() : minH(0) {}
};

void StatusSize(PetWnd* w, Status* s)
{
	if (!w->parent) return;
	int pw, ph;
	PetClientSize(w->parent, &pw, &ph);
	int fh = TextH(FontOf(w));
	int h = std::max(s->minH, fh) + 8;
	MoveWindow((HWND)w, 0, ph - h, pw, h, TRUE);
}

LRESULT CALLBACK StatusProc(HWND hw, UINT m, WPARAM wp, LPARAM lp)
{
	PetWnd* w = W(hw);
	Status* s = State<Status>(w);
	if (!s && m != WM_NCCREATE) return DefWindowProc(hw, m, wp, lp);
	switch (m)
	{
	case WM_NCCREATE: { Status* n = new Status(); n->right.push_back(-1); n->parts.resize(1); n->parts[0].type = 0; n->parts[0].data = 0; w->ctl = n; return 1; }
	case WM_ERASEBKGND: return 1;
	case WM_SIZE: StatusSize(w, s); PetInvalidate(w, NULL, true); return 0;
	case WM_SETFONT: w->font = (PetFont*)wp; PetInvalidate(w, NULL, true); return 0;
	case SB_SETPARTS:
	{
		const int* p = (const int*)lp;
		s->right.assign(p, p + wp);
		s->parts.resize(wp);
		PetInvalidate(w, NULL, true);
		return TRUE;
	}
	case SB_GETPARTS: return (LRESULT)s->right.size();
	case SB_SETMINHEIGHT: s->minH = (int)wp; StatusSize(w, s); return 0;
	case SB_SETTEXT:
	{
		int i = (int)(wp & 0xFF);
		UINT type = (UINT)(wp & 0xFF00);
		if (i >= (int)s->parts.size()) return FALSE;
		s->parts[i].type = type;
		if (type & SBT_OWNERDRAW) s->parts[i].data = lp; else s->parts[i].text = lp ? (const char*)lp : "";
		PetInvalidate(w, NULL, true);
		return TRUE;
	}
	case SB_GETTEXT: { int i = (int)wp; if (i >= (int)s->parts.size()) return 0; if (lp) strcpy((char*)lp, s->parts[i].text.c_str()); return (LRESULT)s->parts[i].text.size(); }
	case SB_SIMPLE: return TRUE;
	case WM_PAINT:
	{
		PAINTSTRUCT ps;
		HDC h = BeginPaint(hw, &ps);
		PetDC* dc = (PetDC*)h;
		int cw, ch;
		PetClientSize(w, &cw, &ch);
		RECT all = { 0, 0, cw, ch };
		Rect(dc, all, PetSysColor(15));
		PetFont* f = FontOf(w);
		int x = 0;
		for (size_t i = 0; i < s->right.size(); i++)
		{
			int rx = s->right[i] < 0 ? cw : s->right[i];
			int x1 = (i == s->right.size() - 1 && (w->style & SBARS_SIZEGRIP)) ? std::min(rx, cw) : rx;
			RECT r = { x + 1, 2, x1 - 1, ch - 1 };
			if (i == s->right.size() - 1 && (w->style & SBARS_SIZEGRIP)) r.right = cw - 16 < r.left ? r.left : cw - 16 + 14;
			// the sunken border (the Material look: a line above the bar and a separator between the parts)
			if (PetSkinOn())
			{
				if (i == 0) PetFill(dc, 0, 0, cw, 1, PetSkinColor(SK_OUTLINEVAR));
				if (i > 0) PetFill(dc, r.left, r.top + 2, 1, r.bottom - r.top - 4, PetSkinColor(SK_OUTLINEVAR));
			}
			else
			{
			PetFill(dc, r.left, r.top, r.right - r.left, 1, PetSysColor(16)); PetFill(dc, r.left, r.top, 1, r.bottom - r.top, PetSysColor(16));
			PetFill(dc, r.left, r.bottom - 1, r.right - r.left, 1, PetSysColor(20)); PetFill(dc, r.right - 1, r.top, 1, r.bottom - r.top, PetSysColor(20));
			}
			RECT in = { r.left + 1, r.top + 1, r.right - 1, r.bottom - 1 };
			if (s->parts[i].type & SBT_OWNERDRAW)
			{
				PetDC sub = *dc;
				sub.clip.left = std::max(dc->clip.left, dc->ox + in.left); sub.clip.top = std::max(dc->clip.top, dc->oy + in.top);
				sub.clip.right = std::min(dc->clip.right, dc->ox + in.right); sub.clip.bottom = std::min(dc->clip.bottom, dc->oy + in.bottom);
				DRAWITEMSTRUCT di;
				memset(&di, 0, sizeof(di));
				di.CtlType = ODT_STATIC; di.CtlID = (UINT)w->id; di.itemID = (UINT)i; di.itemAction = ODA_DRAWENTIRE; di.hwndItem = hw; di.hDC = (HDC)&sub; di.rcItem = in; di.itemData = (ULONG_PTR)s->parts[i].data;
				sub.font = f;
				SendMessage((HWND)w->parent, WM_DRAWITEM, (WPARAM)w->id, (LPARAM)&di);
			}
			else DrawStrClip(dc, f, in.left + 2, in.top + (in.bottom - in.top - TextH(f)) / 2, s->parts[i].text, PetSysColor(18), in);
			x = rx;
		}
		if (w->style & SBARS_SIZEGRIP)
		{
			// the grip of the size
			for (int k = 0; k < 3; k++)
				for (int j = 0; j <= k; j++)
				{
					int gx = cw - 3 - 4 * j - 1, gy = ch - 3 - 4 * (k - j) - 1;
					if (PetSkinOn()) PetFill(dc, gx, gy, 2, 2, PetSkinColor(SK_OUTLINE));
					else { PetFill(dc, gx, gy, 2, 2, PetSysColor(20)); PetFill(dc, gx - 1, gy - 1, 2, 2, PetSysColor(16)); }
				}
		}
		EndPaint(hw, &ps);
		return 0;
	}
	case WM_NCDESTROY: delete s; w->ctl = NULL; return 0;
	}
	return DefWindowProc(hw, m, wp, lp);
}

// the timer of the tooltips
LRESULT CALLBACK HoverProc(HWND h, UINT m, WPARAM wp, LPARAM lp)
{
	if (m == WM_TIMER && wp == PETTM_TIP)
	{
		KillTimer(h, PETTM_TIP);
		PetWnd* tg = HoverTarget;
		if (!tg || !PetWndValid(tg)) return 0;
		std::string text;
		PetWnd* notifyParent = NULL;
		PetWnd* tipWindow = NULL;
		UINT_PTR idFrom = 0;
		UINT flags = 0;
		if (strcasecmp(tg->cls.c_str(), "ToolbarWindow32") == 0)
		{
			int cmd;
			Toolbar* t = State<Toolbar>(tg);
			if (t && ToolbarHit(tg, HoverX, HoverY, &cmd) >= 0 && t->tips) { notifyParent = tg->parent; tipWindow = t->tips; idFrom = cmd; }
		}
		else
		{
			for (size_t i = 0; i < Tools.size(); i++)
			{
				const Tool& tl = Tools[i];
				if ((tl.flags & TTF_IDISHWND) && ((UINT)(uintptr_t)tg == (UINT)tl.id)) { notifyParent = tl.owner; tipWindow = tl.tip; idFrom = (UINT_PTR)tg; flags = TTF_IDISHWND; break; }
			}
		}
		if (notifyParent && tipWindow)
		{
			TOOLTIPTEXT tt;
			memset(&tt, 0, sizeof(tt));
			tt.hdr.hwndFrom = (HWND)tipWindow; tt.hdr.idFrom = idFrom; tt.hdr.code = TTN_NEEDTEXT;
			tt.lpszText = tt.szText; tt.uFlags = flags;
			SendMessage((HWND)notifyParent, WM_NOTIFY, (WPARAM)idFrom, (LPARAM)&tt);
			if (tt.lpszText && tt.lpszText[0]) text = tt.lpszText;
			if (!text.empty())
			{
				ShowTip(text, HoverSX, HoverSY);
				TipFor = notifyParent; TipTipWnd = tipWindow;
			}
		}
		return 0;
	}
	return DefWindowProc(h, m, wp, lp);
}
}	// anonymous

void PetHover(PetWnd* target, int lx, int ly, int sx, int sy)
{
	if (!TipWnd)
	{
		PetAddClass("PetHover", HoverProc, 0, NULL);
		TipWnd = W(CreateWindowEx(0, "PetHover", "", WS_POPUP, 0, 0, 1, 1, NULL, NULL, NULL, NULL));
	}
	if (!TipWnd) return;
	// the tip of the same place stays; another place hides it
	bool same = target == HoverTarget && abs(lx - HoverX) < 4 && abs(ly - HoverY) < 4;
	if (target == HoverTarget && TipShown && strcasecmp(target->cls.c_str(), "ToolbarWindow32") == 0)
	{
		int c1 = -1, c2 = -1;
		Toolbar* t = State<Toolbar>(target);
		if (t) { int i1 = BtnAt(t, HoverX, HoverY), i2 = BtnAt(t, lx, ly); (void)c1; (void)c2; same = i1 == i2; }
	}
	HoverTarget = target; HoverX = lx; HoverY = ly; HoverSX = sx; HoverSY = sy;
	if (same && TipShown) return;
	HideTip();
	KillTimer((HWND)TipWnd, PETTM_TIP);
	SetTimer((HWND)TipWnd, PETTM_TIP, 450, NULL);
}

void PetHoverCancel()
{
	if (TipWnd) KillTimer((HWND)TipWnd, PETTM_TIP);
	HideTip();
	HoverTarget = NULL;
}

void PetRegisterBars()
{
	PetAddClass("ToolbarWindow32", ToolbarProc, CS_DBLCLKS, NULL);
	PetAddClass("msctls_statusbar32", StatusProc, 0, NULL);
	PetAddClass("tooltips_class32", TipProc, 0, NULL);
}
