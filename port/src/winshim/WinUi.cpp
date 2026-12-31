// The plain interface to the platform for the shim of the Windows API (WinCore.h): the screen of pixels and the events.
// Two backends in one file: headless (no window, virtual time, input from a script, pictures of the screen into files; for tests) and
// SDL2 (a window, keyboard, mouse, clipboard).  The one used: SDL2 when it is compiled in and PETER_ED_HEADLESS is not set.
//
// The script of the headless backend (PETER_ED_SCRIPT=file), one command in a line, # starts a comment:
//   wait MS            let the time pass
//   move X Y | down X Y [BUTTON] | up X Y [BUTTON] | click X Y [BUTTON] | dblclick X Y | wheel X Y AMOUNT
//   key NAME [MODS]    press and release (NAME: ENTER TAB ESC F1.. A.. 0.. or a number of the virtual key; MODS: letters s c a)
//   keydown NAME | keyup NAME
//   type TEXT          the characters of the text, one by one
//   shot FILE          the picture of the screen as FILE.ppm (PETER_ED_OUT is the directory)
//   size W H           the size of the screen is changed
//   quit
#include <unistd.h>
#include "WinCore.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <sstream>
#include <fstream>

#ifdef PET_ED_SDL2
#include <SDL.h>
#endif

namespace
{
	std::vector<uint32_t>	Shown;							// the last picture
	int						ShownW = 0, ShownH = 0;
	bool					Headless = true;
	std::string				Clip;

	// ------------------------------------------------------------------------------------------------ headless
	struct Cmd { unsigned at; PetUiEvent ev; std::string shot; bool isShot; };
	std::deque<Cmd>			Script;
	unsigned				Virtual = 1000;
	unsigned				ScriptTime = 0;					// when the next command may run
	int						Settle = 0;
	bool					ScriptLoaded = false;
	bool					QuitSent = false;
	unsigned				NextQuit = 3600000;
	int						QuitTries = 0;
	int						HlW = 1280, HlH = 800;
	std::string				OutDir = ".";

	int KeyByName(const std::string& n)
	{
		std::string u;
		for (size_t i = 0; i < n.size(); i++) u += (char)toupper((unsigned char)n[i]);
		static const struct { const char* n; int vk; } t[] = {
			{"ENTER", 13}, {"RETURN", 13}, {"TAB", 9}, {"ESC", 27}, {"ESCAPE", 27}, {"SPACE", 32}, {"BACK", 8}, {"BACKSPACE", 8}, {"DELETE", 46}, {"DEL", 46}, {"INSERT", 45},
			{"HOME", 36}, {"END", 35}, {"PGUP", 33}, {"PGDN", 34}, {"LEFT", 37}, {"UP", 38}, {"RIGHT", 39}, {"DOWN", 40}, {"SHIFT", 16}, {"CTRL", 17}, {"ALT", 18},
			{"F1", 112}, {"F2", 113}, {"F3", 114}, {"F4", 115}, {"F5", 116}, {"F6", 117}, {"F7", 118}, {"F8", 119}, {"F9", 120}, {"F10", 121}, {"F11", 122}, {"F12", 123}
		};
		for (size_t i = 0; i < sizeof(t) / sizeof(t[0]); i++) if (u == t[i].n) return t[i].vk;
		if (u.size() == 1) return (unsigned char)u[0];
		return atoi(n.c_str());
	}
	int ModsOf(const std::string& s)
	{
		int m = 0;
		for (size_t i = 0; i < s.size(); i++) { char c = (char)tolower((unsigned char)s[i]); if (c == 's') m |= 1; if (c == 'c') m |= 2; if (c == 'a') m |= 4; }
		return m;
	}

	void Add(unsigned& t, int type, int x = 0, int y = 0, int button = 0, int key = 0, unsigned ch = 0, int mods = 0)
	{
		Cmd c; memset(&c.ev, 0, sizeof(c.ev));
		c.at = t; c.isShot = false;
		c.ev.type = type; c.ev.x = x; c.ev.y = y; c.ev.button = button; c.ev.key = key; c.ev.ch = ch; c.ev.mods = mods;
		Script.push_back(c);
		t += 20;
	}

	void LoadScript()
	{
		if (ScriptLoaded) return;
		ScriptLoaded = true;
		const char* e = getenv("PETER_ED_SCRIPT");
		const char* o = getenv("PETER_ED_OUT");
		if (o && *o) OutDir = o;
		const char* sz = getenv("PETER_ED_SIZE");
		if (sz && *sz) sscanf(sz, "%dx%d", &HlW, &HlH);
		if (!e || !*e) return;
		std::ifstream f(e);
		std::string line;
		unsigned t = 200;
		while (std::getline(f, line))
		{
			size_t h = line.find('#');
			if (h != std::string::npos) line = line.substr(0, h);
			std::istringstream is(line);
			std::string c;
			if (!(is >> c)) continue;
			int x = 0, y = 0, b = 1;
			if (c == "wait") { int ms = 0; is >> ms; t += ms; }
			else if (c == "move") { is >> x >> y; Add(t, PUE_MOUSEMOVE, x, y); }
			else if (c == "down") { is >> x >> y >> b; Add(t, PUE_MOUSEMOVE, x, y); Add(t, PUE_MOUSEDOWN, x, y, b); }
			else if (c == "up") { is >> x >> y >> b; Add(t, PUE_MOUSEUP, x, y, b); }
			else if (c == "click") { is >> x >> y >> b; Add(t, PUE_MOUSEMOVE, x, y); Add(t, PUE_MOUSEDOWN, x, y, b); Add(t, PUE_MOUSEUP, x, y, b); }
			else if (c == "dblclick") { is >> x >> y; Add(t, PUE_MOUSEMOVE, x, y); for (int k = 0; k < 2; k++) { Add(t, PUE_MOUSEDOWN, x, y, 1); Add(t, PUE_MOUSEUP, x, y, 1); t -= 12; } t += 12; }
			else if (c == "wheel") { int a = 0; is >> x >> y >> a; Add(t, PUE_WHEEL, x, y, a); }
			else if (c == "key" || c == "keydown" || c == "keyup")
			{
				std::string n, m; is >> n >> m;
				int vk = KeyByName(n), mods = ModsOf(m);
				if (mods & 1) Add(t, PUE_KEYDOWN, 0, 0, 0, 16, 0, 1);
				if (mods & 2) Add(t, PUE_KEYDOWN, 0, 0, 0, 17, 0, mods & 3);
				if (mods & 4) Add(t, PUE_KEYDOWN, 0, 0, 0, 18, 0, mods);
				if (c != "keyup") Add(t, PUE_KEYDOWN, 0, 0, 0, vk, 0, mods);
				if (c != "keydown") Add(t, PUE_KEYUP, 0, 0, 0, vk, 0, mods);
				if (mods & 4) Add(t, PUE_KEYUP, 0, 0, 0, 18, 0, mods & 3);
				if (mods & 2) Add(t, PUE_KEYUP, 0, 0, 0, 17, 0, mods & 1);
				if (mods & 1) Add(t, PUE_KEYUP, 0, 0, 0, 16, 0, 0);
			}
			else if (c == "type")
			{
				std::string rest;
				std::getline(is, rest);
				if (!rest.empty() && rest[0] == ' ') rest = rest.substr(1);
				for (size_t i = 0; i < rest.size(); i++)
				{
					unsigned char ch = (unsigned char)rest[i];
					int vk = isalpha(ch) ? toupper(ch) : isdigit(ch) ? ch : ch == ' ' ? 32 : 0;
					if (vk) Add(t, PUE_KEYDOWN, 0, 0, 0, vk, 0, isupper(ch) ? 1 : 0);
					Add(t, PUE_CHAR, 0, 0, 0, 0, ch);
					if (vk) Add(t, PUE_KEYUP, 0, 0, 0, vk, 0, 0);
				}
			}
			else if (c == "shot") { std::string n; is >> n; Cmd s; memset(&s.ev, 0, sizeof(s.ev)); s.at = t; s.isShot = true; s.shot = n; Script.push_back(s); t += 60; }
			else if (c == "size") { is >> x >> y; Add(t, PUE_RESIZE, x, y); }
			else if (c == "quit") Add(t, PUE_QUIT);
		}
	}

	void DumpShot(const std::string& name)
	{
		std::string path = OutDir + "/" + name + ".ppm";
		FILE* f = fopen(path.c_str(), "wb");
		if (!f) { fprintf(stderr, "peter shim: cannot write %s\n", path.c_str()); return; }
		fprintf(f, "P6\n%d %d\n255\n", ShownW, ShownH);
		std::vector<unsigned char> row((size_t)ShownW * 3);
		for (int y = 0; y < ShownH; y++)
		{
			for (int x = 0; x < ShownW; x++) { uint32_t c = Shown[(size_t)y * ShownW + x]; row[x * 3] = (c >> 16) & 255; row[x * 3 + 1] = (c >> 8) & 255; row[x * 3 + 2] = c & 255; }
			fwrite(row.data(), 1, row.size(), f);
		}
		fclose(f);
	}

	bool HeadlessWait(PetUiEvent* ev, int timeout)
	{
		LoadScript();
		memset(ev, 0, sizeof(*ev));
		if (Settle > 0) { Settle--; Virtual += 15; ev->type = PUE_TIMEOUT; return true; }
		if (Script.empty())
		{
			// nothing more will come: the program ends (once), the timers go on until the program ends
			if (!QuitSent && (timeout < 0 || Virtual > 600000)) { QuitSent = true; ev->type = PUE_QUIT; return true; }
			if (timeout > 0) Virtual += timeout;
			else Virtual += 1;
			// still running long after the end of the script (a question waits for an answer): ask to end again, and give up after a few tries
			if (Virtual > NextQuit)
			{
				NextQuit = Virtual + 60000;
				if (++QuitTries > 5) { fprintf(stderr, "winshim: the program does not end after the script, stopped\n"); fflush(stderr); _exit(3); }
				ev->type = PUE_QUIT;
				return true;
			}
			ev->type = PUE_TIMEOUT;
			return true;
		}
		Cmd& c = Script.front();
		if (c.at <= Virtual)
		{
			if (c.isShot) { DumpShot(c.shot); Script.pop_front(); ev->type = PUE_TIMEOUT; return true; }
			*ev = c.ev;
			Script.pop_front();
			return true;
		}
		// the time to the next command
		int wait = (int)(c.at - Virtual);
		if (timeout < 0 || wait <= timeout) { Virtual = c.at; if (c.isShot) { Settle = 3; } ev->type = PUE_TIMEOUT; return true; }
		Virtual += timeout;
		ev->type = PUE_TIMEOUT;
		return true;
	}

#ifdef PET_ED_SDL2
	SDL_Window*		Win = NULL;
	SDL_Renderer*	Ren = NULL;
	SDL_Texture*	Tex = NULL;
	int				TexW = 0, TexH = 0;
	int				ModsNow = 0;
	std::deque<PetUiEvent> Pending;

	int VkOf(SDL_Keycode k)
	{
		if (k >= SDLK_a && k <= SDLK_z) return 'A' + (k - SDLK_a);
		if (k >= SDLK_0 && k <= SDLK_9) return '0' + (k - SDLK_0);
		if (k >= SDLK_F1 && k <= SDLK_F12) return 112 + (k - SDLK_F1);
		if (k >= SDLK_KP_1 && k <= SDLK_KP_9) return 0x61 + (k - SDLK_KP_1);
		switch (k)
		{
		case SDLK_KP_0: return 0x60; case SDLK_KP_PLUS: return 0x6B; case SDLK_KP_MINUS: return 0x6D; case SDLK_KP_MULTIPLY: return 0x6A; case SDLK_KP_DIVIDE: return 0x6F;
		case SDLK_KP_PERIOD: return 0x6E; case SDLK_KP_ENTER: return 13;
		case SDLK_RETURN: return 13; case SDLK_TAB: return 9; case SDLK_ESCAPE: return 27; case SDLK_SPACE: return 32; case SDLK_BACKSPACE: return 8;
		case SDLK_DELETE: return 46; case SDLK_INSERT: return 45; case SDLK_HOME: return 36; case SDLK_END: return 35; case SDLK_PAGEUP: return 33; case SDLK_PAGEDOWN: return 34;
		case SDLK_LEFT: return 37; case SDLK_UP: return 38; case SDLK_RIGHT: return 39; case SDLK_DOWN: return 40;
		case SDLK_LSHIFT: case SDLK_RSHIFT: return 16; case SDLK_LCTRL: case SDLK_RCTRL: return 17; case SDLK_LALT: case SDLK_RALT: return 18;
		case SDLK_CAPSLOCK: return 20; case SDLK_NUMLOCKCLEAR: return 0x90; case SDLK_SCROLLLOCK: return 0x91; case SDLK_PAUSE: return 0x13; case SDLK_PRINTSCREEN: return 0x2C;
		case SDLK_COMMA: return 0xBC; case SDLK_PERIOD: return 0xBE; case SDLK_MINUS: return 0xBD; case SDLK_EQUALS: return 0xBB; case SDLK_SEMICOLON: return 0xBA;
		case SDLK_SLASH: return 0xBF; case SDLK_BACKQUOTE: return 0xC0; case SDLK_LEFTBRACKET: return 0xDB; case SDLK_BACKSLASH: return 0xDC; case SDLK_RIGHTBRACKET: return 0xDD;
		case SDLK_QUOTE: return 0xDE;
		}
		return 0;
	}
	int ModsOfSdl() { SDL_Keymod m = SDL_GetModState(); return ((m & KMOD_SHIFT) ? 1 : 0) | ((m & KMOD_CTRL) ? 2 : 0) | ((m & KMOD_ALT) ? 4 : 0); }

	void Translate(const SDL_Event& e)
	{
		PetUiEvent ev; memset(&ev, 0, sizeof(ev));
		switch (e.type)
		{
		case SDL_QUIT: ev.type = PUE_QUIT; Pending.push_back(ev); break;
		case SDL_MOUSEMOTION: ev.type = PUE_MOUSEMOVE; ev.x = e.motion.x; ev.y = e.motion.y; Pending.push_back(ev); break;
		case SDL_MOUSEBUTTONDOWN: case SDL_MOUSEBUTTONUP:
			ev.type = e.type == SDL_MOUSEBUTTONDOWN ? PUE_MOUSEDOWN : PUE_MOUSEUP; ev.x = e.button.x; ev.y = e.button.y;
			ev.button = e.button.button == SDL_BUTTON_LEFT ? 1 : e.button.button == SDL_BUTTON_RIGHT ? 2 : 3; Pending.push_back(ev); break;
		case SDL_MOUSEWHEEL: { int mx, my; SDL_GetMouseState(&mx, &my); ev.type = PUE_WHEEL; ev.x = mx; ev.y = my; ev.button = e.wheel.y; Pending.push_back(ev); break; }
		case SDL_KEYDOWN: case SDL_KEYUP:
			ev.type = e.type == SDL_KEYDOWN ? PUE_KEYDOWN : PUE_KEYUP; ev.key = VkOf(e.key.keysym.sym); ev.mods = ModsOfSdl();
			if (ev.key) Pending.push_back(ev);
			break;
		case SDL_TEXTINPUT:
		{
			const unsigned char* p = (const unsigned char*)e.text.text;
			while (*p)
			{
				unsigned c = *p++;
				if (c >= 0xF0) { c = ((c & 7) << 18) | ((p[0] & 63) << 12) | ((p[1] & 63) << 6) | (p[2] & 63); p += 3; }
				else if (c >= 0xE0) { c = ((c & 15) << 12) | ((p[0] & 63) << 6) | (p[1] & 63); p += 2; }
				else if (c >= 0xC0) { c = ((c & 31) << 6) | (p[0] & 63); p += 1; }
				ev.type = PUE_CHAR; ev.ch = c; Pending.push_back(ev);
			}
			break;
		}
		case SDL_WINDOWEVENT:
			if (e.window.event == SDL_WINDOWEVENT_SIZE_CHANGED || e.window.event == SDL_WINDOWEVENT_RESIZED) { ev.type = PUE_RESIZE; ev.x = e.window.data1; ev.y = e.window.data2; Pending.push_back(ev); }
			break;
		}
	}
#endif
}

// ---------------------------------------------------------------------------------------------------------------------- the interface

bool PetUiFullscreenFrames()
{
	static int v = -1;
	// the editor in the application (the remote screen) fills the whole screen without the frame of a window (the application has its own bar);
	// PETER_ED_NOFRAME=1 does it on a computer too, PETER_ED_NOFRAME=0 keeps the frame everywhere
	if (v < 0) { const char* e = getenv("PETER_ED_NOFRAME"); v = (e && *e) ? (*e != '0') : (PetRemoteActive() ? 1 : 0); }
	return v != 0;
}

bool PetUiOpen(int width, int height, const char* title)
{
	const char* sz = getenv("PETER_ED_SIZE");
	if (sz && *sz) sscanf(sz, "%dx%d", &width, &height);
	if (PetRemoteActive()) return PetRemoteOpen(width, height, title);
#ifdef PET_ED_SDL2
	const char* hl = getenv("PETER_ED_HEADLESS");
	if (!(hl && *hl && *hl != '0'))
	{
		if (SDL_Init(SDL_INIT_VIDEO) == 0)
		{
			Win = SDL_CreateWindow(title, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, width, height, SDL_WINDOW_RESIZABLE);
			if (Win)
			{
				Ren = SDL_CreateRenderer(Win, -1, 0);
				if (Ren) { Headless = false; SDL_StartTextInput(); ShownW = width; ShownH = height; return true; }
			}
		}
		fprintf(stderr, "peter shim: SDL2 window failed (%s), running headless\n", SDL_GetError());
	}
#endif
	Headless = true;
	LoadScript();
	HlW = width; HlH = height;
	ShownW = width; ShownH = height;
	return true;
}

void PetUiClose()
{
	if (PetRemoteActive()) { PetRemoteClose(); return; }
#ifdef PET_ED_SDL2
	if (Tex) SDL_DestroyTexture(Tex);
	if (Ren) SDL_DestroyRenderer(Ren);
	if (Win) SDL_DestroyWindow(Win);
	Tex = NULL; Ren = NULL; Win = NULL;
#endif
}

void PetUiScreenSize(int* width, int* height)
{
	if (PetRemoteActive()) { PetRemoteScreenSize(width, height); return; }
#ifdef PET_ED_SDL2
	if (!Headless && Win) { SDL_GetWindowSize(Win, width, height); return; }
#endif
	*width = HlW; *height = HlH;
}

void PetUiPresent(const uint32_t* pixels, int width, int height)
{
	if (PetRemoteActive()) { PetRemotePresent(pixels, width, height); return; }
	Shown.assign(pixels, pixels + (size_t)width * height);
	ShownW = width; ShownH = height;
#ifdef PET_ED_SDL2
	if (!Headless && Ren)
	{
		if (!Tex || TexW != width || TexH != height)
		{
			if (Tex) SDL_DestroyTexture(Tex);
			Tex = SDL_CreateTexture(Ren, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, width, height);
			TexW = width; TexH = height;
		}
		SDL_UpdateTexture(Tex, NULL, pixels, width * 4);
		SDL_RenderClear(Ren);
		SDL_RenderCopy(Ren, Tex, NULL, NULL);
		SDL_RenderPresent(Ren);
	}
#endif
}

bool PetUiWaitEvent(PetUiEvent* ev, int timeoutMs)
{
	if (PetRemoteActive()) return PetRemoteWait(ev, timeoutMs);
#ifdef PET_ED_SDL2
	if (!Headless)
	{
		memset(ev, 0, sizeof(*ev));
		if (Pending.empty())
		{
			SDL_Event e;
			int got = timeoutMs < 0 ? SDL_WaitEvent(&e) : (timeoutMs == 0 ? SDL_PollEvent(&e) : SDL_WaitEventTimeout(&e, timeoutMs));
			if (got) { Translate(e); while (SDL_PollEvent(&e)) Translate(e); }
		}
		if (Pending.empty()) { ev->type = PUE_TIMEOUT; return true; }
		*ev = Pending.front();
		Pending.pop_front();
		return true;
	}
#endif
	return HeadlessWait(ev, timeoutMs);
}

unsigned PetUiTicks()
{
	if (PetRemoteActive()) return PetRemoteTicks();
#ifdef PET_ED_SDL2
	if (!Headless) return (unsigned)SDL_GetTicks();
#endif
	return Virtual;
}

void PetUiSetCursor(int shape)
{
	if (PetRemoteActive()) { PetRemoteCursor(shape); return; }
#ifdef PET_ED_SDL2
	if (Headless) return;
	static SDL_Cursor* cur[8];
	int map[] = { SDL_SYSTEM_CURSOR_ARROW, SDL_SYSTEM_CURSOR_IBEAM, SDL_SYSTEM_CURSOR_WAIT, SDL_SYSTEM_CURSOR_CROSSHAIR, SDL_SYSTEM_CURSOR_SIZEWE, SDL_SYSTEM_CURSOR_SIZENS, SDL_SYSTEM_CURSOR_SIZEALL, SDL_SYSTEM_CURSOR_HAND };
	if (shape < 0 || shape > 7) shape = 0;
	if (!cur[shape]) cur[shape] = SDL_CreateSystemCursor((SDL_SystemCursor)map[shape]);
	if (cur[shape]) SDL_SetCursor(cur[shape]);
#else
	(void)shape;
#endif
}

bool PetUiGetClipboard(std::string* text)
{
	if (PetRemoteActive()) return PetRemoteGetClipboard(text);
#ifdef PET_ED_SDL2
	if (!Headless)
	{
		char* t = SDL_GetClipboardText();
		if (t) { *text = t; SDL_free(t); return true; }
		return false;
	}
#endif
	*text = Clip;
	return true;
}
void PetUiSetClipboard(const std::string& text)
{
	if (PetRemoteActive()) { PetRemoteSetClipboard(text); return; }
	Clip = text;
#ifdef PET_ED_SDL2
	if (!Headless) SDL_SetClipboardText(text.c_str());
#endif
}
