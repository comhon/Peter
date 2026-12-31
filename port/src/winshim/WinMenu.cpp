// Menus of the Windows API: the menu bar of a window, popup menus, the items drawn by the program (MFT_OWNERDRAW: WM_MEASUREITEM and
// WM_DRAWITEM go to the owner window, as the editor draws its menus itself) or by the shim, and the tracking of the menu with the mouse
// and the keyboard (a modal loop that draws the popups as overlays over the screen).
#include "WinCore.h"
#include "WinSkin.h"
#include <stdio.h>
#include <string.h>
#include <map>

namespace
{
	struct Overlay { int x, y; PetBitmap* bmp; };
	std::map<int, Overlay> Overlays;				// by the slot: 0..7 the levels of a menu, 8 a list, 9 the tooltip, 10 the dragged picture

	enum { ODT_MENU_ = 1, ODA_DRAWENTIRE_ = 1, ODS_SEL = 1, ODS_GRAY = 2, ODS_DIS = 4, ODS_CHK = 8 };

	struct Layout { std::vector<RECT> r; int w, h; };

	void MeasureItem(PetWnd* owner, PetMenu* m, size_t i, int* w, int* h)
	{
		PetMenuItem& it = m->items[i];
		if (it.type & MFT_OWNERDRAW)
		{
			MEASUREITEMSTRUCT mi;
			memset(&mi, 0, sizeof(mi));
			mi.CtlType = ODT_MENU_; mi.itemID = it.id; mi.itemData = it.data; mi.itemWidth = 100; mi.itemHeight = 20;
			SendMessage((HWND)owner, WM_MEASUREITEM, 0, (LPARAM)&mi);
			*w = (int)mi.itemWidth; *h = (int)mi.itemHeight;
			return;
		}
		if (it.type & MFT_SEPARATOR) { *w = 20; *h = 8; return; }
		PetFont* f = (PetFont*)GetStockObject(17);
		*w = PetTextWidthRaw(f, it.text.c_str(), (int)it.text.size()) + 40;
		*h = 20;
	}

	void LayoutMenu(PetWnd* owner, PetMenu* m, bool bar, Layout& L)
	{
		L.r.clear();
		int x = 0, y = 0, maxw = 0;
		std::vector<int> ws, hs;
		for (size_t i = 0; i < m->items.size(); i++) { int w, h; MeasureItem(owner, m, i, &w, &h); ws.push_back(w); hs.push_back(h); if (w > maxw) maxw = w; }
		if (bar)
		{
			for (size_t i = 0; i < m->items.size(); i++) { RECT r = { x, 0, x + ws[i] + (m->items[i].type & MFT_OWNERDRAW ? 0 : 16), 20 }; L.r.push_back(r); x = r.right; }
			L.w = x; L.h = 20;
		}
		else
		{
			y = 3;
			for (size_t i = 0; i < m->items.size(); i++) { RECT r = { 3, y, 3 + maxw, y + hs[i] }; L.r.push_back(r); y += hs[i]; }
			L.w = maxw + 6; L.h = y + 3;
		}
	}

	DWORD StateBits(const PetMenuItem& it, bool selected)
	{
		DWORD s = 0;
		if (selected) s |= ODS_SEL;
		if (it.state & MFS_GRAYED) s |= ODS_GRAY | ODS_DIS;
		if (it.state & MFS_CHECKED) s |= ODS_CHK;
		return s;
	}

	void DrawItem(PetWnd* owner, PetMenu* m, size_t i, const RECT& r, PetDC* dc, bool selected, bool bar)
	{
		PetMenuItem& it = m->items[i];
		if (it.type & MFT_OWNERDRAW)
		{
			DRAWITEMSTRUCT di;
			memset(&di, 0, sizeof(di));
			di.CtlType = ODT_MENU_; di.itemID = it.id; di.itemAction = ODA_DRAWENTIRE_; di.itemState = StateBits(it, selected);
			di.hwndItem = (HWND)m; di.hDC = (HDC)dc; di.rcItem = r; di.itemData = it.data;
			SendMessage((HWND)owner, WM_DRAWITEM, 0, (LPARAM)&di);
			return;
		}
		COLORREF bg = PetSysColor(selected && !bar ? 13 : 4), fg = PetSysColor(selected && !bar ? 14 : 7);
		PetFill(dc, r.left, r.top, r.right - r.left, r.bottom - r.top, bg);
		if (PetSkinOn())
		{
			// the Material look: the chosen item is a rounded patch, a separator is a thin line
			PetFill(dc, r.left, r.top, r.right - r.left, r.bottom - r.top, PetSysColor(4));
			if (selected) PetRoundFill(dc, r.left + (bar ? 1 : 3), r.top + 1, r.right - r.left - (bar ? 2 : 6), r.bottom - r.top - 2, 6, PetSkinColor(bar ? SK_HIGH : SK_SECCONT));
			fg = PetSysColor(selected && !bar ? 14 : 7);
			if (it.type & MFT_SEPARATOR) { PetFill(dc, r.left + 8, (r.top + r.bottom) / 2, r.right - r.left - 16, 1, PetSkinColor(SK_OUTLINEVAR)); return; }
		}
		else
		if (it.type & MFT_SEPARATOR) { PetFill(dc, r.left + 2, (r.top + r.bottom) / 2, r.right - r.left - 4, 1, PetSysColor(16)); return; }
		if (it.state & MFS_GRAYED) fg = PetSysColor(17);
		PetFont* f = (PetFont*)GetStockObject(17);
		PetDC t = *dc;
		t.font = f;
		int asc, desc, hg, avg;
		PetFontMetrics(f, &asc, &desc, &hg, &avg);
		std::string s;
		for (size_t k = 0; k < it.text.size(); k++) { if (it.text[k] == '&') continue; if (it.text[k] == '\t') break; s += it.text[k]; }
		PetDrawTextRaw(&t, r.left + (bar ? 8 : 24), r.top + (r.bottom - r.top - hg) / 2, s.c_str(), (int)s.size(), fg, false);
		if (it.state & MFS_CHECKED) PetDrawTextRaw(&t, r.left + 6, r.top + (r.bottom - r.top - hg) / 2, "x", 1, fg, false);
	}

	void RenderPopup(PetWnd* owner, PetMenu* m, const Layout& L, int hot, PetBitmap* bmp)
	{
		PetDC dc;
		dc.bmp = bmp;
		dc.clip.left = dc.clip.top = 0; dc.clip.right = bmp->w; dc.clip.bottom = bmp->h;
		PetFill(&dc, 0, 0, bmp->w, bmp->h, PetSysColor(4));
		RECT all = { 0, 0, bmp->w, bmp->h };
		DrawEdge((HDC)&dc, &all, 5, 0xF);
		for (size_t i = 0; i < m->items.size(); i++) DrawItem(owner, m, i, L.r[i], &dc, (int)i == hot, false);
	}

	PetMenu* FindById(PetMenu* m, UINT id, int* pos, PetMenu** parent)
	{
		for (size_t i = 0; i < m->items.size(); i++)
		{
			if (m->items[i].id == id && !m->items[i].sub) { *pos = (int)i; *parent = m; return m; }
			if (m->items[i].sub) { PetMenu* r = FindById(m->items[i].sub, id, pos, parent); if (r) return r; }
		}
		return NULL;
	}

	void DestroyRec(PetMenu* m)
	{
		for (size_t i = 0; i < m->items.size(); i++) if (m->items[i].sub) DestroyRec(m->items[i].sub);
		delete m;
	}
}

// a picture over the desktop (menus, drop-down lists, tooltips, dragged pictures); the bitmap is owned by the overlay; NULL removes it
void PetOverlaySet(int slot, int x, int y, PetBitmap* bmp)
{
	std::map<int, Overlay>::iterator it = Overlays.find(slot);
	if (it != Overlays.end()) { delete it->second.bmp; Overlays.erase(it); }
	if (bmp) { Overlay o = { x, y, bmp }; Overlays[slot] = o; }
}

void PetDrawOverlays(uint32_t* px, int w, int h)
{
	for (std::map<int, Overlay>::iterator it = Overlays.begin(); it != Overlays.end(); ++it)
	{
		PetBitmap* b = it->second.bmp;
		for (int y = 0; y < b->h; y++)
		{
			int dy = it->second.y + y;
			if (dy < 0 || dy >= h) continue;
			for (int x = 0; x < b->w; x++)
			{
				int dx = it->second.x + x;
				if (dx < 0 || dx >= w) continue;
				uint32_t c = b->px[(size_t)y * b->w + x];
				if ((c >> 24) == 0 && b->bpp == 32 && it->first == 10) continue;
				px[(size_t)dy * w + dx] = c;
			}
		}
	}
}

HMENU CreateMenu(void) { return (HMENU)new PetMenu(false); }
HMENU CreatePopupMenu(void) { return (HMENU)new PetMenu(true); }
BOOL DestroyMenu(HMENU h) { if (h) DestroyRec((PetMenu*)h); return TRUE; }

BOOL InsertMenuItem(HMENU hm, UINT item, BOOL byPos, LPCMENUITEMINFOA mi)
{
	PetMenu* m = (PetMenu*)hm;
	if (!m || !mi) return FALSE;
	PetMenuItem it;
	if (mi->fMask & MIIM_ID) it.id = mi->wID;
	if (mi->fMask & MIIM_TYPE) { it.type = mi->fType; if (!(mi->fType & (MFT_OWNERDRAW | MFT_SEPARATOR)) && mi->dwTypeData) it.text = mi->dwTypeData; }
	if (mi->fMask & MIIM_FTYPE) it.type = mi->fType;
	if (mi->fMask & MIIM_STRING) { if (mi->dwTypeData) it.text = mi->dwTypeData; }
	if (mi->fMask & MIIM_STATE) it.state = mi->fState;
	if (mi->fMask & MIIM_SUBMENU) it.sub = (PetMenu*)mi->hSubMenu;
	if (mi->fMask & MIIM_DATA) it.data = mi->dwItemData;
	size_t pos = m->items.size();
	if (byPos) { if (item < pos) pos = item; }
	else { int p = 0; PetMenu* par = NULL; if (FindById(m, item, &p, &par) == m) pos = (size_t)p; }
	m->items.insert(m->items.begin() + pos, it);
	return TRUE;
}

static PetMenuItem* ItemOf(HMENU hm, UINT idOrPos, UINT flags)
{
	PetMenu* m = (PetMenu*)hm;
	if (!m) return NULL;
	if (flags & MF_BYPOSITION) return idOrPos < m->items.size() ? &m->items[idOrPos] : NULL;
	int pos; PetMenu* par;
	if (!FindById(m, idOrPos, &pos, &par)) return NULL;
	return &par->items[pos];
}
DWORD CheckMenuItem(HMENU hm, UINT id, UINT flags)
{
	PetMenuItem* it = ItemOf(hm, id, flags);
	if (!it) return (DWORD)-1;
	DWORD old = (it->state & MFS_CHECKED) ? MF_CHECKED : MF_UNCHECKED;
	if (flags & MF_CHECKED) it->state |= MFS_CHECKED; else it->state &= ~MFS_CHECKED;
	return old;
}
BOOL EnableMenuItem(HMENU hm, UINT id, UINT flags)
{
	PetMenuItem* it = ItemOf(hm, id, flags);
	if (!it) return (BOOL)-1;
	BOOL old = (it->state & MFS_GRAYED) ? MF_GRAYED : MF_ENABLED;
	if (flags & (MF_GRAYED | MF_DISABLED)) it->state |= MFS_GRAYED; else it->state &= ~MFS_GRAYED;
	return old;
}

BOOL SetMenu(HWND h, HMENU m)
{
	PetWnd* w = W(h);
	if (!PetWndValid(w)) return FALSE;
	w->menu = (PetMenu*)m;
	PetInvalidate(w, NULL, true);
	PetPaintNc(w);
	int cw, ch;
	PetClientSize(w, &cw, &ch);
	SendMessage(h, WM_SIZE, w->zoomed ? 2 : 0, MAKELPARAM(cw, ch));
	return TRUE;
}

// the bar of a window (WM_NCPAINT): the items one after another over the caption
void PetDrawMenuBar(PetWnd* w)
{
	if (!w->menu) return;
	int b, cap, mh;
	PetFrameSizes(w, &b, &cap, &mh);
	PetDC* dc = PetNewWindowDC(w, false);
	int ww = w->rc.right - w->rc.left;
	PetFill(dc, b, b + cap, ww - 2 * b, 20, PetSysColor(4));
	Layout L;
	LayoutMenu(w, w->menu, true, L);
	for (size_t i = 0; i < w->menu->items.size(); i++)
	{
		RECT r = L.r[i];
		OffsetRect(&r, b, b + cap);
		if (r.right > b + ww - 2 * b) r.right = b + ww - 2 * b;
		DrawItem(w, w->menu, i, r, dc, false, true);
	}
	PetFreeDC(dc);
}

// ---------------------------------------------------------------------------------------------------------------------- tracking

namespace
{
	struct Level { PetMenu* m; int x, y; Layout L; int hot; PetBitmap* bmp; };

	void Rebuild(PetWnd* owner, std::vector<Level>& lv)
	{
		for (int k = 0; k < 8; k++) PetOverlaySet(k, 0, 0, NULL);
		for (size_t i = 0; i < lv.size() && i < 8; i++)
		{
			Level& l = lv[i];
			PetBitmap* b = new PetBitmap(l.L.w, l.L.h, 32);
			RenderPopup(owner, l.m, l.L, l.hot, b);
			PetOverlaySet((int)i, l.x, l.y, b);
		}
		PetPresentScreen();
	}

	int ItemAt(const Level& l, int sx, int sy)
	{
		int px = sx - l.x, py = sy - l.y;
		if (px < 0 || py < 0 || px >= l.L.w || py >= l.L.h) return -2;
		for (size_t i = 0; i < l.L.r.size(); i++)
		{
			const RECT& r = l.L.r[i];
			if (px >= r.left && px < r.right && py >= r.top && py < r.bottom) return (int)i;
		}
		return -1;
	}

	bool Selectable(PetMenu* m, int i) { return i >= 0 && i < (int)m->items.size() && !(m->items[i].type & MFT_SEPARATOR) && !(m->items[i].state & MFS_GRAYED); }
}

// the modal loop: the bar (bar = 1: x, y are in the window) or a popup menu (x, y in the desktop); gives the command (0 = nothing)
int PetTrackMenu(PetWnd* owner, PetMenu* menu, int x, int y, int bar)
{
	if (!menu) return 0;
	int result = 0;
	std::vector<Level> lv;
	Layout barL;
	int barHot = -1, barX0 = 0, barY0 = 0;
	bool moved = false;
	SendMessage((HWND)owner, WM_ENTERMENULOOP, 1, 0);
	SendMessage((HWND)owner, WM_INITMENU, (WPARAM)menu, 0);
	if (bar)
	{
		LayoutMenu(owner, menu, true, barL);
		int b, cap, mh;
		PetFrameSizes(owner, &b, &cap, &mh);
		barX0 = owner->rc.left + b; barY0 = owner->rc.top + b + cap;
		for (size_t i = 0; i < barL.r.size(); i++)
		{
			const RECT& r = barL.r[i];
			if (x >= b + r.left && x < b + r.right) { barHot = (int)i; break; }
		}
		if (barHot < 0) { SendMessage((HWND)owner, WM_EXITMENULOOP, 1, 0); return 0; }
	}
	auto openFor = [&](int idx)
	{
		// the popup under the bar item
		lv.clear();
		PetMenu* sub = menu->items[idx].sub;
		if (!sub) return;
		SendMessage((HWND)owner, WM_INITMENUPOPUP, (WPARAM)sub, MAKELPARAM(idx, 0));
		Level l;
		l.m = sub; l.hot = -1; l.bmp = NULL;
		LayoutMenu(owner, sub, false, l.L);
		l.x = barX0 + barL.r[idx].left; l.y = barY0 + 20;
		int sw, sh;
		PetScreenSize(&sw, &sh);
		if (l.x + l.L.w > sw) l.x = sw - l.L.w;
		if (l.y + l.L.h > sh) l.y = sh - l.L.h;
		lv.push_back(l);
	};
	if (bar) openFor(barHot);
	else
	{
		Level l;
		l.m = menu; l.hot = -1; l.bmp = NULL;
		SendMessage((HWND)owner, WM_INITMENUPOPUP, (WPARAM)menu, 0);
		LayoutMenu(owner, menu, false, l.L);
		l.x = x; l.y = y;
		lv.push_back(l);
	}
	Rebuild(owner, lv);
	bool held = true;
	for (;;)
	{
		PetUiEvent ev;
		if (!PetUiWaitEvent(&ev, -1)) break;
		if (ev.type == PUE_TIMEOUT) continue;
		if (ev.type == PUE_QUIT) break;
		bool redraw = false;
		if (ev.type == PUE_MOUSEMOVE)
		{
			if (held) moved = true;
			// the bar item under the mouse opens its menu
			if (bar && ev.y >= barY0 && ev.y < barY0 + 20)
			{
				for (size_t i = 0; i < barL.r.size(); i++)
				{
					const RECT& r = barL.r[i];
					if (ev.x >= barX0 + r.left && ev.x < barX0 + r.right && (int)i != barHot && menu->items[i].sub) { barHot = (int)i; openFor(barHot); redraw = true; break; }
				}
			}
			for (size_t li = lv.size(); li > 0; li--)
			{
				int it = ItemAt(lv[li - 1], ev.x, ev.y);
				if (it == -2) continue;
				// the deeper levels close when the mouse is on a shallower one
				while (lv.size() > li) { lv.pop_back(); redraw = true; }
				Level& l = lv[li - 1];
				int nh = Selectable(l.m, it) ? it : -1;
				if (nh != l.hot) { l.hot = nh; redraw = true; }
				// a submenu opens beside the item
				if (nh >= 0 && l.m->items[nh].sub && lv.size() == li)
				{
					Level n;
					n.m = l.m->items[nh].sub; n.hot = -1; n.bmp = NULL;
					SendMessage((HWND)owner, WM_INITMENUPOPUP, (WPARAM)n.m, MAKELPARAM(nh, 0));
					LayoutMenu(owner, n.m, false, n.L);
					n.x = l.x + l.L.w - 3; n.y = l.y + l.L.r[nh].top - 3;
					lv.push_back(n);
					redraw = true;
				}
				break;
			}
		}
		else if (ev.type == PUE_MOUSEDOWN || ev.type == PUE_MOUSEUP)
		{
			if (ev.type == PUE_MOUSEDOWN) held = true; else held = false;
			int hitLevel = -1, hitItem = -1;
			for (size_t li = lv.size(); li > 0; li--) { int it = ItemAt(lv[li - 1], ev.x, ev.y); if (it != -2) { hitLevel = (int)li - 1; hitItem = it; break; } }
			bool onBar = bar && ev.y >= barY0 && ev.y < barY0 + 20 && ev.x >= barX0 && ev.x < barX0 + barL.w;
			if (hitLevel >= 0 && Selectable(lv[hitLevel].m, hitItem))
			{
				PetMenuItem& it = lv[hitLevel].m->items[hitItem];
				if (!it.sub && (ev.type == PUE_MOUSEDOWN || moved)) { result = (int)it.id; break; }
			}
			else if (ev.type == PUE_MOUSEDOWN && hitLevel < 0 && !onBar) break;
			else if (ev.type == PUE_MOUSEDOWN && onBar)
			{
				for (size_t i = 0; i < barL.r.size(); i++) { const RECT& r = barL.r[i]; if (ev.x >= barX0 + r.left && ev.x < barX0 + r.right && (int)i == barHot) { lv.clear(); barHot = -1; redraw = true; } }
				if (barHot < 0) break;
			}
		}
		else if (ev.type == PUE_KEYDOWN)
		{
			if (ev.key == VK_ESCAPE) break;
			Level* top = lv.empty() ? NULL : &lv.back();
			if (top && (ev.key == VK_DOWN || ev.key == VK_UP))
			{
				int n = (int)top->m->items.size(), i = top->hot, dir = ev.key == VK_DOWN ? 1 : -1;
				for (int k = 0; k < n; k++) { i = (i + dir + n) % n; if (Selectable(top->m, i)) { top->hot = i; redraw = true; break; } }
			}
			else if (bar && (ev.key == VK_LEFT || ev.key == VK_RIGHT))
			{
				int n = (int)menu->items.size(), i = barHot, dir = ev.key == VK_RIGHT ? 1 : -1;
				i = (i + dir + n) % n; barHot = i; openFor(i); redraw = true;
			}
			else if (top && ev.key == VK_RETURN && Selectable(top->m, top->hot) && !top->m->items[top->hot].sub) { result = (int)top->m->items[top->hot].id; break; }
		}
		if (redraw) Rebuild(owner, lv);
	}
	for (int k = 0; k < 8; k++) PetOverlaySet(k, 0, 0, NULL);
	PetPresentScreen();
	SendMessage((HWND)owner, WM_EXITMENULOOP, 1, 0);
	if (result) PostMessage((HWND)owner, WM_COMMAND, MAKEWPARAM(result, 0), 0);
	return result;
}

BOOL TrackPopupMenu(HMENU hm, UINT, int x, int y, int, HWND owner, const RECT*)
{
	return PetTrackMenu(W(owner), (PetMenu*)hm, x, y, 0) != 0;
}
