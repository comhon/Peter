// The "remote" backend of the plain interface (WinCore.h): the editor runs as a process of its own, and the application around it (the
// Android app: EditorActivity) shows its screen and gives it the input.  Used when PETER_ED_REMOTE=<the file of the frames> is set.
//
//   screen   the file PETER_ED_FRAME (the editor makes it) holds a header of 64 bytes and the pixels as bytes R,G,B,255
//            header (little endian): "PETF", u32 version = 1, u32 width, u32 height, u32 stride in bytes, u32 sequence number
//   input    the standard input, one command in a line (the application writes, the editor reads):
//              r W H              the size of the screen (virtual pixels); the first one is waited for when the editor starts
//              m X Y | d X Y B | u X Y B       the mouse: move, button down, button up (B = 1 left, 2 right, 3 middle)
//              w X Y N            the wheel (N > 0 up)
//              k VK MODS D        a key (virtual key of Windows, MODS = 1 shift, 2 control, 4 alt, D = 1 down / 0 up)
//              c CODE             a character (Unicode)
//              C BASE64           the clipboard of the system (the text), sent when it changes and when the application gets the focus
//              x ID               the command of the editor (the number of resource.h, as a menu item), e.g. Save, Start
//                                 the commands that exist only for the application: 22000 Make a program, 22200 dump the state of the program,
//                                 22201 read the folder of the programs again
//              q                  quit (the editor asks about unsaved work like when its window is closed)
//   output   the standard output (the application reads); the standard output of the editor itself goes to the standard error
//              F SEQ W H          a new picture of the screen is in the file
//              T TEXT             the title of the editor window
//              K 1|0              the keyboard of the system is wanted or not
//              B BASE64           put this text into the clipboard of the system
//              RUN PATH           start the program (the game), F5 of the editor
//              SHARE PATH         give the file to the user (the exported programs)
//              CUR N              the shape of the cursor (0 arrow, 1 text, 2 wait, 3 cross, 4 sizeWE, 5 sizeNS, 6 sizeAll, 7 hand)
//              DUMP PATH          the state of the program (the format is in src/ed/ProgDump.cpp) is in this file: the answer to the command 22200
//                                 (IDN_DUMPPROG); the lessons of the app check the work of the learner with it
#include "WinCore.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <poll.h>
#include <time.h>
#include <errno.h>
#include <sys/mman.h>

namespace
{
	bool					Active = false;
	int						MsgFd = -1;
	std::string				InBuf;
	bool					InEof = false;
	unsigned				EofAt = 0;
	std::deque<PetUiEvent>	Pending;
	int						ScrW = 1024, ScrH = 700;
	std::string				FramePath;
	int						FrameFd = -1;
	uint8_t*				Frame = NULL;
	size_t					FrameSize = 0;
	uint32_t				Seq = 0;
	std::string				Clip;
	bool					GotSize = false;

	const char B64[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

	std::string Encode(const std::string& s)
	{
		std::string o;
		for (size_t i = 0; i < s.size(); i += 3)
		{
			unsigned v = (unsigned char)s[i] << 16;
			if (i + 1 < s.size()) v |= (unsigned char)s[i + 1] << 8;
			if (i + 2 < s.size()) v |= (unsigned char)s[i + 2];
			o += B64[(v >> 18) & 63]; o += B64[(v >> 12) & 63];
			o += i + 1 < s.size() ? B64[(v >> 6) & 63] : '=';
			o += i + 2 < s.size() ? B64[v & 63] : '=';
		}
		return o;
	}

	std::string Decode(const std::string& s)
	{
		std::string o;
		unsigned v = 0; int bits = 0;
		for (size_t i = 0; i < s.size(); i++)
		{
			const char* p = strchr(B64, s[i]);
			if (!p || !s[i]) continue;
			v = (v << 6) | (unsigned)(p - B64);
			bits += 6;
			if (bits >= 8) { bits -= 8; o += (char)((v >> bits) & 255); }
		}
		return o;
	}

	unsigned NowMs()
	{
		struct timespec ts;
		clock_gettime(CLOCK_MONOTONIC, &ts);
		return (unsigned)(ts.tv_sec * 1000u + ts.tv_nsec / 1000000u);
	}

	void Send(const std::string& line)
	{
		if (MsgFd < 0) return;
		std::string l = line + "\n";
		const char* p = l.data();
		size_t n = l.size();
		while (n > 0)
		{
			ssize_t w = write(MsgFd, p, n);
			if (w < 0) { if (errno == EINTR) continue; return; }
			p += w; n -= (size_t)w;
		}
	}

	void WriteHeader(int w, int h)
	{
		memcpy(Frame, "PETF", 4);
		uint32_t* h32 = (uint32_t*)(Frame + 4);
		h32[0] = 1; h32[1] = (uint32_t)w; h32[2] = (uint32_t)h; h32[3] = (uint32_t)w * 4; h32[4] = Seq;
	}

	// the file grows when a bigger screen is needed and never shrinks: the application keeps it mapped, and the access to a mapped
	// part that was cut off kills it
	int FrameW = 0, FrameH = 0;		// the size of the picture that the header of the file says (ScrW/ScrH is the size the application asked for)

	void MapFrame(int w, int h)
	{
		size_t size = 64 + (size_t)w * h * 4;
		if (FrameFd < 0) FrameFd = open(FramePath.c_str(), O_RDWR | O_CREAT, 0600);
		if (FrameFd < 0) return;
		if (Frame && size <= FrameSize) { WriteHeader(w, h); FrameW = w; FrameH = h; return; }
		if (Frame) munmap(Frame, FrameSize);
		Frame = NULL;
		if (ftruncate(FrameFd, (off_t)size) != 0) return;
		void* m = mmap(NULL, size, PROT_READ | PROT_WRITE, MAP_SHARED, FrameFd, 0);
		if (m == MAP_FAILED) return;
		Frame = (uint8_t*)m;
		FrameSize = size;
		WriteHeader(w, h);
		FrameW = w; FrameH = h;
	}

	void Parse(const std::string& line)
	{
		if (line.empty()) return;
		PetUiEvent ev;
		memset(&ev, 0, sizeof(ev));
		int a = 0, b = 0, c = 0, d = 0;
		const char* s = line.c_str();
		switch (s[0])
		{
		case 'r':
			if (sscanf(s + 1, "%d %d", &a, &b) == 2 && a > 0 && b > 0)
			{
				if (!GotSize) { GotSize = true; ScrW = a; ScrH = b; }
				else { ev.type = PUE_RESIZE; ev.x = a; ev.y = b; Pending.push_back(ev); ScrW = a; ScrH = b; }
			}
			break;
		case 'm': if (sscanf(s + 1, "%d %d", &a, &b) == 2) { ev.type = PUE_MOUSEMOVE; ev.x = a; ev.y = b; Pending.push_back(ev); } break;
		case 'd': case 'u':
			if (sscanf(s + 1, "%d %d %d", &a, &b, &c) >= 2)
			{
				ev.type = s[0] == 'd' ? PUE_MOUSEDOWN : PUE_MOUSEUP; ev.x = a; ev.y = b;
				ev.button = c > 0 ? c : 1;
				Pending.push_back(ev);
			}
			break;
		case 'w': if (sscanf(s + 1, "%d %d %d", &a, &b, &c) == 3) { ev.type = PUE_WHEEL; ev.x = a; ev.y = b; ev.button = c; Pending.push_back(ev); } break;
		case 'k':
			if (sscanf(s + 1, "%d %d %d", &a, &b, &c) == 3) { ev.type = c ? PUE_KEYDOWN : PUE_KEYUP; ev.key = a; ev.mods = b; Pending.push_back(ev); }
			break;
		case 'c': if (sscanf(s + 1, "%d", &a) == 1 && a > 0) { ev.type = PUE_CHAR; ev.ch = (unsigned)a; Pending.push_back(ev); } break;
		case 'C': Clip = Decode(line.size() > 2 ? line.substr(2) : std::string()); break;
		case 'x': if (sscanf(s + 1, "%d", &a) == 1 && a > 0) { ev.type = PUE_COMMAND; ev.key = a; Pending.push_back(ev); } break;
		case 'q': ev.type = PUE_QUIT; Pending.push_back(ev); break;
		default: break;
		}
		(void)d;
	}

	void Read(int timeoutMs)
	{
		struct pollfd p;
		p.fd = 0; p.events = POLLIN; p.revents = 0;
		if (InEof) { if (timeoutMs > 0) usleep((useconds_t)timeoutMs * 1000); return; }
		int r = poll(&p, 1, timeoutMs);
		if (r <= 0) return;
		char buf[4096];
		ssize_t n = read(0, buf, sizeof(buf));
		if (n == 0 || (n < 0 && errno != EINTR && errno != EAGAIN)) { InEof = true; EofAt = NowMs(); PetUiEvent ev; memset(&ev, 0, sizeof(ev)); ev.type = PUE_QUIT; Pending.push_back(ev); return; }
		if (n < 0) return;
		InBuf.append(buf, (size_t)n);
		size_t nl;
		while ((nl = InBuf.find('\n')) != std::string::npos)
		{
			Parse(InBuf.substr(0, nl));
			InBuf.erase(0, nl + 1);
		}
	}
}

bool PetRemoteActive()
{
	static int v = -1;
	if (v < 0) { const char* e = getenv("PETER_ED_REMOTE"); v = (e && *e) ? 1 : 0; }
	return v != 0;
}

void PetRemoteSend(const char* type, const std::string& arg)
{
	if (!Active) return;
	Send(arg.empty() ? std::string(type) : std::string(type) + " " + arg);
}

bool PetRemoteOpen(int width, int height, const char* title)
{
	const char* f = getenv("PETER_ED_FRAME");
	FramePath = (f && *f) ? f : (std::string(getenv("PETER_ED_REMOTE")) == "1" ? "/tmp/peter-ed-frame.bin" : getenv("PETER_ED_REMOTE"));
	// the messages go to the standard output, whatever else prints goes to the standard error
	MsgFd = dup(1);
	dup2(2, 1);
	Active = true;
	ScrW = width; ScrH = height;
	unsigned t0 = NowMs();
	while (!GotSize && NowMs() - t0 < 5000) Read(100);
	MapFrame(ScrW, ScrH);
	Send(std::string("T ") + (title ? title : ""));
	return true;
}

void PetRemoteClose() { Send("T "); if (Frame) munmap(Frame, FrameSize); Frame = NULL; Active = false; }

void PetRemoteScreenSize(int* w, int* h) { *w = ScrW; *h = ScrH; }

void PetRemotePresent(const uint32_t* pixels, int width, int height)
{
	// the size of the picture is the one of the editor, which follows the application only after it has handled the resize event
	if (width != FrameW || height != FrameH || !Frame) { ScrW = width; ScrH = height; MapFrame(width, height); }
	if (!Frame) return;
	uint32_t* dst = (uint32_t*)(Frame + 64);
	size_t n = (size_t)width * height;
	for (size_t i = 0; i < n; i++)
	{
		uint32_t v = pixels[i];
		dst[i] = 0xff000000u | ((v & 0xff) << 16) | (v & 0xff00) | ((v >> 16) & 0xff);
	}
	Seq++;
	((uint32_t*)(Frame + 4))[4] = Seq;
	Send("F " + std::to_string(Seq) + " " + std::to_string(width) + " " + std::to_string(height));
}

bool PetRemoteWait(PetUiEvent* ev, int timeoutMs)
{
	memset(ev, 0, sizeof(*ev));
	if (Pending.empty()) Read(timeoutMs < 0 ? 1000 : timeoutMs);
	if (Pending.empty())
	{
		// the application is gone, and the editor did not quit (it asks about unsaved work): it ends itself
		if (InEof && NowMs() - EofAt > 3000) _exit(0);
		ev->type = PUE_TIMEOUT;
		return true;
	}
	*ev = Pending.front();
	Pending.pop_front();
	return true;
}

unsigned PetRemoteTicks() { return NowMs(); }
void PetRemoteCursor(int shape) { static int last = -1; if (shape != last) { last = shape; Send("CUR " + std::to_string(shape)); } }
bool PetRemoteGetClipboard(std::string* text) { *text = Clip; return true; }
void PetRemoteSetClipboard(const std::string& text) { Clip = text; Send("B " + Encode(text)); }
void PetRemoteKeyboard(bool wanted) { static int last = -1; if ((int)wanted != last) { last = wanted; Send(wanted ? "K 1" : "K 0"); } }

// for the code of the editor that is written for the old compiler and does not include the shim (ProgMake.cpp): give the file to the user
extern "C" void PetShellShare(const char* path)
{
	std::string p = path ? path : "";
	for (size_t i = 0; i < p.size(); i++) if (p[i] == '\\') p[i] = '/';
	if (PetRemoteActive()) PetRemoteSend("SHARE", p);
}

// a message of the editor to the application that is not one of the fixed ones (DUMP file ...)
extern "C" void PetShellMessage(const char* tag, const char* text)
{
	if (PetRemoteActive()) PetRemoteSend(tag ? tag : "?", text ? text : "");
}
