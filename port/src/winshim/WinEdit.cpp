// The EDIT control of the Windows API (one line and many lines) and the RichEdit of the old versions (as a plain text field with the
// streams that the program text editor of Peter uses).
#include "WinCtlBase.h"
#include <string.h>
#include <ctype.h>
#include <algorithm>

using namespace petctl;

namespace
{
struct Edit : Ctl
{
	std::string t;
	int a, b;						// the anchor and the caret of the selection
	int limit;
	bool multi, ro, pass, number, wrap, wantRet, hasV, rich, modified, redraw, selecting, dragWord;
	int align;						// 0 left, 1 center, 2 right
	int upper;						// 1 upper, 2 lower case
	int sx, top;					// the scrolling: pixels, the first visible line
	int wantX;						// the column kept by the arrows up and down (-1 = none)
	int tabPx;
	int wa, wb;						// the word of the double click
	DWORD evMask;
	struct Line { int s, e, n; };
	std::vector<Line> L;
	bool dirty;
	int layoutW;
	ScrollPart vs;
	struct Snap { std::string t; int a, b; };
	Snap undo;
	bool hasUndo;
	int lastEditEnd;
	int lastX, lastY;
	COLORREF bgColor; bool hasBg;
	Edit() : a(0), b(0), limit(30000), multi(false), ro(false), pass(false), number(false), wrap(false), wantRet(false), hasV(false), rich(false), modified(false),
		redraw(true), selecting(false), dragWord(false), align(0), upper(0), sx(0), top(0), wantX(-1), tabPx(32), wa(0), wb(0), evMask(0), dirty(true), layoutW(-1),
		vs(true), hasUndo(false), lastEditEnd(-1), lastX(0), lastY(0), bgColor(0), hasBg(false) {}
};

int Adv(PetFont* f, const std::string& t, int pos, int x, int tab, bool pass)
{
	// the x after the character at pos
	unsigned char c = (unsigned char)t[pos];
	if (c == '\t') return tab > 0 ? (x / tab + 1) * tab : x + 8;
	if (pass) return x + PetTextWidthRaw(f, "*", 1);
	return x + PetTextWidthRaw(f, &t[pos], 1);
}

int Measure(Edit* e, PetFont* f, int s, int to)
{
	// the width of the part of the line from s to to
	int x = 0;
	int i = s;
	while (i < to)
	{
		if (e->t[i] == '\t' || e->pass) { x = Adv(f, e->t, i, x, e->tabPx, e->pass); i++; continue; }
		int j = i;
		while (j < to && e->t[j] != '\t') j++;
		x += PetTextWidthRaw(f, &e->t[i], j - i);
		i = j;
	}
	return x;
}

void Layout(PetWnd* w, Edit* e, int width)
{
	if (!e->dirty && e->layoutW == width) return;
	e->dirty = false; e->layoutW = width;
	e->L.clear();
	PetFont* f = FontOf(w);
	int n = (int)e->t.size();
	int p = 0;
	for (;;)
	{
		int q = p;
		while (q < n && e->t[q] != '\n' && e->t[q] != '\r') q++;
		int next = q;
		if (q < n) { if (e->t[q] == '\r' && q + 1 < n && e->t[q + 1] == '\n') next = q + 2; else next = q + 1; }
		if (!e->multi)
		{
			Edit::Line ln = { 0, n, n };
			e->L.push_back(ln);
			break;
		}
		if (!e->wrap || width <= 8)
		{
			Edit::Line ln = { p, q, next };
			e->L.push_back(ln);
		}
		else
		{
			int s = p;
			for (;;)
			{
				// the part that fits
				int x = 0, i = s, lastSp = -1;
				while (i < q)
				{
					int nx = Adv(f, e->t, i, x, e->tabPx, e->pass);
					if (nx > width && i > s) break;
					if (e->t[i] == ' ') lastSp = i;
					x = nx; i++;
				}
				if (i >= q) { Edit::Line ln = { s, q, next }; e->L.push_back(ln); break; }
				int brk = i;
				if (lastSp > s) brk = lastSp + 1;
				Edit::Line ln = { s, brk, brk };
				e->L.push_back(ln);
				s = brk;
			}
		}
		if (q >= n) break;						// the last line has no terminator
		p = next;
		if (p >= n) { Edit::Line ln = { n, n, n }; e->L.push_back(ln); break; }
	}
	if (e->L.empty()) { Edit::Line ln = { 0, 0, 0 }; e->L.push_back(ln); }
}

int LineOf(Edit* e, int pos)
{
	// the line of a position: a position between the lines of one wrapped line belongs to the next one
	int lo = 0, hi = (int)e->L.size() - 1;
	while (lo < hi)
	{
		int mid = (lo + hi + 1) / 2;
		if (e->L[mid].s <= pos) lo = mid; else hi = mid - 1;
	}
	return lo;
}

struct Geo { int cw, ch, tw, lh, vis; };
Geo GeoOf(PetWnd* w, Edit* e)
{
	Geo g;
	PetClientSize(w, &g.cw, &g.ch);
	PetFont* f = FontOf(w);
	g.lh = TextH(f);
	if (g.lh < 1) g.lh = 1;
	g.tw = g.cw - 2 - ((e->hasV && e->multi) ? 16 : 0);
	g.vis = e->multi ? g.ch / g.lh : 1;
	if (g.vis < 1) g.vis = 1;
	return g;
}

void Prepare(PetWnd* w, Edit* e, Geo* g)
{
	*g = GeoOf(w, e);
	Layout(w, e, e->wrap ? g->tw : 0);
	int n = (int)e->L.size();
	int maxTop = n - g->vis;
	if (maxTop < 0) maxTop = 0;
	if (e->top > maxTop) e->top = maxTop;
	if (e->top < 0) e->top = 0;
}

void UpdateBar(PetWnd* w, Edit* e)
{
	if (!(e->hasV && e->multi)) return;
	Geo g;
	Prepare(w, e, &g);
	e->vs.r.left = g.cw - 16; e->vs.r.right = g.cw; e->vs.r.top = 0; e->vs.r.bottom = g.ch;
	e->vs.min = 0; e->vs.max = (int)e->L.size() - 1; e->vs.page = g.vis; e->vs.pos = e->top; e->vs.enabled = w->enabled;
}

void Redraw(PetWnd* w, Edit* e) { if (e->redraw) PetInvalidate(w, NULL, true); }

int CaretX(PetWnd* w, Edit* e, int pos)
{
	PetFont* f = FontOf(w);
	Geo g;
	Prepare(w, e, &g);
	int ln = LineOf(e, pos);
	return Measure(e, f, e->L[ln].s, pos > e->L[ln].e ? e->L[ln].e : pos);
}

void EnsureCaret(PetWnd* w, Edit* e)
{
	Geo g;
	Prepare(w, e, &g);
	int ln = LineOf(e, e->b);
	if (e->multi)
	{
		if (ln < e->top) e->top = ln;
		if (ln >= e->top + g.vis) e->top = ln - g.vis + 1;
	}
	if (!e->wrap)
	{
		int x = CaretX(w, e, e->b);
		if (x - e->sx < 0) e->sx = x - 20;
		if (x - e->sx > g.tw - 2) e->sx = x - g.tw + 20;
		if (e->sx < 0) e->sx = 0;
		if (!e->multi && Measure(e, FontOf(w), 0, (int)e->t.size()) <= g.tw) e->sx = 0;
	}
	else e->sx = 0;
	UpdateBar(w, e);
}

void Notify(PetWnd* w, Edit* e, UINT code)
{
	Cmd(w, code);
}

void SelNotify(PetWnd* w, Edit* e)
{
	if (!e->rich || !(e->evMask & ENM_SELCHANGE) || !w->parent) return;
	SELCHANGE sc;
	memset(&sc, 0, sizeof(sc));
	sc.chrg.cpMin = e->a < e->b ? e->a : e->b; sc.chrg.cpMax = e->a < e->b ? e->b : e->a;
	sc.seltyp = sc.chrg.cpMin == sc.chrg.cpMax ? SEL_EMPTY : SEL_TEXT;
	PetSendNotify(w, EN_SELCHANGE, &sc);
}

void SetSel(PetWnd* w, Edit* e, int a, int b, bool notify = true)
{
	int n = (int)e->t.size();
	if (a < 0) a = 0; if (a > n) a = n; if (b < 0) b = 0; if (b > n) b = n;
	bool ch = a != e->a || b != e->b;
	e->a = a; e->b = b;
	if (ch) { EnsureCaret(w, e); Redraw(w, e); if (notify) SelNotify(w, e); }
}

void SaveUndo(Edit* e) { e->undo.t = e->t; e->undo.a = e->a; e->undo.b = e->b; e->hasUndo = true; }

// replaces the part from..to
bool Replace(PetWnd* w, Edit* e, int from, int to, const std::string& sIn, bool canUndo, bool notify)
{
	int n = (int)e->t.size();
	if (from > to) std::swap(from, to);
	if (from < 0) from = 0; if (to > n) to = n;
	std::string s = sIn;
	if (e->number) { std::string r; for (size_t i = 0; i < s.size(); i++) if (isdigit((unsigned char)s[i])) r += s[i]; s = r; }
	if (e->upper == 1) for (size_t i = 0; i < s.size(); i++) s[i] = (char)toupper((unsigned char)s[i]);
	if (e->upper == 2) for (size_t i = 0; i < s.size(); i++) s[i] = (char)tolower((unsigned char)s[i]);
	if (!e->multi) { std::string r; for (size_t i = 0; i < s.size(); i++) if (s[i] != '\r' && s[i] != '\n') r += s[i]; s = r; }
	if ((int)(n - (to - from) + s.size()) > e->limit)
	{
		int room = e->limit - (n - (to - from));
		if (room < 0) room = 0;
		s = s.substr(0, room);
	}
	if (from == to && s.empty()) return false;
	if (canUndo && !(from == e->lastEditEnd && to == from)) SaveUndo(e);
	e->t.replace(from, to - from, s);
	e->a = e->b = from + (int)s.size();
	e->lastEditEnd = e->b;
	e->dirty = true; e->modified = true; e->wantX = -1;
	EnsureCaret(w, e);
	Redraw(w, e);
	if (notify) { Notify(w, e, EN_UPDATE); if (!e->rich || (e->evMask & ENM_CHANGE)) Notify(w, e, EN_CHANGE); SelNotify(w, e); }
	return true;
}

int WordStart(Edit* e, int p)
{
	while (p > 0 && isspace((unsigned char)e->t[p - 1])) p--;
	while (p > 0 && !isspace((unsigned char)e->t[p - 1])) p--;
	return p;
}
int WordEnd(Edit* e, int p)
{
	int n = (int)e->t.size();
	while (p < n && !isspace((unsigned char)e->t[p])) p++;
	while (p < n && isspace((unsigned char)e->t[p]) && e->t[p] != '\r' && e->t[p] != '\n') p++;
	return p;
}

int PosAt(PetWnd* w, Edit* e, int x, int y)
{
	Geo g;
	Prepare(w, e, &g);
	PetFont* f = FontOf(w);
	int ln = e->multi ? e->top + y / g.lh : 0;
	if (y < 0 && e->multi) ln = e->top - 1;
	if (ln < 0) ln = 0;
	if (ln >= (int)e->L.size()) ln = (int)e->L.size() - 1;
	Edit::Line& L = e->L[ln];
	int px = x - 1 + e->sx;
	int cx = 0, i = L.s;
	for (; i < L.e; i++)
	{
		int nx = Adv(f, e->t, i, cx, e->tabPx, e->pass);
		if (px < (cx + nx) / 2) break;
		cx = nx;
	}
	return i;
}

void MoveCaret(PetWnd* w, Edit* e, int p, bool extend)
{
	if (p < 0) p = 0;
	if (p > (int)e->t.size()) p = (int)e->t.size();
	e->b = p;
	if (!extend) e->a = p;
	EnsureCaret(w, e);
	Redraw(w, e);
	SelNotify(w, e);
}

std::string SelText(Edit* e) { int s = std::min(e->a, e->b), t = std::max(e->a, e->b); return e->t.substr(s, t - s); }

void DoCopy(Edit* e) { if (e->a != e->b && !e->pass) PetClipboardSet(SelText(e)); }

void DoPaste(PetWnd* w, Edit* e)
{
	if (e->ro) return;
	std::string s = PetClipboardGet();
	if (s.empty()) return;
	Replace(w, e, std::min(e->a, e->b), std::max(e->a, e->b), s, true, true);
}

void Paint(PetWnd* w, Edit* e)
{
	PAINTSTRUCT ps;
	HDC h = BeginPaint((HWND)w, &ps);
	PetDC* dc = (PetDC*)h;
	if (!e->redraw) { EndPaint((HWND)w, &ps); return; }
	Geo g;
	Prepare(w, e, &g);
	UpdateBar(w, e);
	PetFont* f = FontOf(w);
	bool dis = !w->enabled;
	COLORREF bg = (e->ro || dis) ? PetSysColor(15) : PetSysColor(5);
	COLORREF fg = dis ? PetSysColor(17) : PetSysColor(8);
	if (e->hasBg) bg = e->bgColor;
	if (w->parent)
	{
		dc->textColor = fg; dc->bkColor = bg;
		LRESULT r = SendMessage((HWND)w->parent, (e->ro || dis) ? WM_CTLCOLORSTATIC : WM_CTLCOLOREDIT, (WPARAM)h, (LPARAM)w);
		if (r && !e->hasBg) { bg = ((PetBrush*)r)->color; fg = dc->textColor; }
	}
	RECT all = { 0, 0, g.cw, g.ch };
	Rect(dc, all, bg);
	bool focus = PetFocus == w || (w->style & ES_NOHIDESEL);
	RECT clip = { 0, 0, g.cw - ((e->hasV && e->multi) ? 16 : 0), g.ch };
	int s0 = std::min(e->a, e->b), s1 = std::max(e->a, e->b);
	COLORREF hb = PetSysColor(13), ht = PetSysColor(14);
	int lines = (int)e->L.size();
	for (int k = 0; k < g.vis + 1 && e->top + k < lines; k++)
	{
		int ln = e->top + k;
		Edit::Line& L = e->L[ln];
		int y = e->multi ? k * g.lh : (g.ch - g.lh) / 2;
		int x = 1 - e->sx;
		if (!e->multi && e->align)
		{
			int tw = Measure(e, f, L.s, L.e);
			x = e->align == 1 ? (g.tw - tw) / 2 + 1 : g.tw - tw + 1;
		}
		// the pieces by the selection
		int pos = L.s;
		while (pos < L.e)
		{
			int stop = L.e;
			bool sel = e->a != e->b && pos >= s0 && pos < s1 && focus;
			if (e->a != e->b && focus)
			{
				if (pos < s0 && s0 < stop) stop = s0;
				else if (pos >= s0 && pos < s1 && s1 < stop) stop = s1;
			}
			// the tabs inside
			int i = pos;
			while (i < stop)
			{
				if (e->t[i] == '\t')
				{
					int nx = Adv(f, e->t, i, x - 1 + e->sx, e->tabPx, false) - e->sx + 1;
					if (sel) { RECT r = { x, y, nx, y + g.lh }; Rect(dc, r, hb); }
					x = nx; i++;
					continue;
				}
				int j = i;
				while (j < stop && e->t[j] != '\t') j++;
				std::string part = e->pass ? std::string(j - i, '*') : e->t.substr(i, j - i);
				int pw = TextW(f, part);
				if (sel) { RECT r = { x, y, x + pw, y + g.lh }; Rect(dc, r, hb); }
				if (x < clip.right && x + pw > 0) DrawStrClip(dc, f, x, y, part, sel ? ht : fg, clip);
				x += pw; i = j;
			}
			pos = stop;
		}
		// the line end of the selection
		if (e->a != e->b && focus && s0 <= L.e && s1 > L.e && L.n > L.e && L.e == L.n - (L.n - L.e)) { }
	}
	// the caret
	if (PetFocus == w && w->enabled && !e->ro)
	{
		int ln = LineOf(e, e->b);
		if (ln >= e->top && ln < e->top + g.vis + 1)
		{
			int x = Measure(e, f, e->L[ln].s, std::min(e->b, e->L[ln].e)) - e->sx + 1;
			if (!e->multi && e->align) { int tw = Measure(e, f, e->L[ln].s, e->L[ln].e); x += e->align == 1 ? (g.tw - tw) / 2 : g.tw - tw; }
			int y = e->multi ? (ln - e->top) * g.lh : (g.ch - g.lh) / 2;
			PetFill(dc, x, y, 1, g.lh, PetSkinOn() ? PetSysColor(8) : 0);
			(void)fg;
		}
	}
	if (e->hasV && e->multi) e->vs.Draw(dc);
	EndPaint((HWND)w, &ps);
}

int LineIndex(Edit* e, int line)
{
	if (line < 0) line = LineOf(e, e->a < e->b ? e->a : e->b);
	if (line >= (int)e->L.size()) return -1;
	return e->L[line].s;
}

void ScrollLines(PetWnd* w, Edit* e, int d)
{
	Geo g;
	Prepare(w, e, &g);
	int max = (int)e->L.size() - g.vis;
	if (max < 0) max = 0;
	int n = e->top + d;
	if (n < 0) n = 0; if (n > max) n = max;
	if (n != e->top) { e->top = n; UpdateBar(w, e); Redraw(w, e); }
}

LRESULT CALLBACK EditProc(HWND h, UINT m, WPARAM wp, LPARAM lp)
{
	PetWnd* w = W(h);
	Edit* e = State<Edit>(w);
	if (!e && m != WM_NCCREATE) return DefWindowProc(h, m, wp, lp);
	switch (m)
	{
	case WM_NCCREATE:
	{
		Edit* n = new Edit();
		n->multi = (w->style & ES_MULTILINE) != 0;
		n->ro = (w->style & ES_READONLY) != 0;
		n->pass = (w->style & ES_PASSWORD) != 0;
		n->number = (w->style & ES_NUMBER) != 0;
		n->wantRet = (w->style & ES_WANTRETURN) != 0;
		n->hasV = (w->style & WS_VSCROLL) != 0;
		n->wrap = n->multi && !(w->style & ES_AUTOHSCROLL) && !(w->style & WS_HSCROLL);
		n->align = (w->style & ES_CENTER) ? 1 : (w->style & ES_RIGHT) ? 2 : 0;
		n->upper = (w->style & ES_UPPERCASE) ? 1 : (w->style & ES_LOWERCASE) ? 2 : 0;
		n->rich = strncasecmp(w->cls.c_str(), "RichEdit", 8) == 0;
		if (n->rich) { n->limit = 0x7fffffff; n->wrap = false; }
		w->ctl = n;
		return 1;
	}
	case WM_ERASEBKGND: return 1;
	case WM_PAINT: Paint(w, e); return 0;
	case WM_GETDLGCODE:
	{
		LRESULT c = DLGC_WANTCHARS | DLGC_HASSETSEL;
		if (e->multi && e->wantRet) c |= DLGC_WANTALLKEYS;
		else if (e->multi) c |= DLGC_WANTARROWS;
		else c |= DLGC_WANTARROWS;
		return c;
	}
	case WM_SETFOCUS: Redraw(w, e); if (!e->multi && !(w->style & ES_NOHIDESEL) && e->a == e->b && false) {} Cmd(w, EN_SETFOCUS); return 0;
	case WM_KILLFOCUS: Redraw(w, e); Cmd(w, EN_KILLFOCUS); return 0;
	case WM_ENABLE: Redraw(w, e); return 0;
	case WM_SIZE: e->dirty = true; EnsureCaret(w, e); return 0;
	case WM_SETFONT: w->font = (PetFont*)wp; e->dirty = true; if (lp) Redraw(w, e); return 0;
	case WM_GETFONT: return (LRESULT)w->font;
	case WM_SETREDRAW: e->redraw = wp != 0; if (e->redraw) { e->dirty = true; EnsureCaret(w, e); Redraw(w, e); } return 0;
	case WM_GETTEXTLENGTH: return (LRESULT)e->t.size();
	case WM_GETTEXT:
	{
		size_t n = std::min((size_t)wp, e->t.size() + 1);
		if (!lp || n == 0) return 0;
		memcpy((char*)lp, e->t.data(), n - 1);
		((char*)lp)[n - 1] = 0;
		return (LRESULT)(n - 1);
	}
	case WM_SETTEXT:
	{
		const char* s = (const char*)lp;
		e->t = s ? s : "";
		if (!e->multi) { std::string r; for (size_t i = 0; i < e->t.size(); i++) if (e->t[i] != '\r' && e->t[i] != '\n') r += e->t[i]; e->t = r; }
		if ((int)e->t.size() > e->limit) e->t.resize(e->limit);
		e->a = e->b = 0; e->dirty = true; e->sx = 0; e->top = 0; e->modified = false; e->hasUndo = false;
		w->text.clear();
		UpdateBar(w, e);
		Redraw(w, e);
		Notify(w, e, EN_UPDATE);
		if (!e->rich || (e->evMask & ENM_CHANGE)) Notify(w, e, EN_CHANGE);
		return 1;
	}
	case WM_CLEAR: if (!e->ro && e->a != e->b) Replace(w, e, e->a, e->b, "", true, true); return 0;
	case WM_COPY: DoCopy(e); return 0;
	case WM_CUT: if (!e->ro && e->a != e->b) { DoCopy(e); Replace(w, e, e->a, e->b, "", true, true); } return 0;
	case WM_PASTE: DoPaste(w, e); return 0;
	case WM_UNDO: case EM_UNDO:
		if (!e->hasUndo) return FALSE;
		{
			Edit::Snap s = e->undo;
			SaveUndo(e);
			e->t = s.t; e->a = s.a; e->b = s.b; e->dirty = true; e->lastEditEnd = -1;
			EnsureCaret(w, e); Redraw(w, e);
			Notify(w, e, EN_UPDATE); if (!e->rich || (e->evMask & ENM_CHANGE)) Notify(w, e, EN_CHANGE);
		}
		return TRUE;
	case EM_CANUNDO: return e->hasUndo;
	case EM_EMPTYUNDOBUFFER: e->hasUndo = false; return 0;
	case EM_GETSEL:
	{
		int s = std::min(e->a, e->b), t = std::max(e->a, e->b);
		if (wp) *(DWORD*)wp = (DWORD)s;
		if (lp) *(DWORD*)lp = (DWORD)t;
		return MAKELONG(s, t);
	}
	case EM_EXGETSEL: { CHARRANGE* r = (CHARRANGE*)lp; r->cpMin = std::min(e->a, e->b); r->cpMax = std::max(e->a, e->b); return 0; }
	case EM_EXSETSEL: { CHARRANGE* r = (CHARRANGE*)lp; int n = (int)e->t.size(); int x = r->cpMin, y = r->cpMax; if (y < 0 || y > n) y = n; if (x < 0) x = 0; SetSel(w, e, x, y); return y; }
	case EM_SETSEL:
	{
		int n = (int)e->t.size(), x = (int)wp, y = (int)lp;
		if (x == -1) { SetSel(w, e, e->b, e->b); return 0; }
		if (y == -1 || y > n) y = n;
		SetSel(w, e, x, y);
		return 0;
	}
	case EM_REPLACESEL: if (!e->ro) Replace(w, e, e->a, e->b, lp ? (const char*)lp : "", wp != 0, true); return 0;
	case EM_GETLINECOUNT: { Geo g; Prepare(w, e, &g); return (int)e->L.size(); }
	case EM_LINEINDEX: { Geo g; Prepare(w, e, &g); return LineIndex(e, (int)wp); }
	case EM_LINEFROMCHAR: { Geo g; Prepare(w, e, &g); int p = (int)wp; if (p < 0) p = std::min(e->a, e->b); if (p > (int)e->t.size()) p = (int)e->t.size(); return LineOf(e, p); }
	case EM_LINELENGTH:
	{
		Geo g; Prepare(w, e, &g);
		int p = (int)wp;
		if (p < 0) p = std::min(e->a, e->b);
		int ln = LineOf(e, p);
		return e->L[ln].e - e->L[ln].s;
	}
	case EM_GETLINE:
	{
		Geo g; Prepare(w, e, &g);
		int ln = (int)wp;
		if (ln < 0 || ln >= (int)e->L.size()) return 0;
		char* buf = (char*)lp;
		int cap = *(WORD*)buf, n = e->L[ln].e - e->L[ln].s;
		if (n > cap) n = cap;
		memcpy(buf, e->t.data() + e->L[ln].s, n);
		return n;
	}
	case EM_SETLIMITTEXT: e->limit = wp ? (int)wp : (e->rich ? 0x7fffffff : 30000); return 0;
	case EM_EXLIMITTEXT: e->limit = lp ? (int)lp : 0x7fffffff; return 0;
	case EM_SETREADONLY: e->ro = wp != 0; Redraw(w, e); return TRUE;
	case EM_GETMODIFY: return e->modified;
	case EM_SETMODIFY: e->modified = wp != 0; return 0;
	case EM_SETPASSWORDCHAR: e->pass = wp != 0; Redraw(w, e); return 0;
	case EM_SETTABSTOPS: if (wp >= 1 && lp) e->tabPx = (*(int*)lp) * 6 / 4; e->dirty = true; Redraw(w, e); return TRUE;
	case EM_FMTLINES: return 0;
	case EM_SETTEXTMODE: return 0;
	case EM_SETPARAFORMAT:
	{
		const PARAFORMAT* pf = (const PARAFORMAT*)lp;
		if ((pf->dwMask & PFM_TABSTOPS) && pf->cTabCount > 1) { int tw = (int)((long long)pf->rgxTabs[1] * 96 / 1440); if (tw > 0) e->tabPx = tw; e->dirty = true; Redraw(w, e); }
		return TRUE;
	}
	case EM_SETCHARFORMAT: return TRUE;
	case EM_SETBKGNDCOLOR: if (wp) e->hasBg = false; else { e->hasBg = true; e->bgColor = (COLORREF)lp; } Redraw(w, e); return 0;
	case EM_SETEVENTMASK: { DWORD o = e->evMask; e->evMask = (DWORD)lp; return o; }
	case EM_GETEVENTMASK: return e->evMask;
	case EM_SETOPTIONS: return 0;
	case EM_SCROLLCARET: EnsureCaret(w, e); Redraw(w, e); return 0;
	case EM_LINESCROLL: ScrollLines(w, e, (int)lp); return TRUE;
	case EM_GETFIRSTVISIBLELINE: return e->top;
	case EM_SCROLL:
	{
		Geo g; Prepare(w, e, &g);
		int d = wp == SB_LINEUP ? -1 : wp == SB_LINEDOWN ? 1 : wp == SB_PAGEUP ? -(g.vis - 1) : wp == SB_PAGEDOWN ? g.vis - 1 : 0;
		ScrollLines(w, e, d);
		return MAKELONG(d, 1);
	}
	case EM_GETTEXTRANGE:
	{
		TEXTRANGE* tr = (TEXTRANGE*)lp;
		int s = tr->chrg.cpMin, t = tr->chrg.cpMax, n = (int)e->t.size();
		if (t < 0 || t > n) t = n;
		if (s < 0) s = 0;
		if (s > t) s = t;
		memcpy(tr->lpstrText, e->t.data() + s, t - s);
		tr->lpstrText[t - s] = 0;
		return t - s;
	}
	case EM_STREAMIN:
	{
		EDITSTREAM* es = (EDITSTREAM*)lp;
		std::string acc;
		char buf[4096];
		for (;;)
		{
			LONG got = 0;
			DWORD r = es->pfnCallback(es->dwCookie, (LPBYTE)buf, sizeof(buf), &got);
			if (r) { es->dwError = r; break; }
			if (got <= 0) break;
			acc.append(buf, got);
		}
		if (wp & SFF_SELECTION) Replace(w, e, e->a, e->b, acc, false, true);
		else
		{
			e->t = acc;
			if ((int)e->t.size() > e->limit) e->t.resize(e->limit);
			e->a = e->b = 0; e->dirty = true; e->sx = 0; e->top = 0; e->modified = false; e->hasUndo = false;
			UpdateBar(w, e); Redraw(w, e);
			if (e->evMask & ENM_CHANGE) Notify(w, e, EN_CHANGE);
		}
		return (LRESULT)acc.size();
	}
	case EM_STREAMOUT:
	{
		EDITSTREAM* es = (EDITSTREAM*)lp;
		std::string src = (wp & SFF_SELECTION) ? SelText(e) : e->t;
		size_t pos = 0;
		while (pos < src.size())
		{
			LONG chunk = (LONG)std::min((size_t)4096, src.size() - pos), wrote = 0;
			DWORD r = es->pfnCallback(es->dwCookie, (LPBYTE)&src[pos], chunk, &wrote);
			if (r) { es->dwError = r; break; }
			if (wrote <= 0) break;
			pos += wrote;
		}
		return (LRESULT)pos;
	}
	case EM_POSFROMCHAR: { Geo g; Prepare(w, e, &g); int ln = LineOf(e, (int)wp); return MAKELONG(CaretX(w, e, (int)wp) - e->sx + 1, (ln - e->top) * g.lh); }
	case EM_CHARFROMPOS: { POINT p; p.x = (short)LOWORD(lp); p.y = (short)HIWORD(lp); int pos = PosAt(w, e, p.x, p.y); Geo g; Prepare(w, e, &g); return MAKELONG(pos, LineOf(e, pos)); }
	case WM_LBUTTONDOWN: case WM_LBUTTONDBLCLK:
	{
		SetFocus(h);
		int x = (short)LOWORD(lp), y = (short)HIWORD(lp);
		e->lastX = x; e->lastY = y;
		if (e->hasV && e->multi && In(e->vs.r, x, y))
		{
			int code;
			UpdateBar(w, e);
			SetCapture(h);
			if (e->vs.Down(x, y, &code)) { e->top = e->vs.pos; Redraw(w, e); }
			if (e->vs.part && e->vs.part != 3) SetTimer(h, PETTM_REPEAT, 400, NULL);
			Redraw(w, e);
			return 0;
		}
		int p = PosAt(w, e, x, y);
		if (m == WM_LBUTTONDBLCLK)
		{
			e->wa = WordStart(e, p); e->wb = WordEnd(e, p);
			e->a = e->wa; e->b = e->wb; e->dragWord = true;
		}
		else
		{
			e->dragWord = false;
			bool shift = (wp & MK_SHIFT) != 0;
			e->b = p; if (!shift) e->a = p;
		}
		e->selecting = true; e->wantX = -1;
		SetCapture(h);
		EnsureCaret(w, e); Redraw(w, e); SelNotify(w, e);
		return 0;
	}
	case WM_MOUSEMOVE:
	{
		int x = (short)LOWORD(lp), y = (short)HIWORD(lp);
		e->lastX = x; e->lastY = y;
		if (e->vs.part == 3) { int code; if (e->vs.Move(x, y, &code)) { e->top = e->vs.pos; Redraw(w, e); } return 0; }
		if (e->selecting)
		{
			int p = PosAt(w, e, x, y);
			if (e->dragWord)
			{
				if (p < e->wa) { e->a = e->wb; e->b = WordStart(e, p); }
				else { e->a = e->wa; e->b = WordEnd(e, p); }
			}
			else e->b = p;
			EnsureCaret(w, e); Redraw(w, e); SelNotify(w, e);
		}
		return 0;
	}
	case WM_TIMER:
		if (wp == PETTM_REPEAT && e->vs.part)
		{
			int code;
			SetTimer(h, PETTM_REPEAT, 60, NULL);
			if (e->vs.Repeat(e->lastX, e->lastY, &code)) { e->top = e->vs.pos; Redraw(w, e); }
		}
		return 0;
	case WM_LBUTTONUP:
		if (e->vs.part) { e->vs.Up(); KillTimer(h, PETTM_REPEAT); ReleaseCapture(); Redraw(w, e); return 0; }
		if (e->selecting) { e->selecting = false; ReleaseCapture(); }
		return 0;
	case WM_CAPTURECHANGED: e->selecting = false; e->vs.Up(); KillTimer(h, PETTM_REPEAT); return 0;
	case WM_MOUSEWHEEL: { int d = (short)HIWORD(wp); ScrollLines(w, e, d > 0 ? -3 : 3); return 0; }
	case WM_SETCURSOR: SetCursor(LoadCursor(NULL, IDC_IBEAM)); return TRUE;
	case WM_KEYDOWN:
	{
		bool shift = PetKeyDown(VK_SHIFT), ctrl = PetKeyDown(VK_CONTROL);
		Geo g;
		Prepare(w, e, &g);
		int n = (int)e->t.size();
		int ln = LineOf(e, e->b);
		int vk = (int)wp;
		switch (vk)
		{
		case VK_LEFT:
			if (e->a != e->b && !shift) MoveCaret(w, e, std::min(e->a, e->b), false);
			else MoveCaret(w, e, ctrl ? WordStart(e, e->b) : e->b - (e->b >= 2 && e->t[e->b - 1] == '\n' && e->t[e->b - 2] == '\r' ? 2 : 1), shift);
			e->wantX = -1; return 0;
		case VK_RIGHT:
			if (e->a != e->b && !shift) MoveCaret(w, e, std::max(e->a, e->b), false);
			else MoveCaret(w, e, ctrl ? WordEnd(e, e->b) : e->b + (e->b + 1 < n && e->t[e->b] == '\r' && e->t[e->b + 1] == '\n' ? 2 : 1), shift);
			e->wantX = -1; return 0;
		case VK_UP: case VK_DOWN: case VK_PRIOR: case VK_NEXT:
		{
			if (!e->multi) return 0;
			if (e->wantX < 0) e->wantX = CaretX(w, e, e->b);
			int d = vk == VK_UP ? -1 : vk == VK_DOWN ? 1 : vk == VK_PRIOR ? -(g.vis - 1) : g.vis - 1;
			int nl = ln + d;
			if (nl < 0) nl = 0; if (nl >= (int)e->L.size()) nl = (int)e->L.size() - 1;
			int keep = e->wantX;
			int p = PosAt(w, e, keep + 1 - e->sx, (nl - e->top) * g.lh);
			if (nl == ln && d > 0) p = n; else if (nl == ln && d < 0) p = 0;
			MoveCaret(w, e, p, shift);
			e->wantX = keep;
			return 0;
		}
		case VK_HOME: MoveCaret(w, e, ctrl ? 0 : e->L[ln].s, shift); e->wantX = -1; return 0;
		case VK_END: MoveCaret(w, e, ctrl ? n : e->L[ln].e, shift); e->wantX = -1; return 0;
		case VK_DELETE:
			if (e->ro) return 0;
			if (e->a != e->b) { if (shift) { DoCopy(e); } Replace(w, e, e->a, e->b, "", true, true); }
			else if (e->b < n) Replace(w, e, e->b, e->b + (e->t[e->b] == '\r' && e->b + 1 < n && e->t[e->b + 1] == '\n' ? 2 : 1), "", true, true);
			return 0;
		case VK_INSERT: if (ctrl) DoCopy(e); else if (shift) DoPaste(w, e); return 0;
		case 'A': if (ctrl) SetSel(w, e, 0, n); return 0;
		case 'C': if (ctrl) DoCopy(e); return 0;
		case 'X': if (ctrl && !e->ro && e->a != e->b) { DoCopy(e); Replace(w, e, e->a, e->b, "", true, true); } return 0;
		case 'V': if (ctrl) DoPaste(w, e); return 0;
		case 'Z': if (ctrl) SendMessage(h, EM_UNDO, 0, 0); return 0;
		}
		return 0;
	}
	case WM_CHAR:
	{
		unsigned c = (unsigned)wp;
		if (e->ro) { return 0; }
		if (c == 8)
		{
			if (e->a != e->b) Replace(w, e, e->a, e->b, "", true, true);
			else if (e->b > 0)
			{
				int k = (e->b >= 2 && e->t[e->b - 1] == '\n' && e->t[e->b - 2] == '\r') ? 2 : 1;
				Replace(w, e, e->b - k, e->b, "", true, true);
			}
			return 0;
		}
		if (c == 13) { if (e->multi && e->wantRet) Replace(w, e, e->a, e->b, "\r\n", true, true); return 0; }
		if (c == 9) { if (e->multi) Replace(w, e, e->a, e->b, "\t", true, true); return 0; }
		if (c < 32 || c == 127) return 0;
		char s[2] = { (char)c, 0 };
		Replace(w, e, std::min(e->a, e->b), std::max(e->a, e->b), s, true, true);
		return 0;
	}
	case WM_NCDESTROY: delete e; w->ctl = NULL; return 0;
	}
	return DefWindowProc(h, m, wp, lp);
}
}	// anonymous

void PetRegisterEdit()
{
	PetAddClass("EDIT", EditProc, CS_DBLCLKS, NULL);
	PetAddClass("RichEdit", EditProc, CS_DBLCLKS, NULL);
	PetAddClass("RICHEDIT", EditProc, CS_DBLCLKS, NULL);
	PetAddClass("RichEdit20A", EditProc, CS_DBLCLKS, NULL);
}
