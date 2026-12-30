// The resources of the editor (the data are made by tools/genwinres.py from src/ed/Resource.rc and embedded in the program) and the
// functions of the Windows API that read them: FindResource, LoadResource, LoadBitmap, LoadIcon, LoadCursor.
#include "WinCore.h"
#include "resource.h"
#include <string.h>

#ifndef PET_ED_DIR
#define PET_ED_DIR "src/ed"
#endif
#include "WinResData.inc"

const PetResFile* PetFindResFile(const char* type, int id)
{
	for (const PetResFile* r = PetResFiles; r->type; r++)
		if (r->id == id && !strcasecmp(r->type, type)) return r;
	return NULL;
}

const PetDlgTemplate* PetFindDialog(int id)
{
	for (const PetDlgTemplate* d = PetDialogs; d->ctl; d++) if (d->id == id) return d;
	return NULL;
}

const PetAccel* PetAccelList() { return PetAccels; }

static const char* TypeName(LPCSTR type, char* buf)
{
	if ((uintptr_t)type > 0xFFFF) return type;
	switch ((int)(uintptr_t)type)
	{
	case 2: return "BITMAP"; case 3: return "ICON"; case 1: return "CURSOR"; case 5: return "DIALOG";
	}
	sprintf(buf, "#%d", (int)(uintptr_t)type);
	return buf;
}

HRSRC FindResource(HMODULE, LPCSTR name, LPCSTR type)
{
	char tb[16];
	const char* t = TypeName(type, tb);
	if ((uintptr_t)name > 0xFFFF) return NULL;
	return (HRSRC)PetFindResFile(t, (int)(uintptr_t)name);
}
// The resource compiler of Windows takes the picture from a .bmp file without its header of the file (14 bytes); the resources of the shim are the
// files as they are, so the data of a bitmap start after the header.
static int HeadSkip(const PetResFile* r) { return (!strcasecmp(r->type, "BITMAP") && r->end - r->begin > 14 && r->begin[0] == 'B' && r->begin[1] == 'M') ? 14 : 0; }
HGLOBAL LoadResource(HMODULE, HRSRC r) { return r ? (HGLOBAL)(((const PetResFile*)r)->begin + HeadSkip((const PetResFile*)r)) : NULL; }
LPVOID LockResource(HGLOBAL h) { return (LPVOID)h; }
DWORD SizeofResource(HMODULE, HRSRC r) { return r ? (DWORD)(((const PetResFile*)r)->end - ((const PetResFile*)r)->begin - HeadSkip((const PetResFile*)r)) : 0; }

HBITMAP LoadBitmap(HINSTANCE, LPCSTR name)
{
	if ((uintptr_t)name > 0xFFFF) return NULL;
	const PetResFile* r = PetFindResFile("BITMAP", (int)(uintptr_t)name);
	if (!r) return NULL;
	return (HBITMAP)PetBitmapFromFile(r->begin, (size_t)(r->end - r->begin), false, NULL, NULL);
}

HICON LoadIcon(HINSTANCE, LPCSTR name)
{
	if ((uintptr_t)name > 0xFFFF) return NULL;
	const PetResFile* r = PetFindResFile("ICON", (int)(uintptr_t)name);
	PetCursor* c = new PetCursor();
	c->kind = GDI_ICON;
	if (r) c->image = PetBitmapFromFile(r->begin, (size_t)(r->end - r->begin), true, &c->hx, &c->hy);
	return (HICON)c;
}

HCURSOR LoadCursor(HINSTANCE inst, LPCSTR name)
{
	int id = (int)(uintptr_t)name;
	PetCursor* c = new PetCursor();
	if (!inst || (uintptr_t)name > 0xFFFF)
	{
		int shape = 0;
		switch (id)
		{
		case 32513: shape = 1; break; case 32514: case 32650: shape = 2; break; case 32515: shape = 3; break;
		case 32644: shape = 4; break; case 32645: shape = 5; break; case 32646: case 32642: case 32643: shape = 6; break; case 32649: shape = 7; break;
		}
		c->hx = shape;
		return (HCURSOR)c;
	}
	const PetResFile* r = PetFindResFile("CURSOR", id);
	if (r) c->image = PetBitmapFromFile(r->begin, (size_t)(r->end - r->begin), true, &c->hx, &c->hy);
	else c->hx = 0;
	return (HCURSOR)c;
}

int LoadString(HINSTANCE, UINT, LPSTR buf, int n) { if (buf && n > 0) buf[0] = 0; return 0; }
