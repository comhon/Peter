// The OpenGL of the platform through EGL (Linux, Android), loaded at run time.  The rendering goes to a pbuffer, the picture of the
// 3D view is read back and handed to the platform as an overlay (PlatOverlay): this is the way of the headless backend, which has no
// window.  A backend with a window (SDL2, Android) draws into the window instead, with the same functions of Plat.h.
//
// The environment variable PETER_GL selects the OpenGL that the headless backend offers:
//   es      OpenGL ES 2/3: the fixed pipeline of OpenGL 1.x is made by GLFixed (shaders)
//   core    desktop OpenGL 3.3 core profile: the same, with the shaders for desktop
//   compat  desktop OpenGL with the fixed pipeline (the functions are used directly)
//   auto    the first of them that works
// Without it the headless backend has no OpenGL (the software OpenGL is used), so that the tests are the same everywhere.

#include "Main.h"
#include <dlfcn.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <vector>

namespace
{
	typedef void* EGLDisplay;
	typedef void* EGLConfig;
	typedef void* EGLContext;
	typedef void* EGLSurface;
	typedef int EGLint;
	typedef unsigned int EGLBoolean;
	typedef unsigned int EGLenum;

	#define EGL_NONE 0x3038
	#define EGL_SURFACE_TYPE 0x3033
	#define EGL_PBUFFER_BIT 0x0001
	#define EGL_RENDERABLE_TYPE 0x3040
	#define EGL_OPENGL_ES2_BIT 0x0004
	#define EGL_OPENGL_BIT 0x0008
	#define EGL_RED_SIZE 0x3024
	#define EGL_GREEN_SIZE 0x3023
	#define EGL_BLUE_SIZE 0x3022
	#define EGL_ALPHA_SIZE 0x3021
	#define EGL_DEPTH_SIZE 0x3025
	#define EGL_STENCIL_SIZE 0x3026
	#define EGL_WIDTH 0x3057
	#define EGL_HEIGHT 0x3056
	#define EGL_CONTEXT_MAJOR_VERSION 0x3098
	#define EGL_CONTEXT_MINOR_VERSION 0x30FB
	#define EGL_CONTEXT_OPENGL_PROFILE_MASK 0x30FD
	#define EGL_CONTEXT_OPENGL_CORE_PROFILE_BIT 0x1
	#define EGL_CONTEXT_OPENGL_COMPATIBILITY_PROFILE_BIT 0x2
	#define EGL_OPENGL_ES_API 0x30A0
	#define EGL_OPENGL_API 0x30A2
	#define EGL_PLATFORM_SURFACELESS_MESA 0x31DD

	struct Egl
	{
		void* lib;
		void* libGL;
		void* libGLES;
		EGLDisplay (*GetPlatformDisplay)(EGLenum, void*, const EGLint*);
		EGLDisplay (*GetDisplay)(void*);
		EGLBoolean (*Initialize)(EGLDisplay, EGLint*, EGLint*);
		EGLBoolean (*Terminate)(EGLDisplay);
		EGLBoolean (*BindAPI)(EGLenum);
		EGLBoolean (*ChooseConfig)(EGLDisplay, const EGLint*, EGLConfig*, EGLint, EGLint*);
		EGLContext (*CreateContext)(EGLDisplay, EGLConfig, EGLContext, const EGLint*);
		EGLSurface (*CreatePbufferSurface)(EGLDisplay, EGLConfig, const EGLint*);
		EGLBoolean (*MakeCurrent)(EGLDisplay, EGLSurface, EGLSurface, EGLContext);
		EGLBoolean (*DestroySurface)(EGLDisplay, EGLSurface);
		EGLBoolean (*DestroyContext)(EGLDisplay, EGLContext);
		void* (*GetProcAddress)(const char*);
	};

	Egl E;
	bool Loaded = false, LoadTried = false;
	EGLDisplay Dpy = NULL;
	EGLConfig Cfg = NULL;
	EGLContext Ctx = NULL;
	EGLSurface Surf = NULL;
	int Kind = 0;					// 0 = desktop OpenGL with the fixed pipeline, 1 = OpenGL ES, 2 = desktop core profile
	int PosX = 0, PosY = 0, SizeW = 0, SizeH = 0;
	int StencilWanted = 8;
	bool Opened = false;
	void (*GlReadPixels)(int, int, int, int, unsigned, unsigned, void*) = NULL;
	void (*GlFinish)() = NULL;

	const char* Mode()
	{
		const char* e = getenv("PETER_GL");
		return (e && *e) ? e : NULL;
	}

	bool LoadEgl()
	{
		if (LoadTried) return Loaded;
		LoadTried = true;
		if (!Mode()) return false;
		memset(&E, 0, sizeof(E));
		E.lib = dlopen("libEGL.so.1", RTLD_NOW | RTLD_GLOBAL);
		if (!E.lib) E.lib = dlopen("libEGL.so", RTLD_NOW | RTLD_GLOBAL);
		if (!E.lib) return false;
		E.libGLES = dlopen("libGLESv2.so.2", RTLD_NOW | RTLD_GLOBAL);
		if (!E.libGLES) E.libGLES = dlopen("libGLESv2.so", RTLD_NOW | RTLD_GLOBAL);
		E.libGL = dlopen("libOpenGL.so.0", RTLD_NOW | RTLD_GLOBAL);
		if (!E.libGL) E.libGL = dlopen("libGL.so.1", RTLD_NOW | RTLD_GLOBAL);
		#define S(n, name) *(void**)&E.n = dlsym(E.lib, name)
		S(GetPlatformDisplay, "eglGetPlatformDisplay");
		S(GetDisplay, "eglGetDisplay");
		S(Initialize, "eglInitialize");
		S(Terminate, "eglTerminate");
		S(BindAPI, "eglBindAPI");
		S(ChooseConfig, "eglChooseConfig");
		S(CreateContext, "eglCreateContext");
		S(CreatePbufferSurface, "eglCreatePbufferSurface");
		S(MakeCurrent, "eglMakeCurrent");
		S(DestroySurface, "eglDestroySurface");
		S(DestroyContext, "eglDestroyContext");
		S(GetProcAddress, "eglGetProcAddress");
		#undef S
		Loaded = E.Initialize && E.BindAPI && E.ChooseConfig && E.CreateContext && E.CreatePbufferSurface && E.MakeCurrent && E.GetProcAddress
			&& (E.GetPlatformDisplay || E.GetDisplay);
		return Loaded;
	}

	bool OpenDisplay()
	{
		if (Dpy) return true;
		EGLint major = 0, minor = 0;
		// no window system: the surfaceless platform of Mesa first, then what the library selects itself
		if (E.GetPlatformDisplay)
		{
			Dpy = E.GetPlatformDisplay(EGL_PLATFORM_SURFACELESS_MESA, NULL, NULL);
			if (Dpy && !E.Initialize(Dpy, &major, &minor)) Dpy = NULL;
		}
		if (!Dpy && E.GetDisplay)
		{
			Dpy = E.GetDisplay(NULL);
			if (Dpy && !E.Initialize(Dpy, &major, &minor)) Dpy = NULL;
		}
		return Dpy != NULL;
	}

	void DestroyAll()
	{
		if (!Dpy) return;
		E.MakeCurrent(Dpy, NULL, NULL, NULL);
		if (Surf) { E.DestroySurface(Dpy, Surf); Surf = NULL; }
		if (Ctx) { E.DestroyContext(Dpy, Ctx); Ctx = NULL; }
	}

	bool MakeSurface(int w, int h)
	{
		if (Surf) { E.MakeCurrent(Dpy, NULL, NULL, NULL); E.DestroySurface(Dpy, Surf); Surf = NULL; }
		const EGLint sattr[] = { EGL_WIDTH, w, EGL_HEIGHT, h, EGL_NONE };
		Surf = E.CreatePbufferSurface(Dpy, Cfg, sattr);
		if (!Surf) return false;
		return E.MakeCurrent(Dpy, Surf, Surf, Ctx) != 0;
	}

	// tries to make a context of the kind
	bool TryKind(int kind, int w, int h)
	{
		if (!E.BindAPI(kind == 1 ? EGL_OPENGL_ES_API : EGL_OPENGL_API)) return false;
		// the depth and stencil buffers: what is wanted first, then what a small device may offer
		static const int tries[][2] = { { 24, 8 }, { 24, 0 }, { 16, 8 }, { 16, 0 } };
		bool found = false;
		for (int t = 0; t < 4 && !found; t++)
		{
			if (!StencilWanted && tries[t][1]) continue;
			const EGLint cattr[] =
			{
				EGL_SURFACE_TYPE, EGL_PBUFFER_BIT,
				EGL_RENDERABLE_TYPE, (kind == 1) ? EGL_OPENGL_ES2_BIT : EGL_OPENGL_BIT,
				EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_ALPHA_SIZE, 8,
				EGL_DEPTH_SIZE, tries[t][0], EGL_STENCIL_SIZE, tries[t][1],
				EGL_NONE
			};
			EGLint n = 0;
			if (E.ChooseConfig(Dpy, cattr, &Cfg, 1, &n) && (n >= 1)) found = true;
		}
		if (!found) return false;

		if (kind == 1)
		{
			const EGLint ctxattr[] = { EGL_CONTEXT_MAJOR_VERSION, 2, EGL_NONE };
			Ctx = E.CreateContext(Dpy, Cfg, NULL, ctxattr);
		}
		else if (kind == 2)
		{
			const EGLint ctxattr[] = { EGL_CONTEXT_MAJOR_VERSION, 3, EGL_CONTEXT_MINOR_VERSION, 3,
				EGL_CONTEXT_OPENGL_PROFILE_MASK, EGL_CONTEXT_OPENGL_CORE_PROFILE_BIT, EGL_NONE };
			Ctx = E.CreateContext(Dpy, Cfg, NULL, ctxattr);
		}
		else
		{
			const EGLint ctxattr[] = { EGL_CONTEXT_MAJOR_VERSION, 2, EGL_CONTEXT_MINOR_VERSION, 1,
				EGL_CONTEXT_OPENGL_PROFILE_MASK, EGL_CONTEXT_OPENGL_COMPATIBILITY_PROFILE_BIT, EGL_NONE };
			Ctx = E.CreateContext(Dpy, Cfg, NULL, ctxattr);
			if (!Ctx)
			{
				const EGLint plain[] = { EGL_NONE };
				Ctx = E.CreateContext(Dpy, Cfg, NULL, plain);
			}
		}
		if (!Ctx) return false;
		if (!MakeSurface(w, h)) { DestroyAll(); return false; }
		Kind = kind;
		return true;
	}
}

BOOL PlatGLAvailable()
{
	return LoadEgl() ? TRUE : FALSE;
}

int PlatGLKind() { return Kind; }

BOOL PlatGLOpen(int left, int top, int width, int height, int colorBits, int stencilBits)
{
	if (!LoadEgl() || !OpenDisplay()) return FALSE;
	if (Opened) PlatGLClose();
	if (width < 1) width = 1;
	if (height < 1) height = 1;
	StencilWanted = stencilBits;

	const char* m = Mode();
	bool ok = false;
	if (!strcmp(m, "es")) ok = TryKind(1, width, height);
	else if (!strcmp(m, "core")) ok = TryKind(2, width, height);
	else if (!strcmp(m, "compat")) ok = TryKind(0, width, height);
	else ok = TryKind(1, width, height) || TryKind(2, width, height) || TryKind(0, width, height);
	if (!ok) return FALSE;

	GlReadPixels = (void (*)(int, int, int, int, unsigned, unsigned, void*))PlatGLProc("glReadPixels");
	GlFinish = (void (*)())PlatGLProc("glFinish");
	if (!GlReadPixels) { DestroyAll(); return FALSE; }

	PosX = left; PosY = top; SizeW = width; SizeH = height;
	Opened = true;
	return TRUE;
}

void PlatGLClose()
{
	if (!Opened) return;
	Opened = false;
	DestroyAll();
	PlatOverlay(0, 0, 0, 0, NULL);
}

void PlatGLSize(int left, int top, int width, int height)
{
	if (!Opened) return;
	PosX = left; PosY = top;
	if (width < 1) width = 1;
	if (height < 1) height = 1;
	if ((width != SizeW) || (height != SizeH))
	{
		if (MakeSurface(width, height)) { SizeW = width; SizeH = height; }
	}
}

void PlatGLSwap()
{
	if (!Opened || !GlReadPixels) return;
	std::vector<unsigned char> rgba((size_t)SizeW * SizeH * 4);
	GlReadPixels(0, 0, SizeW, SizeH, 0x1908, 0x1401, &rgba[0]);			// GL_RGBA, GL_UNSIGNED_BYTE
	std::vector<DWORD> px((size_t)SizeW * SizeH);
	for (int y = 0; y < SizeH; y++)
	{
		const unsigned char* s = &rgba[(size_t)(SizeH - 1 - y) * SizeW * 4];
		DWORD* d = &px[(size_t)y * SizeW];
		for (int x = 0; x < SizeW; x++, s += 4) d[x] = ((DWORD)s[0] << 16) | ((DWORD)s[1] << 8) | s[2];
	}
	PlatOverlay(PosX, PosY, SizeW, SizeH, &px[0]);
}

void* PlatGLProc(const char* name)
{
	if (!Loaded) return NULL;
	void* p = E.GetProcAddress ? E.GetProcAddress(name) : NULL;
	if (!p && E.libGL) p = dlsym(E.libGL, name);
	if (!p && E.libGLES) p = dlsym(E.libGLES, name);
	return p;
}
