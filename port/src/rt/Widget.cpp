#include "Main.h"

// The controls are not drawn yet (the first runtime runs the programs without them); the items keep their state and
// the programs get valid ids, so they run and just do not show the controls.

static int WidgetCounter = 0;

void* WidgetCreate(WINITEM* item, bool window) { return (void*)(intptr_t)(++WidgetCounter); }
void WidgetInit(WINITEM* item) {}
void WidgetDestroy(WINITEM* item) { item->Wnd = NULL; }
void WidgetFocus(WINITEM* item) {}
void WidgetEnable(WINITEM* item, bool enable) {}
void WidgetSetFont(WINITEM* item) {}
void WidgetInvalidate(WINITEM* item) {}
void WidgetReadText(WINITEM* item) {}
void WidgetSetCheck(WINITEM* item, int state) {}
int WidgetGetPos(WINITEM* item) { return -1; }
void WidgetGetSel(WINITEM* item, int* from, int* to) { if (from) *from = 0; if (to) *to = 0; }
int WidgetLineFromChar(WINITEM* item, int pos) { return 0; }
int WidgetLineIndex(WINITEM* item, int line) { return 0; }
void WidgetTableAddColumn(WINITEM* item, int col, const char* title, int width, int align) {}
void WidgetTableAddRow(WINITEM* item, int row) {}
int WidgetTableColumnWidth(WINITEM* item, int col) { return 16*8; }

// --- state changes are only recorded in the item for now; the controls get drawn by the runtime later ---
void WidgetSetText(WINITEM* item, const char* text) { }
void WidgetSelectString(WINITEM* item, const char* text) { }
void WidgetSetSel(WINITEM* item, int from, int to) { }
void WidgetScrollCaret(WINITEM* item) { }
int WidgetFirstLine(WINITEM* item) { return 0; }
void WidgetScrollLines(WINITEM* item, int lines) { }
void WidgetSetRedraw(WINITEM* item, bool redraw) { }
void WidgetSetRichText(WINITEM* item, const char* text, bool rtf) { }
void WidgetSetReadOnly(WINITEM* item, bool readonly) { }
void WidgetListClear(WINITEM* item) { }
void WidgetListAdd(WINITEM* item, const char* text) { }
void WidgetSetPos(WINITEM* item, int pos) { }
void WidgetSetScroll(WINITEM* item, int pos, int page) { }
void WidgetTableClear(WINITEM* item) { }
void WidgetTableSetText(WINITEM* item, int row, int col) { }
void WidgetTableSelect(WINITEM* item, int row, bool focus) { }
void WidgetTableEnsureVisible(WINITEM* item, int row) { }
void WidgetTableSetColumnWidth(WINITEM* item, int col, int width) { }
void WidgetTableSetNoScroll(WINITEM* item, bool noscroll, bool noheader) { }
void WidgetSetColor(WINITEM* item, int what, DWORD rgb) { }
void WidgetShow(WINITEM* item, bool show) { }
void WidgetMove(WINITEM* item) { }
void WidgetFrame(WINITEM* item) { }
void WidgetSetIcon(WINITEM* item, void* icon) { }
void WidgetSetTop(WINITEM* item, bool top) { }
void WidgetState(WINITEM* item, int state) { }
void WidgetGetRect(WINITEM* item, int* left, int* top, int* width, int* height) { *left = item->Left; *top = item->Top; *width = item->Width; *height = item->Height; }
void WidgetGetClient(WINITEM* item, int* width, int* height) { *width = item->Width; *height = item->Height; }
void WidgetPress(WINITEM* item) { }
