// The controls of the programs: drawn and handled here, on top of the graphics of the runtime.
//
// The state of a control is in its WINITEM (text, colors, check, table data ...) and in a Ctl structure behind item->Wnd (lines
// of a list, the cursor of an edit box, the widths of table columns ...).  The look is the classic Windows one, the colors
// are the ones of the program (item->FontCol, FontBack).
#include "Main.h"
void PlatFontMaterial(bool on);		// PlatFont.cpp: Roboto for the sans serif face in the Material skin
#include "Font.h"
#include <string>
#include <vector>
#include <string.h>
#include <math.h>
#include <stdlib.h>
#include <stdio.h>
#include <stdarg.h>

extern void* MainFrame;			// the main window (not a control)

namespace
{
	struct Ctl
	{
		int					Style;				// WG_* flags the program created the control with
		int					ExStyle;
		bool				Window;				// a window, not a control
		std::string			Text;				// content of an edit box
		bool				HasText;
		std::vector<std::string> Lines;			// lines of a list, combo box and tabs
		int					Sel;				// selected line, tab
		int					Top;				// first visible line (list, table, memo)
		int					Left;				// horizontal scroll (edit)
		int					From, To;			// cursor and the end of selection in the text (From = the anchor)
		bool				ReadOnly;
		bool				Enabled;
		int					Pos;				// 0..100 of a trackbar, progress
		bool				Open;				// the list of a combo box is open
		bool				Pressed;			// the button is pressed by the mouse
		int					Drag;				// what the mouse drags: 0 nothing, 1 thumb, 2 text selection, 3 arrow/track repeat
		int					DragOff;
		bool				NoScroll, NoHead;	// table
		std::vector<int>	ColW;
		std::vector<std::string> ColTitle;
		std::vector<int>	ColAlign;
		int					Hover;
		bool				Redraw;
		DWORD				ColText, ColBack;	// own colors (WG_COLOR_*) when HasColors
		bool				HasColors;
		__int64				PressNs, ReleaseNs;	// the touch effect (a ripple that grows from the point of the press): the times of the press and the release
		int					PressX, PressY;		// the point of the press in the control
	};

	Ctl* C(WINITEM* item) { return (item->Wnd == MainFrame) ? NULL : (Ctl*)item->Wnd; }
	int IndexOf(WINITEM* item) { return (int)(item - Win.Data()); }

	int FocusId = -1;

	// the mark of the focus of a button, a switch or a radio: on a touch screen the finger does not need it (it only draws the eye to the last control that
	// was touched), so it appears there only when a key is pressed (a keyboard, a pad); on a computer it is always there
#ifdef __ANDROID__
	bool FocusRing = false;
#else
	bool FocusRing = true;
#endif

	// ---------------------------------------------------------------------------------------------------------------
	// drawing primitives (the canvas is the display of the program)

	DWORD*	CV = NULL;
	int		CW = 0, CH = 0;
	int		ClipL = 0, ClipT = 0, ClipR = 0, ClipB = 0;

	DWORD Rgb(int bgr) { return ((bgr & 0xff) << 16) | (bgr & 0xff00) | ((bgr >> 16) & 0xff); }

	void SetClip(int l, int t, int r, int b)
	{
		ClipL = l < 0 ? 0 : l;
		ClipT = t < 0 ? 0 : t;
		ClipR = r > CW ? CW : r;
		ClipB = b > CH ? CH : b;
	}

	void Fill(int x, int y, int w, int h, DWORD c)
	{
		int x0 = x < ClipL ? ClipL : x, x1 = x + w > ClipR ? ClipR : x + w;
		int y0 = y < ClipT ? ClipT : y, y1 = y + h > ClipB ? ClipB : y + h;
		for (int j = y0; j < y1; j++)
			for (int i = x0; i < x1; i++) CV[(size_t)j * CW + i] = c;
	}

	void Pix(int x, int y, DWORD c)
	{
		if (x >= ClipL && x < ClipR && y >= ClipT && y < ClipB) CV[(size_t)y * CW + x] = c;
	}

	void HLine(int x, int y, int w, DWORD c) { Fill(x, y, w, 1, c); }
	void VLine(int x, int y, int h, DWORD c) { Fill(x, y, 1, h, c); }

	void Rect(int x, int y, int w, int h, DWORD c)
	{
		HLine(x, y, w, c); HLine(x, y + h - 1, w, c); VLine(x, y, h, c); VLine(x + w - 1, y, h, c);
	}

	const DWORD C_FACE = 0xD4D0C8, C_LIGHT = 0xFFFFFF, C_SHADOW = 0x808080, C_DARK = 0x404040;

	void Raised(int x, int y, int w, int h)
	{
		HLine(x, y, w - 1, C_FACE); VLine(x, y, h - 1, C_FACE);
		HLine(x, y, w - 1, C_LIGHT); VLine(x, y, h - 1, C_LIGHT);
		HLine(x + 1, y + 1, w - 3, C_FACE); VLine(x + 1, y + 1, h - 3, C_FACE);
		HLine(x, y + h - 1, w, C_DARK); VLine(x + w - 1, y, h, C_DARK);
		HLine(x + 1, y + h - 2, w - 2, C_SHADOW); VLine(x + w - 2, y + 1, h - 2, C_SHADOW);
	}

	void Sunken(int x, int y, int w, int h)
	{
		HLine(x, y, w, C_SHADOW); VLine(x, y, h, C_SHADOW);
		HLine(x, y + h - 1, w, C_LIGHT); VLine(x + w - 1, y, h, C_LIGHT);
		HLine(x + 1, y + 1, w - 2, C_DARK); VLine(x + 1, y + 1, h - 2, C_DARK);
		HLine(x + 1, y + h - 2, w - 2, C_FACE); VLine(x + w - 2, y + 1, h - 2, C_FACE);
	}

	void Etched(int x, int y, int w, int h)
	{
		Rect(x, y, w, h, C_SHADOW);
		Rect(x + 1, y + 1, w, h, C_LIGHT);
	}

	void Dotted(int x, int y, int w, int h, DWORD c)
	{
		for (int i = 0; i < w; i += 2) { Pix(x + i, y, c); Pix(x + i, y + h - 1, c); }
		for (int j = 0; j < h; j += 2) { Pix(x, y + j, c); Pix(x + w - 1, y + j, c); }
	}

#include "WidgetSkin.inc"

	// ---------------------------------------------------------------------------------------------------------------
	// text

	int FontFlags(WINITEM* item)
	{
		return (item->Bold ? PLAT_FONT_BOLD : 0) | (item->Italic ? PLAT_FONT_ITALIC : 0) | (item->Underline ? PLAT_FONT_UNDERLINE : 0) |
			(item->Strikeout ? PLAT_FONT_STRIKEOUT : 0) | (item->Serif ? PLAT_FONT_SERIF : 0) | (item->Fixed ? PLAT_FONT_MONO : 0);
	}

	int FontH(WINITEM* item) { return item->FontHeight > 0 ? item->FontHeight : 16; }
	double FontW(WINITEM* item) { return item->FontWidth > 0 ? item->FontWidth : 1.0; }

	// The font of the platform is not the one that the program was made with (its letters are wider), and a text then does not fit into its control.
	// A control sets FitW (the width of its text field, 0 = no limit) while it draws its label: a longer text is squeezed to fit (not below 72 %).
	int FitW = 0;

	double FitScale(WINITEM* item, const char* s)
	{
		if (FitW <= 0 || !s || !*s) return 1.0;
		int full = FontMeasure(s, -1, FontH(item), FontW(item), FontFlags(item));
		if (full <= FitW) return 1.0;
		double k = (double)FitW / full;
		return k < 0.72 ? 0.72 : k;
	}

	int TextW(WINITEM* item, const char* s, int n = -1) { return FontMeasure(s, n, FontH(item), FontW(item) * FitScale(item, s), FontFlags(item)); }

	void Text(WINITEM* item, int x, int y, const char* s, int n, DWORD color)
	{
		FontDraw(CV, CW, CH, x, y, s, n, FontH(item), FontW(item) * FitScale(item, s), FontFlags(item), color, ClipL, ClipT, ClipR, ClipB);
	}

	void DisabledText(WINITEM* item, int x, int y, const char* s, int n)
	{
		Text(item, x + 1, y + 1, s, n, C_LIGHT);
		Text(item, x, y, s, n, C_SHADOW);
	}


	// a label with a mnemonic: "&Start" is shown as "Start" with the S underlined ("&&" is one "&")
	std::string Label(const char* s, int* ul)
	{
		std::string out;
		*ul = -1;
		for (; *s; s++)
		{
			if (*s == '&')
			{
				if (s[1] == '&') { out += '&'; s++; }
				else if (s[1] && *ul < 0) *ul = (int)out.size();
			}
			else out += *s;
		}
		return out;
	}

	int LabelW(WINITEM* item, const char* s) { int ul; std::string t = Label(s, &ul); return TextW(item, t.c_str()); }

	void DrawLabel(WINITEM* item, int x, int y, const char* s, DWORD color, bool disabled)
	{
		int ul;
		std::string t = Label(s, &ul);
		if (disabled && Material()) Text(item, x, y, t.c_str(), -1, Dim(TH.onSurface));
		else if (disabled) DisabledText(item, x, y, t.c_str(), -1);
		else Text(item, x, y, t.c_str(), -1, color);
		if (ul >= 0 && ul < (int)t.size())
		{
			int x0 = x + TextW(item, t.c_str(), ul), x1 = x + TextW(item, t.c_str(), ul + 1);
			int ly = y + FontH(item) - FontH(item) / 6 - 1;
			Fill(x0, ly, x1 - x0, 1, disabled ? C_SHADOW : color);
		}
	}

	// the lines of a text (separated by CR LF or LF)
	void SplitLines(const std::string& t, std::vector<std::string>& lines)
	{
		lines.clear();
		size_t p = 0;
		for (;;)
		{
			size_t e = t.find('\n', p);
			std::string l = t.substr(p, e == std::string::npos ? std::string::npos : e - p);
			if (!l.empty() && l[l.size() - 1] == '\r') l.erase(l.size() - 1);
			lines.push_back(l);
			if (e == std::string::npos) break;
			p = e + 1;
		}
	}

	DWORD PalColor(int i)
	{
		const RGBQUAD* p = StdBitmapInfo->bmiColors + (i & 255);
		return ((DWORD)p->rgbRed << 16) | ((DWORD)p->rgbGreen << 8) | p->rgbBlue;
	}

	// an icon (32 x 32, the background color is transparent)
	void DrawIcon(const CIcon& icon, int x, int y)
	{
		CIcon ic = icon;
		ic.DeComp();
		const BYTE* d = ic.DataData();
		if (!d) return;
		for (int j = 0; j < ICONHEIGHT; j++)
			for (int i = 0; i < ICONWIDTH; i++)
			{
				BYTE c = d[(ICONHEIGHT - 1 - j) * ICONWIDTH + i];
				if (c != BackCol) Pix(x + i, y + j, PalColor(c));
			}
	}

	// ---------------------------------------------------------------------------------------------------------------
	// geometry

	const int CAPTIONH = 19;

	void FrameSizes(WINITEM* item, int* border, int* caption)
	{
		*border = item->HasSize ? 4 : (item->HasBorder ? 3 : 0);
		*caption = item->HasCaption ? CAPTIONH : 0;
	}

	// the position of the client area of a window (absolute in the display)
	void ClientOrigin(int win, int* ox, int* oy)
	{
		if (win == 0 || Win.IsNotValid(win)) { *ox = 0; *oy = 0; return; }
		WINITEM* w = &Win[win];
		int b, c;
		FrameSizes(w, &b, &c);
		*ox = w->Left + b;
		*oy = w->Top + b + c;
	}

	void Absolute(WINITEM* item, int* x, int* y)
	{
		int ox, oy;
		ClientOrigin(item->Parent, &ox, &oy);
		*x = ox + item->Left;
		*y = oy + item->Top;
	}

	bool IsWindowItem(WINITEM* item) { return item->Typ == WINITEM_WINDOW || item->Typ == WINITEM_WINDOWRO; }

	// a window and all its parents are shown
	bool Visible(WINITEM* item)
	{
		for (int guard = 0; guard < 16; guard++)
		{
			if (&Win[0] == item) return true;
			if (!item->Show) return false;
			if (Win.IsNotValid(item->Parent)) return false;
			item = &Win[item->Parent];
		}
		return false;
	}

	bool Active(WINITEM* item)			// the control accepts the input
	{
		return Visible(item) && !item->Disable && (item->Parent == DialogParent) && (!C(item) || C(item)->Enabled);
	}

	bool IsEditType(int t)
	{
		return t == WINITEM_EDIT || t == WINITEM_MEMO || t == WINITEM_RICHEDIT || t == WINITEM_RICHMEMO;
	}

	bool IsMulti(int t) { return t == WINITEM_MEMO || t == WINITEM_RICHEDIT || t == WINITEM_RICHMEMO; }

	bool IsListType(int t) { return t == WINITEM_LISTBOX || t == WINITEM_LISTEDIT; }
	bool IsComboType(int t) { return t == WINITEM_COMBOBOX || t == WINITEM_COMBOEDIT; }

	DWORD RawBack(WINITEM* item) { Ctl* c = C(item); return (c && c->HasColors) ? c->ColBack : Rgb(item->FontBack); }
	DWORD ColText(WINITEM* item) { Ctl* c = C(item); return SkinText((c && c->HasColors) ? c->ColText : Rgb(item->FontCol), RawBack(item)); }
	DWORD ColBack(WINITEM* item) { return SkinBack(RawBack(item)); }
	DWORD DisCol() { return Material() ? Dim(TH.onSurface) : C_SHADOW; }		// the text of a disabled control
	DWORD HiBack(bool list) { return Material() ? (list ? TH.secondaryContainer : TH.primaryContainer) : Rgb(StdColorHighlight); }
	DWORD HiText(bool list) { return Material() ? (list ? TH.onSecondaryContainer : TH.onPrimaryContainer) : Rgb(StdColorHighlightText); }

	void SyncText(WINITEM* item)
	{
		Ctl* c = C(item);
		if (c && !c->HasText) { c->Text = (const char*)item->Text; c->HasText = true; }
	}

	// ---------------------------------------------------------------------------------------------------------------
	// scroll bars

	const int SBW = 16;

#include "WidgetMaterial.inc"

	void Arrow(int cx, int cy, int dir, DWORD col)		// dir 0 up, 1 down, 2 left, 3 right
	{
		for (int k = 0; k < 4; k++)
		{
			switch (dir)
			{
			case 0: HLine(cx - k, cy - 2 + k, 2 * k + 1, col); break;
			case 1: HLine(cx - k, cy + 2 - k, 2 * k + 1, col); break;
			case 2: VLine(cx - 2 + k, cy - k, 2 * k + 1, col); break;
			default: VLine(cx + 2 - k, cy - k, 2 * k + 1, col); break;
			}
		}
	}

	void ArrowButton(int x, int y, int w, int h, int dir, bool pressed)
	{
		if (Material()) { MArrowButton(x, y, w, h, dir, pressed); return; }
		if (pressed) { Rect(x, y, w, h, C_SHADOW); Fill(x + 1, y + 1, w - 2, h - 2, C_FACE); }
		else { Fill(x, y, w, h, C_FACE); Raised(x, y, w, h); }
		Arrow(x + w / 2 + (pressed ? 1 : 0), y + h / 2 + (pressed ? 1 : 0), dir, 0);
	}

	// a scroll bar in a rectangle: pos and page as fractions 0..1 of the range (page = visible part)
	void ScrollBar(int x, int y, int w, int h, bool vert, double pos, double page, bool enabled)
	{
		if (Material()) { MScrollBar(x, y, w, h, vert, pos, page, enabled); return; }
		DWORD track = 0xE8E4DC;
		Fill(x, y, w, h, track);
		int len = vert ? h : w;
		ArrowButton(x, y, vert ? w : SBW, vert ? SBW : h, vert ? 0 : 2, false);
		ArrowButton(vert ? x : x + w - SBW, vert ? y + h - SBW : y, vert ? w : SBW, vert ? SBW : h, vert ? 1 : 3, false);
		int area = len - 2 * SBW;
		if (area < 8 || !enabled) return;
		int thumb = (int)(area * page);
		if (thumb < 12) thumb = 12;
		if (thumb > area) thumb = area;
		int off = (int)((area - thumb) * pos + 0.5);
		if (vert) { Fill(x, y + SBW + off, w, thumb, C_FACE); Raised(x, y + SBW + off, w, thumb); }
		else { Fill(x + SBW + off, y, thumb, h, C_FACE); Raised(x + SBW + off, y, thumb, h); }
	}

	// ---------------------------------------------------------------------------------------------------------------
	// text editing

	void LineOfPos(const std::string& t, int pos, int* line, int* col)
	{
		int l = 0, start = 0;
		if (pos > (int)t.size()) pos = (int)t.size();
		for (int i = 0; i < pos; i++)
			if (t[i] == '\n') { l++; start = i + 1; }
		*line = l;
		*col = pos - start;
	}

	int PosOfLine(const std::string& t, int line, int col)
	{
		int l = 0, start = 0;
		for (size_t i = 0; i < t.size() && l < line; i++)
			if (t[i] == '\n') { l++; start = (int)i + 1; }
		int end = (int)t.find('\n', start);
		if (end < 0) end = (int)t.size();
		int len = end - start;
		if (len > 0 && t[start + len - 1] == '\r') len--;
		if (col > len) col = len;
		if (col < 0) col = 0;
		return start + col;
	}

	void NotifyChange(WINITEM* item)
	{
		OnWidgetChange(IndexOf(item));
	}

	void ReplaceSel(WINITEM* item, const std::string& ins)
	{
		Ctl* c = C(item);
		int a = c->From < c->To ? c->From : c->To, b = c->From < c->To ? c->To : c->From;
		if (a < 0) a = 0;
		if (b > (int)c->Text.size()) b = (int)c->Text.size();
		c->Text.replace(a, b - a, ins);
		c->From = c->To = a + (int)ins.size();
	}

	int LineHeightOf(WINITEM* item) { return FontH(item) + 1; }

	// the position in the text under a point of the edit box (relative to its text area)
	int PosAt(WINITEM* item, int px, int py)
	{
		Ctl* c = C(item);
		std::vector<std::string> lines;
		SplitLines(c->Text, lines);
		int line = IsMulti(item->Typ) ? (py / LineHeightOf(item)) + c->Top : 0;
		if (line < 0) line = 0;
		if (line >= (int)lines.size()) line = (int)lines.size() - 1;
		const std::string& s = lines[line];
		int col = 0;
		px += c->Left;
		while (col < (int)s.size())
		{
			int w0 = TextW(item, s.c_str(), col), w1 = TextW(item, s.c_str(), col + 1);
			if (px < (w0 + w1) / 2) break;
			col++;
		}
		return PosOfLine(c->Text, line, col);
	}

	void EnsureCaret(WINITEM* item, int viewW, int viewH)
	{
		Ctl* c = C(item);
		int line, col;
		LineOfPos(c->Text, c->To, &line, &col);
		if (IsMulti(item->Typ))
		{
			int rows = viewH / LineHeightOf(item);
			if (rows < 1) rows = 1;
			if (line < c->Top) c->Top = line;
			if (line >= c->Top + rows) c->Top = line - rows + 1;
		}
		std::vector<std::string> lines;
		SplitLines(c->Text, lines);
		int cx = TextW(item, lines[line].c_str(), col);
		if (cx < c->Left) c->Left = cx;
		if (cx > c->Left + viewW - 4) c->Left = cx - viewW + 4;
		if (c->Left < 0) c->Left = 0;
	}

	int TextAreaOf(WINITEM* item, int* x, int* y, int* w, int* h)		// the area of the text of an edit-like control
	{
		int ax, ay;
		Absolute(item, &ax, &ay);
		int b = item->HasBorder ? 2 : 0;
		*x = ax + b + 1; *y = ay + b + 1; *w = item->Width - 2 * b - 2; *h = item->Height - 2 * b - 2;
		if (item->Typ == WINITEM_COMBOEDIT || item->Typ == WINITEM_COMBOBOX || item->Typ == WINITEM_LISTEDIT) *w -= SBW;
		return 0;
	}

	// ---------------------------------------------------------------------------------------------------------------
	// drawing the controls

	void DrawEdit(WINITEM* item, int x, int y)
	{
		Ctl* c = C(item);
		SyncText(item);
		if (Material()) MField(item, x, y, item->Width, item->Height, FocusId == IndexOf(item), item->HasBorder != 0);
		else
		{
			Fill(x, y, item->Width, item->Height, ColBack(item));
			if (item->HasBorder) Sunken(x, y, item->Width, item->Height);
		}
		int tx, ty, tw, th;
		TextAreaOf(item, &tx, &ty, &tw, &th);
		SetClip(tx, ty, tx + tw, ty + th);

		std::vector<std::string> lines;
		SplitLines(c->Text, lines);
		int lh = LineHeightOf(item);
		int a = c->From < c->To ? c->From : c->To, b = c->From < c->To ? c->To : c->From;
		bool focus = (FocusId == IndexOf(item));
		bool multi = IsMulti(item->Typ);
		int rows = multi ? th / lh + 1 : 1;
		int pos = 0;
		for (int l = 0; l < (int)lines.size(); l++)
		{
			int lstart = pos;
			pos += (int)lines[l].size() + 1;
			if (l > 0) lstart = lstart;
			if (l < c->Top || l >= c->Top + rows) continue;
			int ly = ty + (l - c->Top) * lh;
			if (!multi && l > 0) break;
			const std::string& s = lines[l];
// the line start in the whole text (CR LF is two characters)
			int start = PosOfLine(c->Text, l, 0);
			int end = start + (int)s.size();
			if (focus || true)
			{
				int sa = a > start ? a : start, sb = b < end ? b : end;
				if (sb > sa && focus)
				{
					int x0 = tx - c->Left + TextW(item, s.c_str(), sa - start);
					int x1 = tx - c->Left + TextW(item, s.c_str(), sb - start);
					Fill(x0, ly, x1 - x0, lh, HiBack(false));
					Text(item, tx - c->Left, ly, s.c_str(), sa - start, item->Disable ? DisCol() : ColText(item));
					Text(item, x0, ly, s.c_str() + (sa - start), sb - sa, HiText(false));
					Text(item, x1, ly, s.c_str() + (sb - start), end - sb, item->Disable ? DisCol() : ColText(item));
					goto drawn;
				}
			}
			if (item->Disable) DisabledText(item, tx - c->Left, ly, s.c_str(), -1);
			else Text(item, tx - c->Left, ly, s.c_str(), -1, ColText(item));
		drawn:;
		}

// the cursor
		if (focus && !item->Disable && !c->ReadOnly)
		{
			int line, col;
			LineOfPos(c->Text, c->To, &line, &col);
			if (line < (int)lines.size() && line >= c->Top)
			{
				int cx = tx - c->Left + TextW(item, lines[line].c_str(), col);
				int cy = ty + (multi ? (line - c->Top) * lh : 0);
				VLine(cx, cy, lh - 1, ColText(item));
			}
		}

		SetClip(0, 0, CW, CH);

// the scroll bar of a memo
		if (multi && (c->Style & WG_VSCROLL))
		{
			int total = (int)lines.size();
			int vis = th / lh;
			ScrollBar(x + item->Width - SBW - 2, y + 2, SBW, item->Height - 4, true, total > vis ? (double)c->Top / (total - vis) : 0,
				total > 0 ? (double)vis / total : 1, total > vis);
		}
	}

	void DrawList(WINITEM* item, int x, int y, int w, int h, bool dropdown)
	{
		Ctl* c = C(item);
		if (Material()) MField(item, x, y, w, h, FocusId == IndexOf(item) && !dropdown, true, 8);
		else
		{
			Fill(x, y, w, h, ColBack(item));
			Sunken(x, y, w, h);
		}
		int lh = LineHeightOf(item) + 1;
		int rows = (h - 4) / lh;
		if (rows < 1) rows = 1;
		bool scroll = (int)c->Lines.size() > rows;
		int tw = w - 4 - (scroll ? SBW : 0);
		SetClip(x + 2, y + 2, x + 2 + tw, y + h - 2);
		for (int i = c->Top; i < (int)c->Lines.size() && i < c->Top + rows; i++)
		{
			int ly = y + 2 + (i - c->Top) * lh;
			bool sel = (i == c->Sel);
			if (sel && Material()) ShapeFill(x + 3, ly, tw - 2, lh, lh * 0.5f > 8 ? 8.0f : lh * 0.5f, 0, HiBack(true));
			else if (sel) Fill(x + 2, ly, tw, lh, Rgb(StdColorHighlight));
			Text(item, x + 4, ly, c->Lines[i].c_str(), -1, sel ? HiText(true) : ColText(item));
			if (sel && FocusId == IndexOf(item) && !dropdown && !Material()) Dotted(x + 2, ly, tw, lh, C_LIGHT);
		}
		SetClip(0, 0, CW, CH);
		if (scroll)
			ScrollBar(x + w - SBW - 2, y + 2, SBW, h - 4, true, (double)c->Top / (c->Lines.size() - rows), (double)rows / c->Lines.size(), true);
	}

	void DrawTable(WINITEM* item, int x, int y)
	{
		Ctl* c = C(item);
		if (Material()) MField(item, x, y, item->Width, item->Height, FocusId == IndexOf(item), true, 8);
		else
		{
			Fill(x, y, item->Width, item->Height, ColBack(item));
			Sunken(x, y, item->Width, item->Height);
		}
		int lh = LineHeightOf(item) + 3;
		int hx = x + 2, hy = y + 2, hw = item->Width - 4;
		int headh = (item->TabHead && !c->NoHead) ? lh + 2 : 0;
		int rows = (item->Height - 4 - headh) / lh;
		if (rows < 1) rows = 1;
		bool scroll = item->TabRows > rows && !c->NoScroll;
		int tw = hw - (scroll ? SBW : 0);

		SetClip(hx, hy, hx + tw, y + item->Height - 2);
		if (headh)
		{
			int cx = hx;
			for (int col = 0; col < item->TabCols; col++)
			{
				int cw = col < (int)c->ColW.size() ? c->ColW[col] : 100;
				const char* t = col < (int)c->ColTitle.size() ? c->ColTitle[col].c_str() : "";
				if (Material())
				{
					Fill(cx, hy, cw, headh, TH.container);
					Fill(cx, hy + headh - 1, cw, 1, TH.outlineVariant);
					Text(item, cx + 4, hy + 2, t, -1, TH.onSurfaceVariant);
				}
				else
				{
					Fill(cx, hy, cw, headh, C_FACE);
					Raised(cx, hy, cw, headh);
					Text(item, cx + 4, hy + 2, t, -1, 0);
				}
				cx += cw;
			}
			if (cx < hx + tw && Material()) Fill(cx, hy, hx + tw - cx, headh, TH.container);
			else if (cx < hx + tw) { Fill(cx, hy, hx + tw - cx, headh, C_FACE); Raised(cx, hy, hx + tw - cx, headh); }
		}
		for (int r = c->Top; r < item->TabRows && r < c->Top + rows; r++)
		{
			int ry = hy + headh + (r - c->Top) * lh;
			bool sel = (r == item->TabRowF);
			int cx = hx;
			if (sel && Material()) Fill(hx, ry, tw, lh, FocusId == IndexOf(item) ? HiBack(true) : TH.container);
			else if (sel) Fill(hx, ry, tw, lh, FocusId == IndexOf(item) ? Rgb(StdColorHighlight) : C_FACE);
			for (int col = 0; col < item->TabCols; col++)
			{
				int cw = col < (int)c->ColW.size() ? c->ColW[col] : 100;
				const CString& s = item->TabData[(size_t)r * item->TabCols + col];
				SetClip(cx + 1, ry, cx + cw - 1, y + item->Height - 2);
				int tx = cx + 4;
				if (col < (int)c->ColAlign.size() && c->ColAlign[col] == 1) tx = cx + (cw - TextW(item, s, s.Length())) / 2;
				Text(item, tx, ry + 1, s, s.Length(), (sel && FocusId == IndexOf(item)) ? HiText(true) : ColText(item));
				cx += cw;
			}
			SetClip(hx, hy, hx + tw, y + item->Height - 2);
		}
		SetClip(0, 0, CW, CH);
		if (scroll)
			ScrollBar(x + item->Width - SBW - 2, y + 2, SBW, item->Height - 4, true, (double)c->Top / (item->TabRows - rows),
				(double)rows / item->TabRows, true);
	}

	void DrawButton(WINITEM* item, int x, int y)
	{
		Ctl* c = C(item);
		int w = item->Width, h = item->Height;
		bool pressed = c->Pressed || ((item->Typ == WINITEM_BUTTONCHECK2 || item->Typ == WINITEM_BUTTONICON) && item->Check);
		bool def = (item->Typ == WINITEM_DEFBUTTON);
		if (Material()) { MButton(item, x, y, def); return; }
		Fill(x, y, w, h, C_FACE);
		if (def)
		{
			Rect(x, y, w, h, 0);
			if (pressed) { Rect(x + 1, y + 1, w - 2, h - 2, C_SHADOW); }
			else Raised(x + 1, y + 1, w - 2, h - 2);
		}
		else
		{
			if (pressed) { Rect(x, y, w, h, C_SHADOW); }
			else Raised(x, y, w, h);
		}
		int off = pressed ? 1 : 0;
		SetClip(x + 2, y + 2, x + w - 2, y + h - 2);
		if (item->Typ == WINITEM_BUTTONICON || item->Icon.DataData() != NULL)
		{
			if (item->Typ == WINITEM_BUTTONICON)
				DrawIcon(item->Icon, x + (w - ICONWIDTH) / 2 + off, y + (h - ICONHEIGHT) / 2 + off);
		}
		if (item->Typ != WINITEM_BUTTONICON)
		{
			const char* s = item->Text;
			FitW = w - 10;
			int tw = LabelW(item, s), th = FontH(item);
			int tx = x + (w - tw) / 2 + off, ty = y + (h - th) / 2 + off;
			DrawLabel(item, tx, ty, s, Rgb(item->FontCol), item->Disable);
			FitW = 0;
		}
		SetClip(0, 0, CW, CH);
		if (FocusRing && FocusId == IndexOf(item) && !item->Disable) Dotted(x + 4, y + 4, w - 8, h - 8, 0);
	}

	void DrawCheck(WINITEM* item, int x, int y)
	{
		bool radio = item->Typ == WINITEM_BUTTONRADIO || item->Typ == WINITEM_BUTTONRADIO2;
		if (Material()) { MCheck(item, x, y, radio); return; }
		int h = item->Height;
		Fill(x, y, item->Width, h, ColBack(item));
		int bs = 13, by = y + (h - bs) / 2;
		DWORD white = item->Disable ? C_FACE : 0xFFFFFF;
		if (radio)
		{
			for (int j = 0; j < bs; j++)
				for (int i = 0; i < bs; i++)
				{
					double dx = i - 6.0, dy = j - 6.0, d = sqrt(dx * dx + dy * dy);
					if (d <= 5.6) Pix(x + i, by + j, white);
					if (d > 5.0 && d <= 6.5) Pix(x + i, by + j, (dx + dy < 0) ? C_SHADOW : C_LIGHT);
				}
			if (item->Check)
				for (int j = 0; j < bs; j++)
					for (int i = 0; i < bs; i++)
					{
						double dx = i - 6.0, dy = j - 6.0;
						if (dx * dx + dy * dy <= 5.0) Pix(x + i, by + j, item->Disable ? C_SHADOW : 0);
					}
		}
		else
		{
			Fill(x, by, bs, bs, white);
			Sunken(x, by, bs, bs);
			if (item->Check3 && !item->Check) Fill(x + 2, by + 2, bs - 4, bs - 4, C_FACE);
			if (item->Check)
			{
				DWORD col = item->Disable ? C_SHADOW : 0;
				for (int k = 0; k < 3; k++)
				{
					Pix(x + 3 + k, by + 5 + k, col); Pix(x + 3 + k, by + 6 + k, col); Pix(x + 3 + k, by + 7 + k, col);
				}
				for (int k = 0; k < 4; k++)
				{
					Pix(x + 6 + k, by + 7 - k, col); Pix(x + 6 + k, by + 8 - k, col); Pix(x + 6 + k, by + 9 - k, col);
				}
			}
		}
		SetClip(x, y, x + item->Width, y + h);
		const char* s = item->Text;
		int th = FontH(item), ty = y + (h - th) / 2;
		FitW = item->Width - bs - 7;
		DrawLabel(item, x + bs + 5, ty, s, ColText(item), item->Disable);
		SetClip(0, 0, CW, CH);
		if (FocusRing && FocusId == IndexOf(item) && !item->Disable) Dotted(x + bs + 3, y + 1, LabelW(item, s) + 4, h - 2, 0);
		FitW = 0;
	}

	void DrawStatic(WINITEM* item, int x, int y)
	{
		Ctl* c = C(item);
		DWORD back = ColBack(item);
		if (!(c->ExStyle & WG_EX_TRANSPARENT)) Fill(x, y, item->Width, item->Height, back);
		if (item->HasBorder && Material()) ShapeFill(x, y, item->Width, item->Height, 4, 1.0f, TH.outlineVariant);
		else if (item->HasBorder) Sunken(x, y, item->Width, item->Height);
		SetClip(x, y, x + item->Width, y + item->Height);
		std::vector<std::string> lines;
		SplitLines((const char*)item->Text, lines);
		int lh = FontH(item);
		int ty = y;
		for (size_t l = 0; l < lines.size(); l++, ty += lh)
		{
			int tw = LabelW(item, lines[l].c_str());
			int tx = x;
			if (c->Style & WG_CENTER) tx = x + (item->Width - tw) / 2;
			else if (c->Style & WG_RIGHT) tx = x + item->Width - tw;
			DrawLabel(item, tx, ty, lines[l].c_str(), ColText(item), item->Disable);
		}
		SetClip(0, 0, CW, CH);
	}

	void DrawGroup(WINITEM* item, int x, int y)
	{
		if (Material()) { MGroup(item, x, y); return; }
		int th = FontH(item);
		Etched(x, y + th / 2, item->Width - 1, item->Height - th / 2 - 1);
		const char* s = item->Text;
		if (*s)
		{
			int tw = LabelW(item, s);
			Fill(x + 6, y, tw + 4, th, ColBack(item));
			DrawLabel(item, x + 8, y, s, ColText(item), false);
		}
	}

	void DrawPic(WINITEM* item, int x, int y)
	{
		CPicture pic = item->Picture;
		pic.DeComp();
		int pw = pic.Width(), ph = pic.Height();
		const BYTE* d = pic.DataData();
		if (!d || pw <= 0 || ph <= 0) return;
		SetClip(x, y, x + item->Width, y + item->Height);
		for (int j = 0; j < item->Height; j++)
		{
			int sy = (int)((int64_t)j * ph / item->Height);
			const BYTE* row = d + (size_t)(ph - 1 - sy) * pw;
			for (int i = 0; i < item->Width; i++)
				Pix(x + i, y + j, PalColor(row[(int64_t)i * pw / item->Width]));
		}
		SetClip(0, 0, CW, CH);
	}

	void DrawTrack(WINITEM* item, int x, int y, bool vert)
	{
		if (Material()) { MTrack(item, x, y, vert); return; }
		Ctl* c = C(item);
		Fill(x, y, item->Width, item->Height, ColBack(item));
		int len = vert ? item->Height : item->Width;
		int thumbL = 11, thumbT = 21;
		int span = len - thumbL - 8;
		int off = 4 + (span * c->Pos) / 100;
		if (vert) { Sunken(x + item->Width / 2 - 2, y + 4, 4, item->Height - 8); Fill(x + item->Width / 2 - 1, y + 5, 2, item->Height - 10, 0x808080); }
		else { Sunken(x + 4, y + item->Height / 2 - 2, item->Width - 8, 4); Fill(x + 5, y + item->Height / 2 - 1, item->Width - 10, 2, 0x808080); }
		int tx = vert ? x + (item->Width - thumbT) / 2 : x + off;
		int ty = vert ? y + off : y + (item->Height - thumbT) / 2;
		int tw = vert ? thumbT : thumbL, th = vert ? thumbL : thumbT;
		Fill(tx, ty, tw, th, C_FACE);
		Raised(tx, ty, tw, th);
	}

	void DrawProgress(WINITEM* item, int x, int y)
	{
		if (Material()) { MProgress(item, x, y); return; }
		Ctl* c = C(item);
		Fill(x, y, item->Width, item->Height, ColBack(item));
		Sunken(x, y, item->Width, item->Height);
		int w = item->Width - 6, n = (w * c->Pos) / 100;
		for (int bx = 0; bx < n; bx += 9)
			Fill(x + 3 + bx, y + 3, (bx + 7 <= n ? 7 : n - bx), item->Height - 6, Rgb(StdColorHighlight));
	}

	void DrawTabs(WINITEM* item, int x, int y)
	{
		if (Material()) { MTabs(item, x, y); return; }
		Ctl* c = C(item);
		Fill(x, y, item->Width, item->Height, C_FACE);
		int th = FontH(item) + 8;
		Raised(x, y + th - 2, item->Width, item->Height - th + 2);
		int cx = x + 2;
		for (int i = 0; i < (int)c->Lines.size(); i++)
		{
			int tw = TextW(item, c->Lines[i].c_str()) + 16;
			bool sel = (i == c->Sel);
			int ty = sel ? y : y + 2, hh = sel ? th : th - 2;
			Fill(cx, ty, tw, hh, C_FACE);
			HLine(cx, ty, tw, C_LIGHT); VLine(cx, ty, hh, C_LIGHT); VLine(cx + tw - 1, ty, hh, C_DARK); VLine(cx + tw - 2, ty + 1, hh - 1, C_SHADOW);
			if (sel) HLine(cx + 1, y + th - 2, tw - 2, C_FACE);
			Text(item, cx + 8, ty + 4, c->Lines[i].c_str(), -1, ColText(item));
			cx += tw;
		}
	}

	void DrawWindowFrame(WINITEM* item, int id)
	{
		if (Material()) { MWindowFrame(item, id); return; }
		int b, cap;
		FrameSizes(item, &b, &cap);
		int x = item->Left, y = item->Top, w = item->Width, h = item->Height;
		Fill(x, y, w, h, Rgb(item->FontBack));
		if (b > 0)
		{
			Fill(x, y, w, h, C_FACE);
			Raised(x, y, w, h);
		}
		if (cap > 0)
		{
			bool active = (id == DialogParent);
			Fill(x + b, y + b, w - 2 * b, cap - 1, active ? Rgb(StdColorHighlight) : 0x808080);
			SetClip(x + b, y + b, x + w - b - cap, y + b + cap);
			Text(item, x + b + 4, y + b + 1, item->Text, -1, 0xFFFFFF);
			SetClip(0, 0, CW, CH);
			if (item->MayClose)
			{
				int bx = x + w - b - cap + 2, by = y + b + 2, bs = cap - 5;
				Fill(bx, by, bs, bs, C_FACE);
				Raised(bx, by, bs, bs);
				for (int k = 0; k < 7; k++) { Pix(bx + 4 + k, by + 3 + k, 0); Pix(bx + 10 - k, by + 3 + k, 0); Pix(bx + 5 + k, by + 3 + k, 0); Pix(bx + 9 - k, by + 3 + k, 0); }
			}
		}
		int ox, oy;
		ClientOrigin(id, &ox, &oy);
		Fill(ox, oy, item->ClientWidth, item->ClientHeight, Rgb(item->FontBack));
	}

	void DrawControl(WINITEM* item, int id)
	{
		Ctl* c = C(item);
		if (!c->Redraw) return;
		int x, y;
		Absolute(item, &x, &y);
		SetClip(0, 0, CW, CH);
		switch (item->Typ)
		{
		case WINITEM_BUTTON: case WINITEM_DEFBUTTON: case WINITEM_BUTTONICON: case WINITEM_BUTTONCHECK2:
			DrawButton(item, x, y); break;
		case WINITEM_BUTTONCHECK: case WINITEM_BUTTON3: case WINITEM_BUTTONRADIO: case WINITEM_BUTTONRADIO2:
			DrawCheck(item, x, y); break;
		case WINITEM_EDIT: case WINITEM_MEMO: case WINITEM_RICHEDIT: case WINITEM_RICHMEMO:
			DrawEdit(item, x, y); break;
		case WINITEM_GROUP: DrawGroup(item, x, y); break;
		case WINITEM_LISTBOX: case WINITEM_LISTEDIT: DrawList(item, x, y, item->Width, item->Height, false); break;
		case WINITEM_COMBOBOX: case WINITEM_COMBOEDIT:
		{
			int h = FontH(item) + 8;
			if (h > item->Height) h = item->Height;
			if (Material()) MCombo(item, x, y, h, c->Open, FocusId == id);
			else
			{
				Fill(x, y, item->Width, h, ColBack(item));
				Sunken(x, y, item->Width, h);
				ArrowButton(x + item->Width - SBW - 2, y + 2, SBW, h - 4, 1, c->Open);
			}
			SetClip(x + 3, y + 2, x + item->Width - SBW - 2, y + h - 2);
			std::string t;
			if (item->Typ == WINITEM_COMBOEDIT) { SyncText(item); t = c->Text; }
			else if (c->Sel >= 0 && c->Sel < (int)c->Lines.size()) t = c->Lines[c->Sel];
			bool focus = FocusId == id;
			if (focus && item->Typ == WINITEM_COMBOBOX && !Material()) Fill(x + 3, y + 3, item->Width - SBW - 7, h - 6, Rgb(StdColorHighlight));
			Text(item, x + 5, y + (h - FontH(item)) / 2, t.c_str(), -1, (focus && item->Typ == WINITEM_COMBOBOX && !Material()) ? Rgb(StdColorHighlightText) : ColText(item));
			if (focus && item->Typ == WINITEM_COMBOEDIT)
				VLine(x + 5 + TextW(item, t.c_str(), c->To), y + 4, h - 8, 0);
			SetClip(0, 0, CW, CH);
			break;
		}
		case WINITEM_WINTEXT: DrawStatic(item, x, y); break;
		case WINITEM_WINICON:
			if (!(c->ExStyle & WG_EX_TRANSPARENT)) Fill(x, y, item->Width, item->Height, ColBack(item));
			SetClip(x, y, x + item->Width, y + item->Height);
			DrawIcon(item->Icon, x + (item->Width - ICONWIDTH) / 2, y + (item->Height - ICONHEIGHT) / 2);
			SetClip(0, 0, CW, CH);
			break;
		case WINITEM_WINPIC: DrawPic(item, x, y); break;
		case WINITEM_PROGRESS: DrawProgress(item, x, y); break;
		case WINITEM_HTRACKBAR: DrawTrack(item, x, y, false); break;
		case WINITEM_VTRACKBAR: DrawTrack(item, x, y, true); break;
		case WINITEM_TABLE: DrawTable(item, x, y); break;
		case WINITEM_HSCROLLBAR:
			ScrollBar(x, y, item->Width, item->Height, false, item->ScrollPos, item->ScrollPage, true); break;
		case WINITEM_VSCROLLBAR:
			ScrollBar(x, y, item->Width, item->Height, true, item->ScrollPos, item->ScrollPage, true); break;
		case WINITEM_TABS: DrawTabs(item, x, y); break;
		}
	}

	int OpenCombo = -1;

	void DrawWindowTree(int win)
	{
		if (win > 0)
		{
			if (!Visible(&Win[win])) return;
			DrawWindowFrame(&Win[win], win);
		}
// the controls in the order of creation
		int i = Win[win].Next;
		for (int guard = 0; i != win && guard < 100000; guard++, i = Win[i].Next)
		{
			if (Win.IsNotValid(i)) break;
			WINITEM* item = &Win[i];
			if (!item->Show || IsWindowItem(item) || !C(item)) continue;
			if (item->Parent != win) continue;
			DrawControl(item, i);
		}
// the windows opened on this one
		for (int k = 0; k < Win.Max(); k++)
			if (k != win && Win.IsValid(k) && IsWindowItem(&Win[k]) && Win[k].Parent == win && k != 0) DrawWindowTree(k);
	}
}

// =================================================================================================================
// the interface to the runtime

void* WidgetCreate(WINITEM* item, bool window, int style, int exstyle)
{
	Ctl* c = new Ctl;
	c->Style = style;
	c->ExStyle = exstyle;
	c->Window = window;
	c->HasText = false;
	c->Sel = -1;
	c->Top = 0;
	c->Left = 0;
	c->From = c->To = 0;
	c->ReadOnly = false;
	c->Enabled = true;
	c->Pos = 0;
	c->Open = false;
	c->Pressed = false;
	c->Drag = 0;
	c->DragOff = 0;
	c->NoScroll = c->NoHead = false;
	c->Hover = -1;
	c->Redraw = true;
	c->ColText = c->ColBack = 0;
	c->HasColors = false;
	c->PressNs = c->ReleaseNs = 0;
	c->PressX = c->PressY = 0;
	return c;
}

void WidgetInit(WINITEM* item) {}

void WidgetDestroy(WINITEM* item)
{
	if (FocusId == IndexOf(item)) FocusId = -1;
	delete C(item);
	item->Wnd = NULL;
}

void WidgetFocus(WINITEM* item)
{
	FocusId = IndexOf(item);
	if (Win.IsValid(FocusId) && IsEditType(item->Typ) && C(item) && !C(item)->HasText) SyncText(item);
}

void WidgetEnable(WINITEM* item, bool enable) { if (C(item)) C(item)->Enabled = enable; }
void WidgetSetFont(WINITEM* item) {}
void WidgetInvalidate(WINITEM* item) {}

void WidgetReadText(WINITEM* item)
{
	Ctl* c = C(item);
	if (!c) return;
	if (IsEditType(item->Typ) || item->Typ == WINITEM_COMBOEDIT)
	{
		SyncText(item);
		item->Text = c->Text.c_str();
	}
	else if (IsListType(item->Typ) || item->Typ == WINITEM_COMBOBOX)
	{
		if (c->Sel >= 0 && c->Sel < (int)c->Lines.size()) item->Text = c->Lines[c->Sel].c_str();
		else item->Text = "";
	}
}

void WidgetSetCheck(WINITEM* item, int state) {}

int WidgetGetPos(WINITEM* item)
{
	Ctl* c = C(item);
	if (!c) return -1;
	switch (item->Typ)
	{
	case WINITEM_PROGRESS: case WINITEM_HTRACKBAR: case WINITEM_VTRACKBAR: return c->Pos;
	default: return c->Sel;
	}
}

void WidgetGetSel(WINITEM* item, int* from, int* to)
{
	Ctl* c = C(item);
	int a = c ? c->From : 0, b = c ? c->To : 0;
	if (a > b) { int t = a; a = b; b = t; }
	if (from) *from = a;
	if (to) *to = b;
}

int WidgetLineFromChar(WINITEM* item, int pos)
{
	Ctl* c = C(item);
	if (!c) return 0;
	SyncText(item);
	int l, col;
	LineOfPos(c->Text, pos < 0 ? c->To : pos, &l, &col);
	return l;
}

int WidgetLineIndex(WINITEM* item, int line)
{
	Ctl* c = C(item);
	if (!c) return 0;
	SyncText(item);
	return PosOfLine(c->Text, line, 0);
}

void WidgetTableAddColumn(WINITEM* item, int col, const char* title, int width, int align)
{
	Ctl* c = C(item);
	if (!c) return;
	if (col > (int)c->ColW.size()) col = (int)c->ColW.size();
	c->ColW.insert(c->ColW.begin() + col, width);
	c->ColTitle.insert(c->ColTitle.begin() + col, title);
	c->ColAlign.insert(c->ColAlign.begin() + col, align);
}

void WidgetTableAddRow(WINITEM* item, int row) {}
int WidgetTableColumnWidth(WINITEM* item, int col)
{
	Ctl* c = C(item);
	return (c && col >= 0 && col < (int)c->ColW.size()) ? c->ColW[col] : 100;
}

void WidgetSetText(WINITEM* item, const char* text)
{
	Ctl* c = C(item);
	if (!c) return;
	if (IsEditType(item->Typ) || item->Typ == WINITEM_COMBOEDIT)
	{
		c->Text = text ? text : "";
		c->HasText = true;
		if (c->From > (int)c->Text.size()) c->From = (int)c->Text.size();
		if (c->To > (int)c->Text.size()) c->To = (int)c->Text.size();
	}
}

void WidgetSelectString(WINITEM* item, const char* text)
{
	Ctl* c = C(item);
	if (!c) return;
	for (size_t i = 0; i < c->Lines.size(); i++)
		if (c->Lines[i] == text) { c->Sel = (int)i; return; }
	c->Sel = -1;
}

void WidgetSetSel(WINITEM* item, int from, int to)
{
	Ctl* c = C(item);
	if (!c) return;
	SyncText(item);
	if (to < 0 || to > (int)c->Text.size()) to = (int)c->Text.size();
	if (from < 0) from = 0;
	if (from > (int)c->Text.size()) from = (int)c->Text.size();
	c->From = from;
	c->To = to;
}

void WidgetScrollCaret(WINITEM* item)
{
	Ctl* c = C(item);
	if (!c) return;
	SyncText(item);
	int tx, ty, tw, th;
	TextAreaOf(item, &tx, &ty, &tw, &th);
	EnsureCaret(item, tw, th);
}

int WidgetFirstLine(WINITEM* item) { return C(item) ? C(item)->Top : 0; }
void WidgetScrollLines(WINITEM* item, int lines) { Ctl* c = C(item); if (c) { c->Top += lines; if (c->Top < 0) c->Top = 0; } }
void WidgetSetRedraw(WINITEM* item, bool redraw) { if (C(item)) C(item)->Redraw = redraw; }

// the text of an RTF document without the formatting
static void RtfToText(const char* rtf, std::string& out)
{
	int depth = 0, skipDepth = -1;
	for (const char* p = rtf; *p; )
	{
		char ch = *p;
		if (ch == '{') { depth++; p++; if (*p == '\\' && p[1] == '*') skipDepth = depth; continue; }
		if (ch == '}') { if (depth == skipDepth) skipDepth = -1; depth--; p++; continue; }
		if (ch == '\\')
		{
			p++;
			if (*p == '\\' || *p == '{' || *p == '}') { if (skipDepth < 0) out += *p; p++; continue; }
			if (*p == '\'')
			{
				int v = 0; p++;
				for (int k = 0; k < 2 && *p; k++, p++) v = v * 16 + ((*p >= 'a') ? *p - 'a' + 10 : (*p >= 'A') ? *p - 'A' + 10 : *p - '0');
				if (skipDepth < 0) out += (char)v;
				continue;
			}
			std::string word;
			while ((*p >= 'a' && *p <= 'z') || (*p >= 'A' && *p <= 'Z')) word += *p++;
			if (*p == '-') p++;
			while (*p >= '0' && *p <= '9') p++;
			if (*p == ' ') p++;
			if (word == "fonttbl" || word == "colortbl" || word == "stylesheet" || word == "info") skipDepth = depth;
			if (skipDepth < 0)
			{
				if (word == "par" || word == "line") out += "\r\n";
				else if (word == "tab") out += "\t";
			}
			continue;
		}
		if (ch != '\r' && ch != '\n' && skipDepth < 0) out += ch;
		p++;
	}
}

void WidgetSetRichText(WINITEM* item, const char* text, bool rtf)
{
	Ctl* c = C(item);
	if (!c) return;
	c->Text.clear();
	if (rtf) RtfToText(text, c->Text);
	else c->Text = text;
	c->HasText = true;
	c->From = c->To = 0;
	c->Top = 0;
}

void WidgetSetReadOnly(WINITEM* item, bool readonly) { if (C(item)) C(item)->ReadOnly = readonly; }
void WidgetListClear(WINITEM* item) { Ctl* c = C(item); if (c) { c->Lines.clear(); c->Sel = -1; c->Top = 0; } }
void WidgetListAdd(WINITEM* item, const char* text) { Ctl* c = C(item); if (c) c->Lines.push_back(text); }

void WidgetSetPos(WINITEM* item, int pos)
{
	Ctl* c = C(item);
	if (!c) return;
	switch (item->Typ)
	{
	case WINITEM_PROGRESS: case WINITEM_HTRACKBAR: case WINITEM_VTRACKBAR:
		c->Pos = pos < 0 ? 0 : (pos > 100 ? 100 : pos); break;
	default:
		c->Sel = (pos >= (int)c->Lines.size()) ? -1 : pos;
		if (c->Sel >= 0) { if (c->Sel < c->Top) c->Top = c->Sel; }
		break;
	}
}

void WidgetSetScroll(WINITEM* item, int pos, int page) {}
void WidgetTableClear(WINITEM* item) { Ctl* c = C(item); if (c) c->Top = 0; }
void WidgetTableSetText(WINITEM* item, int row, int col) {}
void WidgetTableSelect(WINITEM* item, int row, bool focus) {}
void WidgetTableEnsureVisible(WINITEM* item, int row)
{
	Ctl* c = C(item);
	if (!c || row < 0) return;
	int lh = LineHeightOf(item) + 3;
	int rows = (item->Height - 4 - ((item->TabHead && !c->NoHead) ? lh + 2 : 0)) / lh;
	if (rows < 1) rows = 1;
	if (row < c->Top) c->Top = row;
	if (row >= c->Top + rows) c->Top = row - rows + 1;
}
void WidgetTableSetColumnWidth(WINITEM* item, int col, int width)
{
	Ctl* c = C(item);
	if (c && col >= 0 && col < (int)c->ColW.size()) c->ColW[col] = width;
}
void WidgetTableSetNoScroll(WINITEM* item, bool noscroll, bool noheader) { Ctl* c = C(item); if (c) { c->NoScroll = noscroll; c->NoHead = noheader; } }
void WidgetSetColor(WINITEM* item, int what, DWORD rgb)
{
	Ctl* c = C(item);
	if (!c) return;
	if (!c->HasColors) { c->ColText = Rgb(item->FontCol); c->ColBack = Rgb(item->FontBack); c->HasColors = true; }
	if (what == WG_COLOR_TEXT) c->ColText = rgb; else c->ColBack = rgb;
}
void WidgetShow(WINITEM* item, bool show) {}
void WidgetMove(WINITEM* item) {}
void WidgetFrame(WINITEM* item) {}
void WidgetSetIcon(WINITEM* item, void* icon) {}
void WidgetSetTop(WINITEM* item, bool top) {}
void WidgetState(WINITEM* item, int state) {}

void WidgetGetRect(WINITEM* item, int* left, int* top, int* width, int* height)
{
	*left = item->Left; *top = item->Top; *width = item->Width; *height = item->Height;
}

void WidgetGetClient(WINITEM* item, int* width, int* height)
{
	if (IsWindowItem(item))
	{
		int b, cap;
		FrameSizes(item, &b, &cap);
		*width = item->Width - 2 * b;
		*height = item->Height - 2 * b - cap;
	}
	else
	{
		*width = item->Width;
		*height = item->Height;
	}
}

void WidgetPress(WINITEM* item)
{
	int id = IndexOf(item);
	switch (item->Typ)
	{
	case WINITEM_BUTTONCHECK: case WINITEM_BUTTONCHECK2: case WINITEM_BUTTON3: case WINITEM_BUTTONICON:
		if (item->Typ == WINITEM_BUTTON3)
		{
			if (item->Check3) { item->Check3 = false; item->Check = true; }
			else if (item->Check) { item->Check = false; }
			else { item->Check3 = true; }
		}
		else if (item->Typ != WINITEM_BUTTONICON || true) item->Check = !item->Check;
		OnWidgetClick(id);
		break;
	case WINITEM_BUTTONRADIO: case WINITEM_BUTTONRADIO2:
	{
		int k = id;
		while (Win[k].Typ == WINITEM_BUTTONRADIO) k = Win[k].Prev;
		for (int guard = 0; guard < 1000; guard++)
		{
			WINITEM* r = &Win[k];
			if (r->Typ == WINITEM_BUTTONRADIO || r->Typ == WINITEM_BUTTONRADIO2) r->Check = (k == id);
			k = r->Next;
			if (Win[k].Typ != WINITEM_BUTTONRADIO) break;
		}
		OnWidgetClick(id);
		break;
	}
	default:
		OnWidgetClick(id);
	}
}

// =================================================================================================================
// the whole display of the program: the controls and the status bar over the graphics

// the skin of the controls
namespace
{
	// the environment variable PETER_SKIN (SDL2 and headless: there is no settings screen): classic, material, material-dark, material-switches ...
	void SkinFromEnvironment()
	{
		SkinSet = true;
		const char* e = getenv("PETER_SKIN");
		if (!e || !*e) return;
		std::string t = e;
		bool material = t.find("material") != std::string::npos, dark = t.find("dark") != std::string::npos, sw = t.find("switch") != std::string::npos;
		SkinMode = material ? WG_SKIN_MATERIAL : WG_SKIN_CLASSIC;
		SkinSwitches = material && sw;
		TH = MakeTheme(dark);
		PlatFontMaterial(material);
	}
}

void WidgetSetSkin(int skin, const WidgetTheme* theme)
{
	SkinSet = true;
	SkinMode = (skin & WG_SKIN_MATERIAL) ? WG_SKIN_MATERIAL : WG_SKIN_CLASSIC;
	SkinSwitches = SkinMode == WG_SKIN_MATERIAL && (skin & WG_SKIN_SWITCHES) != 0;
	TH = theme ? *theme : MakeTheme(false);
	PlatFontMaterial(SkinMode == WG_SKIN_MATERIAL);
}

void WidgetCompose(DWORD* screen, int w, int h)
{
	CV = screen; CW = w; CH = h;
	SetClip(0, 0, w, h);
	if (!SkinSet) SkinFromEnvironment();

// a dialog without graphics: the whole window has the color of the background (Windows paints it again when a control is hidden, moved or
// deleted; here it is painted at every display, the controls cover it)
	if (DialogMode && !DialogGraph && Win.Num() > 1 && Win.IsValid(0))
	{
		COLORREF cr = Win[0].FontBack;
		DWORD rgb = SkinBack(((cr & 0xff) << 16) | (cr & 0xff00) | ((cr >> 16) & 0xff));
		for (size_t i = 0, n = (size_t)w * h; i < n; i++) screen[i] = rgb;
	}

	if (StatusVisible && h > STATUSBARHEIGHT)
	{
		int y = h - STATUSBARHEIGHT;
		if (Material())
		{
			Fill(0, y, w, STATUSBARHEIGHT, TH.container);
			Fill(0, y, w, 1, TH.outlineVariant);
		}
		else
		{
			Fill(0, y, w, STATUSBARHEIGHT, C_FACE);
			Sunken(2, y + 2, w - 4, STATUSBARHEIGHT - 3);
		}
		SetClip(4, y + 3, w - 4, h - 1);
		FontDraw(CV, CW, CH, 6, y + 3, AktStatusText, AktStatusText.Length(), 16, 1.0, 0, Material() ? TH.onSurfaceVariant : 0, ClipL, ClipT, ClipR, ClipB);
		SetClip(0, 0, w, h);
	}

	if (Win.Num() > 1)
	{
		if (DialogMode) DrawWindowTree(0);
		else
			for (int k = 1; k < Win.Max(); k++)
				if (Win.IsValid(k) && IsWindowItem(&Win[k]) && Win[k].Parent == 0) DrawWindowTree(k);

// the open list of a combo box over everything
		if (OpenCombo >= 0 && Win.IsValid(OpenCombo) && C(&Win[OpenCombo]))
		{
			WINITEM* item = &Win[OpenCombo];
			Ctl* c = C(item);
			int x, y;
			Absolute(item, &x, &y);
			int bh = FontH(item) + 8;
			int lh = LineHeightOf(item) + 1;
			int rows = (int)c->Lines.size();
			if (rows > 8) rows = 8;
			if (rows < 1) rows = 1;
			SetClip(0, 0, w, h);
			DrawList(item, x, y + bh - 1, item->Width, rows * lh + 4, true);
		}
	}
	SetClip(0, 0, w, h);
}

// =================================================================================================================
// the input

namespace
{
	// a finger is not a mouse: the buttons, the check boxes and the radio buttons of a program (they are often only as large as their box) are
	// hit also a little beside them (on Android; the slop is in the pixels of the program window)
#ifdef __ANDROID__
	const int TouchSlop = 12;
#else
	const int TouchSlop = 0;
#endif
	bool IsPress(WINITEM* item)
	{
		switch (item->Typ)
		{
		case WINITEM_BUTTON: case WINITEM_DEFBUTTON: case WINITEM_BUTTONICON: case WINITEM_BUTTONCHECK2: case WINITEM_BUTTONCHECK: case WINITEM_BUTTON3:
		case WINITEM_BUTTONRADIO: case WINITEM_BUTTONRADIO2: return true;
		}
		return false;
	}
	bool InsideItem(WINITEM* item, int mx, int my)
	{
		int x, y;
		Absolute(item, &x, &y);
		int s = IsPress(item) ? TouchSlop : 0;
		return mx >= x - s && mx < x + item->Width + s && my >= y - s && my < y + item->Height + s;
	}

	WINITEM* Hit(int mx, int my, int* id)
	{
		for (int i = Win.Max() - 1; i >= 0; i--)
		{
			if (!Win.IsValid(i) || i == 0) continue;
			WINITEM* item = &Win[i];
			if (IsWindowItem(item) || !C(item) || !item->Show || !Visible(item) || item->Parent != DialogParent) continue;
			if (item->Typ == WINITEM_GROUP || item->Typ == WINITEM_WINTEXT) continue;
			int x, y;
			Absolute(item, &x, &y);
			if (mx >= x && mx < x + item->Width && my >= y && my < y + item->Height) { *id = i; return item; }
		}
		if (TouchSlop > 0)
		{
			// nothing exactly: the nearest control that is pressed (a button, a check box ...) within the slop
			int best = -1, bestD = 0;
			for (int i = Win.Max() - 1; i >= 0; i--)
			{
				if (!Win.IsValid(i) || i == 0) continue;
				WINITEM* item = &Win[i];
				if (IsWindowItem(item) || !C(item) || !item->Show || !Visible(item) || item->Parent != DialogParent || !IsPress(item) || !InsideItem(item, mx, my)) continue;
				int x, y;
				Absolute(item, &x, &y);
				int dx = mx < x ? x - mx : (mx >= x + item->Width ? mx - (x + item->Width) + 1 : 0);
				int dy = my < y ? y - my : (my >= y + item->Height ? my - (y + item->Height) + 1 : 0);
				int d = dx * dx + dy * dy;
				if (best < 0 || d < bestD) { best = i; bestD = d; }
			}
			if (best >= 0) { *id = best; return &Win[best]; }
		}
		return NULL;
	}

	int ComboBoxH(WINITEM* item) { int h = FontH(item) + 8; return h > item->Height ? item->Height : h; }

	void Select(WINITEM* item, int sel, bool notify)
	{
		Ctl* c = C(item);
		if (sel < 0 || sel >= (int)c->Lines.size()) return;
		if (c->Sel == sel && !notify) return;
		c->Sel = sel;
		if (item->Typ == WINITEM_COMBOEDIT) { c->Text = c->Lines[sel]; c->From = c->To = (int)c->Text.size(); }
		if (notify) NotifyChange(item);
	}

	int ListRows(WINITEM* item, int h) { int r = (h - 4) / (LineHeightOf(item) + 1); return r < 1 ? 1 : r; }

	void ScrollTrack(WINITEM* item, int id, bool vert, int mx, int my, int phase)
	{
		// phase 0 = press, 1 = drag, 2 = release; works for the scroll bars of the program
		Ctl* c = C(item);
		int x, y;
		Absolute(item, &x, &y);
		int len = vert ? item->Height : item->Width;
		int p = vert ? my - y : mx - x;
		int area = len - 2 * SBW;
		int thumb = (int)(area * item->ScrollPage);
		if (thumb < 12) thumb = 12;
		if (thumb > area) thumb = area;
		int off = (int)((area - thumb) * item->ScrollPos + 0.5);
		if (phase == 0)
		{
			if (p < SBW) OnWidgetScroll(id, WG_SCROLL_LINEUP, 0);
			else if (p >= len - SBW) OnWidgetScroll(id, WG_SCROLL_LINEDOWN, 0);
			else if (p < SBW + off) OnWidgetScroll(id, WG_SCROLL_PAGEUP, 0);
			else if (p >= SBW + off + thumb) OnWidgetScroll(id, WG_SCROLL_PAGEDOWN, 0);
			else { c->Drag = 1; c->DragOff = p - (SBW + off); }
		}
		else if (phase == 1 && c->Drag == 1)
		{
			int t = p - c->DragOff - SBW;
			int range = area - thumb;
			if (range <= 0) return;
			if (t < 0) t = 0;
			if (t > range) t = range;
			OnWidgetScroll(id, WG_SCROLL_THUMB, (int)((int64_t)t * item->ScrollMax / range));
		}
	}

	int CapturedId = -1;
}

void (*PlatTouchTrace)(const char* text) = NULL;

static void TouchTrace(const char* fmt, ...)
{
	if (!PlatTouchTrace) return;
	char b[240];
	va_list a;
	va_start(a, fmt);
	vsnprintf(b, sizeof(b), fmt, a);
	va_end(a);
	PlatTouchTrace(b);
}

bool WidgetMouse(int mx, int my, int buttons, int what)
{
	if (Win.Num() <= 1) return false;
	bool left = (buttons & 1) != 0;

// a captured control gets the mouse moves and the release
	if (CapturedId >= 0 && Win.IsValid(CapturedId) && C(&Win[CapturedId]))
	{
		WINITEM* item = &Win[CapturedId];
		Ctl* c = C(item);
		int x, y;
		Absolute(item, &x, &y);
		int id = CapturedId;
		if (!left || what == PLAT_MOUSE_LUP)
		{
			CapturedId = -1;
			bool inside = InsideItem(item, mx, my);
			TouchTrace("release x=%d y=%d control=%d type=%d inside=%d pressed=%d", mx, my, id, (int)item->Typ, (int)inside, (int)c->Pressed);
			if (c->Pressed)
			{
				c->Pressed = false;
				c->ReleaseNs = PlatClockNs();
				if (inside) WidgetPress(item);
			}
			c->Drag = 0;
			return true;
		}
		switch (item->Typ)
		{
		case WINITEM_BUTTON: case WINITEM_DEFBUTTON: case WINITEM_BUTTONICON: case WINITEM_BUTTONCHECK2:
		{
			bool was = c->Pressed;
			c->Pressed = InsideItem(item, mx, my);
			if (was != c->Pressed) TouchTrace("move x=%d y=%d control=%d pressed=%d", mx, my, id, (int)c->Pressed);
			break;
		}
		case WINITEM_HSCROLLBAR: ScrollTrack(item, id, false, mx, my, 1); break;
		case WINITEM_VSCROLLBAR: ScrollTrack(item, id, true, mx, my, 1); break;
		case WINITEM_HTRACKBAR: case WINITEM_VTRACKBAR:
		{
			bool vert = item->Typ == WINITEM_VTRACKBAR;
			int len = vert ? item->Height : item->Width, span = len - 11 - 8;
			int p = (vert ? my - y : mx - x) - 4 - 5;
			int pos = span > 0 ? (p * 100 + span / 2) / span : 0;
			pos = pos < 0 ? 0 : (pos > 100 ? 100 : pos);
			if (pos != c->Pos) { c->Pos = pos; NotifyChange(item); }
			break;
		}
		case WINITEM_EDIT: case WINITEM_MEMO: case WINITEM_RICHEDIT: case WINITEM_RICHMEMO: case WINITEM_COMBOEDIT:
		{
			int tx, ty, tw, th;
			TextAreaOf(item, &tx, &ty, &tw, &th);
			if (c->Drag == 2) { c->To = PosAt(item, mx - tx, my - ty); EnsureCaret(item, tw, th); }
			break;
		}
		}
		return true;
	}

	if (what != PLAT_MOUSE_LDOWN && what != PLAT_MOUSE_LDBL) return false;

// the open list of a combo box takes the click first
	if (OpenCombo >= 0 && Win.IsValid(OpenCombo) && C(&Win[OpenCombo]))
	{
		WINITEM* item = &Win[OpenCombo];
		Ctl* c = C(item);
		int x, y;
		Absolute(item, &x, &y);
		int bh = ComboBoxH(item);
		int lh = LineHeightOf(item) + 1;
		int rows = (int)c->Lines.size() > 8 ? 8 : (int)c->Lines.size();
		if (mx >= x && mx < x + item->Width && my >= y + bh && my < y + bh + rows * lh + 4)
		{
			int i = c->Top + (my - y - bh - 2) / lh;
			Select(item, i, true);
		}
		c->Open = false;
		OpenCombo = -1;
		return true;
	}

	int id;
	WINITEM* item = Hit(mx, my, &id);
	if (PlatTouchTrace)
	{
		if (item)
		{
			int ax, ay;
			Absolute(item, &ax, &ay);
			TouchTrace("press x=%d y=%d control=%d type=%d rect=%d,%d,%d,%d active=%d focus=%d", mx, my, id, (int)item->Typ, ax, ay, (int)item->Width, (int)item->Height, (int)Active(item), FocusId);
		}
		else TouchTrace("press x=%d y=%d no control (dialog=%d)", mx, my, DialogParent);
	}
	if (!item)
	{
		if (DialogParent != 0 && Win.IsValid(DialogParent))
		{
// a click in the title of a dialog window: the close button
			WINITEM* w = &Win[DialogParent];
			int b, cap;
			FrameSizes(w, &b, &cap);
			if (cap > 0 && w->MayClose && mx >= w->Left + w->Width - b - cap + 2 && mx < w->Left + w->Width - b - 2 &&
				my >= w->Top + b && my < w->Top + b + cap)
			{
				OnWinClose(DialogParent);
				return true;
			}
		}
		return false;
	}

	Ctl* c = C(item);
	if (!Active(item)) return true;
	int x, y;
	Absolute(item, &x, &y);
	bool focusable = item->TabStop || IsEditType(item->Typ) || IsListType(item->Typ) || IsComboType(item->Typ) || item->Typ == WINITEM_TABLE;
	if (focusable || item->Typ == WINITEM_BUTTON || item->Typ == WINITEM_DEFBUTTON)
	{
		WindowFocus = id;
		FocusId = id;
		OnWidgetFocus(id);
	}
#ifdef __ANDROID__
	FocusRing = false;			// a touch: no mark of the focus until a key is pressed
#endif

	switch (item->Typ)
	{
	case WINITEM_BUTTON: case WINITEM_DEFBUTTON: case WINITEM_BUTTONICON: case WINITEM_BUTTONCHECK2:
	case WINITEM_BUTTONCHECK: case WINITEM_BUTTON3: case WINITEM_BUTTONRADIO: case WINITEM_BUTTONRADIO2:
		c->Pressed = true;
		c->PressNs = PlatClockNs(); c->ReleaseNs = 0; c->PressX = mx - x; c->PressY = my - y;
		CapturedId = id;
		break;

	case WINITEM_EDIT: case WINITEM_MEMO: case WINITEM_RICHEDIT: case WINITEM_RICHMEMO:
	{
		SyncText(item);
		int tx, ty, tw, th;
		TextAreaOf(item, &tx, &ty, &tw, &th);
		if (IsMulti(item->Typ) && (c->Style & WG_VSCROLL) && mx >= x + item->Width - SBW - 2)
		{
			std::vector<std::string> lines;
			SplitLines(c->Text, lines);
			int vis = th / LineHeightOf(item);
			c->Top += (my < y + item->Height / 2) ? -vis : vis;
			int maxtop = (int)lines.size() - vis;
			if (c->Top > maxtop) c->Top = maxtop;
			if (c->Top < 0) c->Top = 0;
			break;
		}
		c->To = PosAt(item, mx - tx, my - ty);
		c->From = c->To;
		c->Drag = 2;
		CapturedId = id;
		break;
	}

	case WINITEM_LISTBOX: case WINITEM_LISTEDIT:
	{
		int rows = ListRows(item, item->Height);
		bool scroll = (int)c->Lines.size() > rows;
		if (scroll && mx >= x + item->Width - SBW - 2)
		{
			int maxtop = (int)c->Lines.size() - rows;
			c->Top += (my < y + item->Height / 2) ? -rows : rows;
			if (c->Top > maxtop) c->Top = maxtop;
			if (c->Top < 0) c->Top = 0;
			break;
		}
		int i = c->Top + (my - y - 2) / (LineHeightOf(item) + 1);
		Select(item, i, true);
		break;
	}

	case WINITEM_COMBOBOX: case WINITEM_COMBOEDIT:
	{
		int bh = ComboBoxH(item);
		if (my < y + bh)
		{
			if (mx >= x + item->Width - SBW - 2 || item->Typ == WINITEM_COMBOBOX)
			{
				c->Open = true;
				OpenCombo = id;
				if (c->Sel >= 8) c->Top = c->Sel - 7; else c->Top = 0;
			}
			else
			{
				SyncText(item);
				c->To = c->From = (int)c->Text.size();
			}
		}
		break;
	}

	case WINITEM_TABLE:
	{
		int lh = LineHeightOf(item) + 3;
		int headh = (item->TabHead && !c->NoHead) ? lh + 2 : 0;
		int row = c->Top + (my - y - 2 - headh) / lh;
		if (my >= y + 2 + headh && row >= 0 && row < item->TabRows)
		{
			item->TabRow = item->TabRowF = row;
			int cx = x + 2, col = 0;
			for (; col < item->TabCols; col++)
			{
				int cw = col < (int)c->ColW.size() ? c->ColW[col] : 100;
				if (mx < cx + cw) break;
				cx += cw;
			}
			item->TabCol = col < item->TabCols ? col : item->TabCols - 1;
			OnWidgetChange(id);
		}
		break;
	}

	case WINITEM_HSCROLLBAR: ScrollTrack(item, id, false, mx, my, 0); CapturedId = id; break;
	case WINITEM_VSCROLLBAR: ScrollTrack(item, id, true, mx, my, 0); CapturedId = id; break;

	case WINITEM_HTRACKBAR: case WINITEM_VTRACKBAR:
		CapturedId = id;
		c->Drag = 1;
		return WidgetMouse(mx, my, buttons, PLAT_MOUSE_MOVE);

	case WINITEM_TABS:
	{
		int cx = x + 2;
		for (int i = 0; i < (int)c->Lines.size(); i++)
		{
			int tw = TextW(item, c->Lines[i].c_str()) + 16;
			if (mx >= cx && mx < cx + tw && my < y + FontH(item) + 8)
			{
				if (c->Sel != i) { c->Sel = i; OnWidgetTabChange(id); }
				break;
			}
			cx += tw;
		}
		break;
	}
	}
	return true;
}

bool WidgetKey(int vk, bool down)
{
	if (!down || FocusId < 0 || Win.IsNotValid(FocusId)) return false;
	FocusRing = true;
	WINITEM* item = &Win[FocusId];
	Ctl* c = C(item);
	if (!c || !Active(item)) return false;

	if (OpenCombo >= 0)
	{
		if (vk == VK_ESCAPE || vk == VK_RETURN) { C(&Win[OpenCombo])->Open = false; OpenCombo = -1; return true; }
	}

	int type = item->Typ;
	bool shift = PlatKeyState(VK_SHIFT) != 0, ctrl = PlatKeyState(VK_CONTROL) != 0;

	if (IsEditType(type) || type == WINITEM_COMBOEDIT)
	{
		SyncText(item);
		bool multi = IsMulti(type);
		int line, col;
		LineOfPos(c->Text, c->To, &line, &col);
		int to = c->To;
		bool move = false, changed = false;
		switch (vk)
		{
		case VK_LEFT: if (to > 0) to--; if (to > 0 && c->Text[to] == '\n' && c->Text[to - 1] == '\r') to--; move = true; break;
		case VK_RIGHT: if (to < (int)c->Text.size()) to++; if (to < (int)c->Text.size() && c->Text[to - 1] == '\r' && c->Text[to] == '\n') to++; move = true; break;
		case VK_HOME: to = PosOfLine(c->Text, line, 0); move = true; break;
		case VK_END: to = PosOfLine(c->Text, line, 100000); move = true; break;
		case VK_UP: if (!multi) return false; to = PosOfLine(c->Text, line - 1 < 0 ? 0 : line - 1, col); move = true; break;
		case VK_DOWN: if (!multi) return false; to = PosOfLine(c->Text, line + 1, col); move = true; break;
		case VK_PRIOR: if (!multi) return false; to = PosOfLine(c->Text, line > 10 ? line - 10 : 0, col); move = true; break;
		case VK_NEXT: if (!multi) return false; to = PosOfLine(c->Text, line + 10, col); move = true; break;
		case VK_BACK:
			if (!c->ReadOnly)
			{
				if (c->From == c->To && c->To > 0)
				{
					int n = 1;
					if (c->To > 1 && c->Text[c->To - 1] == '\n' && c->Text[c->To - 2] == '\r') n = 2;
					c->From = c->To - n;
				}
				if (c->From != c->To) { ReplaceSel(item, ""); changed = true; }
			}
			break;
		case VK_DELETE:
			if (!c->ReadOnly)
			{
				if (c->From == c->To && c->To < (int)c->Text.size())
				{
					int n = 1;
					if (c->Text[c->To] == '\r' && c->To + 1 < (int)c->Text.size() && c->Text[c->To + 1] == '\n') n = 2;
					c->From = c->To + n;
				}
				if (c->From != c->To) { ReplaceSel(item, ""); changed = true; }
			}
			break;
		case VK_RETURN:
			if (multi && !c->ReadOnly) { ReplaceSel(item, "\r\n"); changed = true; }
			else return false;
			break;
		case 'A':
			if (ctrl) { c->From = 0; c->To = (int)c->Text.size(); }
			else return false;
			break;
		default:
			return false;
		}
		if (move)
		{
			c->To = to;
			if (!shift) c->From = to;
		}
		int tx, ty, tw, th;
		TextAreaOf(item, &tx, &ty, &tw, &th);
		EnsureCaret(item, tw, th);
		if (changed) NotifyChange(item);
		return true;
	}

	if (IsListType(type) || (type == WINITEM_COMBOBOX))
	{
		int sel = c->Sel;
		switch (vk)
		{
		case VK_UP: sel--; break;
		case VK_DOWN: sel++; break;
		case VK_HOME: sel = 0; break;
		case VK_END: sel = (int)c->Lines.size() - 1; break;
		default: return false;
		}
		if (sel < 0) sel = 0;
		if (sel >= (int)c->Lines.size()) sel = (int)c->Lines.size() - 1;
		if (sel >= 0)
		{
			Select(item, sel, true);
			int rows = ListRows(item, type == WINITEM_COMBOBOX ? 8 * (LineHeightOf(item) + 1) + 4 : item->Height);
			if (sel < c->Top) c->Top = sel;
			if (sel >= c->Top + rows) c->Top = sel - rows + 1;
		}
		return true;
	}

	if (type == WINITEM_TABLE)
	{
		int row = item->TabRowF;
		switch (vk)
		{
		case VK_UP: row--; break;
		case VK_DOWN: row++; break;
		case VK_HOME: row = 0; break;
		case VK_END: row = item->TabRows - 1; break;
		default: return false;
		}
		if (row < 0) row = 0;
		if (row >= item->TabRows) row = item->TabRows - 1;
		if (row >= 0 && row != item->TabRowF)
		{
			item->TabRow = item->TabRowF = row;
			WidgetTableEnsureVisible(item, row);
			OnWidgetChange(FocusId);
		}
		return true;
	}

	if (type == WINITEM_HTRACKBAR || type == WINITEM_VTRACKBAR)
	{
		int d = 0;
		if (vk == VK_LEFT || vk == VK_UP) d = -5; else if (vk == VK_RIGHT || vk == VK_DOWN) d = 5; else return false;
		int pos = c->Pos + d;
		c->Pos = pos < 0 ? 0 : (pos > 100 ? 100 : pos);
		NotifyChange(item);
		return true;
	}

	if (type == WINITEM_HSCROLLBAR || type == WINITEM_VSCROLLBAR)
	{
		switch (vk)
		{
		case VK_LEFT: case VK_UP: OnWidgetScroll(FocusId, WG_SCROLL_LINEUP, 0); return true;
		case VK_RIGHT: case VK_DOWN: OnWidgetScroll(FocusId, WG_SCROLL_LINEDOWN, 0); return true;
		case VK_PRIOR: OnWidgetScroll(FocusId, WG_SCROLL_PAGEUP, 0); return true;
		case VK_NEXT: OnWidgetScroll(FocusId, WG_SCROLL_PAGEDOWN, 0); return true;
		case VK_HOME: OnWidgetScroll(FocusId, WG_SCROLL_TOP, 0); return true;
		case VK_END: OnWidgetScroll(FocusId, WG_SCROLL_BOTTOM, 0); return true;
		}
		return false;
	}

	if (type == WINITEM_TABS)
	{
		int sel = c->Sel;
		if (vk == VK_LEFT) sel--; else if (vk == VK_RIGHT) sel++; else return false;
		if (sel >= 0 && sel < (int)c->Lines.size() && sel != c->Sel) { c->Sel = sel; OnWidgetTabChange(FocusId); }
		return true;
	}

	if (vk == VK_SPACE)
	{
		switch (type)
		{
		case WINITEM_BUTTON: case WINITEM_DEFBUTTON: case WINITEM_BUTTONICON: case WINITEM_BUTTONCHECK2:
		case WINITEM_BUTTONCHECK: case WINITEM_BUTTON3: case WINITEM_BUTTONRADIO: case WINITEM_BUTTONRADIO2:
			WidgetPress(item);
			return true;
		}
	}
	return false;
}

bool WidgetChar(int ch)
{
	if (FocusId < 0 || Win.IsNotValid(FocusId)) return false;
	WINITEM* item = &Win[FocusId];
	Ctl* c = C(item);
	if (!c || !Active(item)) return false;
	if (!(IsEditType(item->Typ) || item->Typ == WINITEM_COMBOEDIT)) return false;
	if (c->ReadOnly) return true;
	if (ch < 32 || ch == 127) return false;
	SyncText(item);
	ReplaceSel(item, std::string(1, (char)ch));
	int tx, ty, tw, th;
	TextAreaOf(item, &tx, &ty, &tw, &th);
	EnsureCaret(item, tw, th);
	NotifyChange(item);
	return true;
}

// the controls or the status bar are shown: the platform shows the display again at every tick (the controls change without a drawing)
bool WidgetsShown()
{
	return StatusVisible || Win.Num() > 1;
}

// the focused control takes a text: a soft keyboard is wanted (Android)
bool WidgetWantsText()
{
	if (FocusId < 0 || Win.IsNotValid(FocusId)) return false;
	WINITEM* item = &Win[FocusId];
	return !item->Disable && (IsEditType(item->Typ) || item->Typ == WINITEM_COMBOEDIT);
}
