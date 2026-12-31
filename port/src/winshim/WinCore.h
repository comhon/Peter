// Inside of the shim of the Windows API for the editor: the objects behind the handles, and the plain interface to the platform
// (a screen of pixels and a stream of events).  The editor itself sees only the Windows names (WinShim.h); new code of the
// platforms (Android, SDL2, tests) uses the plain interface here (PetUi...) and never the Windows names.
#ifndef WINCORE_H
#define WINCORE_H

#include "WinShim.h"
#include <string>
#include <vector>
#include <map>
#include <deque>

// ----------------------------------------------------------------------------------------------------------------------
// The plain interface to the platform: one screen of 32 bit pixels (0x00RRGGBB) and events.

enum PetUiEventType
{
	PUE_NONE = 0, PUE_QUIT, PUE_MOUSEMOVE, PUE_MOUSEDOWN, PUE_MOUSEUP, PUE_WHEEL, PUE_KEYDOWN, PUE_KEYUP, PUE_CHAR, PUE_RESIZE, PUE_TIMEOUT, PUE_COMMAND
};

struct PetUiEvent
{
	int type;
	int x, y;			// the position of the mouse; the size of the screen for PUE_RESIZE
	int button;			// 1 left, 2 right, 3 middle; the amount of the wheel (+ up) for PUE_WHEEL
	int key;			// the virtual key code of Windows (VK_...)
	unsigned ch;		// the Unicode character of PUE_CHAR
	int mods;			// 1 shift, 2 control, 4 alt
};

bool PetUiOpen(int width, int height, const char* title);			// makes the screen; false = no screen (the shim keeps running without one)
void PetUiClose();
void PetUiScreenSize(int* width, int* height);
void PetUiPresent(const uint32_t* pixels, int width, int height);	// shows the whole picture
bool PetUiWaitEvent(PetUiEvent* ev, int timeoutMs);					// the next event, or PUE_TIMEOUT when nothing came in the time (-1 = wait)
unsigned PetUiTicks();												// milliseconds
void PetUiSetCursor(int shape);										// 0 arrow ... (only a hint)
bool PetUiGetClipboard(std::string* text);
void PetUiSetClipboard(const std::string& text);

// the remote backend (WinUiRemote.cpp): the editor is a process, the application around it shows the screen (PETER_ED_REMOTE)
bool PetRemoteActive();
bool PetRemoteOpen(int width, int height, const char* title);
void PetRemoteClose();
void PetRemoteScreenSize(int* w, int* h);
void PetRemotePresent(const uint32_t* pixels, int width, int height);
bool PetRemoteWait(PetUiEvent* ev, int timeoutMs);
unsigned PetRemoteTicks();
void PetRemoteCursor(int shape);
bool PetRemoteGetClipboard(std::string* text);
void PetRemoteSetClipboard(const std::string& text);
void PetRemoteKeyboard(bool wanted);							// the keyboard of the system is wanted (a text is edited)
void PetRemoteSend(const char* type, const std::string& arg);	// a message to the application (RUN, SHARE ...)

// ----------------------------------------------------------------------------------------------------------------------
// Objects of the drawing

enum PetGdiKind { GDI_BITMAP = 1, GDI_BRUSH, GDI_PEN, GDI_FONT, GDI_PALETTE, GDI_CURSOR, GDI_ICON, GDI_IMAGELIST, GDI_MENU, GDI_ACCEL };

struct PetGdi
{
	int kind;
	bool stock;
	PetGdi(int k);
	virtual ~PetGdi();
};
bool PetIsGdi(const void* p);		// is it a live GDI object (the editor calls DeleteObject with a DC, which Windows refuses)

struct PetBitmap : PetGdi
{
	int w, h;
	int bpp;							// the depth it was made with (1, 4, 8, 24, 32)
	std::vector<uint32_t> px;			// top-down, 0xAARRGGBB; alpha 0 only for the transparent part of icons and cursors
	std::vector<RGBQUAD> pal;			// the color table of a bitmap with a palette (for the reading back)
	PetBitmap(int ww = 0, int hh = 0, int b = 32) : PetGdi(GDI_BITMAP), w(ww), h(hh), bpp(b), px((size_t)ww * hh, 0xff000000u) {}
};

struct PetBrush : PetGdi
{
	COLORREF color; bool hollow; PetBitmap* pattern;
	PetBrush() : PetGdi(GDI_BRUSH), color(0), hollow(false), pattern(NULL) {}
};

struct PetPen : PetGdi
{
	int style, width; COLORREF color;
	PetPen() : PetGdi(GDI_PEN), style(0), width(1), color(0) {}
};

struct PetFont : PetGdi
{
	LOGFONTA lf;
	int face;							// 0 sans, 1 serif, 2 mono
	int style;							// 1 bold, 2 italic
	int pixels;							// the height of the em square in pixels
	int codepage;
	PetFont() : PetGdi(GDI_FONT), face(0), style(0), pixels(11), codepage(0) { memset(&lf, 0, sizeof(lf)); }
};

struct PetPalette : PetGdi
{
	std::vector<PALETTEENTRY> e;
	PetPalette() : PetGdi(GDI_PALETTE) {}
};

struct PetCursor : PetGdi
{
	PetBitmap* image; int hx, hy;
	PetCursor() : PetGdi(GDI_CURSOR), image(NULL), hx(0), hy(0) {}
};

struct PetWnd;

// a device context: a window (or a part of it) or a bitmap
struct PetDC
{
	PetBitmap* bmp;						// the bitmap of a memory context
	PetWnd* wnd;						// the window of a window context
	int ox, oy;							// the position of the origin in the pixels of the target
	RECT clip;							// in the pixels of the target
	PetBrush* brush; PetPen* pen; PetFont* font; PetPalette* pal;
	COLORREF textColor, bkColor;
	int bkMode, textAlign, rop2;
	int px, py;							// the current position of the pen
	PetDC() : bmp(NULL), wnd(NULL), ox(0), oy(0), brush(NULL), pen(NULL), font(NULL), pal(NULL), textColor(0), bkColor(0xffffff),
		bkMode(2), textAlign(0), rop2(13), px(0), py(0) { clip.left = clip.top = 0; clip.right = clip.bottom = 0x7fffffff; }
};

// ----------------------------------------------------------------------------------------------------------------------
// the drawing (WinGdi.cpp); the target is a pixel buffer
struct PetTarget { uint32_t* px; int w, h; };
PetTarget PetDCTarget(PetDC* dc);
uint32_t PetColor(COLORREF c);								// COLORREF -> 0xAARRGGBB
void PetFill(PetDC* dc, int x, int y, int w, int h, COLORREF color);
void PetDrawTextRaw(PetDC* dc, int x, int y, const char* text, int len, COLORREF fg, bool opaque);
int PetTextWidthRaw(PetFont* font, const char* text, int len);
void PetFontMetrics(PetFont* font, int* ascent, int* descent, int* height, int* avgwidth);
PetBitmap* PetBitmapFromDIB(const BITMAPINFO* bi, const void* bits, int usage);
PetBitmap* PetBitmapFromFile(const unsigned char* data, size_t size, bool isIcon, int* hotX, int* hotY);	// .bmp, .ico, .cur
void PetBlend(PetTarget t, int x, int y, const PetBitmap* src, int sx, int sy, int w, int h, const RECT& clip, bool keyed);

// ----------------------------------------------------------------------------------------------------------------------
// Resources (WinRes.cpp)
struct PetResFile { const char* type; int id; const unsigned char* begin; const unsigned char* end; };
struct PetDlgControl { const char* cls; const char* text; int textId; int id; DWORD style; DWORD exstyle; int x, y, w, h; };
struct PetDlgTemplate
{
	int id; DWORD style, exstyle; int x, y, w, h; const char* caption; const char* font; int fontSize; const PetDlgControl* ctl;
};
struct PetAccel { int tableId; int key; int cmd; int flags; };
const PetDlgTemplate* PetFindDialog(int id);
const PetResFile* PetFindResFile(const char* type, int id);


// ----------------------------------------------------------------------------------------------------------------------
// Windows, menus and messages (WinWnd.cpp)

struct PetMenuItem
{
	UINT id;				// the identifier of a command
	UINT type;				// MFT_*
	UINT state;				// MFS_*
	std::string text;
	struct PetMenu* sub;	// a popup menu
	ULONG_PTR data;
	PetMenuItem() : id(0), type(0), state(0), sub(NULL), data(0) {}
};
struct PetMenu : PetGdi
{
	std::vector<PetMenuItem> items;
	bool popup;
	PetMenu(bool p = false) : PetGdi(GDI_MENU), popup(p) {}
};

struct PetWnd
{
	std::string cls;
	WNDPROC proc;				// the current window procedure (it can be replaced by the program)
	DWORD style, exstyle;
	RECT rc;					// the position of the window: relative to the client area of the parent, a top-level window in the desktop
	PetWnd* parent;
	PetWnd* owner;
	std::vector<PetWnd*> kids;	// the child windows, the lowest first
	UINT_PTR id;
	std::string text;
	LONG_PTR user;
	std::vector<char> extra;
	bool visible, enabled, dead, erase, hasInval, zoomed, created;
	RECT inval;
	PetMenu* menu;
	void* ctl;					// the state of a control of the system (WinCtl.cpp)
	PetFont* font;
	PetBitmap* surf;			// the picture of a top-level window (the frame and the client area)
	HINSTANCE inst;
	bool dialog;				// DialogBoxParam: the window is a dialog
	DLGPROC dlgProc;
	INT_PTR dlgResult;
	bool dlgEnded;
	HWND dlgDefault;
	PetWnd() : proc(NULL), style(0), exstyle(0), parent(NULL), owner(NULL), id(0), user(0), visible(false), enabled(true), dead(false), erase(false), hasInval(false),
		zoomed(false), created(false), menu(NULL), ctl(NULL), font(NULL), surf(NULL), inst(NULL), dialog(false), dlgProc(NULL), dlgResult(0), dlgEnded(false), dlgDefault(NULL)
	{ rc.left = rc.top = rc.right = rc.bottom = 0; inval = rc; }
};

inline PetWnd* W(HWND h) { return (PetWnd*)h; }
bool PetWndValid(PetWnd* w);
PetWnd* PetTop(PetWnd* w);							// the top-level window
void PetClientOffset(PetWnd* w, int* l, int* t);	// the position of the client area in the window (the frame, the caption, the menu)
void PetClientSize(PetWnd* w, int* cw, int* ch);
void PetAbsClient(PetWnd* w, int* x, int* y);		// the position of the client area in the surface of its top-level window
void PetInvalidate(PetWnd* w, const RECT* r, bool erase);	// r in the client area, NULL = everything
void PetFlushPaint();								// sends WM_PAINT to the windows with something to draw and shows the screen
PetWnd* PetWindowAt(int sx, int sy, int* lx, int* ly);		// the window under a point of the desktop, the point in its client area
void PetPump(bool wait);							// handles the events of the platform and the timers (one step of the message loop)
void PetSendNotify(PetWnd* from, UINT code, void* hdr = NULL);	// WM_NOTIFY (or WM_COMMAND for the old controls) to the parent
LRESULT PetCallProc(PetWnd* w, UINT msg, WPARAM wp, LPARAM lp);
bool PetRegisterBuiltinClasses();					// WinCtl.cpp: BUTTON, STATIC, EDIT ...
void PetCtlDestroy(PetWnd* w);
PetDC* PetNewWindowDC(PetWnd* w, bool clientOnly = true);
void PetFreeDC(PetDC* dc);
void PetDrawMenuBar(PetWnd* w);
int PetTrackMenu(PetWnd* owner, PetMenu* menu, int x, int y, int bar);	// the modal menu: the identifier of the command (0 = none)
HWND PetCreateControl(PetWnd* parent, const char* cls, const char* text, DWORD style, DWORD exstyle, int x, int y, int w, int h, int id);
DWORD PetSysColor(int i);
extern PetWnd* PetFocus;
extern PetWnd* PetCapture;
extern PetWnd* PetActive;
PetFont* PetDefaultFont();
PetFont* PetDialogFont();
bool PetKeyDown(int vk);
bool PetUiFullscreenFrames();
void PetFrameSizes(PetWnd* w, int* border, int* caption, int* menu);
COLORREF PetSysColorRGB(int i);
bool PetAddClass(const char* name, WNDPROC proc, UINT style, HBRUSH bg);
void PetPaintNc(PetWnd* w);
void PetScreenSize(int* w, int* h);
const uint32_t* PetScreenPixels(int* w, int* h);
void PetPresentScreen();
void PetClipboardSet(const std::string& s);
std::string PetClipboardGet();
const PetAccel* PetAccelList();
void PetHover(PetWnd* target, int lx, int ly, int sx, int sy);	// the pointer moved: the tooltips (WinBar.cpp)
void PetHoverCancel();
void PetOverlaySet(int slot, int x, int y, PetBitmap* bmp);	// a picture over the desktop (WinMenu.cpp)

#endif
