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
