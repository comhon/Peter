// Shared parts of the controls of the shim (WinCtl*.cpp): drawing helpers and the scroll bar part that the lists, the edit field and the
// standalone scroll bar use.  Not seen by the editor.
#ifndef WINCTLBASE_H
#define WINCTLBASE_H

#include "WinCore.h"
#include "WinSkin.h"

namespace petctl
{
struct Ctl { virtual ~Ctl() {} };

template<class T> inline T* State(PetWnd* w) { return (T*)w->ctl; }

PetFont* FontOf(PetWnd* w);
int TextW(PetFont* f, const std::string& s);
int TextH(PetFont* f);
void DrawStr(PetDC* dc, PetFont* f, int x, int y, const std::string& s, COLORREF c);
void DrawStrClip(PetDC* dc, PetFont* f, int x, int y, const std::string& s, COLORREF c, const RECT& clip);	// clip in logical coordinates
void Cmd(PetWnd* w, UINT code);										// WM_COMMAND to the parent: (id, code), hwnd
void Raised(PetDC* dc, RECT r);										// the 3D edges of the Windows 2000 look
void Sunken(PetDC* dc, RECT r);
void Frame1(PetDC* dc, RECT r, COLORREF c);
void Rect(PetDC* dc, const RECT& r, COLORREF c);
void Dotted(PetDC* dc, RECT r);										// the focus rectangle
void Triangle(PetDC* dc, int cx, int cy, int dir, int size, COLORREF c);	// dir 0 up, 1 down, 2 left, 3 right
std::string StripAmp(const std::string& s, int* ulPos);
void Dither(PetDC* dc, const RECT& r);
inline bool In(const RECT& r, int x, int y) { return x >= r.left && x < r.right && y >= r.top && y < r.bottom; }

// A scroll bar inside of a control: a part of the client area.
struct ScrollPart
{
	bool vert;
	int min, max, page, pos;				// as SCROLLINFO: the position goes from min to max - page + 1
	RECT r;									// in the client area
	int part;								// the pressed part: 0 none, 1 arrow-, 2 arrow+, 3 thumb, 4 page-, 5 page+
	int grab, startPos;
	bool enabled;
	ScrollPart(bool v = true) : vert(v), min(0), max(0), page(0), pos(0), part(0), grab(0), startPos(0), enabled(true) { r.left = r.top = r.right = r.bottom = 0; }
	int Top() const;						// the largest position
	int Length() const { return vert ? r.bottom - r.top : r.right - r.left; }
	int Arrow() const;
	void Thumb(int* from, int* len) const;	// in the pixels along the bar, from its beginning
	int Hit(int x, int y) const;
	void Draw(PetDC* dc) const;
	int PosAt(int mouse) const;				// the position for the thumb moved by the mouse
	void Clamp();
	bool Needed() const { return max - min + 1 > page && page > 0; }
	// the actions of the mouse: gives true when the position changed; code is the SB_ code of the change
	bool Down(int x, int y, int* code);
	bool Move(int x, int y, int* code);
	void Up() { part = 0; }
	bool Repeat(int x, int y, int* code);	// the timer, while the button is down on an arrow or a page
};

// the standard identifiers of the timers of the controls
enum { PETTM_REPEAT = 0x7F01, PETTM_CARET = 0x7F02, PETTM_TIP = 0x7F03, PETTM_SCROLL = 0x7F04, PETTM_EDITLABEL = 0x7F05 };

}

#endif
