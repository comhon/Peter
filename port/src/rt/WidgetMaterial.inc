// The Material 3 look of the controls (included into the unnamed namespace of Widget.cpp, after the text helpers and ColText/ColBack).
// Every function draws into the same rectangle the classic drawing uses, so the hit tests of the mouse stay the same.

int RadiusFor(int h) { int r = h / 2; return r > 20 ? 20 : r; }

// the touch effect: a circle grows from the point of the press (250 ms) and fades after the release; it stays inside the rounded rectangle of the control.
// It is drawn as long as it lasts, so a quick tap shows it as well (the press itself may be over before the next picture).
void Ripple(Ctl* c, int x, int y, int w, int h, float r, DWORD color)
{
	if (c->PressNs == 0) return;
	const float GROW = 250e6f, HOLD = 100e6f, FADE = 220e6f;
	__int64 now = PlatClockNs();
	float t = (float)(now - c->PressNs) / GROW;
	if (t < 0) t = 0;
	float amount = 0.20f;
	if (c->ReleaseNs != 0)
	{
		__int64 from = c->ReleaseNs > c->PressNs + (__int64)HOLD ? c->ReleaseNs : c->PressNs + (__int64)HOLD;
		float f = (float)(now - from) / FADE;
		if (f >= 1.0f) { c->PressNs = 0; return; }
		if (f > 0) amount *= 1.0f - f;
	}
	float g = t >= 1.0f ? 1.0f : 1.0f - (1.0f - t) * (1.0f - t);
	float px = (float)c->PressX, py = (float)c->PressY;
	if (px < 0) px = 0;
	if (px > w) px = (float)w;
	if (py < 0) py = 0;
	if (py > h) py = (float)h;
	float dx = px > w - px ? px : w - px, dy = py > h - py ? py : h - py;
	float R = sqrtf(dx * dx + dy * dy) * g + 1.0f;
	if (r > w * 0.5f) r = w * 0.5f;
	if (r > h * 0.5f) r = h * 0.5f;
	float hw = w * 0.5f, hh = h * 0.5f, cx = x + hw, cy = y + hh;
	int x0 = x < ClipL ? ClipL : x, x1 = x + w > ClipR ? ClipR : x + w;
	int y0 = y < ClipT ? ClipT : y, y1 = y + h > ClipB ? ClipB : y + h;
	for (int j = y0; j < y1; j++)
		for (int i = x0; i < x1; i++)
		{
			float ex = i + 0.5f - (x + px), ey = j + 0.5f - (y + py);
			float dd = R + 0.5f - sqrtf(ex * ex + ey * ey);
			if (dd <= 0) continue;
			float inBox = 0.5f - SdRound(i + 0.5f - cx, j + 0.5f - cy, hw, hh, r);
			if (inBox <= 0) continue;
			float cov = (dd > 1 ? 1.0f : dd) * (inBox > 1 ? 1.0f : inBox) * amount;
			int a = (int)(cov * 255.0f + 0.5f);
			if (a > 0) Cover(i, j, color, a);
		}
}

// the corners of a control are over the background of a window (the colour of the theme), not over a picture or a panel of the program
bool OnPlainBack(int x, int y, int w, int h)
{
	int xs[2] = { x + 1, x + w - 2 }, ys[2] = { y + 1, y + h - 2 };
	for (int i = 0; i < 2; i++)
		for (int j = 0; j < 2; j++)
		{
			if (xs[i] < 0 || xs[i] >= CW || ys[j] < 0 || ys[j] >= CH) continue;
			DWORD p = CV[(size_t)ys[j] * CW + xs[i]] & 0xffffff;
			if (p != TH.surface && p != TH.container && p != TH.containerHigh && p != TH.containerHighest) return false;
		}
	return true;
}

// a button: Start (the default button) is filled, the others are tonal, a toggle button is outlined until it is on
void MButton(WINITEM* item, int x, int y, bool def)
{
	Ctl* c = C(item);
	int w = item->Width, h = item->Height;
	bool dis = item->Disable != 0, down = c->Pressed;
	bool icon = item->Typ == WINITEM_BUTTONICON;
	bool toggle = icon || item->Typ == WINITEM_BUTTONCHECK2;
	bool on = toggle && item->Check;
	bool outline = false, none = false;
	DWORD fillc, fg;
	if (def && !toggle) { fillc = TH.primary; fg = TH.onPrimary; }
	else if (on) { fillc = TH.secondaryContainer; fg = TH.onSecondaryContainer; }
	else if (toggle) { if (icon) none = true; else outline = true; fillc = TH.surface; fg = TH.onSurfaceVariant; }
	else { fillc = TH.secondaryContainer; fg = TH.onSecondaryContainer; }
	if (dis) { fillc = none ? TH.surface : MixCol(TH.surface, TH.onSurface, 31); fg = Dim(TH.onSurface); }
	else if (down) fillc = StateLayer(fillc, fg);
	DWORD own = Rgb(item->FontCol);
	if (own != 0 && !dis) fg = own;
	float r = (float)RadiusFor(h);
	if (!OnPlainBack(x, y, w, h)) r = 3.0f;		// over a picture of the program (a menu on a scene): a pill would show the corners of the rectangle behind it
	if (!none) ShapeFill(x, y, w, h, r, 0, fillc);
	else if (down) ShapeFill(x, y, w, h, (w < h ? w : h) * 0.5f, 0, StateLayer(TH.surface, TH.onSurface));
	if (outline) ShapeFill(x, y, w, h, r, 1.0f, dis ? MixCol(TH.surface, TH.onSurface, 31) : TH.outline);
	if (!dis) Ripple(c, x, y, w, h, none ? (w < h ? w : h) * 0.5f : r, fg);
	SetClip(x + 2, y + 1, x + w - 2, y + h - 1);
	if (icon)
		DrawIcon(item->Icon, x + (w - ICONWIDTH) / 2, y + (h - ICONHEIGHT) / 2);
	else
	{
		const char* s = item->Text;
		FitW = w - 12;
		DrawLabel(item, x + (w - LabelW(item, s)) / 2, y + (h - FontH(item)) / 2, s, fg, false);
		FitW = 0;
	}
	SetClip(0, 0, CW, CH);
	if (FocusRing && FocusId == IndexOf(item) && !dis) ShapeFill(x - 1, y - 1, w + 2, h + 2, r + 1, 2.0f, def ? TH.onSurface : TH.primary);
}

// a check box (a rounded square), a radio button (a circle) or a switch
void MCheck(WINITEM* item, int x, int y, bool radio)
{
	bool dis = item->Disable != 0;
	int w = item->Width, h = item->Height;
	Fill(x, y, w, h, ColBack(item));
	DWORD on = dis ? Dim(TH.onSurface) : TH.primary;
	DWORD off = dis ? Dim(TH.onSurface) : TH.onSurfaceVariant;
	int bs = h - 4;
	if (bs > 20) bs = 20;
	if (bs < 14) bs = 14;
	if (bs > h) bs = h;
	int by = y + (h - bs) / 2, tx;
	bool checked = item->Check != 0;
	if (radio)
	{
		float cx = x + bs * 0.5f, cy = by + bs * 0.5f, R = bs * 0.5f;
		MDisc(cx, cy, R, checked ? on : off, 2.0f);
		if (checked) MDisc(cx, cy, R * 0.5f, on);
		tx = x + bs + 6;
	}
	else if (SkinSwitches)
	{
		int sh = bs + 4;
		if (sh > h) sh = h;
		int sw = sh * 3 / 2, sy = y + (h - sh) / 2;
		float r = sh * 0.5f;
		if (checked)
		{
			ShapeFill(x, sy, sw, sh, r, 0, on);
			MDisc(x + sw - r, sy + r, r * 0.72f, dis ? TH.surface : TH.onPrimary);
		}
		else
		{
			ShapeFill(x, sy, sw, sh, r, 0, TH.containerHighest);
			ShapeFill(x, sy, sw, sh, r, 2.0f, off);
			MDisc(x + r, sy + r, r * 0.5f, off);
		}
		tx = x + sw + 6;
	}
	else
	{
		if (checked || item->Check3)
		{
			ShapeFill(x, by, bs, bs, 2.5f, 0, on);
			DWORD mark = dis ? TH.surface : TH.onPrimary;
			float t = bs * 0.12f + 0.8f;
			if (checked)
			{
				MLine(x + bs * 0.24f, by + bs * 0.52f, x + bs * 0.43f, by + bs * 0.72f, t, mark);
				MLine(x + bs * 0.43f, by + bs * 0.72f, x + bs * 0.77f, by + bs * 0.30f, t, mark);
			}
			else MLine(x + bs * 0.25f, by + bs * 0.5f, x + bs * 0.75f, by + bs * 0.5f, t, mark);
		}
		else ShapeFill(x, by, bs, bs, 2.5f, 2.0f, off);
		tx = x + bs + 8;
	}
	if (!dis) Ripple(C(item), x, y, w, h, h * 0.5f, on);
	SetClip(x, y, x + w, y + h);
	const char* s = item->Text;
	FitW = x + w - tx - 2;
	DrawLabel(item, tx, y + (h - FontH(item)) / 2, s, dis ? Dim(TH.onSurface) : ColText(item), false);
	SetClip(0, 0, CW, CH);
	if (FocusRing && FocusId == IndexOf(item) && !dis)
	{
		int fw = tx - x + LabelW(item, s) + 6;
		ShapeFill(x, y, fw > w ? w : fw, h, 6, 2.0f, TH.primary);
	}
	FitW = 0;
}

// a group of controls: an outlined card with the title in the line
void MGroup(WINITEM* item, int x, int y)
{
	int th = FontH(item), w = item->Width, h = item->Height;
	ShapeFill(x, y + th / 2, w, h - th / 2, 12, 1.0f, TH.outlineVariant);
	const char* s = item->Text;
	if (*s)
	{
		int tw = LabelW(item, s);
		Fill(x + 10, y, tw + 8, th, ColBack(item));
		DWORD col = ColText(item);
		if (col == TH.onSurface) col = TH.onSurfaceVariant;
		DrawLabel(item, x + 14, y, s, col, false);
	}
}

// an outlined field (edit boxes, lists, combo boxes)
void MField(WINITEM* item, int x, int y, int w, int h, bool focused, bool border, float r = 4)
{
	ShapeFill(x, y, w, h, r, 0, ColBack(item));
	if (border)
		ShapeFill(x, y, w, h, r, focused ? 2.0f : 1.0f, item->Disable ? TH.outlineVariant : (focused ? TH.primary : TH.outline));
}

// the arrow of a scroll bar or a combo box (dir 0 up, 1 down, 2 left, 3 right)
void MChevron(float cx, float cy, int dir, float s, float t, DWORD col)
{
	float a = s * 0.5f, b = s * 0.28f;
	switch (dir)
	{
	case 0: MLine(cx - a, cy + b, cx, cy - b, t, col); MLine(cx, cy - b, cx + a, cy + b, t, col); break;
	case 1: MLine(cx - a, cy - b, cx, cy + b, t, col); MLine(cx, cy + b, cx + a, cy - b, t, col); break;
	case 2: MLine(cx + b, cy - a, cx - b, cy, t, col); MLine(cx - b, cy, cx + b, cy + a, t, col); break;
	default: MLine(cx - b, cy - a, cx + b, cy, t, col); MLine(cx + b, cy, cx - b, cy + a, t, col); break;
	}
}

void MArrowButton(int x, int y, int w, int h, int dir, bool pressed)
{
	if (pressed) ShapeFill(x + 1, y + 1, w - 2, h - 2, (w < h ? w : h) * 0.5f - 1, 0, StateLayer(TH.surface, TH.onSurface));
	MChevron(x + w * 0.5f, y + h * 0.5f, dir, 8, 1.8f, TH.onSurfaceVariant);
}

void MScrollBar(int x, int y, int w, int h, bool vert, double pos, double page, bool enabled)
{
	Fill(x, y, w, h, TH.surface);
	int len = vert ? h : w;
	MArrowButton(x, y, vert ? w : SBW, vert ? SBW : h, vert ? 0 : 2, false);
	MArrowButton(vert ? x : x + w - SBW, vert ? y + h - SBW : y, vert ? w : SBW, vert ? SBW : h, vert ? 1 : 3, false);
	int area = len - 2 * SBW;
	if (area < 8 || !enabled) return;
	int thumb = (int)(area * page);
	if (thumb < 12) thumb = 12;
	if (thumb > area) thumb = area;
	int off = (int)((area - thumb) * pos + 0.5);
	DWORD col = MixCol(TH.surface, TH.outline, 190);
	if (vert) ShapeFill(x + (w - 6) / 2, y + SBW + off, 6, thumb, 3, 0, col);
	else ShapeFill(x + SBW + off, y + (h - 6) / 2, thumb, 6, 3, 0, col);
}

// a combo box: the field and the arrow (the text is drawn by the caller)
void MCombo(WINITEM* item, int x, int y, int h, bool open, bool focused)
{
	MField(item, x, y, item->Width, h, focused || open, true);
	MChevron(x + item->Width - SBW * 0.5f - 4, y + h * 0.5f, open ? 0 : 1, 9, 1.8f, item->Disable ? Dim(TH.onSurface) : TH.onSurfaceVariant);
}

// a slider: the active part of the track is primary, the rest is tonal; the position is the one of the classic thumb
void MTrack(WINITEM* item, int x, int y, bool vert)
{
	Ctl* c = C(item);
	bool dis = item->Disable != 0;
	Fill(x, y, item->Width, item->Height, ColBack(item));
	int len = vert ? item->Height : item->Width, thumbL = 11;
	int span = len - thumbL - 8, off = 4 + (span * c->Pos) / 100;
	int center = off + thumbL / 2;
	DWORD act = dis ? Dim(TH.onSurface) : TH.primary;
	DWORD ina = dis ? MixCol(TH.surface, TH.onSurface, 31) : TH.secondaryContainer;
	if (!vert)
	{
		int cy = y + item->Height / 2;
		ShapeFill(x + 4, cy - 2, center - 4, 4, 2, 0, act);
		ShapeFill(x + center, cy - 2, item->Width - 4 - center, 4, 2, 0, ina);
		MDisc(x + center + 0.0f, cy + 0.0f, 8, act);
	}
	else
	{
		int cx = x + item->Width / 2;
		ShapeFill(cx - 2, y + 4, 4, center - 4, 2, 0, act);
		ShapeFill(cx - 2, y + center, 4, item->Height - 4 - center, 2, 0, ina);
		MDisc(cx + 0.0f, y + center + 0.0f, 8, act);
	}
}

void MProgress(WINITEM* item, int x, int y)
{
	Ctl* c = C(item);
	Fill(x, y, item->Width, item->Height, ColBack(item));
	int ph = item->Height < 8 ? item->Height : 8, py = y + (item->Height - ph) / 2;
	ShapeFill(x, py, item->Width, ph, ph * 0.5f, 0, TH.secondaryContainer);
	int n = (item->Width * c->Pos) / 100;
	if (n > 0) ShapeFill(x, py, n, ph, ph * 0.5f, 0, TH.primary);
}

// primary tabs: the labels over a line, the selected one with an indicator
void MTabs(WINITEM* item, int x, int y)
{
	Ctl* c = C(item);
	int th = FontH(item) + 8;
	Fill(x, y, item->Width, item->Height, SkinBack(C_FACE));
	Fill(x, y + th - 1, item->Width, 1, TH.outlineVariant);
	int cx = x + 2;
	for (int i = 0; i < (int)c->Lines.size(); i++)
	{
		int tw = TextW(item, c->Lines[i].c_str()) + 16;
		bool sel = (i == c->Sel);
		Text(item, cx + 8, y + 4, c->Lines[i].c_str(), -1, sel ? TH.primary : TH.onSurfaceVariant);
		if (sel) ShapeFill(cx + 4, y + th - 3, tw - 8, 3, 1.5f, 0, TH.primary);
		cx += tw;
	}
}

// a window of the program: a surface with a thin line, the caption is a bar of the container color
void MWindowFrame(WINITEM* item, int id)
{
	int b, cap;
	FrameSizes(item, &b, &cap);
	int x = item->Left, y = item->Top, w = item->Width, h = item->Height;
	Fill(x, y, w, h, SkinBack(Rgb(item->FontBack)));
	if (b > 0)
	{
		Fill(x, y, w, h, TH.surface);
		Rect(x, y, w, h, TH.outlineVariant);
	}
	if (cap > 0)
	{
		bool active = (id == DialogParent);
		Fill(x + b, y + b, w - 2 * b, cap - 1, active ? TH.containerHigh : TH.container);
		SetClip(x + b, y + b, x + w - b - cap, y + b + cap);
		Text(item, x + b + 8, y + b + 1, item->Text, -1, TH.onSurface);
		SetClip(0, 0, CW, CH);
		if (item->MayClose)
		{
			float cx = x + w - b - cap + 2 + (cap - 5) * 0.5f, cy = y + b + 2 + (cap - 5) * 0.5f;
			MLine(cx - 4, cy - 4, cx + 4, cy + 4, 1.6f, TH.onSurfaceVariant);
			MLine(cx - 4, cy + 4, cx + 4, cy - 4, 1.6f, TH.onSurfaceVariant);
		}
	}
	int ox, oy;
	ClientOrigin(id, &ox, &oy);
	Fill(ox, oy, item->ClientWidth, item->ClientHeight, SkinBack(Rgb(item->FontBack)));
}
