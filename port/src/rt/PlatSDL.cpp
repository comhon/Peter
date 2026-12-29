// The platform layer on SDL2 (Linux, Windows): the window and its display, the keyboard and the mouse, the timer, the message boxes.
// The display is a buffer of the runtime (0x00RRGGBB); the window shows it through its surface, together with the picture of the 3D
// renderer (PlatOverlay) and the controls of the program (Widget.cpp).  The sound is in PlatAudioSDL.cpp, the hardware 3D in
// PlatGLSDL.cpp.  Environment: SDL_VIDEODRIVER, SDL_AUDIODRIVER (SDL's own); PETER_SCALE is not used, the window is the client
// area of the program, as it was in Windows, and the runtime scales the picture itself when the window is resized.
#define SDL_MAIN_HANDLED
#include <SDL.h>
#include "Main.h"
#include <vector>
#include <string>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "PlatIcon.inc"

namespace
{
	SDL_Window*				Wnd = NULL;
	bool					VideoOk = false;
	bool					Created = false;
	int						WinW = 640, WinH = 480;
	std::vector<DWORD>		Screen;				// 0x00RRGGBB, rows from the top
	std::vector<DWORD>		Frame;				// what is shown: the screen with the 3D picture and the controls
	std::vector<DWORD>		Overlay;			// the picture of the 3D renderer
	int						OvLeft = 0, OvTop = 0, OvW = 0, OvH = 0;
	bool					Full = false;
	bool					Dirty = false;
	DWORD					LastPresent = 0;
	int						MPosX = 0, MPosY = 0, Buttons = 0;
	bool					Keys[256];
	bool					ScrollOn = false, InsertOn = false;
	bool					Quit = false;

	int						TimerMs = 0;
	__int64					NextTick = 0;
	bool					TickPending = false;

	// UTF-8 of a text in the code page of the program (for the titles and the messages)
	std::string Utf8(const char* text)
	{
		std::string res;
		if (!text) return res;
		int len = (int)strlen(text);
		std::vector<WCHAR> w(len + 2);
		int n = PlatMultiToWide(CodePage ? (int)CodePage : PlatCodePage(), text, len, &w[0], len + 1);
		for (int i = 0; i < n; i++)
		{
			unsigned c = w[i];
			if (c >= 0xd800 && c < 0xdc00 && i + 1 < n && w[i + 1] >= 0xdc00 && w[i + 1] < 0xe000)
			{
				c = 0x10000 + ((c - 0xd800) << 10) + (w[i + 1] - 0xdc00);
				i++;
			}
			if (c < 0x80) res += (char)c;
			else if (c < 0x800) { res += (char)(0xc0 | (c >> 6)); res += (char)(0x80 | (c & 63)); }
			else if (c < 0x10000) { res += (char)(0xe0 | (c >> 12)); res += (char)(0x80 | ((c >> 6) & 63)); res += (char)(0x80 | (c & 63)); }
			else { res += (char)(0xf0 | (c >> 18)); res += (char)(0x80 | ((c >> 12) & 63)); res += (char)(0x80 | ((c >> 6) & 63)); res += (char)(0x80 | (c & 63)); }
		}
		return res;
	}

	// a typed text (UTF-8) as characters of the code page of the program
	void TypeText(const char* utf8)
	{
		std::vector<WCHAR> w;
		const unsigned char* s = (const unsigned char*)utf8;
		while (*s)
		{
			unsigned c = *s++;
			int more = 0;
			if (c >= 0xf0) { c &= 7; more = 3; }
			else if (c >= 0xe0) { c &= 15; more = 2; }
			else if (c >= 0xc0) { c &= 31; more = 1; }
			else if (c >= 0x80) continue;
			while (more-- > 0 && (*s & 0xc0) == 0x80) c = (c << 6) | (*s++ & 63);
			if (c >= 0x10000) { c -= 0x10000; w.push_back((WCHAR)(0xd800 + (c >> 10))); w.push_back((WCHAR)(0xdc00 + (c & 0x3ff))); }
			else w.push_back((WCHAR)c);
		}
		if (w.empty()) return;
		std::vector<char> out(w.size() * 4 + 4);
		int n = PlatWideToMulti(CodePage ? (int)CodePage : PlatCodePage(), &w[0], (int)w.size(), &out[0], (int)out.size());
		for (int i = 0; i < n; i++) OnPlatChar((unsigned char)out[i]);
	}

	void Resize(int w, int h)
	{
		if (w < 1) w = 1;
		if (h < 1) h = 1;
		if ((w == WinW) && (h == WinH) && !Screen.empty()) return;
		WinW = w; WinH = h;
		Screen.assign((size_t)w * h, 0);
		Dirty = true;
	}

	// the size of the window as it is now: the window system does a change (a new size, maximize, full screen) a little later,
	// so wait (at most 150 ms) until the window has the wanted size, or, when the wanted size is not known (0), until it stops changing
	void SyncSize(int wantW = 0, int wantH = 0)
	{
		if (!Wnd) return;
		int w, h, lastW = -1, lastH = -1, same = 0;
		for (int i = 0; i < 30; i++)
		{
			SDL_PumpEvents();
			SDL_GetWindowSize(Wnd, &w, &h);
			if (wantW > 0) { if (w == wantW && h == wantH) break; }
			else
			{
				if (w == lastW && h == lastH) { if (++same >= 6) break; } else same = 0;
				lastW = w; lastH = h;
			}
			SDL_Delay(5);
		}
		SDL_GetWindowSize(Wnd, &w, &h);
		Resize(w, h);
	}

	void PresentNow()
	{
		if (!Wnd || !Created) return;
		Dirty = false;
		LastPresent = SDL_GetTicks();
		SDL_Surface* s = SDL_GetWindowSurface(Wnd);
		if (!s) return;

		Frame = Screen;
		for (int y = 0; y < OvH; y++)
		{
			int dy = OvTop + y;
			if (dy < 0 || dy >= WinH) continue;
			for (int x = 0; x < OvW; x++)
			{
				int dx = OvLeft + x;
				if (dx < 0 || dx >= WinW) continue;
				Frame[(size_t)dy * WinW + dx] = Overlay[(size_t)y * OvW + x] & 0xffffff;
			}
		}
		WidgetCompose(Frame.data(), WinW, WinH);

		// PETER_SDLDUMP=file.ppm: what is shown is also written to a file (for tests)
		static const char* dump = getenv("PETER_SDLDUMP");
		if (dump && *dump)
		{
			std::string tmp = std::string(dump) + ".tmp";
			FILE* f = fopen(tmp.c_str(), "wb");
			if (f)
			{
				fprintf(f, "P6\n%d %d\n255\n", WinW, WinH);
				std::vector<unsigned char> row(WinW * 3);
				for (int y = 0; y < WinH; y++)
				{
					for (int x = 0; x < WinW; x++)
					{
						DWORD c = Frame[(size_t)y * WinW + x];
						row[x*3+0] = (unsigned char)(c >> 16); row[x*3+1] = (unsigned char)(c >> 8); row[x*3+2] = (unsigned char)c;
					}
					fwrite(row.data(), 1, row.size(), f);
				}
				fclose(f);
				rename(tmp.c_str(), dump);
			}
		}

		SDL_Surface* src = SDL_CreateRGBSurfaceWithFormatFrom(Frame.data(), WinW, WinH, 32, WinW * 4, SDL_PIXELFORMAT_XRGB8888);
		if (src)
		{
			SDL_BlitSurface(src, NULL, s, NULL);
			SDL_FreeSurface(src);
		}
		SDL_UpdateWindowSurface(Wnd);
	}

	// Windows virtual key of a key of SDL (ext = the key is an extended one: it was on the grey part of the keyboard)
	int MapKey(const SDL_KeyboardEvent& k, bool* ext)
	{
		*ext = false;
		SDL_Keycode sym = k.keysym.sym;
		SDL_Scancode sc = k.keysym.scancode;
		bool num = (k.keysym.mod & KMOD_NUM) != 0;

		if (sym >= 'a' && sym <= 'z') return 'A' + (sym - 'a');
		if (sc >= SDL_SCANCODE_A && sc <= SDL_SCANCODE_Z) return 'A' + (sc - SDL_SCANCODE_A);
		if (sc >= SDL_SCANCODE_1 && sc <= SDL_SCANCODE_9) return '1' + (sc - SDL_SCANCODE_1);
		if (sc == SDL_SCANCODE_0) return '0';
		if (sc >= SDL_SCANCODE_F1 && sc <= SDL_SCANCODE_F12) return 0x70 + (sc - SDL_SCANCODE_F1);
		if (sc >= SDL_SCANCODE_F13 && sc <= SDL_SCANCODE_F24) return 0x7c + (sc - SDL_SCANCODE_F13);

		switch (sc)
		{
		case SDL_SCANCODE_RETURN:		return 0x0d;
		case SDL_SCANCODE_ESCAPE:		return 0x1b;
		case SDL_SCANCODE_BACKSPACE:	return 0x08;
		case SDL_SCANCODE_TAB:			return 0x09;
		case SDL_SCANCODE_SPACE:		return 0x20;
		case SDL_SCANCODE_MINUS:		return 0xbd;
		case SDL_SCANCODE_EQUALS:		return 0xbb;
		case SDL_SCANCODE_LEFTBRACKET:	return 0xdb;
		case SDL_SCANCODE_RIGHTBRACKET:	return 0xdd;
		case SDL_SCANCODE_BACKSLASH:	return 0xdc;
		case SDL_SCANCODE_NONUSHASH:	return 0xdc;
		case SDL_SCANCODE_SEMICOLON:	return 0xba;
		case SDL_SCANCODE_APOSTROPHE:	return 0xde;
		case SDL_SCANCODE_GRAVE:		return 0xc0;
		case SDL_SCANCODE_COMMA:		return 0xbc;
		case SDL_SCANCODE_PERIOD:		return 0xbe;
		case SDL_SCANCODE_SLASH:		return 0xbf;
		case SDL_SCANCODE_NONUSBACKSLASH: return 0xe2;
		case SDL_SCANCODE_CAPSLOCK:		return 0x14;
		case SDL_SCANCODE_PRINTSCREEN:	*ext = true; return 0x2c;
		case SDL_SCANCODE_SCROLLLOCK:	return 0x91;
		case SDL_SCANCODE_PAUSE:		return 0x13;
		case SDL_SCANCODE_INSERT:		*ext = true; return 0x2d;
		case SDL_SCANCODE_HOME:			*ext = true; return 0x24;
		case SDL_SCANCODE_PAGEUP:		*ext = true; return 0x21;
		case SDL_SCANCODE_DELETE:		*ext = true; return 0x2e;
		case SDL_SCANCODE_END:			*ext = true; return 0x23;
		case SDL_SCANCODE_PAGEDOWN:		*ext = true; return 0x22;
		case SDL_SCANCODE_RIGHT:		*ext = true; return 0x27;
		case SDL_SCANCODE_LEFT:			*ext = true; return 0x25;
		case SDL_SCANCODE_DOWN:			*ext = true; return 0x28;
		case SDL_SCANCODE_UP:			*ext = true; return 0x26;
		case SDL_SCANCODE_NUMLOCKCLEAR:	*ext = true; return 0x90;
		case SDL_SCANCODE_KP_DIVIDE:	*ext = true; return 0x6f;
		case SDL_SCANCODE_KP_MULTIPLY:	return 0x6a;
		case SDL_SCANCODE_KP_MINUS:		return 0x6d;
		case SDL_SCANCODE_KP_PLUS:		return 0x6b;
		case SDL_SCANCODE_KP_ENTER:		*ext = true; return 0x0d;
		case SDL_SCANCODE_KP_1:			return num ? 0x61 : 0x23;
		case SDL_SCANCODE_KP_2:			return num ? 0x62 : 0x28;
		case SDL_SCANCODE_KP_3:			return num ? 0x63 : 0x22;
		case SDL_SCANCODE_KP_4:			return num ? 0x64 : 0x25;
		case SDL_SCANCODE_KP_5:			return num ? 0x65 : 0x0c;
		case SDL_SCANCODE_KP_6:			return num ? 0x66 : 0x27;
		case SDL_SCANCODE_KP_7:			return num ? 0x67 : 0x24;
		case SDL_SCANCODE_KP_8:			return num ? 0x68 : 0x26;
		case SDL_SCANCODE_KP_9:			return num ? 0x69 : 0x21;
		case SDL_SCANCODE_KP_0:			return num ? 0x60 : 0x2d;
		case SDL_SCANCODE_KP_PERIOD:	return num ? 0x6e : 0x2e;
		case SDL_SCANCODE_APPLICATION:	*ext = true; return 0x5d;
		case SDL_SCANCODE_LGUI:			*ext = true; return 0x5b;
		case SDL_SCANCODE_RGUI:			*ext = true; return 0x5c;
		case SDL_SCANCODE_LSHIFT:		return 0x10;
		case SDL_SCANCODE_RSHIFT:		return 0x10;
		case SDL_SCANCODE_LCTRL:		return 0x11;
		case SDL_SCANCODE_RCTRL:		*ext = true; return 0x11;
		case SDL_SCANCODE_LALT:			return 0x12;
		case SDL_SCANCODE_RALT:			*ext = true; return 0x12;
		default: break;
		}
		return 0;
	}

	// the keys that have a left and a right variant: the states of the three generic keys and of both variants
	void SetModifier(SDL_Scancode sc, bool down)
	{
		int generic = 0, side = 0;
		switch (sc)
		{
		case SDL_SCANCODE_LSHIFT: generic = 0x10; side = 0xa0; break;
		case SDL_SCANCODE_RSHIFT: generic = 0x10; side = 0xa1; break;
		case SDL_SCANCODE_LCTRL:  generic = 0x11; side = 0xa2; break;
		case SDL_SCANCODE_RCTRL:  generic = 0x11; side = 0xa3; break;
		case SDL_SCANCODE_LALT:   generic = 0x12; side = 0xa4; break;
		case SDL_SCANCODE_RALT:   generic = 0x12; side = 0xa5; break;
		default: return;
		}
		Keys[side] = down;
		Keys[generic] = Keys[(generic - 0x10) * 2 + 0xa0] || Keys[(generic - 0x10) * 2 + 0xa1];
	}

	void ReleaseAll()
	{
		memset(Keys, 0, sizeof(Keys));
		Buttons = 0;
	}

	void OnKey(const SDL_KeyboardEvent& k)
	{
		bool down = (k.type == SDL_KEYDOWN);
		bool ext;
		int vk = MapKey(k, &ext);
		if (vk == 0) return;

		SetModifier(k.keysym.scancode, down);
		if (vk < 0x10 || vk > 0x12) Keys[vk] = down;
		if (down && !k.repeat)
		{
			if (vk == 0x2d) InsertOn = !InsertOn;
			if (vk == 0x91) ScrollOn = !ScrollOn;
		}

		OnPlatKey(vk, down, ext);

		// the characters that the keyboard sends besides the typed ones (as WM_CHAR did)
		if (down)
		{
			bool ctrl = (k.keysym.mod & KMOD_CTRL) != 0;
			bool alt = (k.keysym.mod & KMOD_ALT) != 0;
			if (vk == 0x0d && !ctrl) OnPlatChar(13);
			else if (vk == 0x08) OnPlatChar(8);
			else if (vk == 0x09) OnPlatChar(9);
			else if (vk == 0x1b) OnPlatChar(27);
			else if (ctrl && !alt && vk >= 'A' && vk <= 'Z') OnPlatChar(vk - 'A' + 1);
		}
	}

	void OnMouseEvent(int x, int y, int what)
	{
		static int debug = -1;
		if (debug < 0) debug = getenv("PETER_SDLDEBUG") ? 1 : 0;
		if (debug) fprintf(stderr, "mouse %d %d buttons %d what %d\n", x, y, Buttons, what);
		MPosX = x; MPosY = y;
		OnPlatMouse(x, y, Buttons, what);
		if (debug) fprintf(stderr, "  -> LMouseDown %d LMouseClick %d AppActive %d\n", (int)LMouseDown, (int)LMouseClick, (int)AppActive);
	}

	void OnWindow(const SDL_WindowEvent& w)
	{
		switch (w.event)
		{
		case SDL_WINDOWEVENT_CLOSE:
			OnWinClose(0);
			break;
		case SDL_WINDOWEVENT_SIZE_CHANGED:
			if ((w.data1 != WinW) || (w.data2 != WinH))
			{
				Resize(w.data1, w.data2);
				OnWinSize(0, (SDL_GetWindowFlags(Wnd) & SDL_WINDOW_MAXIMIZED) ? 2 : 0);
			}
			break;
		case SDL_WINDOWEVENT_MINIMIZED:
			OnWinSize(0, 1);
			break;
		case SDL_WINDOWEVENT_RESTORED:
			OnWinSize(0, 0);
			Dirty = true;
			break;
		case SDL_WINDOWEVENT_EXPOSED:
		case SDL_WINDOWEVENT_SHOWN:
			Dirty = true;
			break;
		case SDL_WINDOWEVENT_FOCUS_GAINED:
			OnPlatActivate(TRUE);
			OnPlatFocus();
			break;
		case SDL_WINDOWEVENT_FOCUS_LOST:
			ReleaseAll();
			OnPlatActivate(FALSE);
			break;
		}
	}

	void Handle(const SDL_Event& e)
	{
		static int debug = -1;
		if (debug < 0) debug = getenv("PETER_SDLDEBUG") ? 1 : 0;
		if (debug && e.type != SDL_SYSWMEVENT)
		{
			if (e.type == SDL_WINDOWEVENT) fprintf(stderr, "sdl window event %d (%d, %d)\n", e.window.event, e.window.data1, e.window.data2);
			else fprintf(stderr, "sdl event %x\n", e.type);
		}
		switch (e.type)
		{
		case SDL_QUIT:
			OnWinClose(0);
			break;
		case SDL_WINDOWEVENT:
			OnWindow(e.window);
			break;
		case SDL_KEYDOWN:
		case SDL_KEYUP:
			OnKey(e.key);
			break;
		case SDL_TEXTINPUT:
			TypeText(e.text.text);
			break;
		case SDL_MOUSEMOTION:
			OnMouseEvent(e.motion.x, e.motion.y, PLAT_MOUSE_MOVE);
			break;
		case SDL_MOUSEBUTTONDOWN:
			if (e.button.button == SDL_BUTTON_LEFT) { Buttons |= 1; SDL_CaptureMouse(SDL_TRUE); OnMouseEvent(e.button.x, e.button.y, e.button.clicks >= 2 ? PLAT_MOUSE_LDBL : PLAT_MOUSE_LDOWN); }
			else if (e.button.button == SDL_BUTTON_RIGHT) { Buttons |= 2; SDL_CaptureMouse(SDL_TRUE); OnMouseEvent(e.button.x, e.button.y, e.button.clicks >= 2 ? PLAT_MOUSE_RDBL : PLAT_MOUSE_RDOWN); }
			break;
		case SDL_MOUSEBUTTONUP:
			if (e.button.button == SDL_BUTTON_LEFT) { Buttons &= ~1; OnMouseEvent(e.button.x, e.button.y, PLAT_MOUSE_LUP); }
			else if (e.button.button == SDL_BUTTON_RIGHT) { Buttons &= ~2; OnMouseEvent(e.button.x, e.button.y, PLAT_MOUSE_RUP); }
			if (!Buttons) SDL_CaptureMouse(SDL_FALSE);
			break;
		}
	}
}

// --- the window ---

BOOL PlatCreateWindow(const char* title, int clientWidth, int clientHeight)
{
	if (Created) return TRUE;
	if (!VideoOk)
	{
		SDL_SetHint(SDL_HINT_VIDEO_ALLOW_SCREENSAVER, "1");
		SDL_SetHint(SDL_HINT_MOUSE_FOCUS_CLICKTHROUGH, "1");
		// the surface of the window is drawn by the system itself: with the accelerated framebuffer SDL makes its own OpenGL context and
		// leaves it current, which would take the context of the 3D renderer away from the runtime
		SDL_SetHint(SDL_HINT_FRAMEBUFFER_ACCELERATION, "0");
		if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS | SDL_INIT_TIMER) != 0)
		{
			fprintf(stderr, "SDL: %s\n", SDL_GetError());
			return FALSE;
		}
		VideoOk = true;
	}

	SDL_Rect usable;
	if (SDL_GetDisplayUsableBounds(0, &usable) == 0)
	{
		if (clientWidth > usable.w) clientWidth = usable.w;
		if (clientHeight > usable.h - 40) clientHeight = usable.h - 40;
	}
	if (clientWidth < 64) clientWidth = 64;
	if (clientHeight < 48) clientHeight = 48;

	Wnd = SDL_CreateWindow(Utf8(title).c_str(), SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, clientWidth, clientHeight,
		SDL_WINDOW_HIDDEN | SDL_WINDOW_RESIZABLE);
	if (!Wnd)
	{
		fprintf(stderr, "SDL: %s\n", SDL_GetError());
		return FALSE;
	}
	SDL_SetWindowMinimumSize(Wnd, 64, 48);

	SDL_Surface* icon = SDL_CreateRGBSurfaceWithFormatFrom((void*)PlatIconRGBA, 64, 64, 32, 64 * 4, SDL_PIXELFORMAT_RGBA32);
	if (icon)
	{
		SDL_SetWindowIcon(Wnd, icon);
		SDL_FreeSurface(icon);
	}

	memset(Keys, 0, sizeof(Keys));
	Created = true;
	WinW = 0; WinH = 0;
	Screen.clear();
	Resize(clientWidth, clientHeight);
	SDL_StartTextInput();
	return TRUE;
}

void PlatSetCaption(const char* text)
{
	if (Wnd) SDL_SetWindowTitle(Wnd, Utf8(text).c_str());
}

void PlatShowWindow(int state)
{
	if (!Wnd) return;
	switch (state)
	{
	case PLAT_WIN_HIDE:
		SDL_HideWindow(Wnd);
		break;
	case PLAT_WIN_SHOW:
		SDL_ShowWindow(Wnd);
		SDL_RaiseWindow(Wnd);
		SyncSize();
		Dirty = true;
		break;
	case PLAT_WIN_MAXIMIZE:
		SDL_ShowWindow(Wnd);
		SDL_MaximizeWindow(Wnd);
		SyncSize();
		Dirty = true;
		break;
	case PLAT_WIN_MINIMIZE:
		SDL_MinimizeWindow(Wnd);
		break;
	case PLAT_WIN_RESTORE:
		SDL_RestoreWindow(Wnd);
		SyncSize();
		Dirty = true;
		break;
	}
}

BOOL PlatWindowMaximized()
{
	return Wnd && (SDL_GetWindowFlags(Wnd) & SDL_WINDOW_MAXIMIZED) != 0;
}

void PlatClientSize(int* width, int* height) { *width = WinW; *height = WinH; }

void PlatSetClientSize(int width, int height)
{
	if (width < 1) width = 1;
	if (height < 1) height = 1;
	if (!Wnd) { Resize(width, height); return; }

	// a window never gets bigger than the screen (a program with a huge map asks for a huge window)
	SDL_Rect usable;
	if (SDL_GetDisplayUsableBounds(0, &usable) == 0)
	{
		if (width > usable.w) width = usable.w;
		if (height > usable.h - 40) height = usable.h - 40;
	}

	if (Full || PlatWindowMaximized())
	{
		Resize(WinW, WinH);			// the window keeps its size
		return;
	}

	int x, y;
	SDL_GetWindowPosition(Wnd, &x, &y);
	int cx = x + WinW / 2, cy = y + WinH / 2;
	SDL_SetWindowSize(Wnd, width, height);
	SDL_SetWindowPosition(Wnd, cx - width / 2, cy - height / 2);
	SyncSize(width, height);
}

void PlatWindowRect(int* left, int* top, int* width, int* height)
{
	if (!Wnd) { *left = 0; *top = 0; *width = WinW; *height = WinH; return; }
	int x, y, w, h, bt = 0, bl = 0, bb = 0, br = 0;
	SDL_GetWindowPosition(Wnd, &x, &y);
	SDL_GetWindowSize(Wnd, &w, &h);
	SDL_GetWindowBordersSize(Wnd, &bt, &bl, &bb, &br);
	*left = x - bl;
	*top = y - bt;
	*width = w + bl + br;
	*height = h + bt + bb;
}

BOOL PlatSetFullScreen(BOOL full, int* width, int* height)
{
	if (!Wnd) return FALSE;
	if (SDL_SetWindowFullscreen(Wnd, full ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0) != 0) return FALSE;
	Full = (full != FALSE);
	SyncSize();
	if (width) *width = WinW;
	if (height) *height = WinH;
	return TRUE;
}

int PlatVideoModes(int* width, int* height, int* bits, int max)
{
	int n = 0;
	int count = SDL_GetNumDisplayModes(0);
	for (int i = 0; i < count && n < max; i++)
	{
		SDL_DisplayMode m;
		if (SDL_GetDisplayMode(0, i, &m) != 0) continue;
		int b = SDL_BITSPERPIXEL(m.format);
		if (b < 16) continue;
		bool have = false;
		for (int j = 0; j < n; j++) if (width[j] == m.w && height[j] == m.h) have = true;
		if (have) continue;
		width[n] = m.w; height[n] = m.h; bits[n] = (b == 24) ? 32 : b;
		n++;
	}
	if (n == 0 && max > 0)
	{
		SDL_DisplayMode m;
		if (SDL_GetDesktopDisplayMode(0, &m) == 0) { width[0] = m.w; height[0] = m.h; bits[0] = 32; n = 1; }
	}
	return n;
}

void PlatScreenInfo(int* width, int* height, int* fullWidth, int* fullHeight, int* bits)
{
	SDL_Rect usable, all;
	*width = 1024; *height = 768; *fullWidth = 1024; *fullHeight = 768; *bits = 32;
	if (!VideoOk)
	{
		SDL_SetHint(SDL_HINT_VIDEO_ALLOW_SCREENSAVER, "1");
		SDL_SetHint(SDL_HINT_FRAMEBUFFER_ACCELERATION, "0");
		if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS | SDL_INIT_TIMER) != 0) return;
		VideoOk = true;
	}
	if (SDL_GetDisplayBounds(0, &all) == 0) { *fullWidth = all.w; *fullHeight = all.h; *width = all.w; *height = all.h; }
	if (SDL_GetDisplayUsableBounds(0, &usable) == 0) { *width = usable.w; *height = usable.h; }
	SDL_DisplayMode m;
	if (SDL_GetDesktopDisplayMode(0, &m) == 0)
	{
		int b = SDL_BITSPERPIXEL(m.format);
		*bits = (b == 24 || b == 0) ? 32 : b;
	}
}

void PlatSetTopmost(BOOL top)
{
#if SDL_VERSION_ATLEAST(2, 0, 16)
	if (Wnd) SDL_SetWindowAlwaysOnTop(Wnd, top ? SDL_TRUE : SDL_FALSE);
#endif
}

void PlatSetForeground(BOOL front)
{
	if (Wnd && front) SDL_RaiseWindow(Wnd);
}

void PlatSetCursor(void* cursor) { }

void PlatSetMousePos(int x, int y)
{
	MPosX = x; MPosY = y;
	if (Wnd) SDL_WarpMouseInWindow(Wnd, x, y);
}

void PlatMousePos(int* x, int* y) { *x = MPosX; *y = MPosY; }

void PlatScreenCapture(int x, int y, int width, int height, BYTE* rgb)
{
	// rows from the bottom, 24 bits B,G,R, rounded to 4 bytes per row as a DIB
	int stride = (width * 3 + 3) & ~3;
	for (int r = 0; r < height; r++)
	{
		int sy = y + height - 1 - r;
		BYTE* d = rgb + (size_t)r * stride;
		for (int i = 0; i < width; i++)
		{
			int sx = x + i;
			DWORD c = 0;
			if (sx >= 0 && sx < WinW && sy >= 0 && sy < WinH) c = Screen[(size_t)sy * WinW + sx];
			d[3*i+0] = (BYTE)c; d[3*i+1] = (BYTE)(c >> 8); d[3*i+2] = (BYTE)(c >> 16);
		}
	}
}

BOOL PlatKeyState(int vk)
{
	if (vk == 1) return (Buttons & 1) != 0;
	if (vk == 2) return (Buttons & 2) != 0;
	return (vk >= 0 && vk < 256) ? Keys[vk] : FALSE;
}

BOOL PlatToggleState(int vk)
{
	switch (vk)
	{
	case 0x14: return (SDL_GetModState() & KMOD_CAPS) != 0;
	case 0x90: return (SDL_GetModState() & KMOD_NUM) != 0;
	case 0x91: return ScrollOn;
	case 0x2d: return InsertOn;
	}
	return FALSE;
}

void PlatCloseWindow() { Quit = true; }

// --- the display ---

void PlatBlit(int left, int top, int width, int height, const BYTE* data, int srcLeft, int stride, int bpp, const BYTE* palette)
{
	if (Screen.empty()) return;
	for (int k = 0; k < height; k++)
	{
		int y = top + height - 1 - k;
		if (y < 0 || y >= WinH) continue;
		const BYTE* src = data + (size_t)k * stride;
		DWORD* dst = &Screen[(size_t)y * WinW];
		if (bpp == 8)
		{
			src += srcLeft;
			for (int i = 0; i < width; i++)
			{
				int x = left + i;
				if (x < 0 || x >= WinW) continue;
				const BYTE* p = palette + 4 * src[i];
				dst[x] = ((DWORD)p[2] << 16) | ((DWORD)p[1] << 8) | p[0];
			}
		}
		else
		{
			src += (size_t)srcLeft * 4;
			for (int i = 0; i < width; i++)
			{
				int x = left + i;
				if (x < 0 || x >= WinW) continue;
				const BYTE* p = src + 4 * i;
				dst[x] = ((DWORD)p[2] << 16) | ((DWORD)p[1] << 8) | p[0];
			}
		}
	}
	Dirty = true;
}

void PlatFillRect(int left, int top, int width, int height, DWORD rgb)
{
	for (int y = top; y < top + height; y++)
	{
		if (y < 0 || y >= WinH) continue;
		for (int x = left; x < left + width; x++)
		{
			if (x < 0 || x >= WinW) continue;
			Screen[(size_t)y * WinW + x] = rgb & 0xffffff;
		}
	}
	Dirty = true;
}

void PlatPresent()
{
	Dirty = true;
	if (SDL_GetTicks() - LastPresent >= 8) PresentNow();
}

void PlatOverlay(int left, int top, int width, int height, const DWORD* pixels)
{
	if (!pixels || width <= 0 || height <= 0)
	{
		OvW = OvH = 0;
		Overlay.clear();
	}
	else
	{
		OvLeft = left; OvTop = top; OvW = width; OvH = height;
		Overlay.assign(pixels, pixels + (size_t)width * height);
	}
	Dirty = true;
}

const DWORD* PlatScreen(int* width, int* height)
{
	*width = WinW; *height = WinH;
	return Screen.empty() ? NULL : &Screen[0];
}

// --- the timer and the events ---

void PlatSetTimer(int ms)
{
	TimerMs = ms;
	NextTick = PlatClockNs() + (__int64)ms * 1000000LL;
	TickPending = false;
}

void PlatKillTimer() { TimerMs = 0; TickPending = false; }

BOOL PlatTickPending()
{
	if (TimerMs > 0 && !TickPending && PlatClockNs() >= NextTick) TickPending = true;
	return TickPending;
}

int PlatPump(BOOL wait)
{
	int res = 0;
	SDL_Event e;

	if (Dirty && (!wait || (SDL_GetTicks() - LastPresent >= 8))) PresentNow();

	if (wait)
	{
		// until the next tick of the timer (the events that come meanwhile are handled at once)
		while (!TickPending && !Quit)
		{
			if (TimerMs > 0 && PlatClockNs() >= NextTick) { TickPending = true; break; }
			int ms = 10;
			if (TimerMs > 0)
			{
				__int64 d = NextTick - PlatClockNs();
				ms = (int)((d + 999999) / 1000000);
				if (ms < 1) ms = 1;
			}
			if (Dirty) PresentNow();
			if (SDL_WaitEventTimeout(&e, ms)) Handle(e);
			if (TimerMs <= 0) break;
		}
	}

	while (SDL_PollEvent(&e)) Handle(e);

	if (TimerMs > 0 && !TickPending && PlatClockNs() >= NextTick) TickPending = true;

	if (TickPending)
	{
		TickPending = false;
		__int64 now = PlatClockNs();
		NextTick += (__int64)TimerMs * 1000000LL;
		if (NextTick < now) NextTick = now + (__int64)TimerMs * 1000000LL;
		res |= PLAT_TICK;
		if (WidgetsShown()) Dirty = true;			// the controls change without a drawing of the program
	}

	if (Dirty && (SDL_GetTicks() - LastPresent >= 16)) PresentNow();

	if (Quit)
	{
		res |= PLAT_QUIT;
		Quit = false;
	}
	return res;
}

// --- messages for the user ---

void PlatMessage(const char* title, const char* text)
{
	fprintf(stderr, "%s: %s\n", title ? title : "", text ? text : "");
	if (VideoOk) SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, Utf8(title).c_str(), Utf8(text).c_str(), Wnd);
}

int PlatMessageBox(const char* text, const char* title, int flags)
{
	struct Btn { int id; const char* name; };
	static const Btn ok[] = { { 1, "OK" } };
	static const Btn okcancel[] = { { 1, "OK" }, { 2, "Cancel" } };
	static const Btn abortretryignore[] = { { 3, "Abort" }, { 4, "Retry" }, { 5, "Ignore" } };
	static const Btn yesnocancel[] = { { 6, "Yes" }, { 7, "No" }, { 2, "Cancel" } };
	static const Btn yesno[] = { { 6, "Yes" }, { 7, "No" } };
	static const Btn retrycancel[] = { { 4, "Retry" }, { 2, "Cancel" } };

	const Btn* b = ok; int n = 1;
	switch (flags & 0xf)
	{
	case 1: b = okcancel; n = 2; break;
	case 2: b = abortretryignore; n = 3; break;
	case 3: b = yesnocancel; n = 3; break;
	case 4: b = yesno; n = 2; break;
	case 5: b = retrycancel; n = 2; break;
	}

	int dflt = b[0].id;
	if (!VideoOk || !Wnd)
	{
		fprintf(stderr, "[%s] %s\n", title ? title : "", text ? text : "");
		return dflt;
	}

	SDL_MessageBoxButtonData buttons[3];
	for (int i = 0; i < n; i++)
	{
		buttons[i].flags = (i == 0) ? SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT : 0;
		if (b[i].id == 2 || b[i].id == 7) buttons[i].flags |= SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT;
		buttons[i].buttonid = b[i].id;
		buttons[i].text = b[i].name;
	}

	std::string t = Utf8(title), m = Utf8(text);
	SDL_MessageBoxData d;
	memset(&d, 0, sizeof(d));
	switch (flags & 0xf0)
	{
	case 0x10: d.flags = SDL_MESSAGEBOX_ERROR; break;
	case 0x30: d.flags = SDL_MESSAGEBOX_WARNING; break;
	default: d.flags = SDL_MESSAGEBOX_INFORMATION; break;
	}
	d.window = Wnd;
	d.title = t.c_str();
	d.message = m.c_str();
	d.numbuttons = n;
	d.buttons = buttons;

	int id = dflt;
	if (SDL_ShowMessageBox(&d, &id) != 0) id = dflt;
	ReleaseAll();
	return id;
}
