// Small functions of the Windows API that need no state: rectangles.
#include "WinCore.h"

BOOL OffsetRect(LPRECT r, int dx, int dy) { if (!r) return FALSE; r->left += dx; r->right += dx; r->top += dy; r->bottom += dy; return TRUE; }
