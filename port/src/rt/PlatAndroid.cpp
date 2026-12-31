// The platform layer of Android: the display is the surface of a SurfaceView of the Java side (io.github.comhon.peter), the touch screen
// is the mouse, the keys come from the keyboards (hardware and soft), the dialogs are made by Java.  The runtime of the program runs on its
// own thread (started by Native.start); everything the Java side tells (touch, keys, the size of the view ...) goes through a queue that
// PlatPump takes on that thread.  The sound is in PlatAudioAndroid.cpp, the hardware 3D (EGL, a pbuffer) in PlatGLEgl.cpp.
//
// The size of the client area is the size of the window of the program (as it was in Windows): the program asks for it (PlatSetClientSize)
// or the window is maximized, then the client area has the size of the view.  The display buffer of the system has the size of the client
// area; the system scales it into the view, which Java fits to the shape of the client area.  Touch coordinates are in the view and are
// scaled to the client area here.
#include "Main.h"
#include <jni.h>
#include <android/native_window.h>
#include <android/native_window_jni.h>
#include <android/log.h>
#include <pthread.h>
#include <unistd.h>
#include <signal.h>
#include <fcntl.h>
#include <dlfcn.h>
#include <unwind.h>
#include <ucontext.h>
#include <errno.h>
#include <stdio.h>
#include <time.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <vector>
#include <deque>
#include <mutex>
#include <condition_variable>
#include <chrono>

#include "PlatIcon.inc"

bool WidgetWantsText();
#include "Widget.h"
bool WidgetsShown();

#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, "Peter", __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, "Peter", __VA_ARGS__)

namespace
{
	JavaVM*					Vm = NULL;
	jclass					BridgeClass = NULL;
	jmethodID				MMessageBox = NULL, MTextDialog = NULL, MClientSize = NULL, MTitle = NULL, MKeyboard = NULL, MFinished = NULL, MVibrate = NULL;
	jmethodID				MMusicOpen = NULL, MMusicPlay = NULL, MMusicPause = NULL, MMusicSeek = NULL, MMusicPos = NULL, MMusicEnded = NULL, MMusicClose = NULL, MMode3d = NULL;
	int						Sent3dState = 0;			// what the player was told: bit 0 = a 3D picture is shown, bit 1 = controls (a menu) are over it
	std::string				MusicDir;				// where the file of the music is written (the MediaPlayer of Android plays files)

	std::mutex				Lock;					// the window of the system and the queue of the events
	std::condition_variable	Cond;
	ANativeWindow*			NWin = NULL;
	int						NWinW = 0, NWinH = 0;	// the geometry of the buffers that was set
	int						ViewW = 0, ViewH = 0;	// the size of the SurfaceView in pixels (touch)
	int						AreaW = 0, AreaH = 0;	// the size of the place for the view (the whole window of the activity): a maximized window fills it
	int						ScreenW = 1280, ScreenH = 720;	// the size of the display of the device (landscape: the long side first)

	struct Ev
	{
		int type;
		int a, b, c, d;
		std::string s;
	};
	enum { EV_VIEW = 1, EV_TOUCH, EV_AKEY, EV_VKEY, EV_TEXT, EV_CLOSE, EV_ACTIVE, EV_WAKE, EV_AREA, EV_AIM, EV_MBTN, EV_FIT };
	std::deque<Ev>			Events;
	bool					Active = true;

	// the state on the runtime thread
	bool					Created = false;
	int						WinW = 640, WinH = 480;		// the client area
	bool					Maximized = false;
	bool					FitMode = true;			// a maximized window keeps the size of the program (the picture is fitted into the screen), not the size of the screen
	int						NormW = 0, NormH = 0;	// the size of the client area that the program has asked for (when it is not maximized)
	std::vector<DWORD>		Screen;				// 0x00RRGGBB, rows from the top
	std::vector<DWORD>		Frame;				// what is shown: the screen with the 3D picture and the controls
	std::vector<DWORD>		Overlay;			// the picture of the 3D renderer
	int						OvLeft = 0, OvTop = 0, OvW = 0, OvH = 0;
	bool					Dirty = false;
	__int64					LastPresentNs = 0;
	int						MPosX = 0, MPosY = 0, Buttons = 0;
	bool					Keys[256];
	bool					ScrollOn = false, InsertOn = false;
	bool					Quit = false;
	bool					KeyboardShown = false;
	int						SentW = 0, SentH = 0;
	bool					SentFull = false;
	__int64					LastUpNs = 0;
	int						LastUpX = -1000, LastUpY = -1000, LastUpBtn = 0;

	int						TimerMs = 0;
	__int64					NextTick = 0;
	bool					TickPending = false;

	// a press that is released at once (a quick tap, a key that is tapped) must still last a timer tick: a program that looks at the buttons and
	// the keys once per tick would miss it.  The release waits in the queue until HoldUntilNs.
	__int64					HoldUntilNs = 0;

	// the program that runs
	std::string				ProgramFile, WorkDir, CmdLine;
	pthread_t				Thread;

	JNIEnv* Env()
	{
		JNIEnv* env = NULL;
		if (Vm && Vm->GetEnv((void**)&env, JNI_VERSION_1_6) != JNI_OK)
		{
			if (Vm->AttachCurrentThread(&env, NULL) != JNI_OK) env = NULL;
		}
		return env;
	}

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

	// the same as a Java string without the characters outside the basic plane (they are not valid in the modified UTF-8 of JNI)
	jstring JStr(JNIEnv* env, const std::string& utf8)
	{
		std::vector<jchar> w;
		const unsigned char* s = (const unsigned char*)utf8.c_str();
		while (*s)
		{
			unsigned c = *s++;
			int more = 0;
			if (c >= 0xf0) { c &= 7; more = 3; }
			else if (c >= 0xe0) { c &= 15; more = 2; }
			else if (c >= 0xc0) { c &= 31; more = 1; }
			else if (c >= 0x80) continue;
			while (more-- > 0 && (*s & 0xc0) == 0x80) c = (c << 6) | (*s++ & 63);
			if (c >= 0x10000) { c -= 0x10000; w.push_back((jchar)(0xd800 + (c >> 10))); w.push_back((jchar)(0xdc00 + (c & 0x3ff))); }
			else w.push_back((jchar)c);
		}
		return env->NewString(w.empty() ? (const jchar*)L"" : &w[0], (jsize)w.size());
	}

	std::string FromJStr(JNIEnv* env, jstring js)
	{
		std::string res;
		if (!js) return res;
		const jchar* w = env->GetStringChars(js, NULL);
		jsize n = env->GetStringLength(js);
		for (jsize i = 0; i < n; i++)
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
		env->ReleaseStringChars(js, w);
		return res;
	}

	// a typed text (UTF-8) as characters of the code page of the program
	void TypeText(const std::string& utf8)
	{
		std::vector<WCHAR> w;
		const unsigned char* s = (const unsigned char*)utf8.c_str();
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

	// the size of the client area: the requested one, or the size of the view when the window is maximized
	void ClientTarget(int* w, int* h)
	{
		int aw = AreaW > 0 ? AreaW : ViewW, ah = AreaH > 0 ? AreaH : ViewH;
		if (Maximized && FitMode)
		{
			if (NormW > 0 && NormH > 0) { *w = NormW; *h = NormH; }
		}
		else if (Maximized && aw > 0 && ah > 0)
		{
			// the display of a phone has more pixels than a program needs: the long side is at most 1600 pixels
			int vw = aw, vh = ah;
			int longer = vw > vh ? vw : vh;
			if (longer > 1600) { vw = (int)((__int64)vw * 1600 / longer); vh = (int)((__int64)vh * 1600 / longer); }
			*w = vw; *h = vh;
		}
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

	// tells Java the shape of the client area (it fits the view to it)
	void TellSize()
	{
		if (!Created || !MClientSize) return;
		bool full = Maximized && !FitMode;
		if (SentW == WinW && SentH == WinH && SentFull == full) return;
		SentW = WinW; SentH = WinH; SentFull = full;
		JNIEnv* env = Env();
		if (env) env->CallStaticVoidMethod(BridgeClass, MClientSize, WinW, WinH, (jboolean)full);
	}

	void PresentNow()
	{
		if (!Created) return;
		Dirty = false;
		LastPresentNs = PlatClockNs();

		{
			bool on3d = OvW > 0 && OvH > 0;
			bool menu = on3d && WidgetsShown();
			int state = (on3d ? 1 : 0) | (menu ? 2 : 0);
			if (state != Sent3dState)
			{
				Sent3dState = state;
				JNIEnv* env = Env();
				if (env && MMode3d) env->CallStaticVoidMethod(BridgeClass, MMode3d, (jboolean)on3d, (jboolean)menu);
			}
		}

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

		std::lock_guard<std::mutex> g(Lock);
		if (!NWin) return;
		if (NWinW != WinW || NWinH != WinH)
		{
			ANativeWindow_setBuffersGeometry(NWin, WinW, WinH, WINDOW_FORMAT_RGBA_8888);
			NWinW = WinW; NWinH = WinH;
		}
		ANativeWindow_Buffer b;
		if (ANativeWindow_lock(NWin, &b, NULL) != 0) return;
		if (b.format == WINDOW_FORMAT_RGBA_8888 || b.format == WINDOW_FORMAT_RGBX_8888)
		{
			int w = b.width < WinW ? b.width : WinW;
			int h = b.height < WinH ? b.height : WinH;
			for (int y = 0; y < h; y++)
			{
				const DWORD* s = &Frame[(size_t)y * WinW];
				DWORD* d = (DWORD*)b.bits + (size_t)y * b.stride;
				for (int x = 0; x < w; x++)
				{
					DWORD c = s[x];
					d[x] = 0xff000000u | ((c & 0xff) << 16) | (c & 0xff00) | ((c >> 16) & 0xff);		// 0x00RRGGBB -> R,G,B,A in memory
				}
			}
		}
		ANativeWindow_unlockAndPost(NWin);
	}

	// Windows virtual key of a key of Android (ext = the key is an extended one: it was on the grey part of the keyboard)
	int MapKey(int k, bool* ext)
	{
		*ext = false;
		if (k >= 29 && k <= 54) return 'A' + (k - 29);				// KEYCODE_A .. KEYCODE_Z
		if (k >= 7 && k <= 16) return '0' + (k - 7);				// KEYCODE_0 .. KEYCODE_9
		if (k >= 131 && k <= 142) return 0x70 + (k - 131);			// KEYCODE_F1 .. KEYCODE_F12
		if (k >= 144 && k <= 153) return 0x60 + (k - 144);			// KEYCODE_NUMPAD_0 .. 9
		switch (k)
		{
		case 66:	return 0x0d;							// ENTER
		case 160:	*ext = true; return 0x0d;				// NUMPAD_ENTER
		case 23:	return 0x0d;							// DPAD_CENTER
		case 111:	return 0x1b;							// ESCAPE
		case 67:	return 0x08;							// DEL (backspace)
		case 112:	*ext = true; return 0x2e;				// FORWARD_DEL
		case 61:	return 0x09;							// TAB
		case 62:	return 0x20;							// SPACE
		case 69:	return 0xbd;							// MINUS
		case 70:	return 0xbb;							// EQUALS
		case 71:	return 0xdb;							// LEFT_BRACKET
		case 72:	return 0xdd;							// RIGHT_BRACKET
		case 73:	return 0xdc;							// BACKSLASH
		case 74:	return 0xba;							// SEMICOLON
		case 75:	return 0xde;							// APOSTROPHE
		case 68:	return 0xc0;							// GRAVE
		case 55:	return 0xbc;							// COMMA
		case 56:	return 0xbe;							// PERIOD
		case 76:	return 0xbf;							// SLASH
		case 115:	return 0x14;							// CAPS_LOCK
		case 116:	return 0x91;							// SCROLL_LOCK
		case 143:	*ext = true; return 0x90;				// NUM_LOCK
		case 121:	return 0x13;							// BREAK
		case 120:	*ext = true; return 0x2c;				// SYSRQ
		case 124:	*ext = true; return 0x2d;				// INSERT
		case 122:	*ext = true; return 0x24;				// MOVE_HOME
		case 123:	*ext = true; return 0x23;				// MOVE_END
		case 92:	*ext = true; return 0x21;				// PAGE_UP
		case 93:	*ext = true; return 0x22;				// PAGE_DOWN
		case 19:	*ext = true; return 0x26;				// DPAD_UP
		case 20:	*ext = true; return 0x28;				// DPAD_DOWN
		case 21:	*ext = true; return 0x25;				// DPAD_LEFT
		case 22:	*ext = true; return 0x27;				// DPAD_RIGHT
		case 154:	*ext = true; return 0x6f;				// NUMPAD_DIVIDE
		case 155:	return 0x6a;							// NUMPAD_MULTIPLY
		case 156:	return 0x6d;							// NUMPAD_SUBTRACT
		case 157:	return 0x6b;							// NUMPAD_ADD
		case 158:	return 0x6e;							// NUMPAD_DOT
		case 59: case 60:	return 0x10;					// SHIFT
		case 113: case 114:	return 0x11;					// CTRL
		case 57: case 58:	return 0x12;					// ALT
		case 117:	*ext = true; return 0x5b;				// META_LEFT
		case 118:	*ext = true; return 0x5c;				// META_RIGHT
		case 82:	*ext = true; return 0x5d;				// MENU
		}
		return 0;
	}

	void ReleaseAll()
	{
		memset(Keys, 0, sizeof(Keys));
		Buttons = 0;
	}

	void KeyEvent(int vk, bool down, bool ext)
	{
		if (vk == 0) return;
		Keys[vk & 255] = down;
		if (vk == 0xa0 || vk == 0xa1) Keys[0x10] = Keys[0xa0] || Keys[0xa1];
		if (down)
		{
			if (vk == 0x2d) InsertOn = !InsertOn;
			if (vk == 0x91) ScrollOn = !ScrollOn;
		}
		OnPlatKey(vk, down, ext);

		// the characters that the keyboard sends besides the typed ones (as WM_CHAR did)
		if (down)
		{
			bool ctrl = Keys[0x11];
			bool alt = Keys[0x12];
			if (vk == 0x0d && !ctrl) OnPlatChar(13);
			else if (vk == 0x08) OnPlatChar(8);
			else if (vk == 0x09) OnPlatChar(9);
			else if (vk == 0x1b) OnPlatChar(27);
			else if (ctrl && !alt && vk >= 'A' && vk <= 'Z') OnPlatChar(vk - 'A' + 1);
		}
	}

	// the record of the touches (TouchLog.java writes the same file): the time is the one of SystemClock.uptimeMillis
	FILE* TouchLogFile = NULL;
	void TouchLogText(const char* text)
	{
		if (!TouchLogFile) return;
		struct timespec ts;
		clock_gettime(CLOCK_MONOTONIC, &ts);
		fprintf(TouchLogFile, "%lld N %s\n", (long long)ts.tv_sec * 1000 + ts.tv_nsec / 1000000, text);
		fflush(TouchLogFile);
	}

	void MouseEvent(int x, int y, int what)
	{
		MPosX = x; MPosY = y;
		OnPlatMouse(x, y, Buttons, what);
	}

	void Touch(int kind, float fx, float fy, int button)
	{
		int vw = ViewW > 0 ? ViewW : WinW, vh = ViewH > 0 ? ViewH : WinH;
		int x = (int)(fx * WinW / vw), y = (int)(fy * WinH / vh);
		if (x < 0) x = 0;
		if (y < 0) y = 0;
		if (x >= WinW) x = WinW - 1;
		if (y >= WinH) y = WinH - 1;
		__int64 now = PlatClockNs();
		if (PlatTouchTrace && kind != 1)
		{
			char t[100];
			snprintf(t, sizeof(t), "touch %s view=%.0f,%.0f program=%d,%d button=%d", kind == 0 ? "down" : "up", fx, fy, x, y, button);
			PlatTouchTrace(t);
		}
		if (kind == 0)											// down
		{
			bool dbl = (button == LastUpBtn) && (now - LastUpNs < 400000000LL) && (abs(x - LastUpX) < 24) && (abs(y - LastUpY) < 24);
			if (button == 2) { Buttons |= 2; MouseEvent(x, y, dbl ? PLAT_MOUSE_RDBL : PLAT_MOUSE_RDOWN); }
			else { Buttons |= 1; MouseEvent(x, y, dbl ? PLAT_MOUSE_LDBL : PLAT_MOUSE_LDOWN); }
		}
		else if (kind == 1)										// move
		{
			MouseEvent(x, y, PLAT_MOUSE_MOVE);
		}
		else													// up
		{
			if (button == 2) { Buttons &= ~2; MouseEvent(x, y, PLAT_MOUSE_RUP); }
			else { Buttons &= ~1; MouseEvent(x, y, PLAT_MOUSE_LUP); }
			LastUpNs = now; LastUpX = x; LastUpY = y; LastUpBtn = button;
		}
	}

	// aim mode: the finger moves the pointer like a trackpad (a change of the position, in pixels of the view), no button is pressed
	void Aim(float dx, float dy)
	{
		int vw = ViewW > 0 ? ViewW : WinW, vh = ViewH > 0 ? ViewH : WinH;
		const float gain = 1.3f;
		int x = MPosX + (int)lroundf(dx * WinW / vw * gain), y = MPosY + (int)lroundf(dy * WinH / vh * gain);
		if (x < 0) x = 0;
		if (y < 0) y = 0;
		if (x >= WinW) x = WinW - 1;
		if (y >= WinH) y = WinH - 1;
		MouseEvent(x, y, PLAT_MOUSE_MOVE);
	}

	// a button of the mouse from the screen of the player (the fire button)
	void MouseButton(int button, bool down)
	{
		if (button == 2)
		{
			if (down) Buttons |= 2; else Buttons &= ~2;
			MouseEvent(MPosX, MPosY, down ? PLAT_MOUSE_RDOWN : PLAT_MOUSE_RUP);
		}
		else
		{
			if (down) Buttons |= 1; else Buttons &= ~1;
			MouseEvent(MPosX, MPosY, down ? PLAT_MOUSE_LDOWN : PLAT_MOUSE_LUP);
		}
	}

	void Handle(const Ev& e)
	{
		switch (e.type)
		{
		case EV_AIM:
			Aim((float)e.a / 16.0f, (float)e.b / 16.0f);
			Dirty = true;
			break;
		case EV_MBTN:
			MouseButton(e.a, e.b != 0);
			Dirty = true;
			break;
		case EV_VIEW:
			ViewW = e.a; ViewH = e.b;
			Dirty = true;
			break;
		case EV_FIT:
			FitMode = e.a != 0;
			if (Maximized)
			{
				int w = WinW, h = WinH;
				ClientTarget(&w, &h);
				if (w != WinW || h != WinH)
				{
					Resize(w, h);
					OnWinSize(0, 2);
				}
			}
			TellSize();
			Dirty = true;
			break;
		case EV_AREA:
			AreaW = e.a; AreaH = e.b;
			if (Maximized && !FitMode)
			{
				int w = WinW, h = WinH;
				ClientTarget(&w, &h);
				if (w != WinW || h != WinH)
				{
					Resize(w, h);
					OnWinSize(0, 2);
				}
			}
			Dirty = true;
			break;
		case EV_TOUCH:
			Touch(e.a, (float)e.b / 16.0f, (float)e.c / 16.0f, e.d);
			Dirty = true;
			break;
		case EV_AKEY:
		{
			bool ext;
			int vk = MapKey(e.a, &ext);
			if (vk) KeyEvent(vk, e.b != 0, ext);
			Dirty = true;
			break;
		}
		case EV_VKEY:
			KeyEvent(e.a, e.b != 0, e.c != 0);
			Dirty = true;
			break;
		case EV_TEXT:
			TypeText(e.s);
			Dirty = true;
			break;
		case EV_CLOSE:
			OnWinClose(0);
			break;
		case EV_ACTIVE:
			if (e.a)
			{
				Active = true;
				OnPlatActivate(TRUE);
				OnPlatFocus();
				PlatAudioPause(FALSE);
				Dirty = true;
			}
			else
			{
				Active = false;
				ReleaseAll();
				OnPlatActivate(FALSE);
				PlatAudioPause(TRUE);
			}
			break;
		}
	}

	bool IsRelease(const Ev& e)
	{
		switch (e.type)
		{
		case EV_TOUCH:	return e.a == 2;
		case EV_AKEY:
		case EV_VKEY:	return e.b == 0;
		}
		return false;
	}

	bool IsPress(const Ev& e)
	{
		switch (e.type)
		{
		case EV_TOUCH:	return e.a == 0;
		case EV_AKEY:
		case EV_VKEY:	return e.b != 0;
		}
		return false;
	}

	// the first event waits for the end of the minimum duration of a press (call it with the lock held)
	bool HeldBack()
	{
		return !Events.empty() && IsRelease(Events.front()) && PlatClockNs() < HoldUntilNs;
	}

	bool TakeEvent(Ev* e)
	{
		std::lock_guard<std::mutex> g(Lock);
		if (Events.empty() || HeldBack()) return false;
		*e = Events.front();
		Events.pop_front();
		if (IsPress(*e))
		{
			int ms = TimerMs > 0 ? TimerMs + 5 : 40;
			if (ms > 120) ms = 120;
			HoldUntilNs = PlatClockNs() + (__int64)ms * 1000000LL;
		}
		return true;
	}

	void Post(int type, int a = 0, int b = 0, int c = 0, int d = 0, const std::string& s = std::string())
	{
		Ev e;
		e.type = type; e.a = a; e.b = b; e.c = c; e.d = d; e.s = s;
		{
			std::lock_guard<std::mutex> g(Lock);
			Events.push_back(e);
		}
		Cond.notify_all();
	}

	// the soft keyboard follows the controls of the program
	void CheckKeyboard()
	{
		bool want = WidgetWantsText();
		if (want == KeyboardShown) return;
		KeyboardShown = want;
		JNIEnv* env = Env();
		if (env && MKeyboard) env->CallStaticVoidMethod(BridgeClass, MKeyboard, (jboolean)want);
	}


	// ---- the report of a crash: a text file that the Java side shows at the next start (nobody can look into the log of a phone) ----
	char					CrashPath[512] = "";
	char					Breadcrumb[256] = "";
	struct Trace { void* ip[48]; int n; };

	_Unwind_Reason_Code TraceStep(struct _Unwind_Context* ctx, void* arg)
	{
		Trace* t = (Trace*)arg;
		if (t->n >= 48) return _URC_END_OF_STACK;
		void* ip = (void*)_Unwind_GetIP(ctx);
		if (ip) t->ip[t->n++] = ip;
		return _URC_NO_REASON;
	}

	void CrashHandler(int sig, siginfo_t* info, void* uctx)
	{
		static volatile int busy = 0;
		if (!busy)
		{
			busy = 1;
			int fd = open(CrashPath, O_WRONLY | O_CREAT | O_TRUNC, 0644);
			if (fd >= 0)
			{
				char buf[512];
				int n = snprintf(buf, sizeof(buf), "Peter runtime crash: signal %d code %d address %p\nprogram: %s\nlast: %s\n", sig, info ? info->si_code : 0,
					info ? info->si_addr : NULL, ProgramFile.c_str(), Breadcrumb);
				write(fd, buf, n);
				Trace t;
				t.n = 0;
				_Unwind_Backtrace(TraceStep, &t);
				for (int i = 0; i < t.n; i++)
				{
					Dl_info di;
					if (dladdr(t.ip[i], &di) && di.dli_fname)
					{
						const char* base = strrchr(di.dli_fname, '/');
						n = snprintf(buf, sizeof(buf), "#%02d %s+0x%lx %s\n", i, base ? base + 1 : di.dli_fname, (unsigned long)((char*)t.ip[i] - (char*)di.dli_fbase),
							di.dli_sname ? di.dli_sname : "");
					}
					else n = snprintf(buf, sizeof(buf), "#%02d %p\n", i, t.ip[i]);
					write(fd, buf, n);
				}
				close(fd);
			}
		}
		signal(sig, SIG_DFL);
		raise(sig);
	}

	void InstallCrashHandler()
	{
		struct sigaction sa;
		memset(&sa, 0, sizeof(sa));
		sa.sa_sigaction = CrashHandler;
		sa.sa_flags = SA_SIGINFO | SA_ONSTACK;
		sigemptyset(&sa.sa_mask);
		static const int sigs[] = { SIGSEGV, SIGBUS, SIGFPE, SIGILL, SIGABRT };
		for (unsigned i = 0; i < sizeof(sigs) / sizeof(sigs[0]); i++) sigaction(sigs[i], &sa, NULL);
	}

	void Mark(const char* what)
	{
		snprintf(Breadcrumb, sizeof(Breadcrumb), "%s", what);
	}

	// an alternative stack for the signals of this thread (the program may overflow its stack)
	void AltStack()
	{
		stack_t ss;
		ss.ss_size = 64 * 1024;
		ss.ss_sp = malloc(ss.ss_size);
		ss.ss_flags = 0;
		if (ss.ss_sp) sigaltstack(&ss, NULL);
	}

	void* RuntimeThread(void*)
	{
		AltStack();
		if (!WorkDir.empty() && chdir(WorkDir.c_str()) != 0) LOGE("chdir %s failed", WorkDir.c_str());
		Mark("start");
		LOGI("start %s", ProgramFile.c_str());
		int code = PeterMain(ProgramFile.c_str(), CmdLine.c_str());
		LOGI("the program ended with %d", code);
		PlatExit(code);
		return NULL;
	}
}

// --- the window ---

BOOL PlatCreateWindow(const char* title, int clientWidth, int clientHeight)
{
	if (Created) return TRUE;
	Mark("create window");
	memset(Keys, 0, sizeof(Keys));
	Created = true;
	Screen.clear();
	WinW = 0; WinH = 0;
	Resize(clientWidth, clientHeight);
	PlatSetCaption(title);
	return TRUE;
}

void PlatSetCaption(const char* text)
{
	JNIEnv* env = Env();
	if (!env || !MTitle) return;
	jstring js = JStr(env, Utf8(text));
	env->CallStaticVoidMethod(BridgeClass, MTitle, js);
	env->DeleteLocalRef(js);
}

void PlatShowWindow(int state)
{
	switch (state)
	{
	case PLAT_WIN_MAXIMIZE:
		{
			if (!Maximized) { NormW = WinW; NormH = WinH; }
			Maximized = true;
			int w = WinW, h = WinH;
			ClientTarget(&w, &h);
			Resize(w, h);
			TellSize();
		}
		break;
	case PLAT_WIN_RESTORE:
		Maximized = false;
		TellSize();
		break;
	}
	Dirty = true;
}

BOOL PlatWindowMaximized() { return Maximized; }

void PlatClientSize(int* width, int* height) { *width = WinW; *height = WinH; }

void PlatSetClientSize(int width, int height)
{
	if (width < 1) width = 1;
	if (height < 1) height = 1;
	// a window never gets bigger than the display (a program with a huge map asks for a huge window)
	if (width > 4096) width = 4096;
	if (height > 4096) height = 4096;
	NormW = width; NormH = height;
	if (Maximized && !FitMode)
	{
		Resize(WinW, WinH);			// the window keeps its size
		return;
	}
	Resize(width, height);
	TellSize();
}

void PlatWindowRect(int* left, int* top, int* width, int* height)
{
	*left = 0; *top = 0; *width = WinW; *height = WinH;
}

BOOL PlatSetFullScreen(BOOL full, int* width, int* height)
{
	if (full && !Maximized) { NormW = WinW; NormH = WinH; }
	Maximized = (full != FALSE);
	if (Maximized)
	{
		int w = WinW, h = WinH;
		ClientTarget(&w, &h);
		Resize(w, h);
	}
	TellSize();
	if (width) *width = WinW;
	if (height) *height = WinH;
	return TRUE;
}

int PlatVideoModes(int* width, int* height, int* bits, int max)
{
	if (max < 1) return 0;
	width[0] = ScreenW; height[0] = ScreenH; bits[0] = 32;
	return 1;
}

void PlatScreenInfo(int* width, int* height, int* fullWidth, int* fullHeight, int* bits)
{
	*width = ScreenW; *height = ScreenH; *fullWidth = ScreenW; *fullHeight = ScreenH; *bits = 32;
}

void PlatSetTopmost(BOOL top) { }
void PlatSetForeground(BOOL front) { }
void PlatSetCursor(void* cursor) { }

void PlatSetMousePos(int x, int y) { MPosX = x; MPosY = y; }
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
	if (PlatClockNs() - LastPresentNs >= 8000000LL) PresentNow();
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
	Ev e;

	TellSize();
	if (Dirty && (!wait || (PlatClockNs() - LastPresentNs >= 8000000LL))) PresentNow();

	// the program is in the background: nothing runs until it comes back (the events are handled)
	while (!Active)
	{
		while (TakeEvent(&e)) Handle(e);
		if (Quit || Active) break;
		std::unique_lock<std::mutex> g(Lock);
		if (Events.empty() || HeldBack()) Cond.wait_for(g, std::chrono::milliseconds(Events.empty() ? 200 : 10));
	}
	if (TimerMs > 0 && PlatClockNs() > NextTick + 500000000LL) { NextTick = PlatClockNs() + (__int64)TimerMs * 1000000LL; TickPending = false; }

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
			if (!TakeEvent(&e))
			{
				std::unique_lock<std::mutex> g(Lock);
				if (Events.empty() || HeldBack()) Cond.wait_for(g, std::chrono::milliseconds(Events.empty() || ms < 10 ? ms : 10));
			}
			while (TakeEvent(&e)) Handle(e);
			if (TimerMs <= 0) break;
		}
	}

	while (TakeEvent(&e)) Handle(e);

	if (TimerMs > 0 && !TickPending && PlatClockNs() >= NextTick) TickPending = true;

	if (TickPending)
	{
		TickPending = false;
		__int64 now = PlatClockNs();
		NextTick += (__int64)TimerMs * 1000000LL;
		if (NextTick < now) NextTick = now + (__int64)TimerMs * 1000000LL;
		res |= PLAT_TICK;
		if (WidgetsShown()) Dirty = true;
	}

	if (Dirty && (PlatClockNs() - LastPresentNs >= 16000000LL)) PresentNow();
	CheckKeyboard();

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
	LOGE("%s: %s", title ? title : "", text ? text : "");
	PlatMessageBox(text, title, 0x10);
}

int PlatMessageBox(const char* text, const char* title, int flags)
{
	int dflt = 1;
	switch (flags & 0xf)
	{
	case 2: dflt = 3; break;
	case 3: case 4: dflt = 6; break;
	case 5: dflt = 4; break;
	}
	JNIEnv* env = Env();
	if (!env || !MMessageBox) return dflt;
	jstring jt = JStr(env, Utf8(text)), jc = JStr(env, Utf8(title));
	int id = env->CallStaticIntMethod(BridgeClass, MMessageBox, jt, jc, flags);
	env->DeleteLocalRef(jt);
	env->DeleteLocalRef(jc);
	ReleaseAll();
	if (env->ExceptionCheck()) { env->ExceptionClear(); return dflt; }
	return id > 0 ? id : dflt;
}

BOOL PlatTextDialog(const char* title, const char* text1, const char* text2, const char* text3, const char* cancel, char* result, int size)
{
	JNIEnv* env = Env();
	if (!env || !MTextDialog) return FALSE;
	jstring a = JStr(env, Utf8(title)), b = JStr(env, Utf8(text1)), c = JStr(env, Utf8(text2)), d = JStr(env, Utf8(text3)), f = JStr(env, Utf8(cancel));
	jstring r = (jstring)env->CallStaticObjectMethod(BridgeClass, MTextDialog, a, b, c, d, f, JStr(env, Utf8(result)));
	env->DeleteLocalRef(a); env->DeleteLocalRef(b); env->DeleteLocalRef(c); env->DeleteLocalRef(d); env->DeleteLocalRef(f);
	ReleaseAll();
	if (env->ExceptionCheck()) { env->ExceptionClear(); return FALSE; }
	if (!r) return FALSE;
	std::string u = FromJStr(env, r);
	env->DeleteLocalRef(r);
	std::vector<WCHAR> w;
	{
		const unsigned char* s = (const unsigned char*)u.c_str();
		while (*s)
		{
			unsigned ch = *s++;
			int more = 0;
			if (ch >= 0xf0) { ch &= 7; more = 3; }
			else if (ch >= 0xe0) { ch &= 15; more = 2; }
			else if (ch >= 0xc0) { ch &= 31; more = 1; }
			else if (ch >= 0x80) continue;
			while (more-- > 0 && (*s & 0xc0) == 0x80) ch = (ch << 6) | (*s++ & 63);
			if (ch >= 0x10000) { ch -= 0x10000; w.push_back((WCHAR)(0xd800 + (ch >> 10))); w.push_back((WCHAR)(0xdc00 + (ch & 0x3ff))); }
			else w.push_back((WCHAR)ch);
		}
	}
	int n = 0;
	if (!w.empty()) n = PlatWideToMulti(CodePage ? (int)CodePage : PlatCodePage(), &w[0], (int)w.size(), result, size - 1);
	if (n < 0) n = 0;
	result[n] = 0;
	return TRUE;
}

void PlatVibrate(int ms)
{
	JNIEnv* env = Env();
	if (env && MVibrate) env->CallStaticVoidMethod(BridgeClass, MVibrate, ms);
}

// --- music: the MediaPlayer of Android (MIDI, MP3, WAV, OGG ...) plays a file made of the data of the music ---

namespace
{
	// the kind of the file by its beginning, and where the music starts in the data (RIFF with a MIDI file inside = RMI)
	const char* MusicExt(const unsigned char* d, int n, int* skip)
	{
		*skip = 0;
		if (n < 12) return NULL;
		if (!memcmp(d, "MThd", 4)) return "mid";
		if (!memcmp(d, "RIFF", 4) && !memcmp(d + 8, "RMID", 4))
		{
			for (int i = 12; i + 4 <= n; i++) if (!memcmp(d + i, "MThd", 4)) { *skip = i; return "mid"; }
			return NULL;
		}
		if (!memcmp(d, "RIFF", 4) && !memcmp(d + 8, "WAVE", 4)) return "wav";
		if (!memcmp(d, "OggS", 4)) return "ogg";
		if (!memcmp(d, "ID3", 3)) return "mp3";
		if (d[0] == 0xff && (d[1] & 0xe0) == 0xe0) return "mp3";
		if (!memcmp(d + 4, "ftyp", 4)) return "m4a";
		if (!memcmp(d, "fLaC", 4)) return "flac";
		if (!memcmp(d, "MTrk", 4) || !memcmp(d, "XMF_", 4)) return "mid";
		return NULL;
	}

	std::string MusicFile;
}

BOOL PlatMusicOpen(const void* data, int size, int* length)
{
	PlatMusicClose();
	*length = 1000;
	JNIEnv* env = Env();
	if (!env || !MMusicOpen || MusicDir.empty() || !data || size < 12) return FALSE;
	int skip = 0;
	const char* ext = MusicExt((const unsigned char*)data, size, &skip);
	if (!ext) return FALSE;
	std::string path = MusicDir + "/music." + ext;
	FILE* f = fopen(path.c_str(), "wb");
	if (!f) return FALSE;
	size_t w = fwrite((const char*)data + skip, 1, (size_t)(size - skip), f);
	fclose(f);
	if (w != (size_t)(size - skip)) { remove(path.c_str()); return FALSE; }
	MusicFile = path;
	jstring js = env->NewStringUTF(path.c_str());
	int len = env->CallStaticIntMethod(BridgeClass, MMusicOpen, js);
	env->DeleteLocalRef(js);
	if (len < 0) { remove(path.c_str()); MusicFile.clear(); return FALSE; }
	*length = len;
	return TRUE;
}

void PlatMusicClose()
{
	JNIEnv* env = Env();
	if (env && MMusicClose && !MusicFile.empty()) env->CallStaticVoidMethod(BridgeClass, MMusicClose);
	if (!MusicFile.empty()) { remove(MusicFile.c_str()); MusicFile.clear(); }
}

BOOL PlatMusicPlay()
{
	JNIEnv* env = Env();
	return (env && MMusicPlay && !MusicFile.empty() && env->CallStaticIntMethod(BridgeClass, MMusicPlay) != 0) ? TRUE : FALSE;
}

void PlatMusicPause()
{
	JNIEnv* env = Env();
	if (env && MMusicPause && !MusicFile.empty()) env->CallStaticVoidMethod(BridgeClass, MMusicPause);
}

void PlatMusicSeek(int pos)
{
	JNIEnv* env = Env();
	if (env && MMusicSeek && !MusicFile.empty()) env->CallStaticVoidMethod(BridgeClass, MMusicSeek, pos);
}

int PlatMusicPos()
{
	JNIEnv* env = Env();
	return (env && MMusicPos && !MusicFile.empty()) ? env->CallStaticIntMethod(BridgeClass, MMusicPos) : 0;
}

BOOL PlatMusicEnded()
{
	JNIEnv* env = Env();
	return (env && MMusicEnded && !MusicFile.empty() && env->CallStaticIntMethod(BridgeClass, MMusicEnded) != 0) ? TRUE : FALSE;
}

void PlatExit(int code)
{
	fflush(NULL);
	JNIEnv* env = Env();
	if (env && MFinished) env->CallStaticVoidMethod(BridgeClass, MFinished, code);
	for (;;) sleep(60);			// Java ends the process
}

// --- JNI: what the Java side calls ---

extern "C"
{
	JNIEXPORT jint JNI_OnLoad(JavaVM* vm, void*)
	{
		Vm = vm;
		JNIEnv* env = NULL;
		if (vm->GetEnv((void**)&env, JNI_VERSION_1_6) != JNI_OK) return JNI_ERR;
		jclass c = env->FindClass("io/github/comhon/peter/Bridge");
		if (!c) return JNI_ERR;
		BridgeClass = (jclass)env->NewGlobalRef(c);
		MMessageBox = env->GetStaticMethodID(c, "messageBox", "(Ljava/lang/String;Ljava/lang/String;I)I");
		MTextDialog = env->GetStaticMethodID(c, "textDialog", "(Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;)Ljava/lang/String;");
		MClientSize = env->GetStaticMethodID(c, "clientSize", "(IIZ)V");
		MTitle = env->GetStaticMethodID(c, "title", "(Ljava/lang/String;)V");
		MKeyboard = env->GetStaticMethodID(c, "keyboard", "(Z)V");
		MFinished = env->GetStaticMethodID(c, "finished", "(I)V");
		MVibrate = env->GetStaticMethodID(c, "vibrate", "(I)V");
		MMode3d = env->GetStaticMethodID(c, "mode3d", "(ZZ)V");
		MMusicOpen = env->GetStaticMethodID(c, "musicOpen", "(Ljava/lang/String;)I");
		MMusicPlay = env->GetStaticMethodID(c, "musicPlay", "()I");
		MMusicPause = env->GetStaticMethodID(c, "musicPause", "()V");
		MMusicSeek = env->GetStaticMethodID(c, "musicSeek", "(I)V");
		MMusicPos = env->GetStaticMethodID(c, "musicPos", "()I");
		MMusicEnded = env->GetStaticMethodID(c, "musicEnded", "()I");
		MMusicClose = env->GetStaticMethodID(c, "musicClose", "()V");
		if (!MMode3d || !MMusicOpen || !MMusicPlay || !MMusicPause || !MMusicSeek || !MMusicPos || !MMusicEnded || !MMusicClose) return JNI_ERR;
		if (!MMessageBox || !MTextDialog || !MClientSize || !MTitle || !MKeyboard || !MFinished || !MVibrate) return JNI_ERR;
		return JNI_VERSION_1_6;
	}

	// the environment of the runtime: the folder of its data, the language (locale), the 3D (PETER_GL), the size of the display
	JNIEXPORT void JNICALL Java_io_github_comhon_peter_Native_init(JNIEnv* env, jclass, jstring dataDir, jstring lang, jstring gl, jint screenW, jint screenH)
	{
		std::string d = FromJStr(env, dataDir), l = FromJStr(env, lang), g = FromJStr(env, gl);
		if (!d.empty())
		{
			PlatSetDataDir(d.c_str());
			MusicDir = d;
			size_t slash = d.rfind('/');
			snprintf(CrashPath, sizeof(CrashPath), "%s/crash.txt", slash == std::string::npos ? d.c_str() : d.substr(0, slash).c_str());
			InstallCrashHandler();
		}
		if (!l.empty()) setenv("LANG", l.c_str(), 1);
		if (!g.empty() && g != "soft") setenv("PETER_GL", g.c_str(), 1);
		else unsetenv("PETER_GL");
		ScreenW = screenW > 0 ? screenW : 1280;
		ScreenH = screenH > 0 ? screenH : 720;
		if (ScreenH > ScreenW) { int t = ScreenW; ScreenW = ScreenH; ScreenH = t; }
	}

	// starts the runtime on its own thread
	JNIEXPORT void JNICALL Java_io_github_comhon_peter_Native_start(JNIEnv* env, jclass, jstring program, jstring workDir, jstring cmdline)
	{
		ProgramFile = FromJStr(env, program);
		WorkDir = FromJStr(env, workDir);
		CmdLine = FromJStr(env, cmdline);
		pthread_attr_t at;
		pthread_attr_init(&at);
		pthread_attr_setstacksize(&at, 16 * 1024 * 1024);
		if (pthread_create(&Thread, &at, RuntimeThread, NULL) != 0) LOGE("the thread of the runtime was not created");
		pthread_attr_destroy(&at);
	}

	JNIEXPORT void JNICALL Java_io_github_comhon_peter_Native_surface(JNIEnv* env, jclass, jobject surface)
	{
		std::lock_guard<std::mutex> g(Lock);
		if (NWin) { ANativeWindow_release(NWin); NWin = NULL; }
		NWinW = NWinH = 0;
		if (surface) NWin = ANativeWindow_fromSurface(env, surface);
		Dirty = true;
		Cond.notify_all();
	}

	JNIEXPORT void JNICALL Java_io_github_comhon_peter_Native_viewSize(JNIEnv*, jclass, jint w, jint h)
	{
		if (ViewW <= 0) { ViewW = w; ViewH = h; }
		Post(EV_VIEW, w, h);
	}

	// aim mode: the change of the position of the finger in pixels of the view
	JNIEXPORT void JNICALL Java_io_github_comhon_peter_Native_aim(JNIEnv*, jclass, jfloat dx, jfloat dy)
	{
		Post(EV_AIM, (int)lroundf(dx * 16.0f), (int)lroundf(dy * 16.0f));
	}

	JNIEXPORT void JNICALL Java_io_github_comhon_peter_Native_mouseButton(JNIEnv*, jclass, jint button, jboolean down)
	{
		Post(EV_MBTN, button, down ? 1 : 0);
	}

	// a maximized window: 1 = the program keeps its size and the picture is fitted into the screen, 0 = the window fills the screen
	JNIEXPORT void JNICALL Java_io_github_comhon_peter_Native_skin(JNIEnv* env, jclass, jint skin, jintArray colors)
	{
		WidgetTheme t;
		memset(&t, 0, sizeof(t));
		jint v[16];
		if (colors && env->GetArrayLength(colors) >= 16)
		{
			env->GetIntArrayRegion(colors, 0, 16, v);
			t.dark = v[0];
			DWORD* f[] = { &t.primary, &t.onPrimary, &t.primaryContainer, &t.onPrimaryContainer, &t.secondaryContainer, &t.onSecondaryContainer,
				&t.surface, &t.onSurface, &t.onSurfaceVariant, &t.outline, &t.outlineVariant, &t.container, &t.containerHigh, &t.containerHighest, &t.error };
			for (int i = 0; i < 15; i++) *f[i] = (DWORD)v[i + 1] & 0x00FFFFFF;
			WidgetSetSkin(skin, &t);
		}
		else WidgetSetSkin(skin, NULL);
		Dirty = true;
	}

	JNIEXPORT void JNICALL Java_io_github_comhon_peter_Native_fitMode(JNIEnv*, jclass, jboolean fit)
	{
		FitMode = fit != JNI_FALSE;
		Post(EV_FIT, fit ? 1 : 0);
	}

	JNIEXPORT void JNICALL Java_io_github_comhon_peter_Native_areaSize(JNIEnv*, jclass, jint w, jint h)
	{
		if (AreaW <= 0) { AreaW = w; AreaH = h; }		// known before the program creates its window
		Post(EV_AREA, w, h);
	}

	// kind 0 down, 1 move, 2 up; the position in the view in 1/16 pixels; button 1 left, 2 right
	JNIEXPORT void JNICALL Java_io_github_comhon_peter_Native_touch(JNIEnv*, jclass, jint kind, jfloat x, jfloat y, jint button)
	{
		Post(EV_TOUCH, kind, (int)(x * 16), (int)(y * 16), button);
	}

	JNIEXPORT void JNICALL Java_io_github_comhon_peter_Native_touchLog(JNIEnv* env, jclass, jstring path)
	{
		if (TouchLogFile) { PlatTouchTrace = NULL; fclose(TouchLogFile); TouchLogFile = NULL; }
		if (!path) return;
		const char* p = env->GetStringUTFChars(path, NULL);
		TouchLogFile = fopen(p, "a");
		env->ReleaseStringUTFChars(path, p);
		if (TouchLogFile) PlatTouchTrace = TouchLogText;
	}

	JNIEXPORT void JNICALL Java_io_github_comhon_peter_Native_androidKey(JNIEnv*, jclass, jint keyCode, jboolean down)
	{
		Post(EV_AKEY, keyCode, down ? 1 : 0);
	}

	JNIEXPORT void JNICALL Java_io_github_comhon_peter_Native_windowsKey(JNIEnv*, jclass, jint vk, jboolean down, jboolean ext)
	{
		Post(EV_VKEY, vk, down ? 1 : 0, ext ? 1 : 0);
	}

	JNIEXPORT void JNICALL Java_io_github_comhon_peter_Native_text(JNIEnv* env, jclass, jstring text)
	{
		Post(EV_TEXT, 0, 0, 0, 0, FromJStr(env, text));
	}

	JNIEXPORT void JNICALL Java_io_github_comhon_peter_Native_close(JNIEnv*, jclass)
	{
		Post(EV_CLOSE);
	}

	JNIEXPORT void JNICALL Java_io_github_comhon_peter_Native_active(JNIEnv*, jclass, jboolean active)
	{
		Post(EV_ACTIVE, active ? 1 : 0);
	}
}
