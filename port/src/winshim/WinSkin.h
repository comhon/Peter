// The skin of the shim: the Windows 95 look of the original controls or a Material look (dark or light).
//
// The editor draws nothing by itself except the contents of its views, so everything that makes the "look" is here and in the places of the shim
// that call these functions: the system colors (the palette of the skin replaces the table of Windows), the 3D edges, the buttons, the scroll
// bars, the tree and the toolbar.  The sizes of everything stay as they are in the classic look (the scripted tests and the lessons depend on them),
// only the painting changes.
//
//   PETER_ED_SKIN = classic | material | material-light      (default: material, the dark one)
#pragma once
#include "WinCore.h"

enum PetSkinKind { PETSKIN_CLASSIC = 0, PETSKIN_DARK = 1, PETSKIN_LIGHT = 2 };

// the roles of the Material color scheme
enum PetSkinRole
{
	SK_SURFACE,			// the window (views, edit fields)
	SK_LOW,				// panels
	SK_CONTAINER,		// dialogs, buttons, the toolbar (the face of the old controls)
	SK_HIGH,			// tonal buttons, inactive captions
	SK_HIGHEST,
	SK_ON,				// text on the surface
	SK_ONVAR,			// the less important text
	SK_OUTLINE,
	SK_OUTLINEVAR,
	SK_PRIMARY,
	SK_ONPRIMARY,
	SK_PRIMCONT,		// active caption of a pane
	SK_ONPRIMCONT,
	SK_SECCONT,			// selection
	SK_ONSECCONT,
	SK_TILE,			// the light tile under the pictures of the toolbar (they are drawn for a light face)
	SK_SCRIM,
	SK_COUNT
};

int PetSkinKindNow();							// the skin in use (decided once from the environment)
inline bool PetSkinOn() { return PetSkinKindNow() != PETSKIN_CLASSIC; }
COLORREF PetSkinColor(int role);
bool PetSkinSysColor(int index, DWORD* color);	// the replacement of GetSysColor (COLOR_BTNFACE ...); false in the classic look

// drawing with an alpha channel (anti-aliased shapes); the colors are COLORREF
void PetBlendPixel(PetDC* dc, int x, int y, COLORREF color, unsigned alpha);		// WinGdi.cpp: one pixel, alpha 0..255
void PetRoundFill(PetDC* dc, int x, int y, int w, int h, int radius, COLORREF color, unsigned alpha = 255);
void PetRoundFrame(PetDC* dc, int x, int y, int w, int h, int radius, int thick, COLORREF color, unsigned alpha = 255);
void PetDisc(PetDC* dc, int cx2, int cy2, int radius2, COLORREF color, unsigned alpha = 255);			// the center and radius in half pixels
void PetRing(PetDC* dc, int cx2, int cy2, int radius2, int thick, COLORREF color, unsigned alpha = 255);
void PetLineAA(PetDC* dc, float x0, float y0, float x1, float y1, float thick, COLORREF color, unsigned alpha = 255);
void PetChevron(PetDC* dc, int cx, int cy, int size, int dir, COLORREF color);		// dir 0 up, 1 down, 2 left, 3 right
void PetTick(PetDC* dc, int x, int y, int size, COLORREF color);					// a check mark in the square x,y,size
