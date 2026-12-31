// The simple controls of the Windows API for the editor: BUTTON, STATIC, SCROLLBAR; the drawing helpers and the scroll bar part
// shared by the controls.  See WinCtlBase.h.
#include "WinCtlBase.h"
#include <string.h>
#include <algorithm>

using namespace petctl;

namespace petctl
{

PetFont* FontOf(PetWnd* w) { return w->font ? w->font : PetDefaultFont(); }
int TextW(PetFont* f, const std::string& s) { return PetTextWidthRaw(f, s.c_str(), (int)s.size()); }
int TextH(PetFont* f) { int a, d, h, v; PetFontMetrics(f, &a, &d, &h, &v); return h; }
void DrawStr(PetDC* dc, PetFont* f, int x, int y, const std::string& s, COLORREF c)
{
	PetDC t = *dc;
	t.font = f;
	PetDrawTextRaw(&t, x, y, s.c_str(), (int)s.size(), c, false);
}
void DrawStrClip(PetDC* dc, PetFont* f, int x, int y, const std::string& s, COLORREF c, const RECT& clip)
{
	PetDC t = *dc;
	t.font = f;
	RECT k = { dc->ox + clip.left, dc->oy + clip.top, dc->ox + clip.right, dc->oy + clip.bottom };
	if (k.left > t.clip.left) t.clip.left = k.left;
	if (k.top > t.clip.top) t.clip.top = k.top;
	if (k.right < t.clip.right) t.clip.right = k.right;
	if (k.bottom < t.clip.bottom) t.clip.bottom = k.bottom;
	PetDrawTextRaw(&t, x, y, s.c_str(), (int)s.size(), c, false);
}
void Cmd(PetWnd* w, UINT code)
{
	if (w->parent) SendMessage((HWND)w->parent, WM_COMMAND, MAKEWPARAM((WORD)w->id, (WORD)code), (LPARAM)w);
}
void Rect(PetDC* dc, const RECT& r, COLORREF c) { PetFill(dc, r.left, r.top, r.right - r.left, r.bottom - r.top, c); }
void Frame1(PetDC* dc, RECT r, COLORREF c)
{
	PetFill(dc, r.left, r.top, r.right - r.left, 1, c);
	PetFill(dc, r.left, r.bottom - 1, r.right - r.left, 1, c);
	PetFill(dc, r.left, r.top, 1, r.bottom - r.top, c);
	PetFill(dc, r.right - 1, r.top, 1, r.bottom - r.top, c);
}
void Raised(PetDC* dc, RECT r)
{
	if (PetSkinOn()) { PetRoundFill(dc, r.left, r.top, r.right - r.left, r.bottom - r.top, 8, PetSkinColor(SK_HIGH)); return; }
	COLORREF hi = PetSysColor(20), li = PetSysColor(22), sh = PetSysColor(16), dk = PetSysColor(21);
	int w = r.right - r.left, h = r.bottom - r.top;
	PetFill(dc, r.left, r.top, w - 1, 1, li); PetFill(dc, r.left, r.top, 1, h - 1, li);
	PetFill(dc, r.left + 1, r.top + 1, w - 3, 1, hi); PetFill(dc, r.left + 1, r.top + 1, 1, h - 3, hi);
	PetFill(dc, r.left, r.bottom - 1, w, 1, dk); PetFill(dc, r.right - 1, r.top, 1, h, dk);
	PetFill(dc, r.left + 1, r.bottom - 2, w - 2, 1, sh); PetFill(dc, r.right - 2, r.top + 1, 1, h - 2, sh);
}
void Sunken(PetDC* dc, RECT r)
{
	if (PetSkinOn()) { PetRoundFrame(dc, r.left, r.top, r.right - r.left, r.bottom - r.top, 4, 1, PetSkinColor(SK_OUTLINE)); return; }
	COLORREF hi = PetSysColor(20), li = PetSysColor(22), sh = PetSysColor(16), dk = PetSysColor(21);
	int w = r.right - r.left, h = r.bottom - r.top;
	PetFill(dc, r.left, r.top, w - 1, 1, sh); PetFill(dc, r.left, r.top, 1, h - 1, sh);
	PetFill(dc, r.left + 1, r.top + 1, w - 3, 1, dk); PetFill(dc, r.left + 1, r.top + 1, 1, h - 3, dk);
	PetFill(dc, r.left, r.bottom - 1, w, 1, hi); PetFill(dc, r.right - 1, r.top, 1, h, hi);
	PetFill(dc, r.left + 1, r.bottom - 2, w - 2, 1, li); PetFill(dc, r.right - 2, r.top + 1, 1, h - 2, li);
}
void Dotted(PetDC* dc, RECT r)
{
	if (PetSkinOn()) { PetRoundFrame(dc, r.left, r.top, r.right - r.left, r.bottom - r.top, 3, 1, PetSkinColor(SK_PRIMARY)); return; }
	for (int x = r.left; x < r.right; x += 2) { PetFill(dc, x, r.top, 1, 1, 0); PetFill(dc, x, r.bottom - 1, 1, 1, 0); }
	for (int y = r.top; y < r.bottom; y += 2) { PetFill(dc, r.left, y, 1, 1, 0); PetFill(dc, r.right - 1, y, 1, 1, 0); }
}
void Triangle(PetDC* dc, int cx, int cy, int dir, int size, COLORREF c)
{
	if (PetSkinOn()) { PetChevron(dc, cx, cy, size * 3 + 1, dir, c); return; }
	for (int i = 0; i < size; i++)
	{
		int len = 1 + 2 * i;
		switch (dir)
		{
		case 0: PetFill(dc, cx - i, cy - size / 2 + i, len, 1, c); break;
		case 1: PetFill(dc, cx - i, cy + size / 2 - i, len, 1, c); break;
		case 2: PetFill(dc, cx - size / 2 + i, cy - i, 1, len, c); break;
		default: PetFill(dc, cx + size / 2 - i, cy - i, 1, len, c); break;
		}
	}
}
std::string StripAmp(const std::string& s, int* ul)
{
	std::string o;
	if (ul) *ul = -1;
	for (size_t i = 0; i < s.size(); i++)
	{
		if (s[i] == '&')
		{
			if (i + 1 < s.size() && s[i + 1] == '&') { o += '&'; i++; }
			else if (ul && *ul < 0) *ul = (int)o.size();
			continue;
		}
		o += s[i];
	}
	return o;
}
void Dither(PetDC* dc, const RECT& r)
{
	if (PetSkinOn()) { Rect(dc, r, PetSkinColor(SK_SURFACE)); return; }
	COLORREF a = PetSysColor(15), b = PetSysColor(20);
	COLORREF m = RGB((GetRValue(a) + GetRValue(b)) / 2, (GetGValue(a) + GetGValue(b)) / 2, (GetBValue(a) + GetBValue(b)) / 2);
	Rect(dc, r, m);
}

// ---------------------------------------------------------------------------------------------------------------------- scroll part

int ScrollPart::Top() const { int t = max - page + 1; return t < min ? min : t; }
int ScrollPart::Arrow() const { int a = 16, l = Length(); if (l < 2 * a + 4) a = l / 2; return a < 0 ? 0 : a; }
void ScrollPart::Thumb(int* from, int* len) const
{
	int a = Arrow(), track = Length() - 2 * a;
	int range = max - min + 1;
	if (range <= 0 || page <= 0 || track <= 0) { *from = a; *len = 0; return; }
	int l = (int)((long long)track * page / range);
	if (l < 8) l = 8;
	if (l > track) l = track;
	int top = Top() - min;
	int f = top > 0 ? (int)((long long)(track - l) * (pos - min) / top) : 0;
	*from = a + f; *len = l;
}
int ScrollPart::Hit(int x, int y) const
{
	if (!In(r, x, y)) return 0;
	int p = vert ? y - r.top : x - r.left, a = Arrow(), l = Length();
	if (p < a) return 1;
	if (p >= l - a) return 2;
	int f, tl;
	Thumb(&f, &tl);
	if (tl == 0) return 0;
	if (p < f) return 4;
	if (p >= f + tl) return 5;
	return 3;
}
void ScrollPart::Draw(PetDC* dc) const
{
	COLORREF face = PetSysColor(15), txt = PetSysColor(18), dis = PetSysColor(17);
	int a = Arrow();
	bool on = enabled && Needed();
	if (PetSkinOn())
	{
		// a flat track, small arrows and a thumb as a pill
		Rect(dc, r, PetSkinColor(SK_SURFACE));
		for (int k = 0; k < 2; k++)
		{
			int cx = vert ? (r.left + r.right) / 2 : (k ? r.right - a / 2 : r.left + a / 2), cy = vert ? (k ? r.bottom - a / 2 : r.top + a / 2) : (r.top + r.bottom) / 2;
			if (part == 1 + k) PetDisc(dc, cx * 2, cy * 2, 2 * (a / 2), PetSkinColor(SK_HIGHEST));
			PetChevron(dc, cx, cy, 7, vert ? k : 2 + k, on ? PetSkinColor(SK_ONVAR) : PetSkinColor(SK_OUTLINEVAR));
		}
		if (on)
		{
			int f, l;
			Thumb(&f, &l);
			RECT t = r;
			if (vert) { t.top = r.top + f; t.bottom = t.top + l; t.left += 3; t.right -= 3; } else { t.left = r.left + f; t.right = t.left + l; t.top += 3; t.bottom -= 3; }
			int rad = (vert ? t.right - t.left : t.bottom - t.top) / 2;
			PetRoundFill(dc, t.left, t.top, t.right - t.left, t.bottom - t.top, rad, part == 3 ? PetSkinColor(SK_ONVAR) : PetSkinColor(SK_OUTLINE));
		}
		return;
	}
	RECT tr = r;
	if (vert) { tr.top += a; tr.bottom -= a; } else { tr.left += a; tr.right -= a; }
	Dither(dc, tr);
	RECT b1 = r, b2 = r;
	if (vert) { b1.bottom = r.top + a; b2.top = r.bottom - a; } else { b1.right = r.left + a; b2.left = r.right - a; }
	for (int k = 0; k < 2; k++)
	{
		RECT b = k ? b2 : b1;
		Rect(dc, b, face);
		if (part == 1 + k) { Frame1(dc, b, PetSysColor(16)); }
		else Raised(dc, b);
		int off = part == 1 + k ? 1 : 0;
		Triangle(dc, (b.left + b.right) / 2 + off, (b.top + b.bottom) / 2 + off, vert ? k : 2 + k, 3, enabled ? txt : dis);
	}
	if (on)
	{
		int f, l;
		Thumb(&f, &l);
		RECT t = r;
		if (vert) { t.top = r.top + f; t.bottom = t.top + l; } else { t.left = r.left + f; t.right = t.left + l; }
		Rect(dc, t, face);
		Raised(dc, t);
	}
}
void ScrollPart::Clamp() { int t = Top(); if (pos > t) pos = t; if (pos < min) pos = min; }
int ScrollPart::PosAt(int mouse) const
{
	int f, l;
	Thumb(&f, &l);
	int a = Arrow(), track = Length() - 2 * a - l;
	if (track <= 0) return pos;
	int p = mouse - (vert ? r.top : r.left) - grab - a;
	if (p < 0) p = 0;
	if (p > track) p = track;
	int top = Top() - min;
	return min + (int)(((long long)p * top + track / 2) / track);
}
bool ScrollPart::Down(int x, int y, int* code)
{
	part = Hit(x, y);
	*code = -1;
	if (!enabled || !Needed()) { part = 0; return false; }
	int old = pos;
	switch (part)
	{
	case 1: pos--; *code = SB_LINEUP; break;
	case 2: pos++; *code = SB_LINEDOWN; break;
	case 4: pos -= page; *code = SB_PAGEUP; break;
	case 5: pos += page; *code = SB_PAGEDOWN; break;
	case 3: { int f, l; Thumb(&f, &l); grab = (vert ? y - r.top : x - r.left) - f; startPos = pos; return false; }
	}
	Clamp();
	return pos != old;
}
bool ScrollPart::Move(int x, int y, int* code)
{
	*code = -1;
	if (part != 3) return false;
	int np = PosAt(vert ? y : x);
	if (np == pos) return false;
	pos = np;
	*code = SB_THUMBTRACK;
	return true;
}
bool ScrollPart::Repeat(int x, int y, int* code)
{
	*code = -1;
	if (part == 0 || part == 3) return false;
	if (Hit(x, y) != part) return false;
	int old = pos;
	switch (part)
	{
	case 1: pos--; *code = SB_LINEUP; break;
	case 2: pos++; *code = SB_LINEDOWN; break;
	case 4: pos -= page; *code = SB_PAGEUP; break;
	case 5: pos += page; *code = SB_PAGEDOWN; break;
	}
	Clamp();
	return pos != old;
}

}	// namespace petctl

// ---------------------------------------------------------------------------------------------------------------------- BUTTON

namespace
{
enum { BT_PUSH, BT_DEFPUSH, BT_CHECK, BT_AUTOCHECK, BT_RADIO, BT_3STATE, BT_AUTO3, BT_GROUP, BT_USER, BT_AUTORADIO, BT_PUSHBOX, BT_OWNER };

struct Button : Ctl
{
	int check;				// 0, 1, 2
	bool pressed, inside, spaceDown;
	bool defPush;
	Button() : check(0), pressed(false), inside(false), spaceDown(false), defPush(false) {}
};

int BtType(PetWnd* w) { return (int)(w->style & 0xF); }

void DrawButtonText(PetDC* dc, PetWnd* w, RECT r, COLORREF col, int style, bool disabled)
{
	int ul;
	std::string t = StripAmp(w->text, &ul);
	PetFont* f = FontOf(w);
	int tw = TextW(f, t), th = TextH(f);
	int x = r.left;
	if (!(style & (BS_LEFT | BS_RIGHT)) || (style & BS_CENTER) == BS_CENTER) x = r.left + (r.right - r.left - tw) / 2;
	else if ((style & BS_CENTER) == BS_RIGHT) x = r.right - tw;
	int y = r.top + (r.bottom - r.top - th) / 2;
	if (disabled)
	{
		DrawStr(dc, f, x + 1, y + 1, t, PetSysColor(20));
		DrawStr(dc, f, x, y, t, PetSysColor(17));
	}
	else DrawStr(dc, f, x, y, t, col);
	if (ul >= 0 && ul < (int)t.size())
	{
		int ux = x + TextW(f, t.substr(0, ul)), uw = TextW(f, t.substr(ul, 1));
		PetFill(dc, ux, y + th - 1, uw, 1, disabled ? PetSysColor(17) : col);
	}
}

void PaintButton(PetWnd* w, Button* b)
{
	PAINTSTRUCT ps;
	HDC h = BeginPaint((HWND)w, &ps);
	PetDC* dc = (PetDC*)h;
	int cw, ch;
	PetClientSize(w, &cw, &ch);
	RECT rc = { 0, 0, cw, ch };
	int type = BtType(w);
	bool disabled = !w->enabled || (w->style & WS_DISABLED);
	bool focus = PetFocus == w;
	COLORREF face = PetSysColor(15), txt = PetSysColor(18);
	if (type == BT_OWNER)
	{
		DRAWITEMSTRUCT di;
		memset(&di, 0, sizeof(di));
		di.CtlType = ODT_BUTTON; di.CtlID = (UINT)w->id; di.itemAction = ODA_DRAWENTIRE;
		di.itemState = (b->pressed && b->inside ? ODS_SELECTED : 0) | (disabled ? ODS_DISABLED : 0) | (focus ? ODS_FOCUS : 0) | (b->check == 1 ? ODS_CHECKED : 0);
		di.hwndItem = (HWND)w; di.hDC = h; di.rcItem = rc;
		SendMessage((HWND)w->parent, WM_DRAWITEM, (WPARAM)w->id, (LPARAM)&di);
	}
	else if (type == BT_GROUP)
	{
		int ul;
		std::string t = StripAmp(w->text, &ul);
		PetFont* f = FontOf(w);
		int th = TextH(f);
		RECT fr = { 0, th / 2, cw, ch };
		PetFill(dc, 0, 0, cw, ch, face);
		COLORREF sh = PetSysColor(16), hi = PetSysColor(20);
		if (PetSkinOn())
		{
			PetRoundFrame(dc, 0, fr.top, cw, ch - fr.top, 8, 1, PetSkinColor(SK_OUTLINEVAR));
			if (!t.empty())
			{
				int tw = TextW(f, t);
				PetFill(dc, 8, 0, tw + 6, th, face);
				DrawStr(dc, f, 11, 0, t, disabled ? PetSkinColor(SK_OUTLINE) : PetSkinColor(SK_ONVAR));
			}
		}
		else
		{
		PetFill(dc, fr.left, fr.top, cw - 1, 1, sh); PetFill(dc, fr.left, fr.top, 1, ch - fr.top - 1, sh);
		PetFill(dc, fr.left, ch - 2, cw - 1, 1, sh); PetFill(dc, cw - 2, fr.top, 1, ch - fr.top - 1, sh);
		PetFill(dc, fr.left + 1, fr.top + 1, cw - 3, 1, hi); PetFill(dc, fr.left + 1, fr.top + 1, 1, ch - fr.top - 3, hi);
		PetFill(dc, fr.left, ch - 1, cw, 1, hi); PetFill(dc, cw - 1, fr.top, 1, ch - fr.top, hi);
		if (!t.empty())
		{
			int tw = TextW(f, t);
			PetFill(dc, 6, 0, tw + 4, th, face);
			DrawStr(dc, f, 8, 0, t, disabled ? PetSysColor(17) : txt);
		}
		}
	}
	else if (type == BT_CHECK || type == BT_AUTOCHECK || type == BT_3STATE || type == BT_AUTO3 || type == BT_RADIO || type == BT_AUTORADIO)
	{
		bool radio = type == BT_RADIO || type == BT_AUTORADIO;
		PetFill(dc, 0, 0, cw, ch, face);
		int bx = 0, by = (ch - 13) / 2;
		bool like = (w->style & BS_PUSHLIKE) != 0;
		if (like)
		{
			bool down = (b->pressed && b->inside) || b->check == 1;
			Rect(dc, rc, down && !(b->pressed && b->inside) ? PetSysColor(20) : face);
			if (down) Sunken(dc, rc); else Raised(dc, rc);
			RECT tr = rc;
			if (down) { tr.left++; tr.top++; }
			DrawButtonText(dc, w, tr, txt, (int)w->style, disabled);
		}
		else
		{
			bool right = (w->style & BS_LEFTTEXT) != 0;
			if (right) bx = cw - 13;
			RECT box = { bx, by, bx + 13, by + 13 };
			COLORREF bg = (disabled || (b->pressed && b->inside)) ? face : PetSysColor(5);
			if (radio && PetSkinOn())
			{
				int cx2 = (box.left + box.right) + 0, cy2 = (box.top + box.bottom) + 0;
				COLORREF edge = disabled ? PetSkinColor(SK_OUTLINEVAR) : (b->check ? PetSkinColor(SK_PRIMARY) : PetSkinColor(SK_OUTLINE));
				PetRing(dc, cx2, cy2, 14, 2, edge);
				if (b->check) PetDisc(dc, cx2, cy2, 7, disabled ? PetSkinColor(SK_OUTLINEVAR) : PetSkinColor(SK_PRIMARY));
			}
			else if (radio)
			{
				// a round button
				for (int y = 0; y < 13; y++)
				{
					static const int half[13] = { 2, 3, 4, 5, 5, 6, 6, 6, 5, 5, 4, 3, 2 };
					int hw = half[y];
					PetFill(dc, box.left + 6 - hw, box.top + y, 2 * hw + 1, 1, bg);
				}
				static const int edge[13][2] = { {4,8},{3,3},{9,9},{2,2},{10,10},{1,1},{11,11},{1,1},{11,11},{2,2},{10,10},{3,3},{9,9} };
				(void)edge;
				COLORREF sh = PetSysColor(16), dk = PetSysColor(21), hi = PetSysColor(20), li = PetSysColor(22);
				for (int y = 0; y < 13; y++)
				{
					static const int half[13] = { 2, 3, 4, 5, 5, 6, 6, 6, 5, 5, 4, 3, 2 };
					int hw = half[y];
					int lx = box.left + 6 - hw - 1, rx = box.left + 6 + hw + 1;
					bool up = y < 7;
					PetFill(dc, lx, box.top + y, 1, 1, up ? sh : hi);
					PetFill(dc, rx, box.top + y, 1, 1, up ? (y < 4 ? sh : hi) : hi);
					(void)dk; (void)li;
				}
				PetFill(dc, box.left + 4, box.top - 1, 5, 1, PetSysColor(16));
				PetFill(dc, box.left + 4, box.top + 13, 5, 1, PetSysColor(20));
				if (b->check)
				{
					COLORREF dot = disabled ? PetSysColor(17) : txt;
					PetFill(dc, box.left + 5, box.top + 4, 3, 5, dot);
					PetFill(dc, box.left + 4, box.top + 5, 5, 3, dot);
				}
			}
			else if (PetSkinOn())
			{
				if (b->check)
				{
					COLORREF fill = disabled ? PetSkinColor(SK_OUTLINEVAR) : PetSkinColor(SK_PRIMARY);
					PetRoundFill(dc, box.left, box.top, 14, 14, 3, fill);
					PetTick(dc, box.left, box.top, 14, disabled ? PetSkinColor(SK_SURFACE) : PetSkinColor(SK_ONPRIMARY));
				}
				else PetRoundFrame(dc, box.left, box.top, 14, 14, 3, 2, disabled ? PetSkinColor(SK_OUTLINEVAR) : PetSkinColor(SK_OUTLINE));
			}
			else
			{
				Rect(dc, box, bg);
				Sunken(dc, box);
				if (b->check)
				{
					COLORREF cc = (disabled || b->check == 2) ? PetSysColor(17) : txt;
					int cx = box.left + 3, cy = box.top + 5;
					for (int i = 0; i < 3; i++) { PetFill(dc, cx + i, cy + i, 1, 3, cc); }
					for (int i = 0; i < 4; i++) { PetFill(dc, cx + 3 + i, cy + 2 - i, 1, 3, cc); }
				}
			}
			int ul;
			std::string t = StripAmp(w->text, &ul);
			PetFont* f = FontOf(w);
			int tx = right ? 0 : 19, th = TextH(f);
			int ty = (ch - th) / 2;
			if (disabled) { if (!PetSkinOn()) DrawStr(dc, f, tx + 1, ty + 1, t, PetSysColor(20)); DrawStr(dc, f, tx, ty, t, PetSysColor(17)); }
			else DrawStr(dc, f, tx, ty, t, txt);
			if (ul >= 0 && ul < (int)t.size()) PetFill(dc, tx + TextW(f, t.substr(0, ul)), ty + th - 1, TextW(f, t.substr(ul, 1)), 1, disabled ? PetSysColor(17) : txt);
			if (focus) { RECT fr = { tx - 2, ty - 1, tx + TextW(f, t) + 2, ty + th + 1 }; if (fr.left < 0) fr.left = 0; if (fr.right > cw) fr.right = cw; Dotted(dc, fr); }
		}
		if (like && focus) { RECT fr = { 4, 4, cw - 4, ch - 4 }; Dotted(dc, fr); }
	}
	else
	{
		// a push button
		bool down = b->pressed && b->inside;
		bool def = type == BT_DEFPUSH || b->defPush;
		RECT r = rc;
		Rect(dc, rc, face);
		if (PetSkinOn())
		{
			// a pill: filled with the primary color when it is the default button, tonal otherwise
			int rad = ch / 2 < 14 ? ch / 2 : 14;
			COLORREF fill = def ? PetSkinColor(SK_PRIMARY) : PetSkinColor(down ? SK_HIGHEST : SK_HIGH);
			COLORREF ink = def ? PetSkinColor(SK_ONPRIMARY) : PetSkinColor(SK_ON);
			if (disabled) { PetRoundFill(dc, 0, 0, cw, ch, rad, PetSkinColor(SK_ON), 30); ink = PetSkinColor(SK_OUTLINE); }
			else
			{
				PetRoundFill(dc, 0, 0, cw, ch, rad, fill);
				if (down) PetRoundFill(dc, 0, 0, cw, ch, rad, PetSkinColor(SK_ON), 40);
			}
			DrawButtonText(dc, w, rc, ink, (int)w->style, disabled);
			if (focus && !disabled) PetRoundFrame(dc, 0, 0, cw, ch, rad, 1, PetSkinColor(SK_PRIMARY));
			EndPaint((HWND)w, &ps);
			return;
		}
		if (def)
		{
			Frame1(dc, r, PetSysColor(21));
			r.left++; r.top++; r.right--; r.bottom--;
		}
		if (down) { Frame1(dc, r, PetSysColor(16)); }
		else Raised(dc, r);
		RECT tr = { r.left + 2, r.top + 2, r.right - 2, r.bottom - 2 };
		if (down) { tr.left++; tr.top++; tr.right++; tr.bottom++; }
		DrawButtonText(dc, w, tr, txt, (int)w->style, disabled);
		if (focus && !disabled)
		{
			RECT fr = { r.left + 4, r.top + 4, r.right - 4, r.bottom - 4 };
			if (down) { fr.left++; fr.top++; fr.right++; fr.bottom++; }
			Dotted(dc, fr);
		}
	}
	EndPaint((HWND)w, &ps);
}

void RadioGroupClear(PetWnd* w)
{
	// the radio buttons of the group (from this one back to the WS_GROUP and forward to the next WS_GROUP)
	PetWnd* p = w->parent;
	if (!p) return;
	size_t me = 0;
	for (size_t i = 0; i < p->kids.size(); i++) if (p->kids[i] == w) me = i;
	size_t from = me;
	while (from > 0 && !(p->kids[from]->style & WS_GROUP)) from--;
	size_t to = me + 1;
	while (to < p->kids.size() && !(p->kids[to]->style & WS_GROUP)) to++;
	for (size_t i = from; i < to; i++)
	{
		PetWnd* k = p->kids[i];
		if (k == w || k->cls.size() == 0 || strcasecmp(k->cls.c_str(), "BUTTON") != 0) continue;
		int t = BtType(k);
		if ((t == BT_RADIO || t == BT_AUTORADIO) && k->ctl && ((Button*)k->ctl)->check) { ((Button*)k->ctl)->check = 0; PetInvalidate(k, NULL, true); }
	}
}

void Click(PetWnd* w, Button* b)
{
	int t = BtType(w);
	if (t == BT_AUTOCHECK) b->check = b->check ? 0 : 1;
	else if (t == BT_AUTO3) b->check = (b->check + 1) % 3;
	else if (t == BT_AUTORADIO) { RadioGroupClear(w); b->check = 1; }
	PetInvalidate(w, NULL, true);
	Cmd(w, BN_CLICKED);
}

LRESULT CALLBACK ButtonProc(HWND h, UINT m, WPARAM wp, LPARAM lp)
{
	PetWnd* w = W(h);
	Button* b = State<Button>(w);
	if (!b && m != WM_NCCREATE) return DefWindowProc(h, m, wp, lp);
	switch (m)
	{
	case WM_NCCREATE: w->ctl = new Button(); return 1;
	case WM_PAINT: PaintButton(w, b); return 0;
	case WM_ERASEBKGND: return 1;
	case WM_GETDLGCODE:
	{
		int t = BtType(w);
		if (t == BT_DEFPUSH || b->defPush) return DLGC_BUTTON | DLGC_DEFPUSHBUTTON;
		if (t == BT_RADIO || t == BT_AUTORADIO) return DLGC_BUTTON | DLGC_RADIOBUTTON;
		if (t == BT_PUSH) return DLGC_BUTTON | DLGC_UNDEFPUSHBUTTON;
		return DLGC_BUTTON;
	}
	case WM_SETTEXT: DefWindowProc(h, m, wp, lp); PetInvalidate(w, NULL, true); return 1;
	case WM_ENABLE: PetInvalidate(w, NULL, true); return 0;
	case WM_SETFOCUS: case WM_KILLFOCUS: PetInvalidate(w, NULL, true); return 0;
	case WM_LBUTTONDBLCLK: case WM_LBUTTONDOWN:
		if (!w->enabled) return 0;
		SetFocus(h);
		SetCapture(h);
		b->pressed = true; b->inside = true;
		PetInvalidate(w, NULL, true);
		return 0;
	case WM_MOUSEMOVE:
		if (b->pressed)
		{
			int cw, ch;
			PetClientSize(w, &cw, &ch);
			int x = (short)LOWORD(lp), y = (short)HIWORD(lp);
			bool in = x >= 0 && y >= 0 && x < cw && y < ch;
			if (in != b->inside) { b->inside = in; PetInvalidate(w, NULL, true); }
		}
		return 0;
	case WM_LBUTTONUP:
		if (b->pressed)
		{
			bool fire = b->inside;
			b->pressed = false;
			ReleaseCapture();
			PetInvalidate(w, NULL, true);
			if (fire) Click(w, b);
		}
		return 0;
	case WM_CAPTURECHANGED: if (b->pressed) { b->pressed = false; PetInvalidate(w, NULL, true); } return 0;
	case WM_KEYDOWN:
		if (wp == VK_SPACE && !b->spaceDown) { b->spaceDown = true; b->pressed = true; b->inside = true; PetInvalidate(w, NULL, true); }
		return 0;
	case WM_KEYUP:
		if (wp == VK_SPACE && b->spaceDown) { b->spaceDown = false; b->pressed = false; PetInvalidate(w, NULL, true); Click(w, b); }
		return 0;
	case BM_GETCHECK: return b->check;
	case BM_SETCHECK:
		if (BtType(w) == BT_AUTORADIO && wp) RadioGroupClear(w);
		b->check = (int)wp; PetInvalidate(w, NULL, true); return 0;
	case BM_GETSTATE: return (b->check ? 3 : 0) | (b->pressed ? 4 : 0) | (PetFocus == w ? 8 : 0);
	case BM_SETSTATE: b->pressed = wp != 0; b->inside = true; PetInvalidate(w, NULL, true); return 0;
	case BM_SETSTYLE: w->style = (w->style & ~0xFu) | ((DWORD)wp & 0xF); b->defPush = BtType(w) == BT_DEFPUSH; if (lp) PetInvalidate(w, NULL, true); return 0;
	case BM_CLICK: if (w->enabled) Click(w, b); return 0;
	case WM_NCHITTEST: return BtType(w) == BT_GROUP ? HTTRANSPARENT : HTCLIENT;
	case WM_NCDESTROY: delete b; w->ctl = NULL; return 0;
	}
	return DefWindowProc(h, m, wp, lp);
}

// ---------------------------------------------------------------------------------------------------------------------- STATIC

struct Static : Ctl { PetBitmap* image; bool own; Static() : image(NULL), own(false) {} };

LRESULT CALLBACK StaticProc(HWND h, UINT m, WPARAM wp, LPARAM lp)
{
	PetWnd* w = W(h);
	Static* s = State<Static>(w);
	if (!s && m != WM_NCCREATE) return DefWindowProc(h, m, wp, lp);
	switch (m)
	{
	case WM_NCCREATE: w->ctl = new Static(); return 1;
	case WM_ERASEBKGND: return 1;
	case WM_SETTEXT: DefWindowProc(h, m, wp, lp); PetInvalidate(w, NULL, true); if (w->parent) PetInvalidate(w->parent, NULL, true); return 1;
	case WM_ENABLE: PetInvalidate(w, NULL, true); return 0;
	case STM_SETIMAGE:
	{
		PetBitmap* old = s->image;
		if (wp == IMAGE_BITMAP) s->image = (PetBitmap*)lp;
		else if (wp == IMAGE_ICON || wp == IMAGE_CURSOR) s->image = lp ? ((PetCursor*)lp)->image : NULL;
		PetInvalidate(w, NULL, true);
		return (LRESULT)old;
	}
	case STM_SETICON: { PetBitmap* old = s->image; s->image = lp ? ((PetCursor*)wp)->image : NULL; if (wp) s->image = ((PetCursor*)wp)->image; PetInvalidate(w, NULL, true); return (LRESULT)old; }
	case STM_GETIMAGE: case STM_GETICON: return (LRESULT)s->image;
	case WM_NCHITTEST: return (w->style & SS_NOTIFY) ? HTCLIENT : HTTRANSPARENT;
	case WM_LBUTTONDOWN: case WM_LBUTTONDBLCLK:
		if (w->style & SS_NOTIFY) Cmd(w, m == WM_LBUTTONDOWN ? STN_CLICKED : STN_DBLCLK);
		return 0;
	case WM_PAINT:
	{
		PAINTSTRUCT ps;
		HDC hdc = BeginPaint(h, &ps);
		PetDC* dc = (PetDC*)hdc;
		int cw, ch;
		PetClientSize(w, &cw, &ch);
		RECT rc = { 0, 0, cw, ch };
		int t = (int)(w->style & SS_TYPEMASK);
		bool dis = !w->enabled;
		switch (t)
		{
		case SS_BLACKRECT: Rect(dc, rc, PetSysColor(8)); break;
		case SS_GRAYRECT: Rect(dc, rc, PetSysColor(1)); break;
		case SS_WHITERECT: Rect(dc, rc, PetSysColor(9)); break;
		case SS_BLACKFRAME: Frame1(dc, rc, PetSysColor(6)); break;
		case SS_GRAYFRAME: Frame1(dc, rc, PetSysColor(1)); break;
		case SS_WHITEFRAME: Frame1(dc, rc, PetSysColor(9)); break;
		case SS_ETCHEDHORZ: PetFill(dc, 0, ch / 2 - 1, cw, 1, PetSysColor(16)); PetFill(dc, 0, ch / 2, cw, 1, PetSysColor(20)); break;
		case SS_ETCHEDVERT: PetFill(dc, cw / 2 - 1, 0, 1, ch, PetSysColor(16)); PetFill(dc, cw / 2, 0, 1, ch, PetSysColor(20)); break;
		case SS_ETCHEDFRAME:
			Frame1(dc, rc, PetSysColor(16));
			{ RECT r2 = { 1, 1, cw, ch }; Frame1(dc, r2, PetSysColor(20)); }
			break;
		case SS_BITMAP: case SS_ICON:
			if (s->image) PetBlend(PetDCTarget(dc), dc->ox, dc->oy, s->image, 0, 0, s->image->w, s->image->h, dc->clip, true);
			break;
		case SS_OWNERDRAW:
		{
			DRAWITEMSTRUCT di;
			memset(&di, 0, sizeof(di));
			di.CtlType = ODT_STATIC; di.CtlID = (UINT)w->id; di.itemAction = ODA_DRAWENTIRE; di.hwndItem = h; di.hDC = hdc; di.rcItem = rc;
			SendMessage((HWND)w->parent, WM_DRAWITEM, (WPARAM)w->id, (LPARAM)&di);
			break;
		}
		default:
		{
			// the background and the text
			HBRUSH bg = NULL;
			COLORREF fg = dis ? PetSysColor(17) : PetSysColor(18), back = PetSysColor(15);
			if (w->parent)
			{
				HDC hd = hdc;
				LRESULT r = SendMessage((HWND)w->parent, WM_CTLCOLORSTATIC, (WPARAM)hd, (LPARAM)h);
				if (r) bg = (HBRUSH)r;
				if (bg) back = ((PetBrush*)bg)->color;
				if (dc->bkMode == 2 /*OPAQUE*/ && dc->bkColor != 0xffffff) back = dc->bkColor;
				if (dc->textColor != 0 && r) fg = dc->textColor;
			}
			Rect(dc, rc, back);
			PetFont* f = FontOf(w);
			std::string txt = (w->style & SS_NOPREFIX) ? w->text : StripAmp(w->text, NULL);
			int th = TextH(f);
			// the wrapping of the lines to the width
			std::vector<std::string> lines;
			bool wrap = t != SS_LEFTNOWORDWRAP && t != SS_SIMPLE;
			std::string cur;
			for (size_t i = 0; i <= txt.size(); i++)
			{
				if (i == txt.size() || txt[i] == '\n' || txt[i] == '\r')
				{
					lines.push_back(cur); cur.clear();
					if (i < txt.size() && txt[i] == '\r' && i + 1 < txt.size() && txt[i + 1] == '\n') i++;
					continue;
				}
				if (wrap && TextW(f, cur + txt[i]) > cw && !cur.empty() && txt[i] != ' ')
				{
					size_t sp = cur.rfind(' ');
					if (sp != std::string::npos) { std::string rest = cur.substr(sp + 1); cur = cur.substr(0, sp); lines.push_back(cur); cur = rest; }
					else { lines.push_back(cur); cur.clear(); }
				}
				cur += txt[i];
			}
			int y = 0;
			if ((w->style & SS_CENTERIMAGE) && lines.size() == 1) y = (ch - th) / 2;
			for (size_t i = 0; i < lines.size(); i++)
			{
				int x = 0, lw = TextW(f, lines[i]);
				if (t == SS_CENTER) x = (cw - lw) / 2; else if (t == SS_RIGHT) x = cw - lw;
				if (dis) DrawStr(dc, f, x + 1, y + 1, lines[i], PetSysColor(20));
				DrawStr(dc, f, x, y, lines[i], fg);
				y += th;
			}
		}
		}
		EndPaint(h, &ps);
		return 0;
	}
	case WM_NCDESTROY: delete s; w->ctl = NULL; return 0;
	}
	return DefWindowProc(h, m, wp, lp);
}

// ---------------------------------------------------------------------------------------------------------------------- SCROLLBAR

struct ScrollCtl : Ctl
{
	ScrollPart sp;
	int lastX, lastY;
	ScrollCtl() : lastX(0), lastY(0) {}
};

void SendScroll(PetWnd* w, ScrollCtl* c, int code)
{
	if (code < 0 || !w->parent) return;
	SendMessage((HWND)w->parent, c->sp.vert ? WM_VSCROLL : WM_HSCROLL, MAKEWPARAM((WORD)code, (WORD)(c->sp.pos & 0xFFFF)), (LPARAM)w);
}

LRESULT CALLBACK ScrollProc(HWND h, UINT m, WPARAM wp, LPARAM lp)
{
	PetWnd* w = W(h);
	ScrollCtl* c = State<ScrollCtl>(w);
	if (!c && m != WM_NCCREATE) return DefWindowProc(h, m, wp, lp);
	int cw = 0, ch = 0;
	if (c) { PetClientSize(w, &cw, &ch); c->sp.r.left = 0; c->sp.r.top = 0; c->sp.r.right = cw; c->sp.r.bottom = ch; c->sp.enabled = w->enabled; }
	switch (m)
	{
	case WM_NCCREATE: { ScrollCtl* n = new ScrollCtl(); n->sp.vert = (w->style & SBS_VERT) != 0; n->sp.max = 100; w->ctl = n; return 1; }
	case WM_ERASEBKGND: return 1;
	case WM_ENABLE: PetInvalidate(w, NULL, true); return 0;
	case WM_PAINT:
	{
		PAINTSTRUCT ps;
		HDC hdc = BeginPaint(h, &ps);
		c->sp.Draw((PetDC*)hdc);
		EndPaint(h, &ps);
		return 0;
	}
	case WM_LBUTTONDOWN: case WM_LBUTTONDBLCLK:
	{
		if (!w->enabled) return 0;
		int x = (short)LOWORD(lp), y = (short)HIWORD(lp), code;
		c->lastX = x; c->lastY = y;
		SetCapture(h);
		bool ch2 = c->sp.Down(x, y, &code);
		if (ch2) { SendScroll(w, c, code); }
		if (c->sp.part == 1 || c->sp.part == 2 || c->sp.part == 4 || c->sp.part == 5) SetTimer(h, PETTM_REPEAT, 400, NULL);
		PetInvalidate(w, NULL, false);
		return 0;
	}
	case WM_MOUSEMOVE:
	{
		int x = (short)LOWORD(lp), y = (short)HIWORD(lp), code;
		c->lastX = x; c->lastY = y;
		if (c->sp.part == 3 && c->sp.Move(x, y, &code)) { SendScroll(w, c, code); PetInvalidate(w, NULL, false); }
		return 0;
	}
	case WM_TIMER:
		if (wp == PETTM_REPEAT)
		{
			int code;
			SetTimer(h, PETTM_REPEAT, 60, NULL);
			if (c->sp.Repeat(c->lastX, c->lastY, &code)) { SendScroll(w, c, code); PetInvalidate(w, NULL, false); }
		}
		return 0;
	case WM_LBUTTONUP:
		if (c->sp.part)
		{
			bool thumb = c->sp.part == 3;
			c->sp.Up();
			KillTimer(h, PETTM_REPEAT);
			ReleaseCapture();
			if (thumb) SendScroll(w, c, SB_THUMBPOSITION);
			SendScroll(w, c, SB_ENDSCROLL);
			PetInvalidate(w, NULL, false);
		}
		return 0;
	case WM_CAPTURECHANGED: c->sp.Up(); KillTimer(h, PETTM_REPEAT); return 0;
	case SBM_SETPOS: { int old = c->sp.pos; c->sp.pos = (int)wp; c->sp.Clamp(); if (lp) PetInvalidate(w, NULL, false); return old; }
	case SBM_GETPOS: return c->sp.pos;
	case SBM_SETRANGE: case SBM_SETRANGEREDRAW: c->sp.min = (int)wp; c->sp.max = (int)lp; c->sp.page = 0; c->sp.Clamp(); if (m == SBM_SETRANGEREDRAW) PetInvalidate(w, NULL, false); return 0;
	case SBM_GETRANGE: if (wp) *(int*)wp = c->sp.min; if (lp) *(int*)lp = c->sp.max; return 0;
	case SBM_SETSCROLLINFO:
	{
		const SCROLLINFO* si = (const SCROLLINFO*)lp;
		if (si->fMask & SIF_RANGE) { c->sp.min = si->nMin; c->sp.max = si->nMax; }
		if (si->fMask & SIF_PAGE) c->sp.page = (int)si->nPage;
		if (si->fMask & SIF_POS) c->sp.pos = si->nPos;
		c->sp.Clamp();
		if (wp) PetInvalidate(w, NULL, false);
		return c->sp.pos;
	}
	case SBM_GETSCROLLINFO:
	{
		SCROLLINFO* si = (SCROLLINFO*)lp;
		if (si->fMask & SIF_RANGE) { si->nMin = c->sp.min; si->nMax = c->sp.max; }
		if (si->fMask & SIF_PAGE) si->nPage = c->sp.page;
		if (si->fMask & SIF_POS) si->nPos = c->sp.pos;
		if (si->fMask & SIF_TRACKPOS) si->nTrackPos = c->sp.pos;
		return TRUE;
	}
	case WM_NCDESTROY: delete c; w->ctl = NULL; return 0;
	}
	return DefWindowProc(h, m, wp, lp);
}
}	// anonymous

// the standard scroll bar functions of the Windows API (only the scroll bars of the controls exist)
static PetWnd* BarWnd(HWND h, int bar) { return (bar == SB_CTL && PetWndValid(W(h))) ? W(h) : NULL; }
int SetScrollInfo(HWND h, int bar, const SCROLLINFO* si, BOOL redraw) { PetWnd* w = BarWnd(h, bar); return w ? (int)SendMessage(h, SBM_SETSCROLLINFO, redraw, (LPARAM)si) : 0; }
BOOL GetScrollInfo(HWND h, int bar, LPSCROLLINFO si) { PetWnd* w = BarWnd(h, bar); return w ? (BOOL)SendMessage(h, SBM_GETSCROLLINFO, 0, (LPARAM)si) : FALSE; }
int GetScrollPos(HWND h, int bar) { PetWnd* w = BarWnd(h, bar); return w ? (int)SendMessage(h, SBM_GETPOS, 0, 0) : 0; }
int SetScrollPos(HWND h, int bar, int pos, BOOL redraw) { PetWnd* w = BarWnd(h, bar); return w ? (int)SendMessage(h, SBM_SETPOS, pos, redraw) : 0; }
BOOL SetScrollRange(HWND h, int bar, int lo, int hi, BOOL redraw) { PetWnd* w = BarWnd(h, bar); if (!w) return FALSE; SendMessage(h, redraw ? SBM_SETRANGEREDRAW : SBM_SETRANGE, lo, hi); return TRUE; }
BOOL GetScrollRange(HWND h, int bar, LPINT lo, LPINT hi) { PetWnd* w = BarWnd(h, bar); if (!w) return FALSE; SendMessage(h, SBM_GETRANGE, (WPARAM)lo, (LPARAM)hi); return TRUE; }

// ---------------------------------------------------------------------------------------------------------------------- registration

bool PetRegisterBuiltinClasses()
{
	extern void PetRegisterEdit(); extern void PetRegisterLists(); extern void PetRegisterViews(); extern void PetRegisterBars();
	PetAddClass("BUTTON", ButtonProc, CS_DBLCLKS, NULL);
	PetAddClass("STATIC", StaticProc, CS_DBLCLKS, NULL);
	PetAddClass("SCROLLBAR", ScrollProc, CS_DBLCLKS, NULL);
	PetRegisterEdit();
	PetRegisterLists();
	PetRegisterViews();
	PetRegisterBars();
	return true;
}

void PetCtlDestroy(PetWnd* w)
{
	if (w->ctl) { PetCallProc(w, WM_NCDESTROY, 0, 0); }
}
