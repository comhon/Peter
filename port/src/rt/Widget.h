// The window controls of the programs (buttons, edit boxes, lists, tables ...) and the windows of a program.
// The original created the Windows controls and talked to them by messages.  The port keeps the state of every control in
// its WINITEM and draws and handles the controls itself (Widget.cpp).  This is the interface the program execution uses.
#ifndef WIDGET_H
#define WIDGET_H

// the properties the program asks for when it creates a control (the bits have the values of the original, which the
// source of the programs uses; the controls of the port look at some of them only)
#define WG_TABSTOP			0x00010000
#define WG_GROUP			0x00020000
#define WG_BORDER			0x00800000
#define WG_VSCROLL			0x00200000
#define WG_HSCROLL			0x00100000
#define WG_NOCOLUMNHEADER	0x00004000
#define WG_EX_CLIENTEDGE	0x00000200
#define WG_EX_TRANSPARENT	0x00000020
#define WG_EX_TOPMOST		0x00000008
#define WG_RIGHT			0x00000002		// text aligned right (SS_RIGHT)
#define WG_CENTER			0x00000001		// text aligned in the middle (SS_CENTER)

// the other flags of the original are not used by the port
#define WS_SYSMENU			0
#define WS_MINIMIZEBOX		0
#define WS_MAXIMIZEBOX		0
#define WS_THICKFRAME		0
#define WS_POPUP			0
#define WS_OVERLAPPEDWINDOW	0
#define WS_OVERLAPPED		0
#define WS_CAPTION			0
#define WS_DLGFRAME			0
#define WS_VISIBLE			0
#define WS_DISABLED			0
#define WS_CHILD			0
#define WS_CLIPSIBLINGS		0
#define WS_CLIPCHILDREN		0
#define WS_EX_STATICEDGE	0
#define WS_EX_DLGMODALFRAME	0
#define WS_EX_WINDOWEDGE	0
#define WS_EX_CONTROLPARENT	0
#define WS_EX_TOOLWINDOW	0
#define WS_EX_APPWINDOW		0
#define BS_NOTIFY			0
#define BS_PUSHBUTTON		0
#define BS_DEFPUSHBUTTON	0
#define BS_3STATE			0
#define BS_PUSHLIKE			0
#define BS_ICON				0
#define BS_AUTOCHECKBOX		0
#define BS_AUTO3STATE		0
#define BS_AUTORADIOBUTTON	0
#define BS_GROUPBOX			0
#define SS_NOTIFY			0
#define SS_NOPREFIX			0
#define SS_LEFT				0
#define SS_ICON				0
#define SS_REALSIZEIMAGE	0
#define SS_OWNERDRAW		0
#define SS_CENTERIMAGE		0
#define ES_WANTRETURN		0
#define ES_MULTILINE		0
#define ES_AUTOVSCROLL		0
#define ES_AUTOHSCROLL		0
#define CBS_NOINTEGRALHEIGHT 0
#define CBS_AUTOHSCROLL		0
#define CBS_SIMPLE			0
#define CBS_DROPDOWN		0
#define CBS_DROPDOWNLIST	0
#define LBS_USETABSTOPS		0
#define LBS_NOTIFY			0
#define LBS_NOINTEGRALHEIGHT 0
#define LVS_NOSORTHEADER	0
#define LVS_SINGLESEL		0
#define LVS_SHOWSELALWAYS	0
#define LVS_REPORT			0
#define LVS_OWNERDRAWFIXED	0
#define LVS_NOSCROLL		0
#define LVS_NOCOLUMNHEADER	WG_NOCOLUMNHEADER
#define TBS_AUTOTICKS		0
#define TBS_VERT			0
#define TBS_HORZ			0
#define TBS_TOP				0
#define TBS_BOTH			0
#define SBS_VERT			0
#define SBS_HORZ			0
#define WS_TABSTOP			WG_TABSTOP
#define WS_GROUP			WG_GROUP
#define WS_BORDER			WG_BORDER
#define WS_VSCROLL			WG_VSCROLL
#define WS_HSCROLL			WG_HSCROLL
#define WS_EX_CLIENTEDGE	WG_EX_CLIENTEDGE
#define WS_EX_TRANSPARENT	WG_EX_TRANSPARENT
#define WS_EX_TOPMOST		WG_EX_TOPMOST

// --- the controls ---
void* WidgetCreate(WINITEM* item, bool window);		// creates the control (state) of the item, gives its handle (never NULL)
void WidgetInit(WINITEM* item);						// the starting state of the control (range of a trackbar ...)
void WidgetDestroy(WINITEM* item);
void WidgetFocus(WINITEM* item);					// the control gets the keyboard focus
void WidgetEnable(WINITEM* item, bool enable);
void WidgetSetFont(WINITEM* item);					// the font of the item changed
void WidgetInvalidate(WINITEM* item);				// the control must be drawn again (NULL = the whole window)
void WidgetSetCheck(WINITEM* item, int state);		// the state of a check box or a radio button (0 off, 1 on, 2 undetermined)
void WidgetReadText(WINITEM* item);					// reads the current text of the control into item->Text (the text of an edit box, the selected line of a list ...)

#endif
