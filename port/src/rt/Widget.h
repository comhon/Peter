// The window controls of the programs (buttons, edit boxes, lists, tables ...).
// The original created the Windows controls and talked to them by messages.  The port keeps the state of every control in
// its WINITEM and draws and handles the controls itself (the Widget.cpp); this is the interface the program execution uses.
#ifndef WIDGET_H
#define WIDGET_H

// reads the current text of the control into item->Text (the text of an edit box, the selected line of a list ...)
void WidgetReadText(WINITEM* item);

#endif
