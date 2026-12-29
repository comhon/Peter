// The OpenGL of the platform layer on SDL2 (hardware 3D).  The rendering goes into a frame buffer object of a context of a hidden
// window; at the end of each frame the picture is read back and handed to the display as the overlay (PlatOverlay), where
// PlatSDL.cpp composes it with the 2D screen and the controls.  So the 3D works in any window, on any system SDL can make a context
// on, and a picture of the 3D is always a picture the runtime can capture.
//
// Which OpenGL: PETER_GL=compat|core|es|auto (default auto: the compatibility profile first, as it runs the fixed pipeline of the
// original drivers directly; then the core profile and OpenGL ES through the shader emulation of GLFixed/FxGLES).
// PETER_GL=off (or soft) switches the hardware off: the software renderer is used.
#define SDL_MAIN_HANDLED
#include <SDL.h>
#include "Main.h"
#include <vector>
#include <string>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#define PGLCALL __stdcall
#else
#define PGLCALL
#endif

namespace
{
	SDL_Window*		GW = NULL;
	SDL_GLContext	Ctx = NULL;
	int				Kind = -1;				// 0 compatibility, 1 ES, 2 core; -1 = not opened
	bool			Tried = false, Works = false;
	int				Left = 0, Top = 0, W = 0, H = 0;
	unsigned		Fbo = 0, ColorTex = 0, DepthRb = 0, StencilRb = 0;
	int				StencilWanted = 0;
	std::vector<unsigned char>	Raw;
	std::vector<DWORD>			Pix;

	typedef void (PGLCALL *PFNGENS)(int, unsigned*);
	typedef void (PGLCALL *PFNDELS)(int, const unsigned*);
	typedef void (PGLCALL *PFNBIND)(unsigned, unsigned);
	typedef void (PGLCALL *PFNRBSTORAGE)(unsigned, unsigned, int, int);
	typedef void (PGLCALL *PFNFBRB)(unsigned, unsigned, unsigned, unsigned);
	typedef void (PGLCALL *PFNFBTEX)(unsigned, unsigned, unsigned, unsigned, int);
	typedef unsigned (PGLCALL *PFNCHECK)(unsigned);
	typedef void (PGLCALL *PFNTEXIMAGE)(unsigned, int, int, int, int, int, unsigned, unsigned, const void*);
	typedef void (PGLCALL *PFNTEXPARAM)(unsigned, unsigned, int);
	typedef void (PGLCALL *PFNGENTEX)(int, unsigned*);
	typedef void (PGLCALL *PFNBINDTEX)(unsigned, unsigned);
	typedef void (PGLCALL *PFNDELTEX)(int, const unsigned*);
	typedef void (PGLCALL *PFNREAD)(int, int, int, int, unsigned, unsigned, void*);
	typedef void (PGLCALL *PFNFINISH)();
	typedef void (PGLCALL *PFNVIEWPORT)(int, int, int, int);
	typedef void (PGLCALL *PFNPIXELSTORE)(unsigned, int);

	PFNGENS GenFramebuffers, GenRenderbuffers;
	PFNDELS DeleteFramebuffers, DeleteRenderbuffers;
	PFNBIND BindFramebuffer, BindRenderbuffer;
	PFNRBSTORAGE RenderbufferStorage;
	PFNFBRB FramebufferRenderbuffer;
	PFNFBTEX FramebufferTexture2D;
	PFNCHECK CheckFramebufferStatus;
	PFNTEXIMAGE TexImage2D;
	PFNTEXPARAM TexParameteri;
	PFNGENTEX GenTextures;
	PFNBINDTEX BindTexture;
	PFNDELTEX DeleteTextures;
	PFNREAD ReadPixels;
	PFNFINISH Finish;
	PFNVIEWPORT Viewport;
	PFNPIXELSTORE PixelStorei;

	const unsigned GL_FRAMEBUFFER_ = 0x8D40, GL_RENDERBUFFER_ = 0x8D41, GL_COLOR_ATTACHMENT0_ = 0x8CE0, GL_DEPTH_ATTACHMENT_ = 0x8D00,
		GL_STENCIL_ATTACHMENT_ = 0x8D20, GL_DEPTH_STENCIL_ATTACHMENT_ = 0x821A, GL_DEPTH24_STENCIL8_ = 0x88F0 /* the ES one; the desktop one is 0x88F0 too */,
		GL_FRAMEBUFFER_COMPLETE_ = 0x8CD5, GL_TEXTURE_2D_ = 0x0DE1, GL_RGBA_ = 0x1908, GL_UNSIGNED_BYTE_ = 0x1401,
		GL_TEXTURE_MIN_FILTER_ = 0x2801, GL_TEXTURE_MAG_FILTER_ = 0x2800, GL_NEAREST_ = 0x2600, GL_DEPTH_COMPONENT16_ = 0x81A5,
		GL_DEPTH_COMPONENT24_ = 0x81A6, GL_STENCIL_INDEX8_ = 0x8D48, GL_PACK_ALIGNMENT_ = 0x0D05;

	void* P(const char* a, const char* b = NULL)
	{
		void* f = SDL_GL_GetProcAddress(a);
		if (!f && b) f = SDL_GL_GetProcAddress(b);
		return f;
	}

	bool LoadFbo()
	{
		GenFramebuffers = (PFNGENS)P("glGenFramebuffers", "glGenFramebuffersEXT");
		DeleteFramebuffers = (PFNDELS)P("glDeleteFramebuffers", "glDeleteFramebuffersEXT");
		BindFramebuffer = (PFNBIND)P("glBindFramebuffer", "glBindFramebufferEXT");
		GenRenderbuffers = (PFNGENS)P("glGenRenderbuffers", "glGenRenderbuffersEXT");
		DeleteRenderbuffers = (PFNDELS)P("glDeleteRenderbuffers", "glDeleteRenderbuffersEXT");
		BindRenderbuffer = (PFNBIND)P("glBindRenderbuffer", "glBindRenderbufferEXT");
		RenderbufferStorage = (PFNRBSTORAGE)P("glRenderbufferStorage", "glRenderbufferStorageEXT");
		FramebufferRenderbuffer = (PFNFBRB)P("glFramebufferRenderbuffer", "glFramebufferRenderbufferEXT");
		FramebufferTexture2D = (PFNFBTEX)P("glFramebufferTexture2D", "glFramebufferTexture2DEXT");
		CheckFramebufferStatus = (PFNCHECK)P("glCheckFramebufferStatus", "glCheckFramebufferStatusEXT");
		TexImage2D = (PFNTEXIMAGE)P("glTexImage2D");
		TexParameteri = (PFNTEXPARAM)P("glTexParameteri");
		GenTextures = (PFNGENTEX)P("glGenTextures");
		BindTexture = (PFNBINDTEX)P("glBindTexture");
		DeleteTextures = (PFNDELTEX)P("glDeleteTextures");
		ReadPixels = (PFNREAD)P("glReadPixels");
		Finish = (PFNFINISH)P("glFinish");
		Viewport = (PFNVIEWPORT)P("glViewport");
		PixelStorei = (PFNPIXELSTORE)P("glPixelStorei");
		return GenFramebuffers && DeleteFramebuffers && BindFramebuffer && GenRenderbuffers && DeleteRenderbuffers && BindRenderbuffer &&
			RenderbufferStorage && FramebufferRenderbuffer && FramebufferTexture2D && CheckFramebufferStatus && TexImage2D && TexParameteri &&
			GenTextures && BindTexture && DeleteTextures && ReadPixels && Finish && Viewport && PixelStorei;
	}

	void FreeFbo()
	{
		if (!Ctx) return;
		if (BindFramebuffer) BindFramebuffer(GL_FRAMEBUFFER_, 0);
		if (Fbo) DeleteFramebuffers(1, &Fbo);
		if (ColorTex) DeleteTextures(1, &ColorTex);
		if (DepthRb) DeleteRenderbuffers(1, &DepthRb);
		if (StencilRb) DeleteRenderbuffers(1, &StencilRb);
		Fbo = ColorTex = DepthRb = StencilRb = 0;
	}

	bool MakeFbo(int w, int h)
	{
		FreeFbo();
		GenFramebuffers(1, &Fbo);
		BindFramebuffer(GL_FRAMEBUFFER_, Fbo);

		GenTextures(1, &ColorTex);
		BindTexture(GL_TEXTURE_2D_, ColorTex);
		TexParameteri(GL_TEXTURE_2D_, GL_TEXTURE_MIN_FILTER_, GL_NEAREST_);
		TexParameteri(GL_TEXTURE_2D_, GL_TEXTURE_MAG_FILTER_, GL_NEAREST_);
		TexImage2D(GL_TEXTURE_2D_, 0, GL_RGBA_, w, h, 0, GL_RGBA_, GL_UNSIGNED_BYTE_, NULL);
		FramebufferTexture2D(GL_FRAMEBUFFER_, GL_COLOR_ATTACHMENT0_, GL_TEXTURE_2D_, ColorTex, 0);
		BindTexture(GL_TEXTURE_2D_, 0);

		// depth and stencil: one packed buffer when there is one, else two
		GenRenderbuffers(1, &DepthRb);
		BindRenderbuffer(GL_RENDERBUFFER_, DepthRb);
		RenderbufferStorage(GL_RENDERBUFFER_, GL_DEPTH24_STENCIL8_, w, h);
		FramebufferRenderbuffer(GL_FRAMEBUFFER_, GL_DEPTH_STENCIL_ATTACHMENT_, GL_RENDERBUFFER_, DepthRb);
		if (CheckFramebufferStatus(GL_FRAMEBUFFER_) != GL_FRAMEBUFFER_COMPLETE_)
		{
			FramebufferRenderbuffer(GL_FRAMEBUFFER_, GL_DEPTH_STENCIL_ATTACHMENT_, GL_RENDERBUFFER_, 0);
			RenderbufferStorage(GL_RENDERBUFFER_, (Kind == 1) ? GL_DEPTH_COMPONENT16_ : GL_DEPTH_COMPONENT24_, w, h);
			FramebufferRenderbuffer(GL_FRAMEBUFFER_, GL_DEPTH_ATTACHMENT_, GL_RENDERBUFFER_, DepthRb);
			GenRenderbuffers(1, &StencilRb);
			BindRenderbuffer(GL_RENDERBUFFER_, StencilRb);
			RenderbufferStorage(GL_RENDERBUFFER_, GL_STENCIL_INDEX8_, w, h);
			FramebufferRenderbuffer(GL_FRAMEBUFFER_, GL_STENCIL_ATTACHMENT_, GL_RENDERBUFFER_, StencilRb);
		}
		BindRenderbuffer(GL_RENDERBUFFER_, 0);
		return CheckFramebufferStatus(GL_FRAMEBUFFER_) == GL_FRAMEBUFFER_COMPLETE_;
	}

	void Destroy()
	{
		FreeFbo();
		if (Ctx) { SDL_GL_DeleteContext(Ctx); Ctx = NULL; }
		if (GW) { SDL_DestroyWindow(GW); GW = NULL; }
		Kind = -1;
	}

	// a context of the kind (0 compatibility, 1 ES, 2 core) on a new hidden window
	bool Create(int kind, int stencil)
	{
		Destroy();
		SDL_GL_ResetAttributes();
		SDL_GL_SetAttribute(SDL_GL_RED_SIZE, 8);
		SDL_GL_SetAttribute(SDL_GL_GREEN_SIZE, 8);
		SDL_GL_SetAttribute(SDL_GL_BLUE_SIZE, 8);
		SDL_GL_SetAttribute(SDL_GL_ALPHA_SIZE, 8);
		SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
		SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, stencil);
		if (kind == 0)
		{
			SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_COMPATIBILITY);
			SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
			SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
		}
		else if (kind == 1)
		{
			SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
			SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
			SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
		}
		else
		{
			SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
			SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
			SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
		}

		GW = SDL_CreateWindow("3D", 0, 0, 64, 64, SDL_WINDOW_HIDDEN | SDL_WINDOW_OPENGL);
		if (!GW) return false;
		Ctx = SDL_GL_CreateContext(GW);
		if (!Ctx) { Destroy(); return false; }
		if (SDL_GL_MakeCurrent(GW, Ctx) != 0) { Destroy(); return false; }
		SDL_GL_SetSwapInterval(0);
		Kind = kind;
		if (!LoadFbo()) { Destroy(); return false; }
		return true;
	}
}

BOOL PlatGLAvailable()
{
	if (!Tried)
	{
		Tried = true;
		const char* e = getenv("PETER_GL");
		bool off = e && (!strcmp(e, "off") || !strcmp(e, "soft") || !strcmp(e, "0"));
		Works = !off && SDL_WasInit(SDL_INIT_VIDEO) && SDL_GL_LoadLibrary(NULL) == 0;
	}
	return Works;
}

int PlatGLKind() { return Kind < 0 ? 0 : Kind; }

BOOL PlatGLOpen(int left, int top, int width, int height, int colorBits, int stencilBits)
{
	if (!PlatGLAvailable()) return FALSE;
	PlatGLClose();
	if (width < 1) width = 1;
	if (height < 1) height = 1;

	int order[3] = { 0, 2, 1 };
	const char* e = getenv("PETER_GL");
	if (e && !strcmp(e, "core")) { order[0] = 2; order[1] = 0; order[2] = 1; }
	else if (e && !strcmp(e, "es")) { order[0] = 1; order[1] = 2; order[2] = 0; }
	else if (e && !strcmp(e, "compat")) { order[0] = 0; order[1] = 2; order[2] = 1; }

	bool ok = false;
	for (int i = 0; i < 3 && !ok; i++)
	{
		if (!Create(order[i], stencilBits)) continue;
		if (MakeFbo(width, height)) ok = true;
		else Destroy();
	}
	if (!ok) return FALSE;

	if (getenv("PETER_GLDEBUG"))
		fprintf(stderr, "gl: open %dx%d, %s context (kind %d)\n", width, height, Kind == 0 ? "compatibility" : (Kind == 1 ? "ES" : "core"), Kind);

	Left = left; Top = top; W = width; H = height;
	StencilWanted = stencilBits;
	Viewport(0, 0, W, H);
	return TRUE;
}

void PlatGLClose()
{
	if (Ctx && getenv("PETER_GLDEBUG")) fprintf(stderr, "gl: close\n");
	Destroy();
	PlatOverlay(0, 0, 0, 0, NULL);
}

void PlatGLSize(int left, int top, int width, int height)
{
	if (!Ctx) return;
	if (width < 1) width = 1;
	if (height < 1) height = 1;
	Left = left; Top = top;
	if (width != W || height != H)
	{
		W = width; H = height;
		SDL_GL_MakeCurrent(GW, Ctx);
		MakeFbo(W, H);
		Viewport(0, 0, W, H);
	}
}

void PlatGLSwap()
{
	if (!Ctx || W < 1 || H < 1) return;
	Finish();
	Raw.resize((size_t)W * H * 4);
	PixelStorei(GL_PACK_ALIGNMENT_, 1);
	ReadPixels(0, 0, W, H, GL_RGBA_, GL_UNSIGNED_BYTE_, &Raw[0]);
	Pix.resize((size_t)W * H);
	for (int y = 0; y < H; y++)
	{
		const unsigned char* s = &Raw[(size_t)(H - 1 - y) * W * 4];
		DWORD* d = &Pix[(size_t)y * W];
		for (int x = 0; x < W; x++, s += 4)
			d[x] = ((DWORD)s[0] << 16) | ((DWORD)s[1] << 8) | s[2];
	}
	PlatOverlay(Left, Top, W, H, &Pix[0]);
}

void* PlatGLProc(const char* name)
{
	return SDL_GL_GetProcAddress(name);
}
