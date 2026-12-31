// The vector icons of the Material look of the editor: the pictures of the tool bar that are drawn by the program (at any size, in the colors of
// the skin) instead of the pixel pictures of the original (ToolBar.bmp).  The icons are numbered as the pictures of that strip; the data is made by
// tools/genicons.py (WinIconData.inc).  The classic pictures stay: PETER_ED_ICONS=classic brings them back, also in the Material skin.
//
//   PETER_ED_ICONS = classic | material | mono      (default: mono when the skin is Material, classic otherwise; mono = the same icons all in the color of the text)
#pragma once
#include "WinSkin.h"

bool PetIconsMaterial();																// the vector icons are in use
bool PetIconHas(int index);																// there is a vector icon for this picture of the strip
bool PetIconDraw(PetDC* dc, int index, int x, int y, int size, unsigned alpha = 255);	// false = no vector icon for the picture: draw the pixel one
