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
void* WidgetCreate(WINITEM* item, bool window, int style = 0, int exstyle = 0);	// creates the control (state) of the item, gives its handle (never NULL)
void WidgetInit(WINITEM* item);						// the starting state of the control (range of a trackbar ...)
void WidgetDestroy(WINITEM* item);
void WidgetFocus(WINITEM* item);					// the control gets the keyboard focus
void WidgetEnable(WINITEM* item, bool enable);
void WidgetSetFont(WINITEM* item);					// the font of the item changed
void WidgetInvalidate(WINITEM* item);				// the control must be drawn again (NULL = the whole window)
void WidgetSetCheck(WINITEM* item, int state);		// the state of a check box or a radio button (0 off, 1 on, 2 undetermined)
int WidgetGetPos(WINITEM* item);					// the position: trackbar and progress 0..100, the selected line of a list, tab, combo box (-1 = none)
void WidgetGetSel(WINITEM* item, int* from, int* to);	// the selection (the cursor) in a text
int WidgetLineFromChar(WINITEM* item, int pos);		// the line of a character position in a text
int WidgetLineIndex(WINITEM* item, int line);		// the position of the first character of a line
void WidgetTableAddColumn(WINITEM* item, int col, const char* title, int width, int align);	// align: 0 left, 1 center
void WidgetTableAddRow(WINITEM* item, int row);
int WidgetTableColumnWidth(WINITEM* item, int col);

// the text and the selection
void WidgetSetText(WINITEM* item, const char* text);	// the text of the control (the title of a button, the content of an edit box)
void WidgetSelectString(WINITEM* item, const char* text);	// selects the line of a list or a combo box with this text
void WidgetSetSel(WINITEM* item, int from, int to);
void WidgetScrollCaret(WINITEM* item);					// scrolls the text so that the cursor is visible
int WidgetFirstLine(WINITEM* item);						// the first visible line of a text
void WidgetScrollLines(WINITEM* item, int lines);
void WidgetSetRedraw(WINITEM* item, bool redraw);		// stops (false) and resumes the drawing while a lot of changes is made
void WidgetSetRichText(WINITEM* item, const char* text, bool rtf);	// the content of a rich edit box (rtf = the text is in the RTF format)
void WidgetSetReadOnly(WINITEM* item, bool readonly);

// lists, combo boxes and tabs
void WidgetListClear(WINITEM* item);
void WidgetListAdd(WINITEM* item, const char* text);
void WidgetSetPos(WINITEM* item, int pos);				// the position of a trackbar and a progress bar (0..100) or the selected line

// scroll bars (pos and page in the range of SCROLLRANGE)
void WidgetSetScroll(WINITEM* item, int pos, int page);

// table
void WidgetTableClear(WINITEM* item);
void WidgetTableSetText(WINITEM* item, int row, int col);	// the text of the cell changed (it is in item->TabData)
void WidgetTableSelect(WINITEM* item, int row, bool focus);	// row -1 = nothing selected
void WidgetTableEnsureVisible(WINITEM* item, int row);
void WidgetTableSetColumnWidth(WINITEM* item, int col, int width);
void WidgetTableSetNoScroll(WINITEM* item, bool noscroll, bool noheader);
#define WG_COLOR_TEXT		0
#define WG_COLOR_BACK		1
void WidgetSetColor(WINITEM* item, int what, DWORD rgb);

// window, button images and the frame
void WidgetShow(WINITEM* item, bool show);
void WidgetMove(WINITEM* item);							// the position and size in the item changed
void WidgetFrame(WINITEM* item);						// the frame (HasBorder, HasSize, HasCaption) changed
void WidgetSetIcon(WINITEM* item, void* icon);			// the icon of a window, a button or an icon box
void WidgetSetTop(WINITEM* item, bool top);				// the window is always on top
void WidgetState(WINITEM* item, int state);				// the window: PLAT_WIN_* state (Plat.h)

// the range of a selection
struct CHARRANGE
{
	LONG cpMin;
	LONG cpMax;
};

void WidgetGetRect(WINITEM* item, int* left, int* top, int* width, int* height);	// the position and size of a window (in the client area of the main window)
void WidgetGetClient(WINITEM* item, int* width, int* height);	// the size of the client area of a window or a control
void WidgetPress(WINITEM* item);						// the user presses the button (as with the space key)

// events the controls report to the runtime (MainFrm.cpp); a control updates item->Check and item->Check3 first
void OnWidgetClick(int id);
void OnWidgetChange(int id);
void OnWidgetFocus(int id);
void OnWidgetScroll(int id, int action, int pos);
void OnWidgetTabChange(int id);
#define WG_SCROLL_TOP		0
#define WG_SCROLL_BOTTOM	1
#define WG_SCROLL_LINEUP	2
#define WG_SCROLL_LINEDOWN	3
#define WG_SCROLL_PAGEUP	4
#define WG_SCROLL_PAGEDOWN	5
#define WG_SCROLL_THUMB		6

// the controls drawn over the graphics of the program (the platform calls it when it shows the display) and the input
void WidgetCompose(DWORD* screen, int width, int height);		// screen = 0x00RRGGBB with the graphics of the program
bool WidgetMouse(int x, int y, int buttons, int what);			// true = a control used the event (what = PLAT_MOUSE_*)
extern void (*PlatTouchTrace)(const char* text);			// the record of the touches (a diagnostic of the Android player); NULL = off
bool WidgetKey(int vk, bool down);								// true = the focused control used the key
bool WidgetChar(int ch);										// true = the focused control used the character

// the skin: the look of the controls.  The platform chooses it (Android: the settings of the application, desktop: PETER_SKIN) and gives
// the colors of its theme; the places and the sizes of the controls always stay the ones of the program.
#define WG_SKIN_CLASSIC		0		// the look of the original (Windows 2000)
#define WG_SKIN_MATERIAL	1		// Material 3
#define WG_SKIN_SWITCHES	2		// (added to WG_SKIN_MATERIAL) check boxes are drawn as switches
struct WidgetTheme						// 0x00RRGGBB, the names of the colors of Material 3
{
	int		dark;
	DWORD	primary, onPrimary, primaryContainer, onPrimaryContainer, secondaryContainer, onSecondaryContainer;
	DWORD	surface, onSurface, onSurfaceVariant, outline, outlineVariant, container, containerHigh, containerHighest, error;
};
void WidgetSetSkin(int skin, const WidgetTheme* theme);		// theme NULL = the default (light, green)

bool WidgetsShown();									// there are controls (or the status bar) over the graphics
void WidgetReadText(WINITEM* item);					// reads the current text of the control into item->Text (the text of an edit box, the selected line of a list ...)

#endif
