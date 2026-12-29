// The platform layer without a window: the display is a buffer in memory, the time is virtual, the input comes from a script.
// It runs programs in tests and on servers.  Environment variables:
//   PETER_FRAMES=n        the program ends after n ticks of its timer
//   PETER_DUMP=prefix     writes the display to prefix-NNNN.ppm every PETER_DUMP_EVERY ticks (default 1) and, at the end, to
//                         prefix-last.ppm
//   PETER_INPUT=file      script of the input, a line per event:
//                           tick key VK down|up [ext]      tick char CODE      tick mouse X Y BUTTONS WHAT
//                           tick close                     (tick = number of the timer tick when it happens)
//   PETER_REALTIME=1      the clock is the real one (the run takes as long as the program wants)
#include "Main.h"
#include <vector>
#include <string>
#include <stdlib.h>
#include <string.h>
#include <time.h>

namespace
{
	struct ScriptEvent
	{
		int		tick;
		int		kind;			// 0 key, 1 char, 2 mouse, 3 close
		int		a, b, c, d;
	};

	bool					Created = false;
	std::string				Title;
	int						WinW = 640, WinH = 480;
	std::vector<DWORD>		Screen;				// 0x00RRGGBB, rows from the top
	std::vector<DWORD>		Overlay;			// the picture of the 3D renderer (shown over the screen)
	int						OvLeft = 0, OvTop = 0, OvW = 0, OvH = 0;
	bool					Shown = false;
	bool					Maximized = false;
	bool					Full = false;
	int						HMouseX = 0, HMouseY = 0, HMouseButtons = 0;
	bool					Keys[256];
	bool					Toggles[256];

	int						TimerMs = 0;
	__int64					NextTick = 0;
	bool					TickPending = false;
	int						Ticks = 0;			// ticks taken by the program
	int						MaxFrames = 0;
	bool					Quit = false;

	std::string				DumpPrefix;
	int						DumpEvery = 1;
	int						DumpCount = 0;

	std::vector<ScriptEvent> Script;
	size_t					ScriptPos = 0;
	bool					Init = false;

	void Setup()
	{
		if (Init) return;
		Init = true;
		memset(Keys, 0, sizeof(Keys));
		memset(Toggles, 0, sizeof(Toggles));
		const char* e = getenv("PETER_REALTIME");
		PlatClockVirtual(!(e && *e && *e != '0'));
		e = getenv("PETER_FRAMES");
		if (e && *e) MaxFrames = atoi(e);
		e = getenv("PETER_DUMP");
		if (e && *e) DumpPrefix = e;
		e = getenv("PETER_DUMP_EVERY");
		if (e && *e) DumpEvery = atoi(e);
		if (DumpEvery < 1) DumpEvery = 1;

		e = getenv("PETER_INPUT");
		if (e && *e)
		{
			FILE* f = fopen(e, "r");
			if (f)
			{
				char line[256];
				while (fgets(line, sizeof(line), f))
				{
					ScriptEvent ev;
					memset(&ev, 0, sizeof(ev));
					char what[32];
					int tick = 0;
					if (sscanf(line, "%d %31s", &tick, what) < 2) continue;
					ev.tick = tick;
					const char* rest = strstr(line, what) + strlen(what);
					if (!strcmp(what, "key"))
					{
						char st[16];
						int vk = 0, ext = 0;
						if (sscanf(rest, "%d %15s %d", &vk, st, &ext) < 2) continue;
						ev.kind = 0; ev.a = vk; ev.b = (strcmp(st, "down") == 0); ev.c = ext;
					}
					else if (!strcmp(what, "char"))
					{
						if (sscanf(rest, "%d", &ev.a) < 1) continue;
						ev.kind = 1;
					}
					else if (!strcmp(what, "mouse"))
					{
						if (sscanf(rest, "%d %d %d %d", &ev.a, &ev.b, &ev.c, &ev.d) < 3) continue;
						ev.kind = 2;
					}
					else if (!strcmp(what, "close"))
					{
						ev.kind = 3;
					}
					else continue;
					Script.push_back(ev);
				}
				fclose(f);
			}
		}
	}

	void DumpFile(const std::string& name)
	{
		std::vector<DWORD> shown(Screen);
		for (int y = 0; y < OvH; y++)
		{
			int dy = OvTop + y;
			if (dy < 0 || dy >= WinH) continue;
			for (int x = 0; x < OvW; x++)
			{
				int dx = OvLeft + x;
				if (dx < 0 || dx >= WinW) continue;
				shown[(size_t)dy * WinW + dx] = Overlay[(size_t)y * OvW + x] & 0xffffff;
			}
		}
		WidgetCompose(shown.data(), WinW, WinH);
		FILE* f = fopen(name.c_str(), "wb");
		if (!f) return;
		fprintf(f, "P6\n%d %d\n255\n", WinW, WinH);
		std::vector<unsigned char> row(WinW * 3);
		for (int y = 0; y < WinH; y++)
		{
			for (int x = 0; x < WinW; x++)
			{
				DWORD c = shown[(size_t)y * WinW + x];
				row[x*3+0] = (unsigned char)(c >> 16);
				row[x*3+1] = (unsigned char)(c >> 8);
				row[x*3+2] = (unsigned char)c;
			}
			fwrite(row.data(), 1, row.size(), f);
		}
		fclose(f);
	}

	void Resize(int w, int h)
	{
		if (w < 1) w = 1;
		if (h < 1) h = 1;
		if ((w == WinW) && (h == WinH) && !Screen.empty()) return;
		WinW = w; WinH = h;
		Screen.assign((size_t)w * h, 0);
	}

	// the events of the script that belong to the tick
	void RunScript()
	{
		while (ScriptPos < Script.size() && Script[ScriptPos].tick <= Ticks)
		{
			ScriptEvent& ev = Script[ScriptPos++];
			switch (ev.kind)
			{
			case 0:
				if (ev.a >= 0 && ev.a < 256) Keys[ev.a] = (ev.b != 0);
				OnPlatKey(ev.a, ev.b != 0, ev.c != 0);
				break;
			case 1:
				OnPlatChar(ev.a);
				break;
			case 2:
				HMouseX = ev.a; HMouseY = ev.b; HMouseButtons = ev.c;
				OnPlatMouse(ev.a, ev.b, ev.c, ev.d);
				break;
			case 3:
				OnWinClose(0);
				break;
			}
		}
	}
}

// --- the window ---

BOOL PlatCreateWindow(const char* title, int clientWidth, int clientHeight)
{
	Setup();
	Created = true;
	Title = title ? title : "";
	Resize(clientWidth, clientHeight);
	return TRUE;
}

void PlatSetCaption(const char* text) { Title = text ? text : ""; }
void PlatShowWindow(int state)
{
	switch (state)
	{
	case PLAT_WIN_HIDE: Shown = false; break;
	case PLAT_WIN_SHOW: Shown = true; break;
	case PLAT_WIN_MAXIMIZE: Shown = true; Maximized = true; break;
	case PLAT_WIN_MINIMIZE: break;
	case PLAT_WIN_RESTORE: Shown = true; Maximized = false; break;
	}
}
BOOL PlatWindowMaximized() { return Maximized; }
void PlatClientSize(int* width, int* height) { *width = WinW; *height = WinH; }
void PlatSetClientSize(int width, int height)
{
	// a window never gets bigger than the screen (a program with a huge map asks for a huge window)
	if (width > 1920) width = 1920;
	if (height > 1040) height = 1040;
	if (width < 1) width = 1;
	if (height < 1) height = 1;
	Resize(width, height);
}
void PlatWindowRect(int* left, int* top, int* width, int* height) { *left = 0; *top = 0; *width = WinW; *height = WinH; }
BOOL PlatSetFullScreen(BOOL full, int* width, int* height)
{
	Full = (full != FALSE);
	if (Full) Resize(1280, 720);
	if (width) *width = WinW;
	if (height) *height = WinH;
	return TRUE;
}
int PlatVideoModes(int* width, int* height, int* bits, int max)
{
	static const int sizes[][2] = { { 640, 480 }, { 800, 600 }, { 1024, 768 }, { 1280, 720 }, { 1280, 1024 }, { 1920, 1080 } };
	int n = 0;
	for (int i = 0; i < 6 && n < max; i++)
	{
		width[n] = sizes[i][0]; height[n] = sizes[i][1]; bits[n] = 32; n++;
	}
	return n;
}
void PlatScreenInfo(int* width, int* height, int* fullWidth, int* fullHeight, int* bits)
{
	*width = 1920; *height = 1040; *fullWidth = 1920; *fullHeight = 1080; *bits = 32;
}
void PlatSetTopmost(BOOL top) { }
void PlatSetForeground(BOOL front) { }
void PlatSetCursor(void* cursor) { }
void PlatSetMousePos(int x, int y) { HMouseX = x; HMouseY = y; }
void PlatMousePos(int* x, int* y) { *x = HMouseX; *y = HMouseY; }
void PlatScreenCapture(int x, int y, int width, int height, BYTE* rgb) { }
BOOL PlatKeyState(int vk) { return (vk >= 0 && vk < 256) ? Keys[vk] : FALSE; }
BOOL PlatToggleState(int vk) { return (vk >= 0 && vk < 256) ? Toggles[vk] : FALSE; }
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
}

void PlatPresent() { }

void PlatOverlay(int left, int top, int width, int height, const DWORD* pixels)
{
	if (!pixels || width <= 0 || height <= 0)
	{
		OvW = OvH = 0;
		Overlay.clear();
		return;
	}
	OvLeft = left; OvTop = top; OvW = width; OvH = height;
	Overlay.assign(pixels, pixels + (size_t)width * height);

	// a program that renders in a loop without waiting is paced by the display: a frame takes 1/60 s of the virtual time
	if (PlatClockIsVirtual()) PlatClockAdvanceTo(PlatClockNs() + 16000000LL);
}

// no hardware OpenGL without a display
BOOL PlatGLAvailable() { return FALSE; }
BOOL PlatGLOpen(int left, int top, int width, int height, int colorBits, int stencilBits) { return FALSE; }
void PlatGLClose() { }
void PlatGLSize(int left, int top, int width, int height) { }
void PlatGLSwap() { }
void* PlatGLProc(const char* name) { return NULL; }

const DWORD* PlatScreen(int* width, int* height)
{
	*width = WinW; *height = WinH;
	return Screen.empty() ? NULL : &Screen[0];
}

// --- the timer and the events ---

void PlatSetTimer(int ms)
{
	Setup();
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
	Setup();

	if (wait && TimerMs > 0)
	{
		if (!TickPending)
		{
			__int64 now = PlatClockNs();
			if (now < NextTick)
			{
				if (PlatClockIsVirtual())
				{
					PlatClockAdvanceTo(NextTick);
				}
				else
				{
					struct timespec ts;
					__int64 d = NextTick - now;
					ts.tv_sec = d / 1000000000LL;
					ts.tv_nsec = d % 1000000000LL;
					nanosleep(&ts, NULL);
				}
			}
			TickPending = true;
		}
	}
	else if (TimerMs > 0)
	{
		// a program that only polls (wait 0 in a loop) must see the time passing: 1 ms per call of the virtual clock
		if (PlatClockIsVirtual()) PlatClockAdvanceTo(PlatClockNs() + 1000000LL);
		PlatTickPending();
	}

	if (TickPending)
	{
		TickPending = false;
		__int64 now = PlatClockNs();
		NextTick += (__int64)TimerMs * 1000000LL;
		if (NextTick < now) NextTick = now + (__int64)TimerMs * 1000000LL;

		Ticks++;
		res |= PLAT_TICK;

		RunScript();

		if (!DumpPrefix.empty() && (Ticks % DumpEvery == 0))
		{
			char name[512];
			snprintf(name, sizeof(name), "%s-%04d.ppm", DumpPrefix.c_str(), ++DumpCount);
			DumpFile(name);
		}

		if (MaxFrames > 0 && Ticks >= MaxFrames) Quit = true;
	}

	if (Quit)
	{
		res |= PLAT_QUIT;
		if (!DumpPrefix.empty()) DumpFile(DumpPrefix + "-last.ppm");
		Quit = false;
		MaxFrames = 0x7fffffff;				// the program may pump again while it closes down
		DumpPrefix.clear();
	}

	return res;
}
