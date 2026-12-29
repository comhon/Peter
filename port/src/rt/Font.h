// Text rendering of the runtime: the fonts are built in (Liberation Sans, Serif and Mono: the metrics of Arial, Times New Roman
// and Courier New) and drawn with stb_truetype.  The size of a font is the height of its cell (ascent + descent), as with the
// "height" of a Windows font.
#ifndef FONT_H
#define FONT_H

struct TextBitmap
{
	int		Width;					// width and height of the bitmap in pixels
	int		Height;
	int		Ascent;					// the baseline is at this row
	BYTE*	Alpha;					// coverage 0..255, row after row from the top (NULL = nothing)
};

// the style (PLAT_FONT_* flags of Plat.h), height 0 = 16, width = relative width of the characters (0 = the natural one)
int FontCellHeight(int height);
int FontTextWidth(const WCHAR* text, int len, int height, double width, int flags);
int FontAscent(int height, int flags);

// draws a line of a text into a bitmap (the caller frees Alpha with FontFree)
bool FontRender(const WCHAR* text, int len, int height, double width, int flags, TextBitmap* bmp);
void FontFree(TextBitmap* bmp);

// the convenient version for the controls: the text is in the code page of the program, drawn into a 0x00RRGGBB bitmap with the
// color (anti-aliased), clipped to the rectangle; returns the width of the text
int FontDraw(DWORD* dst, int dstWidth, int dstHeight, int x, int y, const char* text, int len, int height, double width,
	int flags, DWORD color, int clipLeft, int clipTop, int clipRight, int clipBottom);
int FontMeasure(const char* text, int len, int height, double width, int flags);

#endif
