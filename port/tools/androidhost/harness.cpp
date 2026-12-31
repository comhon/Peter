// A test of the Android backend (src/rt/PlatAndroid.cpp) on a PC: the JNI environment and the native window of Android are replaced by
// fakes, and a script plays the part of the Java side (touch, keys, text, pause, the size of the view).  The runtime and the backend are
// the real ones.  Build: cmake -DPET_BACKEND=android-host -DPET_ANDROID_HEADERS=<folder with jni.h, android/*.h and hostcompat.h> ...
//
//   androidhost program.exe script.txt
//
// The script (one command per line, # = comment):
//   window W H                the size of the window of the activity (default 1280 720); the view is fitted to the client area of the program
//   aim DX DY                 the finger moves the pointer by this many pixels of the view (aim mode of the 3D controls)
//   mbtn B down|up            a button of the mouse (1 left, 2 right) from the screen of the player
//   fit on|off                a maximized window keeps the shape of the program (on) or fills the screen (off)
//   expect3d                  the program has drawn 3D graphics (the player was told)
//   resize W H                the window of the activity changes its size during the test (the device is rotated)
//   gl soft|es                the setting of the 3D graphics (default soft)
//   lang cs_CZ.UTF-8          the locale
//   sleep MS
//   touch KIND X Y BUTTON     KIND 0 down, 1 move, 2 up; X, Y in the view (pixels); BUTTON 1 left, 2 right
//   key CODE down|up          a key of Android (KeyEvent.KEYCODE_*)
//   vkey VK down|up           a key of Windows
//   text TEXT                 typed text (UTF-8)
//   pause / resume            the activity goes to the background / comes back
//   close                     the user closes the window of the program
//   dump FILE.ppm             the last picture the program showed
//   expect finished MS        the program ends within MS milliseconds
//   answer N                  the id the next message box gets (default 1)
//   expect view W H           the view has this size now
//   expect size W H           the client area of the program has this size now
//   expect messages N         the message boxes shown so far
//   expect keyboard 0|1       the soft keyboard is wanted now
//   stat                      prints what happened (frames, size, messages ...)
#include <jni.h>
#include <android/native_window.h>
#include <android/native_window_jni.h>
#include <android/log.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <cmath>
#include <string>
#include <vector>
#include <mutex>
#include <atomic>
#include <thread>
#include <chrono>
#include <unistd.h>

extern "C"
{
	jint JNI_OnLoad(JavaVM*, void*);
	void Java_io_github_comhon_peter_Native_init(JNIEnv*, jclass, jstring, jstring, jstring, jint, jint);
	void Java_io_github_comhon_peter_Native_start(JNIEnv*, jclass, jstring, jstring, jstring);
	void Java_io_github_comhon_peter_Native_surface(JNIEnv*, jclass, jobject);
	void Java_io_github_comhon_peter_Native_viewSize(JNIEnv*, jclass, jint, jint);
	void Java_io_github_comhon_peter_Native_areaSize(JNIEnv*, jclass, jint, jint);
	void Java_io_github_comhon_peter_Native_aim(JNIEnv*, jclass, jfloat, jfloat);
	void Java_io_github_comhon_peter_Native_fitMode(JNIEnv*, jclass, jboolean);
	void Java_io_github_comhon_peter_Native_mouseButton(JNIEnv*, jclass, jint, jboolean);
	void Java_io_github_comhon_peter_Native_touch(JNIEnv*, jclass, jint, jfloat, jfloat, jint);
	extern void (*PlatTouchTrace)(const char* text);
	void Java_io_github_comhon_peter_Native_androidKey(JNIEnv*, jclass, jint, jboolean);
	void Java_io_github_comhon_peter_Native_windowsKey(JNIEnv*, jclass, jint, jboolean, jboolean);
	void Java_io_github_comhon_peter_Native_text(JNIEnv*, jclass, jstring);
	void Java_io_github_comhon_peter_Native_close(JNIEnv*, jclass);
	void Java_io_github_comhon_peter_Native_active(JNIEnv*, jclass, jboolean);
}

namespace
{
	// ---- what Java would show ----
	std::mutex Mx;
	bool Mode3d = false, Mode3dSeen = false;
	int ClientW = 0, ClientH = 0;
	bool ClientFull = false;
	int Messages = 0, NextAnswer = 1;
	std::string LastMessage;
	int KeyboardWanted = 0;
	std::atomic<bool> Finished(false);
	int FinishCode = -1;
	std::string Title;
	std::atomic<int> Frames(0);
	int WinW = 1280, WinH = 720;

	// ---- the fake native window ----
	struct FakeWindow
	{
		int w = 0, h = 0, format = 1;
		int stride = 0;
		std::vector<uint32_t> buf;
		std::vector<uint32_t> shown;
		int shownW = 0, shownH = 0;
		bool locked = false;
	} Fw;
}

extern "C"
{
	int __android_log_print(int prio, const char* tag, const char* fmt, ...)
	{
		va_list ap;
		va_start(ap, fmt);
		fprintf(stderr, "[%s] ", tag);
		vfprintf(stderr, fmt, ap);
		fprintf(stderr, "\n");
		va_end(ap);
		return 0;
	}

	ANativeWindow* ANativeWindow_fromSurface(JNIEnv*, jobject) { return (ANativeWindow*)&Fw; }
	void ANativeWindow_release(ANativeWindow*) { }
	int32_t ANativeWindow_setBuffersGeometry(ANativeWindow*, int32_t w, int32_t h, int32_t format)
	{
		std::lock_guard<std::mutex> g(Mx);
		Fw.w = w; Fw.h = h; Fw.format = format ? format : 1;
		Fw.stride = w + 8;							// the stride is not the width, as on a real device
		Fw.buf.assign((size_t)Fw.stride * h, 0);
		return 0;
	}
	int32_t ANativeWindow_lock(ANativeWindow*, ANativeWindow_Buffer* b, ARect*)
	{
		if (Fw.w <= 0) return -1;
		if (Fw.locked) { fprintf(stderr, "ERROR: the window is locked twice\n"); abort(); }
		Fw.locked = true;
		b->width = Fw.w; b->height = Fw.h; b->stride = Fw.stride; b->format = Fw.format; b->bits = Fw.buf.data();
		return 0;
	}
	int32_t ANativeWindow_unlockAndPost(ANativeWindow*)
	{
		std::lock_guard<std::mutex> g(Mx);
		Fw.locked = false;
		Fw.shownW = Fw.w; Fw.shownH = Fw.h;
		Fw.shown.assign((size_t)Fw.w * Fw.h, 0);
		for (int y = 0; y < Fw.h; y++) memcpy(&Fw.shown[(size_t)y * Fw.w], &Fw.buf[(size_t)y * Fw.stride], Fw.w * 4);
		Frames++;
		return 0;
	}
}

// ---- the fake JNI ----
namespace
{
	struct FakeStr { std::vector<jchar> c; };
	struct FakeMethod { std::string name; };

	std::string Utf8Of(jstring s)
	{
		std::string r;
		if (!s) return r;
		FakeStr* f = (FakeStr*)s;
		for (jchar c : f->c) { if (c < 0x80) r += (char)c; else r += '?'; }
		return r;
	}

	jstring MakeStr(const char* utf8)
	{
		FakeStr* f = new FakeStr();
		for (const unsigned char* p = (const unsigned char*)utf8; *p; p++) f->c.push_back(*p);
		return (jstring)f;
	}

	jclass JFindClass(JNIEnv*, const char* name) { return (jclass)0x1000; }
	jobject JNewGlobalRef(JNIEnv*, jobject o) { return o; }
	jstring JNewStringUTF(JNIEnv*, const char* u) { return MakeStr(u); }
	jmethodID JGetStaticMethodID(JNIEnv*, jclass, const char* name, const char*) { FakeMethod* m = new FakeMethod(); m->name = name; return (jmethodID)m; }
	void JDeleteLocalRef(JNIEnv*, jobject) { }
	jboolean JExceptionCheck(JNIEnv*) { return JNI_FALSE; }
	void JExceptionClear(JNIEnv*) { }
	jstring JNewString(JNIEnv*, const jchar* u, jsize n) { FakeStr* f = new FakeStr(); f->c.assign(u, u + n); return (jstring)f; }
	const jchar* JGetStringChars(JNIEnv*, jstring s, jboolean* copy) { if (copy) *copy = JNI_FALSE; return ((FakeStr*)s)->c.data(); }
	void JReleaseStringChars(JNIEnv*, jstring, const jchar*) { }
	jsize JGetStringLength(JNIEnv*, jstring s) { return (jsize)((FakeStr*)s)->c.size(); }

	void JCallVoidV(JNIEnv*, jclass, jmethodID id, va_list ap)
	{
		const std::string& n = ((FakeMethod*)id)->name;
		std::lock_guard<std::mutex> g(Mx);
		if (n == "clientSize")
		{
			int w = va_arg(ap, int), h = va_arg(ap, int), full = va_arg(ap, int);
			ClientW = w; ClientH = h; ClientFull = full != 0;
			fprintf(stderr, "java: clientSize %d %d %d\n", w, h, full);
		}
		else if (n == "title") { jstring s = va_arg(ap, jstring); Title = Utf8Of(s); fprintf(stderr, "java: title %s\n", Title.c_str()); }
		else if (n == "keyboard") { KeyboardWanted = va_arg(ap, int); fprintf(stderr, "java: keyboard %d\n", KeyboardWanted); }
		else if (n == "finished") { FinishCode = va_arg(ap, int); Finished = true; fprintf(stderr, "java: finished %d\n", FinishCode); }
		else if (n == "vibrate") { fprintf(stderr, "java: vibrate %d\n", va_arg(ap, int)); }
		else if (n == "mode3d")
		{
			int on = va_arg(ap, int), menu = va_arg(ap, int);
			fprintf(stderr, "java: mode3d on=%d menu=%d\n", on, menu);
			if (on && !Mode3d) Java_io_github_comhon_peter_Native_fitMode(0, 0, 0);
			Mode3d = on != 0; if (on) Mode3dSeen = true;
		}
		else if (n == "musicPause" || n == "musicClose" || n == "musicSeek") { fprintf(stderr, "java: %s\n", n.c_str()); }
		else fprintf(stderr, "java: unknown void method %s\n", n.c_str());
	}

	jint JCallIntV(JNIEnv*, jclass, jmethodID id, va_list ap)
	{
		const std::string& n = ((FakeMethod*)id)->name;
		std::lock_guard<std::mutex> g(Mx);
		if (n == "messageBox")
		{
			jstring t = va_arg(ap, jstring), c = va_arg(ap, jstring);
			int flags = va_arg(ap, int);
			Messages++;
			LastMessage = Utf8Of(t);
			fprintf(stderr, "java: messageBox [%s] %s (flags %x) -> %d\n", Utf8Of(c).c_str(), LastMessage.c_str(), flags, NextAnswer);
			return NextAnswer;
		}
		if (n == "musicOpen") { jstring s = va_arg(ap, jstring); fprintf(stderr, "java: musicOpen %s\n", Utf8Of(s).c_str()); return 5000; }
		if (n == "musicPlay") { fprintf(stderr, "java: musicPlay\n"); return 1; }
		if (n == "musicPos" || n == "musicEnded") return 0;
		fprintf(stderr, "java: unknown int method %s\n", n.c_str());
		return 0;
	}

	jobject JCallObjectV(JNIEnv*, jclass, jmethodID id, va_list ap)
	{
		const std::string& n = ((FakeMethod*)id)->name;
		if (n == "textDialog")
		{
			jstring a = va_arg(ap, jstring);
			fprintf(stderr, "java: textDialog %s\n", Utf8Of(a).c_str());
			return (jobject)MakeStr("typed text");
		}
		return NULL;
	}

	JNINativeInterface FnTable;
	JNIEnv FakeEnvObj;
	jint VmGetEnv(JavaVM*, void** env, jint) { *env = &FakeEnvObj; return JNI_OK; }
	jint VmAttach(JavaVM*, JNIEnv** env, void*) { *env = &FakeEnvObj; return JNI_OK; }
	JNIInvokeInterface VmTable;
	JavaVM FakeVmObj;

	void SetupJni()
	{
		memset(&FnTable, 0, sizeof(FnTable));
		FnTable.FindClass = JFindClass;
		FnTable.NewGlobalRef = JNewGlobalRef;
		FnTable.GetStaticMethodID = JGetStaticMethodID;
		FnTable.NewStringUTF = JNewStringUTF;
		FnTable.DeleteLocalRef = JDeleteLocalRef;
		FnTable.ExceptionCheck = JExceptionCheck;
		FnTable.ExceptionClear = JExceptionClear;
		FnTable.NewString = JNewString;
		FnTable.GetStringChars = JGetStringChars;
		FnTable.ReleaseStringChars = JReleaseStringChars;
		FnTable.GetStringLength = JGetStringLength;
		FnTable.CallStaticVoidMethodV = JCallVoidV;
		FnTable.CallStaticIntMethodV = JCallIntV;
		FnTable.CallStaticObjectMethodV = JCallObjectV;
		FakeEnvObj.functions = &FnTable;
		memset(&VmTable, 0, sizeof(VmTable));
		VmTable.GetEnv = VmGetEnv;
		VmTable.AttachCurrentThread = VmAttach;
		FakeVmObj.functions = &VmTable;
	}

	JNIEnv* Env() { return &FakeEnvObj; }

	// the view of the activity: the client area of the program fitted into the window
	int ViewW = 0, ViewH = 0, AreaW = 0, AreaH = 0;
	void FitView()
	{
		int cw, ch; bool full;
		{
			std::lock_guard<std::mutex> g(Mx);
			cw = ClientW; ch = ClientH; full = ClientFull;
		}
		if (WinW != AreaW || WinH != AreaH)
		{
			AreaW = WinW; AreaH = WinH;
			fprintf(stderr, "java: the area is %d x %d\n", AreaW, AreaH);
			Java_io_github_comhon_peter_Native_areaSize(Env(), 0, AreaW, AreaH);
		}
		int w = WinW, h = WinH;
		if (!full && cw > 0 && ch > 0)
		{
			// the same as FitLayout.onLayout in PlayerActivity.java
			double s = std::min((double)WinW / cw, (double)WinH / ch);
			if (s >= 2) s = std::floor(s * 2) / 2.0;
			w = (int)(cw * s + 0.5); h = (int)(ch * s + 0.5);
		}
		if (w != ViewW || h != ViewH)
		{
			ViewW = w; ViewH = h;
			fprintf(stderr, "java: the view is %d x %d\n", w, h);
			Java_io_github_comhon_peter_Native_viewSize(Env(), 0, w, h);
		}
	}

	void Sleep(int ms)
	{
		auto end = std::chrono::steady_clock::now() + std::chrono::milliseconds(ms);
		while (std::chrono::steady_clock::now() < end)
		{
			FitView();
			std::this_thread::sleep_for(std::chrono::milliseconds(10));
		}
	}

	bool Fail = false;
	void Check(bool ok, const char* what)
	{
		fprintf(stderr, "%s: %s\n", ok ? "ok  " : "FAIL", what);
		if (!ok) Fail = true;
	}

	void Dump(const char* file)
	{
		std::lock_guard<std::mutex> g(Mx);
		if (Fw.shown.empty()) { fprintf(stderr, "dump: nothing was shown yet\n"); Fail = true; return; }
		FILE* f = fopen(file, "wb");
		if (!f) return;
		fprintf(f, "P6\n%d %d\n255\n", Fw.shownW, Fw.shownH);
		for (int y = 0; y < Fw.shownH; y++)
			for (int x = 0; x < Fw.shownW; x++)
			{
				uint32_t c = Fw.shown[(size_t)y * Fw.shownW + x];
				unsigned char rgb[3] = { (unsigned char)(c & 0xff), (unsigned char)((c >> 8) & 0xff), (unsigned char)((c >> 16) & 0xff) };	// R,G,B,A in memory
				fwrite(rgb, 1, 3, f);
			}
		fclose(f);
		fprintf(stderr, "dump %s (%d x %d)\n", file, Fw.shownW, Fw.shownH);
	}
}

int main(int argc, char** argv)
{
	if (argc < 3) { fprintf(stderr, "usage: androidhost program.exe script.txt\n"); return 2; }
	SetupJni();
	JavaVM* vm = &FakeVmObj;
	if (JNI_OnLoad(vm, NULL) < 0) { fprintf(stderr, "JNI_OnLoad failed\n"); return 1; }

	std::string program = argv[1], gl = "soft", lang = "cs_CZ.UTF-8";
	std::string work = program.substr(0, program.rfind('/'));
	FILE* sc = fopen(argv[2], "r");
	if (!sc) { fprintf(stderr, "no script\n"); return 2; }
	std::vector<std::string> lines;
	char buf[1024];
	while (fgets(buf, sizeof(buf), sc))
	{
		std::string l = buf;
		while (!l.empty() && (l.back() == '\n' || l.back() == '\r')) l.pop_back();
		lines.push_back(l);
	}
	fclose(sc);

	// the lines that set up the activity come first
	for (auto& l : lines)
	{
		if (l.compare(0, 7, "window ") == 0) sscanf(l.c_str() + 7, "%d %d", &WinW, &WinH);
		else if (l.compare(0, 3, "gl ") == 0) gl = l.substr(3);
		else if (l.compare(0, 5, "lang ") == 0) lang = l.substr(5);
	}

	system("mkdir -p /tmp/andtest/data");
	Java_io_github_comhon_peter_Native_init(Env(), 0, MakeStr("/tmp/andtest/data"), MakeStr(lang.c_str()), MakeStr(gl.c_str()), WinW, WinH);
	Java_io_github_comhon_peter_Native_surface(Env(), 0, (jobject)0x2000);
	ViewW = WinW; ViewH = WinH; AreaW = WinW; AreaH = WinH;
	Java_io_github_comhon_peter_Native_areaSize(Env(), 0, WinW, WinH);
	Java_io_github_comhon_peter_Native_viewSize(Env(), 0, WinW, WinH);
	Java_io_github_comhon_peter_Native_start(Env(), 0, MakeStr(program.c_str()), MakeStr(work.c_str()), MakeStr(""));

	for (auto& l : lines)
	{
		if (l.empty() || l[0] == '#') continue;
		char cmd[64] = "";
		sscanf(l.c_str(), "%63s", cmd);
		const char* rest = l.c_str() + strlen(cmd);
		while (*rest == ' ') rest++;
		std::string c = cmd;
		if (c == "sleep") Sleep(atoi(rest));
		else if (c == "touch")
		{
			int kind, x, y, b;
			if (sscanf(rest, "%d %d %d %d", &kind, &x, &y, &b) == 4) Java_io_github_comhon_peter_Native_touch(Env(), 0, kind, (jfloat)x, (jfloat)y, b);
		}
		else if (c == "key")
		{
			int code; char dir[16];
			if (sscanf(rest, "%d %15s", &code, dir) == 2) Java_io_github_comhon_peter_Native_androidKey(Env(), 0, code, !strcmp(dir, "down"));
		}
		else if (c == "vkey")
		{
			int code; char dir[16];
			if (sscanf(rest, "%d %15s", &code, dir) == 2) Java_io_github_comhon_peter_Native_windowsKey(Env(), 0, code, !strcmp(dir, "down"), (code >= 0x21 && code <= 0x28) ? JNI_TRUE : JNI_FALSE);		// the arrows are extended keys (as the controls pass them)
		}
		else if (c == "trace") PlatTouchTrace = [](const char* t) { fprintf(stderr, "trace: %s\n", t); };		// the record of the touches (as the settings of the app turn it on)
		else if (c == "text") Java_io_github_comhon_peter_Native_text(Env(), 0, MakeStr(rest));
		else if (c == "pause") Java_io_github_comhon_peter_Native_active(Env(), 0, JNI_FALSE);
		else if (c == "resume") Java_io_github_comhon_peter_Native_active(Env(), 0, JNI_TRUE);
		else if (c == "close") Java_io_github_comhon_peter_Native_close(Env(), 0);
		else if (c == "dump") Dump(rest);
		else if (c == "answer") NextAnswer = atoi(rest);
		else if (c == "stat")
		{
			std::lock_guard<std::mutex> g(Mx);
			fprintf(stderr, "stat: frames %d, client %dx%d full %d, buffer %dx%d, view %dx%d, messages %d, keyboard %d, title '%s', finished %d\n",
				(int)Frames, ClientW, ClientH, (int)ClientFull, Fw.w, Fw.h, ViewW, ViewH, Messages, KeyboardWanted, Title.c_str(), (int)Finished);
		}
		else if (c == "expect")
		{
			char what[32] = "";
			int a = 0, b = 0;
			sscanf(rest, "%31s %d %d", what, &a, &b);
			std::string w = what;
			if (w == "finished")
			{
				for (int i = 0; i < a / 10 && !Finished; i++) Sleep(10);
				Check(Finished, "the program ended");
			}
			else if (w == "view") { Sleep(50); Check(ViewW == a && ViewH == b, ("the view is " + std::to_string(ViewW) + "x" + std::to_string(ViewH)).c_str()); }
			else if (w == "size") { std::lock_guard<std::mutex> g(Mx); Check(Fw.w == a && Fw.h == b, ("the buffer is " + std::to_string(Fw.w) + "x" + std::to_string(Fw.h)).c_str()); }
			else if (w == "messages") { std::lock_guard<std::mutex> g(Mx); Check(Messages == a, ("messages " + std::to_string(Messages)).c_str()); }
			else if (w == "keyboard") { std::lock_guard<std::mutex> g(Mx); Check(KeyboardWanted == a, ("keyboard " + std::to_string(KeyboardWanted)).c_str()); }
			else if (w == "frames") { Check((int)Frames >= a, ("frames " + std::to_string((int)Frames)).c_str()); }
		}
		else if (c == "aim") { float dx = 0, dy = 0; sscanf(rest, "%f %f", &dx, &dy); Java_io_github_comhon_peter_Native_aim(Env(), 0, dx, dy); }
		else if (c == "mbtn") { int b = 1; char st[16] = ""; sscanf(rest, "%d %15s", &b, st); Java_io_github_comhon_peter_Native_mouseButton(Env(), 0, b, !strcmp(st, "down")); }
		else if (c == "fit") { char st[16] = ""; sscanf(rest, "%15s", st); Java_io_github_comhon_peter_Native_fitMode(Env(), 0, !strcmp(st, "on")); }
		else if (c == "expect3d") { Sleep(50); Check(Mode3dSeen, "the program draws 3D graphics (mode3d)"); }
		else if (c == "resize") { int w = WinW, h = WinH; sscanf(rest, "%d %d", &w, &h); WinW = w; WinH = h; }		// the window of the activity changes (rotation)
		else if (c == "window" || c == "gl" || c == "lang") { }
		else fprintf(stderr, "unknown command: %s\n", l.c_str());
	}
	fprintf(stderr, Fail ? "RESULT: FAILED\n" : "RESULT: passed\n");
	fflush(NULL);
	_exit(Fail ? 1 : 0);
}
