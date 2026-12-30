// Constants of the Windows API used by the editor.  Made by tools/genwinconsts.py from the Windows headers of MinGW-w64.  Do not edit.
#ifndef WINCONSTS_H
#define WINCONSTS_H

#ifndef ANSI_CHARSET
#define ANSI_CHARSET 0
#endif
#ifndef ANSI_FIXED_FONT
#define ANSI_FIXED_FONT 11
#endif
#ifndef ANSI_VAR_FONT
#define ANSI_VAR_FONT 12
#endif
#ifndef ARABIC_CHARSET
#define ARABIC_CHARSET 178
#endif
#ifndef BALTIC_CHARSET
#define BALTIC_CHARSET 186
#endif
#ifndef BDR_RAISEDINNER
#define BDR_RAISEDINNER 0x0004
#endif
#ifndef BDR_RAISEDOUTER
#define BDR_RAISEDOUTER 0x0001
#endif
#ifndef BDR_SUNKENINNER
#define BDR_SUNKENINNER 0x0008
#endif
#ifndef BDR_SUNKENOUTER
#define BDR_SUNKENOUTER 0x0002
#endif
#ifndef BF_BOTTOM
#define BF_BOTTOM 0x0008
#endif
#ifndef BF_LEFT
#define BF_LEFT 0x0001
#endif
#ifndef BF_RECT
#define BF_RECT (BF_LEFT | BF_TOP | BF_RIGHT | BF_BOTTOM)
#endif
#ifndef BF_RIGHT
#define BF_RIGHT 0x0004
#endif
#ifndef BF_TOP
#define BF_TOP 0x0002
#endif
#ifndef BI_RGB
#define BI_RGB 0
#endif
#ifndef BI_RLE4
#define BI_RLE4 2
#endif
#ifndef BI_RLE8
#define BI_RLE8 1
#endif
#ifndef BLACK_BRUSH
#define BLACK_BRUSH 4
#endif
#ifndef BM_CLICK
#define BM_CLICK 0x00F5
#endif
#ifndef BM_GETCHECK
#define BM_GETCHECK 0x00F0
#endif
#ifndef BM_GETSTATE
#define BM_GETSTATE 0x00F2
#endif
#ifndef BM_SETCHECK
#define BM_SETCHECK 0x00F1
#endif
#ifndef BM_SETSTATE
#define BM_SETSTATE 0x00F3
#endif
#ifndef BM_SETSTYLE
#define BM_SETSTYLE 0x00F4
#endif
#ifndef BN_CLICKED
#define BN_CLICKED 0
#endif
#ifndef BOLD_FONTTYPE
#define BOLD_FONTTYPE 0x100
#endif
#ifndef BST_CHECKED
#define BST_CHECKED 0x0001
#endif
#ifndef BST_UNCHECKED
#define BST_UNCHECKED 0x0000
#endif
#ifndef BS_AUTOCHECKBOX
#define BS_AUTOCHECKBOX 0x00000003
#endif
#ifndef BS_AUTORADIOBUTTON
#define BS_AUTORADIOBUTTON 0x00000009
#endif
#ifndef BS_BOTTOM
#define BS_BOTTOM 0x00000800
#endif
#ifndef BS_CENTER
#define BS_CENTER 0x00000300
#endif
#ifndef BS_CHECKBOX
#define BS_CHECKBOX 0x00000002
#endif
#ifndef BS_DEFPUSHBUTTON
#define BS_DEFPUSHBUTTON 0x00000001
#endif
#ifndef BS_GROUPBOX
#define BS_GROUPBOX 0x00000007
#endif
#ifndef BS_LEFT
#define BS_LEFT 0x00000100
#endif
#ifndef BS_LEFTTEXT
#define BS_LEFTTEXT 0x00000020
#endif
#ifndef BS_NOTIFY
#define BS_NOTIFY 0x00004000
#endif
#ifndef BS_OWNERDRAW
#define BS_OWNERDRAW 0x0000000B
#endif
#ifndef BS_PUSHBUTTON
#define BS_PUSHBUTTON 0x00000000
#endif
#ifndef BS_PUSHLIKE
#define BS_PUSHLIKE 0x00001000
#endif
#ifndef BS_RADIOBUTTON
#define BS_RADIOBUTTON 0x00000004
#endif
#ifndef BS_RIGHT
#define BS_RIGHT 0x00000200
#endif
#ifndef BS_TOP
#define BS_TOP 0x00000400
#endif
#ifndef CALLBACK_NULL
#define CALLBACK_NULL 0x00000000
#endif
#ifndef CBM_INIT
#define CBM_INIT 0x04
#endif
#ifndef CBN_DROPDOWN
#define CBN_DROPDOWN 7
#endif
#ifndef CBN_EDITCHANGE
#define CBN_EDITCHANGE 5
#endif
#ifndef CBN_KILLFOCUS
#define CBN_KILLFOCUS 4
#endif
#ifndef CBN_SELCHANGE
#define CBN_SELCHANGE 1
#endif
#ifndef CBN_SELENDCANCEL
#define CBN_SELENDCANCEL 10
#endif
#ifndef CBN_SELENDOK
#define CBN_SELENDOK 9
#endif
#ifndef CBN_SETFOCUS
#define CBN_SETFOCUS 3
#endif
#ifndef CBS_AUTOHSCROLL
#define CBS_AUTOHSCROLL 0x0040
#endif
#ifndef CBS_DROPDOWN
#define CBS_DROPDOWN 0x0002
#endif
#ifndef CBS_DROPDOWNLIST
#define CBS_DROPDOWNLIST 0x0003
#endif
#ifndef CBS_NOINTEGRALHEIGHT
#define CBS_NOINTEGRALHEIGHT 0x0400
#endif
#ifndef CBS_OWNERDRAWFIXED
#define CBS_OWNERDRAWFIXED 0x0010
#endif
#ifndef CBS_OWNERDRAWVARIABLE
#define CBS_OWNERDRAWVARIABLE 0x0020
#endif
#ifndef CBS_SIMPLE
#define CBS_SIMPLE 0x0001
#endif
#ifndef CBS_SORT
#define CBS_SORT 0x0100
#endif
#ifndef CB_ADDSTRING
#define CB_ADDSTRING 0x0143
#endif
#ifndef CB_DELETESTRING
#define CB_DELETESTRING 0x0144
#endif
#ifndef CB_ERR
#define CB_ERR (-1)
#endif
#ifndef CB_FINDSTRING
#define CB_FINDSTRING 0x014C
#endif
#ifndef CB_FINDSTRINGEXACT
#define CB_FINDSTRINGEXACT 0x0158
#endif
#ifndef CB_GETCOUNT
#define CB_GETCOUNT 0x0146
#endif
#ifndef CB_GETCURSEL
#define CB_GETCURSEL 0x0147
#endif
#ifndef CB_GETDROPPEDSTATE
#define CB_GETDROPPEDSTATE 0x0157
#endif
#ifndef CB_GETEDITSEL
#define CB_GETEDITSEL 0x0140
#endif
#ifndef CB_GETEXTENDEDUI
#define CB_GETEXTENDEDUI 0x0156
#endif
#ifndef CB_GETITEMDATA
#define CB_GETITEMDATA 0x0150
#endif
#ifndef CB_GETITEMHEIGHT
#define CB_GETITEMHEIGHT 0x0154
#endif
#ifndef CB_GETLBTEXT
#define CB_GETLBTEXT 0x0148
#endif
#ifndef CB_GETLBTEXTLEN
#define CB_GETLBTEXTLEN 0x0149
#endif
#ifndef CB_GETTOPINDEX
#define CB_GETTOPINDEX 0x015b
#endif
#ifndef CB_INSERTSTRING
#define CB_INSERTSTRING 0x014A
#endif
#ifndef CB_LIMITTEXT
#define CB_LIMITTEXT 0x0141
#endif
#ifndef CB_RESETCONTENT
#define CB_RESETCONTENT 0x014B
#endif
#ifndef CB_SELECTSTRING
#define CB_SELECTSTRING 0x014D
#endif
#ifndef CB_SETCURSEL
#define CB_SETCURSEL 0x014E
#endif
#ifndef CB_SETEDITSEL
#define CB_SETEDITSEL 0x0142
#endif
#ifndef CB_SETEXTENDEDUI
#define CB_SETEXTENDEDUI 0x0155
#endif
#ifndef CB_SETITEMDATA
#define CB_SETITEMDATA 0x0151
#endif
#ifndef CB_SETITEMHEIGHT
#define CB_SETITEMHEIGHT 0x0153
#endif
#ifndef CB_SETTOPINDEX
#define CB_SETTOPINDEX 0x015c
#endif
#ifndef CB_SHOWDROPDOWN
#define CB_SHOWDROPDOWN 0x014F
#endif
#ifndef CF_DIB
#define CF_DIB 8
#endif
#ifndef CF_INITTOLOGFONTSTRUCT
#define CF_INITTOLOGFONTSTRUCT 0x40
#endif
#ifndef CF_NOVERTFONTS
#define CF_NOVERTFONTS 0x1000000
#endif
#ifndef CF_SCREENFONTS
#define CF_SCREENFONTS 0x1
#endif
#ifndef CF_TEXT
#define CF_TEXT 1
#endif
#ifndef CF_WAVE
#define CF_WAVE 12
#endif
#ifndef CLIP_DEFAULT_PRECIS
#define CLIP_DEFAULT_PRECIS 0
#endif
#ifndef COLOR_3DHILIGHT
#define COLOR_3DHILIGHT COLOR_BTNHIGHLIGHT
#endif
#ifndef COLOR_3DSHADOW
#define COLOR_3DSHADOW COLOR_BTNSHADOW
#endif
#ifndef COLOR_ACTIVECAPTION
#define COLOR_ACTIVECAPTION 2
#endif
#ifndef COLOR_BTNFACE
#define COLOR_BTNFACE 15
#endif
#ifndef COLOR_BTNHIGHLIGHT
#define COLOR_BTNHIGHLIGHT 20
#endif
#ifndef COLOR_BTNHILIGHT
#define COLOR_BTNHILIGHT COLOR_BTNHIGHLIGHT
#endif
#ifndef COLOR_BTNSHADOW
#define COLOR_BTNSHADOW 16
#endif
#ifndef COLOR_BTNTEXT
#define COLOR_BTNTEXT 18
#endif
#ifndef COLOR_CAPTIONTEXT
#define COLOR_CAPTIONTEXT 9
#endif
#ifndef COLOR_HIGHLIGHT
#define COLOR_HIGHLIGHT 13
#endif
#ifndef COLOR_HIGHLIGHTTEXT
#define COLOR_HIGHLIGHTTEXT 14
#endif
#ifndef COLOR_INACTIVECAPTION
#define COLOR_INACTIVECAPTION 3
#endif
#ifndef COLOR_INACTIVECAPTIONTEXT
#define COLOR_INACTIVECAPTIONTEXT 19
#endif
#ifndef COLOR_MENU
#define COLOR_MENU 4
#endif
#ifndef COLOR_MENUTEXT
#define COLOR_MENUTEXT 7
#endif
#ifndef CP_ACP
#define CP_ACP 0
#endif
#ifndef CREATE_ALWAYS
#define CREATE_ALWAYS 2
#endif
#ifndef CREATE_DEFAULT_ERROR_MODE
#define CREATE_DEFAULT_ERROR_MODE 0x4000000
#endif
#ifndef CREATE_NEW
#define CREATE_NEW 1
#endif
#ifndef CREATE_UNICODE_ENVIRONMENT
#define CREATE_UNICODE_ENVIRONMENT 0x400
#endif
#ifndef CS_DBLCLKS
#define CS_DBLCLKS 0x0008
#endif
#ifndef CWP_SKIPDISABLED
#define CWP_SKIPDISABLED 0x0002
#endif
#ifndef CWP_SKIPINVISIBLE
#define CWP_SKIPINVISIBLE 0x0001
#endif
#ifndef DC_HASDEFID
#define DC_HASDEFID 0x534B
#endif
#ifndef DEFAULT_CHARSET
#define DEFAULT_CHARSET 1
#endif
#ifndef DEFAULT_PITCH
#define DEFAULT_PITCH 0
#endif
#ifndef DEFAULT_QUALITY
#define DEFAULT_QUALITY 0
#endif
#ifndef DELETE
#define DELETE (0x00010000)
#endif
#ifndef DFCS_BUTTONCHECK
#define DFCS_BUTTONCHECK 0x0000
#endif
#ifndef DFCS_BUTTONPUSH
#define DFCS_BUTTONPUSH 0x0010
#endif
#ifndef DFCS_BUTTONRADIO
#define DFCS_BUTTONRADIO 0x0004
#endif
#ifndef DFCS_CHECKED
#define DFCS_CHECKED 0x0400
#endif
#ifndef DFCS_INACTIVE
#define DFCS_INACTIVE 0x0100
#endif
#ifndef DFCS_PUSHED
#define DFCS_PUSHED 0x0200
#endif
#ifndef DFC_BUTTON
#define DFC_BUTTON 4
#endif
#ifndef DIB_RGB_COLORS
#define DIB_RGB_COLORS 0
#endif
#ifndef DLGC_BUTTON
#define DLGC_BUTTON 0x2000
#endif
#ifndef DLGC_DEFPUSHBUTTON
#define DLGC_DEFPUSHBUTTON 0x0010
#endif
#ifndef DLGC_HASSETSEL
#define DLGC_HASSETSEL 0x0008
#endif
#ifndef DLGC_RADIOBUTTON
#define DLGC_RADIOBUTTON 0x0040
#endif
#ifndef DLGC_UNDEFPUSHBUTTON
#define DLGC_UNDEFPUSHBUTTON 0x0020
#endif
#ifndef DLGC_WANTALLKEYS
#define DLGC_WANTALLKEYS 0x0004
#endif
#ifndef DLGC_WANTARROWS
#define DLGC_WANTARROWS 0x0001
#endif
#ifndef DLGC_WANTCHARS
#define DLGC_WANTCHARS 0x0080
#endif
#ifndef DLGC_WANTMESSAGE
#define DLGC_WANTMESSAGE 0x0004
#endif
#ifndef DLGC_WANTTAB
#define DLGC_WANTTAB 0x0002
#endif
#ifndef DM_GETDEFID
#define DM_GETDEFID (WM_USER+0)
#endif
#ifndef DM_SETDEFID
#define DM_SETDEFID (WM_USER+1)
#endif
#ifndef DRIVE_CDROM
#define DRIVE_CDROM 5
#endif
#ifndef DS_MODALFRAME
#define DS_MODALFRAME 0x80
#endif
#ifndef DT_CALCRECT
#define DT_CALCRECT 0x00000400
#endif
#ifndef DT_CENTER
#define DT_CENTER 0x00000001
#endif
#ifndef DT_LEFT
#define DT_LEFT 0x00000000
#endif
#ifndef DT_NOCLIP
#define DT_NOCLIP 0x00000100
#endif
#ifndef DT_NOPREFIX
#define DT_NOPREFIX 0x00000800
#endif
#ifndef DT_RIGHT
#define DT_RIGHT 0x00000002
#endif
#ifndef DT_RTLREADING
#define DT_RTLREADING 0x00020000
#endif
#ifndef DT_SINGLELINE
#define DT_SINGLELINE 0x00000020
#endif
#ifndef DT_TOP
#define DT_TOP 0x00000000
#endif
#ifndef DT_VCENTER
#define DT_VCENTER 0x00000004
#endif
#ifndef EASTEUROPE_CHARSET
#define EASTEUROPE_CHARSET 238
#endif
#ifndef EDGE_BUMP
#define EDGE_BUMP (BDR_RAISEDOUTER | BDR_SUNKENINNER)
#endif
#ifndef EDGE_ETCHED
#define EDGE_ETCHED (BDR_SUNKENOUTER | BDR_RAISEDINNER)
#endif
#ifndef EDGE_RAISED
#define EDGE_RAISED (BDR_RAISEDOUTER | BDR_RAISEDINNER)
#endif
#ifndef EDGE_SUNKEN
#define EDGE_SUNKEN (BDR_SUNKENOUTER | BDR_SUNKENINNER)
#endif
#ifndef EM_CANUNDO
#define EM_CANUNDO 0x00C6
#endif
#ifndef EM_CHARFROMPOS
#define EM_CHARFROMPOS 0x00D7
#endif
#ifndef EM_EMPTYUNDOBUFFER
#define EM_EMPTYUNDOBUFFER 0x00CD
#endif
#ifndef EM_EXGETSEL
#define EM_EXGETSEL (WM_USER + 52)
#endif
#ifndef EM_EXLIMITTEXT
#define EM_EXLIMITTEXT (WM_USER + 53)
#endif
#ifndef EM_EXSETSEL
#define EM_EXSETSEL (WM_USER + 55)
#endif
#ifndef EM_FMTLINES
#define EM_FMTLINES 0x00C8
#endif
#ifndef EM_GETEVENTMASK
#define EM_GETEVENTMASK (WM_USER + 59)
#endif
#ifndef EM_GETFIRSTVISIBLELINE
#define EM_GETFIRSTVISIBLELINE 0x00CE
#endif
#ifndef EM_GETLINE
#define EM_GETLINE 0x00C4
#endif
#ifndef EM_GETLINECOUNT
#define EM_GETLINECOUNT 0x00BA
#endif
#ifndef EM_GETMODIFY
#define EM_GETMODIFY 0x00B8
#endif
#ifndef EM_GETSEL
#define EM_GETSEL 0x00B0
#endif
#ifndef EM_GETTEXTRANGE
#define EM_GETTEXTRANGE (WM_USER + 75)
#endif
#ifndef EM_LIMITTEXT
#define EM_LIMITTEXT 0x00C5
#endif
#ifndef EM_LINEFROMCHAR
#define EM_LINEFROMCHAR 0x00C9
#endif
#ifndef EM_LINEINDEX
#define EM_LINEINDEX 0x00BB
#endif
#ifndef EM_LINELENGTH
#define EM_LINELENGTH 0x00C1
#endif
#ifndef EM_LINESCROLL
#define EM_LINESCROLL 0x00B6
#endif
#ifndef EM_POSFROMCHAR
#define EM_POSFROMCHAR 0x00D6
#endif
#ifndef EM_REPLACESEL
#define EM_REPLACESEL 0x00C2
#endif
#ifndef EM_SCROLL
#define EM_SCROLL 0x00B5
#endif
#ifndef EM_SCROLLCARET
#define EM_SCROLLCARET 0x00B7
#endif
#ifndef EM_SETBKGNDCOLOR
#define EM_SETBKGNDCOLOR (WM_USER + 67)
#endif
#ifndef EM_SETCHARFORMAT
#define EM_SETCHARFORMAT (WM_USER + 68)
#endif
#ifndef EM_SETEVENTMASK
#define EM_SETEVENTMASK (WM_USER + 69)
#endif
#ifndef EM_SETLIMITTEXT
#define EM_SETLIMITTEXT EM_LIMITTEXT
#endif
#ifndef EM_SETMODIFY
#define EM_SETMODIFY 0x00B9
#endif
#ifndef EM_SETOPTIONS
#define EM_SETOPTIONS (WM_USER + 77)
#endif
#ifndef EM_SETPARAFORMAT
#define EM_SETPARAFORMAT (WM_USER + 71)
#endif
#ifndef EM_SETPASSWORDCHAR
#define EM_SETPASSWORDCHAR 0x00CC
#endif
#ifndef EM_SETREADONLY
#define EM_SETREADONLY 0x00CF
#endif
#ifndef EM_SETSEL
#define EM_SETSEL 0x00B1
#endif
#ifndef EM_SETTABSTOPS
#define EM_SETTABSTOPS 0x00CB
#endif
#ifndef EM_SETTEXTMODE
#define EM_SETTEXTMODE (WM_USER + 89)
#endif
#ifndef EM_STREAMIN
#define EM_STREAMIN (WM_USER + 73)
#endif
#ifndef EM_STREAMOUT
#define EM_STREAMOUT (WM_USER + 74)
#endif
#ifndef EM_UNDO
#define EM_UNDO 0x00C7
#endif
#ifndef ENM_CHANGE
#define ENM_CHANGE 0x00000001
#endif
#ifndef ENM_SELCHANGE
#define ENM_SELCHANGE 0x00080000
#endif
#ifndef EN_CHANGE
#define EN_CHANGE 0x0300
#endif
#ifndef EN_KILLFOCUS
#define EN_KILLFOCUS 0x0200
#endif
#ifndef EN_SELCHANGE
#define EN_SELCHANGE 0x0702
#endif
#ifndef EN_SETFOCUS
#define EN_SETFOCUS 0x0100
#endif
#ifndef EN_UPDATE
#define EN_UPDATE 0x0400
#endif
#ifndef ERROR_FILE_NOT_FOUND
#define ERROR_FILE_NOT_FOUND 2
#endif
#ifndef ERROR_SUCCESS
#define ERROR_SUCCESS 0
#endif
#ifndef ES_AUTOHSCROLL
#define ES_AUTOHSCROLL 0x0080
#endif
#ifndef ES_AUTOVSCROLL
#define ES_AUTOVSCROLL 0x0040
#endif
#ifndef ES_CENTER
#define ES_CENTER 0x0001
#endif
#ifndef ES_LEFT
#define ES_LEFT 0x0000
#endif
#ifndef ES_LOWERCASE
#define ES_LOWERCASE 0x0010
#endif
#ifndef ES_MULTILINE
#define ES_MULTILINE 0x0004
#endif
#ifndef ES_NOHIDESEL
#define ES_NOHIDESEL 0x0100
#endif
#ifndef ES_NUMBER
#define ES_NUMBER 0x2000
#endif
#ifndef ES_PASSWORD
#define ES_PASSWORD 0x0020
#endif
#ifndef ES_READONLY
#define ES_READONLY 0x0800
#endif
#ifndef ES_RIGHT
#define ES_RIGHT 0x0002
#endif
#ifndef ES_UPPERCASE
#define ES_UPPERCASE 0x0008
#endif
#ifndef ES_WANTRETURN
#define ES_WANTRETURN 0x1000
#endif
#ifndef ETO_CLIPPED
#define ETO_CLIPPED 0x0004
#endif
#ifndef ETO_OPAQUE
#define ETO_OPAQUE 0x0002
#endif
#ifndef FALT
#define FALT 0x10
#endif
#ifndef FCONTROL
#define FCONTROL 0x08
#endif
#ifndef FF_DONTCARE
#define FF_DONTCARE (0<<4)
#endif
#ifndef FF_MODERN
#define FF_MODERN (3<<4)
#endif
#ifndef FILE_ATTRIBUTE_COMPRESSED
#define FILE_ATTRIBUTE_COMPRESSED 0x00000800
#endif
#ifndef FILE_ATTRIBUTE_DIRECTORY
#define FILE_ATTRIBUTE_DIRECTORY 0x00000010
#endif
#ifndef FILE_ATTRIBUTE_HIDDEN
#define FILE_ATTRIBUTE_HIDDEN 0x00000002
#endif
#ifndef FILE_ATTRIBUTE_NORMAL
#define FILE_ATTRIBUTE_NORMAL 0x00000080
#endif
#ifndef FILE_ATTRIBUTE_OFFLINE
#define FILE_ATTRIBUTE_OFFLINE 0x00001000
#endif
#ifndef FILE_ATTRIBUTE_READONLY
#define FILE_ATTRIBUTE_READONLY 0x00000001
#endif
#ifndef FILE_ATTRIBUTE_TEMPORARY
#define FILE_ATTRIBUTE_TEMPORARY 0x00000100
#endif
#ifndef FILE_BEGIN
#define FILE_BEGIN 0
#endif
#ifndef FILE_CURRENT
#define FILE_CURRENT 1
#endif
#ifndef FILE_END
#define FILE_END 2
#endif
#ifndef FILE_FLAG_BACKUP_SEMANTICS
#define FILE_FLAG_BACKUP_SEMANTICS 0x2000000
#endif
#ifndef FILE_MAP_READ
#define FILE_MAP_READ SECTION_MAP_READ
#endif
#ifndef FILE_NOTIFY_CHANGE_ATTRIBUTES
#define FILE_NOTIFY_CHANGE_ATTRIBUTES 0x00000004
#endif
#ifndef FILE_NOTIFY_CHANGE_DIR_NAME
#define FILE_NOTIFY_CHANGE_DIR_NAME 0x00000002
#endif
#ifndef FILE_NOTIFY_CHANGE_FILE_NAME
#define FILE_NOTIFY_CHANGE_FILE_NAME 0x00000001
#endif
#ifndef FILE_SHARE_READ
#define FILE_SHARE_READ 0x00000001
#endif
#ifndef FILE_SHARE_WRITE
#define FILE_SHARE_WRITE 0x00000002
#endif
#ifndef FIXED_PITCH
#define FIXED_PITCH 1
#endif
#ifndef FNOINVERT
#define FNOINVERT 0x02
#endif
#ifndef FSHIFT
#define FSHIFT 0x04
#endif
#ifndef FVIRTKEY
#define FVIRTKEY TRUE
#endif
#ifndef FW_BOLD
#define FW_BOLD 700
#endif
#ifndef FW_NORMAL
#define FW_NORMAL 400
#endif
#ifndef GENERIC_READ
#define GENERIC_READ (0x80000000)
#endif
#ifndef GENERIC_WRITE
#define GENERIC_WRITE (0x40000000)
#endif
#ifndef GMEM_DDESHARE
#define GMEM_DDESHARE 0x2000
#endif
#ifndef GMEM_MOVEABLE
#define GMEM_MOVEABLE 0x2
#endif
#ifndef GREEK_CHARSET
#define GREEK_CHARSET 161
#endif
#ifndef GWL_EXSTYLE
#define GWL_EXSTYLE (-20)
#endif
#ifndef GWL_STYLE
#define GWL_STYLE (-16)
#endif
#ifndef GW_HWNDNEXT
#define GW_HWNDNEXT 2
#endif
#ifndef HEAP_NO_SERIALIZE
#define HEAP_NO_SERIALIZE 0x00000001
#endif
#ifndef HEBREW_CHARSET
#define HEBREW_CHARSET 177
#endif
#ifndef HELP_CONTEXT
#define HELP_CONTEXT 0x0001
#endif
#ifndef HELP_FINDER
#define HELP_FINDER 0x000b
#endif
#ifndef HKEY_LOCAL_MACHINE
#define HKEY_LOCAL_MACHINE ((HKEY) (ULONG_PTR)((LONG)0x80000002))
#endif
#ifndef HTBORDER
#define HTBORDER 18
#endif
#ifndef HTBOTTOM
#define HTBOTTOM 15
#endif
#ifndef HTBOTTOMLEFT
#define HTBOTTOMLEFT 16
#endif
#ifndef HTBOTTOMRIGHT
#define HTBOTTOMRIGHT 17
#endif
#ifndef HTCAPTION
#define HTCAPTION 2
#endif
#ifndef HTCLIENT
#define HTCLIENT 1
#endif
#ifndef HTCLOSE
#define HTCLOSE 20
#endif
#ifndef HTLEFT
#define HTLEFT 10
#endif
#ifndef HTMENU
#define HTMENU 5
#endif
#ifndef HTNOWHERE
#define HTNOWHERE 0
#endif
#ifndef HTRIGHT
#define HTRIGHT 11
#endif
#ifndef HTTOP
#define HTTOP 12
#endif
#ifndef HTTOPLEFT
#define HTTOPLEFT 13
#endif
#ifndef HTTOPRIGHT
#define HTTOPRIGHT 14
#endif
#ifndef HTTRANSPARENT
#define HTTRANSPARENT (-1)
#endif
#ifndef HWND_TOP
#define HWND_TOP ((HWND)0)
#endif
#ifndef IDABORT
#define IDABORT 3
#endif
#ifndef IDCANCEL
#define IDCANCEL 2
#endif
#ifndef IDC_ARROW
#define IDC_ARROW MAKEINTRESOURCE(32512)
#endif
#ifndef IDC_IBEAM
#define IDC_IBEAM MAKEINTRESOURCE(32513)
#endif
#ifndef IDC_WAIT
#define IDC_WAIT MAKEINTRESOURCE(32514)
#endif
#ifndef IDIGNORE
#define IDIGNORE 5
#endif
#ifndef IDNO
#define IDNO 7
#endif
#ifndef IDOK
#define IDOK 1
#endif
#ifndef IDRETRY
#define IDRETRY 4
#endif
#ifndef IDYES
#define IDYES 6
#endif
#ifndef ILC_COLORDDB
#define ILC_COLORDDB 0xfe
#endif
#ifndef ILC_MASK
#define ILC_MASK 0x1
#endif
#ifndef IMAGE_BITMAP
#define IMAGE_BITMAP 0
#endif
#ifndef IMAGE_CURSOR
#define IMAGE_CURSOR 2
#endif
#ifndef IMAGE_DOS_SIGNATURE
#define IMAGE_DOS_SIGNATURE 0x5A4D
#endif
#ifndef IMAGE_ICON
#define IMAGE_ICON 1
#endif
#ifndef IMAGE_NT_SIGNATURE
#define IMAGE_NT_SIGNATURE 0x00004550
#endif
#ifndef IMAGE_RESOURCE_DATA_IS_DIRECTORY
#define IMAGE_RESOURCE_DATA_IS_DIRECTORY 0x80000000
#endif
#ifndef IMAGE_RESOURCE_NAME_IS_STRING
#define IMAGE_RESOURCE_NAME_IS_STRING 0x80000000
#endif
#ifndef IMAGE_SCN_CNT_INITIALIZED_DATA
#define IMAGE_SCN_CNT_INITIALIZED_DATA 0x00000040
#endif
#ifndef IMAGE_SCN_MEM_DISCARDABLE
#define IMAGE_SCN_MEM_DISCARDABLE 0x02000000
#endif
#ifndef IMAGE_SCN_MEM_READ
#define IMAGE_SCN_MEM_READ 0x40000000
#endif
#ifndef IMAGE_SIZEOF_SECTION_HEADER
#define IMAGE_SIZEOF_SECTION_HEADER 40
#endif
#ifndef IMAGE_SUBSYSTEM_WINDOWS_CUI
#define IMAGE_SUBSYSTEM_WINDOWS_CUI 3
#endif
#ifndef IMAGE_SUBSYSTEM_WINDOWS_GUI
#define IMAGE_SUBSYSTEM_WINDOWS_GUI 2
#endif
#ifndef INFINITE
#define INFINITE 0xffffffff
#endif
#ifndef INVALID_HANDLE_VALUE
#define INVALID_HANDLE_VALUE ((HANDLE) (LONG_PTR)-1)
#endif
#ifndef ITALIC_FONTTYPE
#define ITALIC_FONTTYPE 0x200
#endif
#ifndef I_IMAGECALLBACK
#define I_IMAGECALLBACK (-1)
#endif
#ifndef KEY_CREATE_SUB_KEY
#define KEY_CREATE_SUB_KEY (0x0004)
#endif
#ifndef KEY_QUERY_VALUE
#define KEY_QUERY_VALUE (0x0001)
#endif
#ifndef KEY_SET_VALUE
#define KEY_SET_VALUE (0x0002)
#endif
#ifndef KEY_WRITE
#define KEY_WRITE ((STANDARD_RIGHTS_WRITE | KEY_SET_VALUE | KEY_CREATE_SUB_KEY) & (~SYNCHRONIZE))
#endif
#ifndef LANG_CZECH
#define LANG_CZECH 0x05
#endif
#ifndef LANG_NEUTRAL
#define LANG_NEUTRAL 0x00
#endif
#ifndef LANG_USER_DEFAULT
#define LANG_USER_DEFAULT (MAKELANGID(LANG_NEUTRAL,SUBLANG_DEFAULT))
#endif
#ifndef LBN_DBLCLK
#define LBN_DBLCLK 2
#endif
#ifndef LBN_SELCHANGE
#define LBN_SELCHANGE 1
#endif
#ifndef LBS_NOINTEGRALHEIGHT
#define LBS_NOINTEGRALHEIGHT 0x0100
#endif
#ifndef LBS_NOTIFY
#define LBS_NOTIFY 0x0001
#endif
#ifndef LBS_OWNERDRAWFIXED
#define LBS_OWNERDRAWFIXED 0x0010
#endif
#ifndef LBS_OWNERDRAWVARIABLE
#define LBS_OWNERDRAWVARIABLE 0x0020
#endif
#ifndef LBS_SORT
#define LBS_SORT 0x0002
#endif
#ifndef LB_ADDSTRING
#define LB_ADDSTRING 0x0180
#endif
#ifndef LB_DELETESTRING
#define LB_DELETESTRING 0x0182
#endif
#ifndef LB_ERR
#define LB_ERR (-1)
#endif
#ifndef LB_FINDSTRING
#define LB_FINDSTRING 0x018F
#endif
#ifndef LB_FINDSTRINGEXACT
#define LB_FINDSTRINGEXACT 0x01A2
#endif
#ifndef LB_GETCOUNT
#define LB_GETCOUNT 0x018B
#endif
#ifndef LB_GETCURSEL
#define LB_GETCURSEL 0x0188
#endif
#ifndef LB_GETITEMDATA
#define LB_GETITEMDATA 0x0199
#endif
#ifndef LB_GETITEMHEIGHT
#define LB_GETITEMHEIGHT 0x01A1
#endif
#ifndef LB_GETITEMRECT
#define LB_GETITEMRECT 0x0198
#endif
#ifndef LB_GETSEL
#define LB_GETSEL 0x0187
#endif
#ifndef LB_GETTEXT
#define LB_GETTEXT 0x0189
#endif
#ifndef LB_GETTEXTLEN
#define LB_GETTEXTLEN 0x018A
#endif
#ifndef LB_GETTOPINDEX
#define LB_GETTOPINDEX 0x018E
#endif
#ifndef LB_INSERTSTRING
#define LB_INSERTSTRING 0x0181
#endif
#ifndef LB_ITEMFROMPOINT
#define LB_ITEMFROMPOINT 0x01A9
#endif
#ifndef LB_RESETCONTENT
#define LB_RESETCONTENT 0x0184
#endif
#ifndef LB_SELECTSTRING
#define LB_SELECTSTRING 0x018C
#endif
#ifndef LB_SETCURSEL
#define LB_SETCURSEL 0x0186
#endif
#ifndef LB_SETITEMDATA
#define LB_SETITEMDATA 0x019A
#endif
#ifndef LB_SETITEMHEIGHT
#define LB_SETITEMHEIGHT 0x01A0
#endif
#ifndef LB_SETSEL
#define LB_SETSEL 0x0185
#endif
#ifndef LB_SETTOPINDEX
#define LB_SETTOPINDEX 0x0197
#endif
#ifndef LF_FACESIZE
#define LF_FACESIZE 32
#endif
#ifndef LOCALE_USER_DEFAULT
#define LOCALE_USER_DEFAULT (MAKELCID(LANG_USER_DEFAULT,SORT_DEFAULT))
#endif
#ifndef LPSTR_TEXTCALLBACK
#define LPSTR_TEXTCALLBACK ((LPSTR)(INT_PTR)-1)
#endif
#ifndef LTGRAY_BRUSH
#define LTGRAY_BRUSH 1
#endif
#ifndef LVA_ALIGNTOP
#define LVA_ALIGNTOP 0x2
#endif
#ifndef LVHT_NOWHERE
#define LVHT_NOWHERE 0x1
#endif
#ifndef LVHT_ONITEM
#define LVHT_ONITEM (LVHT_ONITEMICON | LVHT_ONITEMLABEL | LVHT_ONITEMSTATEICON)
#endif
#ifndef LVHT_ONITEMICON
#define LVHT_ONITEMICON 0x2
#endif
#ifndef LVHT_ONITEMLABEL
#define LVHT_ONITEMLABEL 0x4
#endif
#ifndef LVHT_ONITEMSTATEICON
#define LVHT_ONITEMSTATEICON 0x8
#endif
#ifndef LVIF_IMAGE
#define LVIF_IMAGE 0x2
#endif
#ifndef LVIF_PARAM
#define LVIF_PARAM 0x4
#endif
#ifndef LVIF_STATE
#define LVIF_STATE 0x8
#endif
#ifndef LVIF_TEXT
#define LVIF_TEXT 0x1
#endif
#ifndef LVIS_FOCUSED
#define LVIS_FOCUSED 0x1
#endif
#ifndef LVIS_SELECTED
#define LVIS_SELECTED 0x2
#endif
#ifndef LVM_ARRANGE
#define LVM_ARRANGE (LVM_FIRST+22)
#endif
#ifndef LVM_DELETEALLITEMS
#define LVM_DELETEALLITEMS (LVM_FIRST+9)
#endif
#ifndef LVM_EDITLABEL
#define LVM_EDITLABEL (LVM_FIRST+23)
#endif
#ifndef LVM_ENSUREVISIBLE
#define LVM_ENSUREVISIBLE (LVM_FIRST+19)
#endif
#ifndef LVM_FIRST
#define LVM_FIRST 0x1000
#endif
#ifndef LVM_GETEDITCONTROL
#define LVM_GETEDITCONTROL (LVM_FIRST+24)
#endif
#ifndef LVM_GETIMAGELIST
#define LVM_GETIMAGELIST (LVM_FIRST+2)
#endif
#ifndef LVM_GETITEM
#define LVM_GETITEM (LVM_FIRST+5)
#endif
#ifndef LVM_GETITEMCOUNT
#define LVM_GETITEMCOUNT (LVM_FIRST+4)
#endif
#ifndef LVM_GETITEMRECT
#define LVM_GETITEMRECT (LVM_FIRST+14)
#endif
#ifndef LVM_GETITEMSTATE
#define LVM_GETITEMSTATE (LVM_FIRST+44)
#endif
#ifndef LVM_GETNEXTITEM
#define LVM_GETNEXTITEM (LVM_FIRST+12)
#endif
#ifndef LVM_GETSELECTEDCOUNT
#define LVM_GETSELECTEDCOUNT (LVM_FIRST+50)
#endif
#ifndef LVM_HITTEST
#define LVM_HITTEST (LVM_FIRST+18)
#endif
#ifndef LVM_INSERTITEM
#define LVM_INSERTITEM (LVM_FIRST+7)
#endif
#ifndef LVM_SETIMAGELIST
#define LVM_SETIMAGELIST (LVM_FIRST+3)
#endif
#ifndef LVM_SETITEM
#define LVM_SETITEM (LVM_FIRST+6)
#endif
#ifndef LVM_SETITEMSTATE
#define LVM_SETITEMSTATE (LVM_FIRST+43)
#endif
#ifndef LVM_SORTITEMS
#define LVM_SORTITEMS (LVM_FIRST+48)
#endif
#ifndef LVNI_FOCUSED
#define LVNI_FOCUSED 0x1
#endif
#ifndef LVNI_SELECTED
#define LVNI_SELECTED 0x2
#endif
#ifndef LVN_BEGINLABELEDIT
#define LVN_BEGINLABELEDIT (LVN_FIRST-5)
#endif
#ifndef LVN_ENDLABELEDIT
#define LVN_ENDLABELEDIT (LVN_FIRST-6)
#endif
#ifndef LVN_FIRST
#define LVN_FIRST (0U-100U)
#endif
#ifndef LVN_GETDISPINFO
#define LVN_GETDISPINFO (LVN_FIRST-50)
#endif
#ifndef LVN_ITEMCHANGED
#define LVN_ITEMCHANGED (LVN_FIRST-1)
#endif
#ifndef LVSIL_NORMAL
#define LVSIL_NORMAL 0
#endif
#ifndef LVS_ALIGNTOP
#define LVS_ALIGNTOP 0x0
#endif
#ifndef LVS_EDITLABELS
#define LVS_EDITLABELS 0x200
#endif
#ifndef LVS_ICON
#define LVS_ICON 0x0
#endif
#ifndef LVS_SHAREIMAGELISTS
#define LVS_SHAREIMAGELISTS 0x40
#endif
#ifndef LVS_SHOWSELALWAYS
#define LVS_SHOWSELALWAYS 0x8
#endif
#ifndef LVS_SINGLESEL
#define LVS_SINGLESEL 0x4
#endif
#ifndef LV_DISPINFO
#define LV_DISPINFO NMLVDISPINFO
#endif
#ifndef LV_ITEM
#define LV_ITEM LVITEM
#endif
#ifndef MAX_TAB_STOPS
#define MAX_TAB_STOPS 32
#endif
#ifndef MB_ABORTRETRYIGNORE
#define MB_ABORTRETRYIGNORE 0x00000002
#endif
#ifndef MB_DEFBUTTON2
#define MB_DEFBUTTON2 0x00000100
#endif
#ifndef MB_DEFBUTTON3
#define MB_DEFBUTTON3 0x00000200
#endif
#ifndef MB_ICONASTERISK
#define MB_ICONASTERISK 0x00000040
#endif
#ifndef MB_ICONERROR
#define MB_ICONERROR MB_ICONHAND
#endif
#ifndef MB_ICONEXCLAMATION
#define MB_ICONEXCLAMATION 0x00000030
#endif
#ifndef MB_ICONHAND
#define MB_ICONHAND 0x00000010
#endif
#ifndef MB_ICONINFORMATION
#define MB_ICONINFORMATION MB_ICONASTERISK
#endif
#ifndef MB_ICONQUESTION
#define MB_ICONQUESTION 0x00000020
#endif
#ifndef MB_ICONSTOP
#define MB_ICONSTOP MB_ICONHAND
#endif
#ifndef MB_ICONWARNING
#define MB_ICONWARNING MB_ICONEXCLAMATION
#endif
#ifndef MB_OK
#define MB_OK 0x00000000
#endif
#ifndef MB_OKCANCEL
#define MB_OKCANCEL 0x00000001
#endif
#ifndef MB_RETRYCANCEL
#define MB_RETRYCANCEL 0x00000005
#endif
#ifndef MB_YESNO
#define MB_YESNO 0x00000004
#endif
#ifndef MB_YESNOCANCEL
#define MB_YESNOCANCEL 0x00000003
#endif
#ifndef MCI_CLOSE
#define MCI_CLOSE 0x0804
#endif
#ifndef MCI_FORMAT_MILLISECONDS
#define MCI_FORMAT_MILLISECONDS 0
#endif
#ifndef MCI_FROM
#define MCI_FROM 0x00000004
#endif
#ifndef MCI_NOTIFY
#define MCI_NOTIFY 0x00000001
#endif
#ifndef MCI_NOTIFY_SUCCESSFUL
#define MCI_NOTIFY_SUCCESSFUL 0x0001
#endif
#ifndef MCI_OPEN
#define MCI_OPEN 0x0803
#endif
#ifndef MCI_OPEN_ELEMENT
#define MCI_OPEN_ELEMENT 0x00000200
#endif
#ifndef MCI_OPEN_TYPE
#define MCI_OPEN_TYPE 0x00002000
#endif
#ifndef MCI_PAUSE
#define MCI_PAUSE 0x0809
#endif
#ifndef MCI_PLAY
#define MCI_PLAY 0x0806
#endif
#ifndef MCI_SET
#define MCI_SET 0x080D
#endif
#ifndef MCI_SET_TIME_FORMAT
#define MCI_SET_TIME_FORMAT 0x00000400
#endif
#ifndef MCI_STATUS
#define MCI_STATUS 0x0814
#endif
#ifndef MCI_STATUS_ITEM
#define MCI_STATUS_ITEM 0x00000100
#endif
#ifndef MCI_STATUS_LENGTH
#define MCI_STATUS_LENGTH 0x00000001
#endif
#ifndef MCI_STATUS_POSITION
#define MCI_STATUS_POSITION 0x00000002
#endif
#ifndef MCI_STOP
#define MCI_STOP 0x0808
#endif
#ifndef MEM_COMMIT
#define MEM_COMMIT 0x1000
#endif
#ifndef MEM_DECOMMIT
#define MEM_DECOMMIT 0x4000
#endif
#ifndef MEM_RELEASE
#define MEM_RELEASE 0x8000
#endif
#ifndef MEM_RESERVE
#define MEM_RESERVE 0x2000
#endif
#ifndef MFS_CHECKED
#define MFS_CHECKED MF_CHECKED
#endif
#ifndef MFS_ENABLED
#define MFS_ENABLED MF_ENABLED
#endif
#ifndef MFS_GRAYED
#define MFS_GRAYED 0x00000003
#endif
#ifndef MFS_UNCHECKED
#define MFS_UNCHECKED MF_UNCHECKED
#endif
#ifndef MFT_OWNERDRAW
#define MFT_OWNERDRAW MF_OWNERDRAW
#endif
#ifndef MFT_SEPARATOR
#define MFT_SEPARATOR MF_SEPARATOR
#endif
#ifndef MF_BYCOMMAND
#define MF_BYCOMMAND 0x00000000
#endif
#ifndef MF_BYPOSITION
#define MF_BYPOSITION 0x00000400
#endif
#ifndef MF_CHECKED
#define MF_CHECKED 0x00000008
#endif
#ifndef MF_DISABLED
#define MF_DISABLED 0x00000002
#endif
#ifndef MF_ENABLED
#define MF_ENABLED 0x00000000
#endif
#ifndef MF_GRAYED
#define MF_GRAYED 0x00000001
#endif
#ifndef MF_OWNERDRAW
#define MF_OWNERDRAW 0x00000100
#endif
#ifndef MF_POPUP
#define MF_POPUP 0x00000010
#endif
#ifndef MF_SEPARATOR
#define MF_SEPARATOR 0x00000800
#endif
#ifndef MF_UNCHECKED
#define MF_UNCHECKED 0x00000000
#endif
#ifndef MIIM_DATA
#define MIIM_DATA 0x00000020
#endif
#ifndef MIIM_FTYPE
#define MIIM_FTYPE 0x00000100
#endif
#ifndef MIIM_ID
#define MIIM_ID 0x00000002
#endif
#ifndef MIIM_STATE
#define MIIM_STATE 0x00000001
#endif
#ifndef MIIM_STRING
#define MIIM_STRING 0x00000040
#endif
#ifndef MIIM_SUBMENU
#define MIIM_SUBMENU 0x00000004
#endif
#ifndef MIIM_TYPE
#define MIIM_TYPE 0x00000010
#endif
#ifndef MK_CONTROL
#define MK_CONTROL 0x0008
#endif
#ifndef MK_LBUTTON
#define MK_LBUTTON 0x0001
#endif
#ifndef MK_MBUTTON
#define MK_MBUTTON 0x0010
#endif
#ifndef MK_RBUTTON
#define MK_RBUTTON 0x0002
#endif
#ifndef MK_SHIFT
#define MK_SHIFT 0x0004
#endif
#ifndef MMSYSERR_NOERROR
#define MMSYSERR_NOERROR 0
#endif
#ifndef MM_MCINOTIFY
#define MM_MCINOTIFY 0x3B9
#endif
#ifndef MNC_EXECUTE
#define MNC_EXECUTE 2
#endif
#ifndef MNC_IGNORE
#define MNC_IGNORE 0
#endif
#ifndef MPEGLAYER3_FLAG_PADDING_OFF
#define MPEGLAYER3_FLAG_PADDING_OFF 0x00000002
#endif
#ifndef MPEGLAYER3_ID_MPEG
#define MPEGLAYER3_ID_MPEG 1
#endif
#ifndef MPEGLAYER3_WFX_EXTRA_BYTES
#define MPEGLAYER3_WFX_EXTRA_BYTES 12
#endif
#ifndef NM_CLICK
#define NM_CLICK (NM_FIRST-2)
#endif
#ifndef NM_DBLCLK
#define NM_DBLCLK (NM_FIRST-3)
#endif
#ifndef NM_FIRST
#define NM_FIRST (0U- 0U)
#endif
#ifndef NM_KILLFOCUS
#define NM_KILLFOCUS (NM_FIRST-8)
#endif
#ifndef NM_LISTVIEW
#define NM_LISTVIEW NMLISTVIEW
#endif
#ifndef NM_RCLICK
#define NM_RCLICK (NM_FIRST-5)
#endif
#ifndef NM_RETURN
#define NM_RETURN (NM_FIRST-4)
#endif
#ifndef NM_SETFOCUS
#define NM_SETFOCUS (NM_FIRST-7)
#endif
#ifndef NM_TREEVIEW
#define NM_TREEVIEW NMTREEVIEW
#endif
#ifndef ODA_DRAWENTIRE
#define ODA_DRAWENTIRE 0x0001
#endif
#ifndef ODS_CHECKED
#define ODS_CHECKED 0x0008
#endif
#ifndef ODS_COMBOBOXEDIT
#define ODS_COMBOBOXEDIT 0x1000
#endif
#ifndef ODS_DISABLED
#define ODS_DISABLED 0x0004
#endif
#ifndef ODS_FOCUS
#define ODS_FOCUS 0x0010
#endif
#ifndef ODS_GRAYED
#define ODS_GRAYED 0x0002
#endif
#ifndef ODS_SELECTED
#define ODS_SELECTED 0x0001
#endif
#ifndef ODT_BUTTON
#define ODT_BUTTON 4
#endif
#ifndef ODT_COMBOBOX
#define ODT_COMBOBOX 3
#endif
#ifndef ODT_LISTBOX
#define ODT_LISTBOX 2
#endif
#ifndef ODT_MENU
#define ODT_MENU 1
#endif
#ifndef ODT_STATIC
#define ODT_STATIC 5
#endif
#ifndef OFN_HIDEREADONLY
#define OFN_HIDEREADONLY 0x4
#endif
#ifndef OFN_NOCHANGEDIR
#define OFN_NOCHANGEDIR 0x8
#endif
#ifndef OFN_OVERWRITEPROMPT
#define OFN_OVERWRITEPROMPT 0x2
#endif
#ifndef OFN_PATHMUSTEXIST
#define OFN_PATHMUSTEXIST 0x800
#endif
#ifndef OPAQUE
#define OPAQUE 2
#endif
#ifndef OPEN_EXISTING
#define OPEN_EXISTING 3
#endif
#ifndef OUT_DEFAULT_PRECIS
#define OUT_DEFAULT_PRECIS 0
#endif
#ifndef PAGE_READONLY
#define PAGE_READONLY 0x02
#endif
#ifndef PAGE_READWRITE
#define PAGE_READWRITE 0x04
#endif
#ifndef PATINVERT
#define PATINVERT (DWORD)0x005A0049
#endif
#ifndef PFM_TABSTOPS
#define PFM_TABSTOPS 0x00000010
#endif
#ifndef PS_SOLID
#define PS_SOLID 0
#endif
#ifndef READ_CONTROL
#define READ_CONTROL (0x00020000)
#endif
#ifndef REG_DWORD
#define REG_DWORD (4)
#endif
#ifndef REG_OPTION_NON_VOLATILE
#define REG_OPTION_NON_VOLATILE (0x00000000)
#endif
#ifndef RT_BITMAP
#define RT_BITMAP MAKEINTRESOURCE(2)
#endif
#ifndef RT_ICON
#define RT_ICON MAKEINTRESOURCE(3)
#endif
#ifndef RUSSIAN_CHARSET
#define RUSSIAN_CHARSET 204
#endif
#ifndef SBARS_SIZEGRIP
#define SBARS_SIZEGRIP 0x100
#endif
#ifndef SBM_GETPOS
#define SBM_GETPOS 0x00E1
#endif
#ifndef SBM_GETRANGE
#define SBM_GETRANGE 0x00E3
#endif
#ifndef SBM_GETSCROLLINFO
#define SBM_GETSCROLLINFO 0x00EA
#endif
#ifndef SBM_SETPOS
#define SBM_SETPOS 0x00E0
#endif
#ifndef SBM_SETRANGE
#define SBM_SETRANGE 0x00E2
#endif
#ifndef SBM_SETRANGEREDRAW
#define SBM_SETRANGEREDRAW 0x00E6
#endif
#ifndef SBM_SETSCROLLINFO
#define SBM_SETSCROLLINFO 0x00E9
#endif
#ifndef SBS_HORZ
#define SBS_HORZ 0x0000
#endif
#ifndef SBS_VERT
#define SBS_VERT 0x0001
#endif
#ifndef SBT_OWNERDRAW
#define SBT_OWNERDRAW 0x1000
#endif
#ifndef SB_BOTTOM
#define SB_BOTTOM 7
#endif
#ifndef SB_CTL
#define SB_CTL 2
#endif
#ifndef SB_ENDSCROLL
#define SB_ENDSCROLL 8
#endif
#ifndef SB_GETPARTS
#define SB_GETPARTS (WM_USER+6)
#endif
#ifndef SB_GETTEXT
#define SB_GETTEXT (WM_USER+2)
#endif
#ifndef SB_LEFT
#define SB_LEFT 6
#endif
#ifndef SB_LINEDOWN
#define SB_LINEDOWN 1
#endif
#ifndef SB_LINELEFT
#define SB_LINELEFT 0
#endif
#ifndef SB_LINERIGHT
#define SB_LINERIGHT 1
#endif
#ifndef SB_LINEUP
#define SB_LINEUP 0
#endif
#ifndef SB_PAGEDOWN
#define SB_PAGEDOWN 3
#endif
#ifndef SB_PAGELEFT
#define SB_PAGELEFT 2
#endif
#ifndef SB_PAGERIGHT
#define SB_PAGERIGHT 3
#endif
#ifndef SB_PAGEUP
#define SB_PAGEUP 2
#endif
#ifndef SB_RIGHT
#define SB_RIGHT 7
#endif
#ifndef SB_SETMINHEIGHT
#define SB_SETMINHEIGHT (WM_USER+8)
#endif
#ifndef SB_SETPARTS
#define SB_SETPARTS (WM_USER+4)
#endif
#ifndef SB_SETTEXT
#define SB_SETTEXT (WM_USER+1)
#endif
#ifndef SB_SIMPLE
#define SB_SIMPLE (WM_USER+9)
#endif
#ifndef SB_THUMBPOSITION
#define SB_THUMBPOSITION 4
#endif
#ifndef SB_THUMBTRACK
#define SB_THUMBTRACK 5
#endif
#ifndef SB_TOP
#define SB_TOP 6
#endif
#ifndef SC_CLOSE
#define SC_CLOSE 0xF060
#endif
#ifndef SC_MAXIMIZE
#define SC_MAXIMIZE 0xF030
#endif
#ifndef SC_RESTORE
#define SC_RESTORE 0xF120
#endif
#ifndef SECTION_MAP_READ
#define SECTION_MAP_READ 0x0004
#endif
#ifndef SEL_EMPTY
#define SEL_EMPTY 0x0000
#endif
#ifndef SEL_TEXT
#define SEL_TEXT 0x0001
#endif
#ifndef SEM_FAILCRITICALERRORS
#define SEM_FAILCRITICALERRORS 0x0001
#endif
#ifndef SEM_NOOPENFILEERRORBOX
#define SEM_NOOPENFILEERRORBOX 0x8000
#endif
#ifndef SFF_SELECTION
#define SFF_SELECTION 0x8000
#endif
#ifndef SF_TEXT
#define SF_TEXT 0x0001
#endif
#ifndef SIF_ALL
#define SIF_ALL (SIF_RANGE | SIF_PAGE | SIF_POS | SIF_TRACKPOS)
#endif
#ifndef SIF_PAGE
#define SIF_PAGE 0x0002
#endif
#ifndef SIF_POS
#define SIF_POS 0x0004
#endif
#ifndef SIF_RANGE
#define SIF_RANGE 0x0001
#endif
#ifndef SIF_TRACKPOS
#define SIF_TRACKPOS 0x0010
#endif
#ifndef SM_CMOUSEBUTTONS
#define SM_CMOUSEBUTTONS 43
#endif
#ifndef SM_CXBORDER
#define SM_CXBORDER 5
#endif
#ifndef SM_CXCURSOR
#define SM_CXCURSOR 13
#endif
#ifndef SM_CXDLGFRAME
#define SM_CXDLGFRAME 7
#endif
#ifndef SM_CXDOUBLECLK
#define SM_CXDOUBLECLK 36
#endif
#ifndef SM_CXDRAG
#define SM_CXDRAG 68
#endif
#ifndef SM_CXEDGE
#define SM_CXEDGE 45
#endif
#ifndef SM_CXFRAME
#define SM_CXFRAME 32
#endif
#ifndef SM_CXFULLSCREEN
#define SM_CXFULLSCREEN 16
#endif
#ifndef SM_CXHSCROLL
#define SM_CXHSCROLL 21
#endif
#ifndef SM_CXHTHUMB
#define SM_CXHTHUMB 10
#endif
#ifndef SM_CXICON
#define SM_CXICON 11
#endif
#ifndef SM_CXMAXIMIZED
#define SM_CXMAXIMIZED 61
#endif
#ifndef SM_CXMIN
#define SM_CXMIN 28
#endif
#ifndef SM_CXMINTRACK
#define SM_CXMINTRACK 34
#endif
#ifndef SM_CXSCREEN
#define SM_CXSCREEN 0
#endif
#ifndef SM_CXSIZE
#define SM_CXSIZE 30
#endif
#ifndef SM_CXSMICON
#define SM_CXSMICON 49
#endif
#ifndef SM_CXVSCROLL
#define SM_CXVSCROLL 2
#endif
#ifndef SM_CYBORDER
#define SM_CYBORDER 6
#endif
#ifndef SM_CYCAPTION
#define SM_CYCAPTION 4
#endif
#ifndef SM_CYCURSOR
#define SM_CYCURSOR 14
#endif
#ifndef SM_CYDLGFRAME
#define SM_CYDLGFRAME 8
#endif
#ifndef SM_CYDOUBLECLK
#define SM_CYDOUBLECLK 37
#endif
#ifndef SM_CYDRAG
#define SM_CYDRAG 69
#endif
#ifndef SM_CYEDGE
#define SM_CYEDGE 46
#endif
#ifndef SM_CYFRAME
#define SM_CYFRAME 33
#endif
#ifndef SM_CYFULLSCREEN
#define SM_CYFULLSCREEN 17
#endif
#ifndef SM_CYHSCROLL
#define SM_CYHSCROLL 3
#endif
#ifndef SM_CYICON
#define SM_CYICON 12
#endif
#ifndef SM_CYMAXIMIZED
#define SM_CYMAXIMIZED 62
#endif
#ifndef SM_CYMENU
#define SM_CYMENU 15
#endif
#ifndef SM_CYMIN
#define SM_CYMIN 29
#endif
#ifndef SM_CYMINTRACK
#define SM_CYMINTRACK 35
#endif
#ifndef SM_CYSCREEN
#define SM_CYSCREEN 1
#endif
#ifndef SM_CYSIZE
#define SM_CYSIZE 31
#endif
#ifndef SM_CYSMICON
#define SM_CYSMICON 50
#endif
#ifndef SM_CYVSCROLL
#define SM_CYVSCROLL 20
#endif
#ifndef SM_CYVTHUMB
#define SM_CYVTHUMB 9
#endif
#ifndef SM_MOUSEPRESENT
#define SM_MOUSEPRESENT 19
#endif
#ifndef SND_ASYNC
#define SND_ASYNC 0x0001
#endif
#ifndef SND_FILENAME
#define SND_FILENAME 0x00020000
#endif
#ifndef SND_LOOP
#define SND_LOOP 0x0008
#endif
#ifndef SND_NODEFAULT
#define SND_NODEFAULT 0x0002
#endif
#ifndef SND_NOSTOP
#define SND_NOSTOP 0x0010
#endif
#ifndef SND_NOWAIT
#define SND_NOWAIT 0x00002000
#endif
#ifndef SORT_DEFAULT
#define SORT_DEFAULT 0x0
#endif
#ifndef SPI_GETLISTBOXSMOOTHSCROLLING
#define SPI_GETLISTBOXSMOOTHSCROLLING 0x1006
#endif
#ifndef SPI_GETWORKAREA
#define SPI_GETWORKAREA 0x0030
#endif
#ifndef SPI_SETLISTBOXSMOOTHSCROLLING
#define SPI_SETLISTBOXSMOOTHSCROLLING 0x1007
#endif
#ifndef SRCAND
#define SRCAND (DWORD)0x008800C6
#endif
#ifndef SRCCOPY
#define SRCCOPY (DWORD)0x00CC0020
#endif
#ifndef SRCPAINT
#define SRCPAINT (DWORD)0x00EE0086
#endif
#ifndef SS_BITMAP
#define SS_BITMAP 0x0000000E
#endif
#ifndef SS_BLACKFRAME
#define SS_BLACKFRAME 0x00000007
#endif
#ifndef SS_BLACKRECT
#define SS_BLACKRECT 0x00000004
#endif
#ifndef SS_CENTER
#define SS_CENTER 0x00000001
#endif
#ifndef SS_CENTERIMAGE
#define SS_CENTERIMAGE 0x00000200
#endif
#ifndef SS_ETCHEDFRAME
#define SS_ETCHEDFRAME 0x00000012
#endif
#ifndef SS_ETCHEDHORZ
#define SS_ETCHEDHORZ 0x00000010
#endif
#ifndef SS_ETCHEDVERT
#define SS_ETCHEDVERT 0x00000011
#endif
#ifndef SS_GRAYFRAME
#define SS_GRAYFRAME 0x00000008
#endif
#ifndef SS_GRAYRECT
#define SS_GRAYRECT 0x00000005
#endif
#ifndef SS_ICON
#define SS_ICON 0x00000003
#endif
#ifndef SS_LEFT
#define SS_LEFT 0x00000000
#endif
#ifndef SS_LEFTNOWORDWRAP
#define SS_LEFTNOWORDWRAP 0x0000000C
#endif
#ifndef SS_NOPREFIX
#define SS_NOPREFIX 0x00000080
#endif
#ifndef SS_NOTIFY
#define SS_NOTIFY 0x00000100
#endif
#ifndef SS_OWNERDRAW
#define SS_OWNERDRAW 0x0000000D
#endif
#ifndef SS_REALSIZEIMAGE
#define SS_REALSIZEIMAGE 0x00000800
#endif
#ifndef SS_RIGHT
#define SS_RIGHT 0x00000002
#endif
#ifndef SS_RIGHTJUST
#define SS_RIGHTJUST 0x00000400
#endif
#ifndef SS_SIMPLE
#define SS_SIMPLE 0x0000000B
#endif
#ifndef SS_TYPEMASK
#define SS_TYPEMASK 0x0000001F
#endif
#ifndef SS_WHITEFRAME
#define SS_WHITEFRAME 0x00000009
#endif
#ifndef SS_WHITERECT
#define SS_WHITERECT 0x00000006
#endif
#ifndef STANDARD_RIGHTS_WRITE
#define STANDARD_RIGHTS_WRITE (READ_CONTROL)
#endif
#ifndef STATUS_WAIT_0
#define STATUS_WAIT_0 ((DWORD)0x00000000)
#endif
#ifndef STD_ERROR_HANDLE
#define STD_ERROR_HANDLE ((DWORD)-12)
#endif
#ifndef STD_INPUT_HANDLE
#define STD_INPUT_HANDLE ((DWORD)-10)
#endif
#ifndef STD_OUTPUT_HANDLE
#define STD_OUTPUT_HANDLE ((DWORD)-11)
#endif
#ifndef STM_GETICON
#define STM_GETICON 0x0171
#endif
#ifndef STM_GETIMAGE
#define STM_GETIMAGE 0x0173
#endif
#ifndef STM_SETICON
#define STM_SETICON 0x0170
#endif
#ifndef STM_SETIMAGE
#define STM_SETIMAGE 0x0172
#endif
#ifndef STN_CLICKED
#define STN_CLICKED 0
#endif
#ifndef STN_DBLCLK
#define STN_DBLCLK 1
#endif
#ifndef SUBLANG_DEFAULT
#define SUBLANG_DEFAULT 0x01
#endif
#ifndef SWP_DRAWFRAME
#define SWP_DRAWFRAME SWP_FRAMECHANGED
#endif
#ifndef SWP_FRAMECHANGED
#define SWP_FRAMECHANGED 0x0020
#endif
#ifndef SWP_HIDEWINDOW
#define SWP_HIDEWINDOW 0x0080
#endif
#ifndef SWP_NOACTIVATE
#define SWP_NOACTIVATE 0x0010
#endif
#ifndef SWP_NOCOPYBITS
#define SWP_NOCOPYBITS 0x0100
#endif
#ifndef SWP_NOMOVE
#define SWP_NOMOVE 0x0002
#endif
#ifndef SWP_NOOWNERZORDER
#define SWP_NOOWNERZORDER 0x0200
#endif
#ifndef SWP_NOSIZE
#define SWP_NOSIZE 0x0001
#endif
#ifndef SWP_NOZORDER
#define SWP_NOZORDER 0x0004
#endif
#ifndef SWP_SHOWWINDOW
#define SWP_SHOWWINDOW 0x0040
#endif
#ifndef SW_HIDE
#define SW_HIDE 0
#endif
#ifndef SW_RESTORE
#define SW_RESTORE 9
#endif
#ifndef SW_SHOW
#define SW_SHOW 5
#endif
#ifndef SW_SHOWMAXIMIZED
#define SW_SHOWMAXIMIZED 3
#endif
#ifndef SW_SHOWNA
#define SW_SHOWNA 8
#endif
#ifndef SW_SHOWNORMAL
#define SW_SHOWNORMAL 1
#endif
#ifndef SYNCHRONIZE
#define SYNCHRONIZE (0x00100000)
#endif
#ifndef SYSTEM_FIXED_FONT
#define SYSTEM_FIXED_FONT 16
#endif
#ifndef SYSTEM_FONT
#define SYSTEM_FONT 13
#endif
#ifndef TA_BASELINE
#define TA_BASELINE 24
#endif
#ifndef TA_CENTER
#define TA_CENTER 6
#endif
#ifndef TA_LEFT
#define TA_LEFT 0
#endif
#ifndef TBSTATE_CHECKED
#define TBSTATE_CHECKED 0x1
#endif
#ifndef TBSTATE_ENABLED
#define TBSTATE_ENABLED 0x4
#endif
#ifndef TBSTYLE_BUTTON
#define TBSTYLE_BUTTON 0x0
#endif
#ifndef TBSTYLE_CHECK
#define TBSTYLE_CHECK 0x2
#endif
#ifndef TBSTYLE_GROUP
#define TBSTYLE_GROUP 0x4
#endif
#ifndef TBSTYLE_SEP
#define TBSTYLE_SEP 0x1
#endif
#ifndef TBSTYLE_TOOLTIPS
#define TBSTYLE_TOOLTIPS 0x100
#endif
#ifndef TB_ADDBITMAP
#define TB_ADDBITMAP (WM_USER+19)
#endif
#ifndef TB_ADDBUTTONS
#define TB_ADDBUTTONS (WM_USER+20)
#endif
#ifndef TB_AUTOSIZE
#define TB_AUTOSIZE (WM_USER+33)
#endif
#ifndef TB_BUTTONCOUNT
#define TB_BUTTONCOUNT (WM_USER+24)
#endif
#ifndef TB_BUTTONSTRUCTSIZE
#define TB_BUTTONSTRUCTSIZE (WM_USER+30)
#endif
#ifndef TB_CHANGEBITMAP
#define TB_CHANGEBITMAP (WM_USER+43)
#endif
#ifndef TB_CHECKBUTTON
#define TB_CHECKBUTTON (WM_USER+2)
#endif
#ifndef TB_DELETEBUTTON
#define TB_DELETEBUTTON (WM_USER+22)
#endif
#ifndef TB_ENABLEBUTTON
#define TB_ENABLEBUTTON (WM_USER+1)
#endif
#ifndef TB_GETITEMRECT
#define TB_GETITEMRECT (WM_USER+29)
#endif
#ifndef TB_GETTOOLTIPS
#define TB_GETTOOLTIPS (WM_USER+35)
#endif
#ifndef TB_ISBUTTONCHECKED
#define TB_ISBUTTONCHECKED (WM_USER+10)
#endif
#ifndef TB_ISBUTTONENABLED
#define TB_ISBUTTONENABLED (WM_USER+9)
#endif
#ifndef TB_SETBITMAPSIZE
#define TB_SETBITMAPSIZE (WM_USER+32)
#endif
#ifndef TB_SETBUTTONSIZE
#define TB_SETBUTTONSIZE (WM_USER+31)
#endif
#ifndef TB_SETTOOLTIPS
#define TB_SETTOOLTIPS (WM_USER+36)
#endif
#ifndef TIME_SAMPLES
#define TIME_SAMPLES 0x0002
#endif
#ifndef TOOLINFO
#define TOOLINFO TTTOOLINFO
#endif
#ifndef TOOLTIPTEXT
#define TOOLTIPTEXT NMTTDISPINFO
#endif
#ifndef TRANSPARENT
#define TRANSPARENT 1
#endif
#ifndef TTF_IDISHWND
#define TTF_IDISHWND 0x1
#endif
#ifndef TTF_SUBCLASS
#define TTF_SUBCLASS 0x10
#endif
#ifndef TTM_ACTIVATE
#define TTM_ACTIVATE (WM_USER+1)
#endif
#ifndef TTM_ADDTOOL
#define TTM_ADDTOOL (WM_USER+4)
#endif
#ifndef TTM_DELTOOL
#define TTM_DELTOOL (WM_USER+5)
#endif
#ifndef TTM_NEWTOOLRECT
#define TTM_NEWTOOLRECT (WM_USER+6)
#endif
#ifndef TTM_RELAYEVENT
#define TTM_RELAYEVENT (WM_USER+7)
#endif
#ifndef TTM_SETDELAYTIME
#define TTM_SETDELAYTIME (WM_USER+3)
#endif
#ifndef TTM_SETMAXTIPWIDTH
#define TTM_SETMAXTIPWIDTH (WM_USER+24)
#endif
#ifndef TTM_SETTOOLINFO
#define TTM_SETTOOLINFO (WM_USER+9)
#endif
#ifndef TTM_UPDATE
#define TTM_UPDATE (WM_USER+29)
#endif
#ifndef TTN_FIRST
#define TTN_FIRST (0U-520U)
#endif
#ifndef TTN_GETDISPINFO
#define TTN_GETDISPINFO (TTN_FIRST - 0)
#endif
#ifndef TTN_NEEDTEXT
#define TTN_NEEDTEXT TTN_GETDISPINFO
#endif
#ifndef TTN_POP
#define TTN_POP (TTN_FIRST - 2)
#endif
#ifndef TURKISH_CHARSET
#define TURKISH_CHARSET 162
#endif
#ifndef TVC_UNKNOWN
#define TVC_UNKNOWN 0x0
#endif
#ifndef TVE_COLLAPSE
#define TVE_COLLAPSE 0x1
#endif
#ifndef TVE_EXPAND
#define TVE_EXPAND 0x2
#endif
#ifndef TVE_TOGGLE
#define TVE_TOGGLE 0x3
#endif
#ifndef TVGN_CARET
#define TVGN_CARET 0x9
#endif
#ifndef TVGN_CHILD
#define TVGN_CHILD 0x4
#endif
#ifndef TVGN_DROPHILITE
#define TVGN_DROPHILITE 0x8
#endif
#ifndef TVGN_FIRSTVISIBLE
#define TVGN_FIRSTVISIBLE 0x5
#endif
#ifndef TVGN_NEXT
#define TVGN_NEXT 0x1
#endif
#ifndef TVGN_NEXTVISIBLE
#define TVGN_NEXTVISIBLE 0x6
#endif
#ifndef TVGN_PARENT
#define TVGN_PARENT 0x3
#endif
#ifndef TVGN_PREVIOUS
#define TVGN_PREVIOUS 0x2
#endif
#ifndef TVGN_PREVIOUSVISIBLE
#define TVGN_PREVIOUSVISIBLE 0x7
#endif
#ifndef TVGN_ROOT
#define TVGN_ROOT 0x0
#endif
#ifndef TVHT_ABOVE
#define TVHT_ABOVE 0x100
#endif
#ifndef TVHT_BELOW
#define TVHT_BELOW 0x200
#endif
#ifndef TVHT_NOWHERE
#define TVHT_NOWHERE 0x1
#endif
#ifndef TVHT_ONITEMBUTTON
#define TVHT_ONITEMBUTTON 0x10
#endif
#ifndef TVHT_ONITEMICON
#define TVHT_ONITEMICON 0x2
#endif
#ifndef TVHT_ONITEMINDENT
#define TVHT_ONITEMINDENT 0x8
#endif
#ifndef TVHT_ONITEMLABEL
#define TVHT_ONITEMLABEL 0x4
#endif
#ifndef TVHT_ONITEMRIGHT
#define TVHT_ONITEMRIGHT 0x20
#endif
#ifndef TVHT_ONITEMSTATEICON
#define TVHT_ONITEMSTATEICON 0x40
#endif
#ifndef TVHT_TOLEFT
#define TVHT_TOLEFT 0x800
#endif
#ifndef TVHT_TORIGHT
#define TVHT_TORIGHT 0x400
#endif
#ifndef TVIF_CHILDREN
#define TVIF_CHILDREN 0x40
#endif
#ifndef TVIF_HANDLE
#define TVIF_HANDLE 0x10
#endif
#ifndef TVIF_IMAGE
#define TVIF_IMAGE 0x2
#endif
#ifndef TVIF_PARAM
#define TVIF_PARAM 0x4
#endif
#ifndef TVIF_SELECTEDIMAGE
#define TVIF_SELECTEDIMAGE 0x20
#endif
#ifndef TVIF_STATE
#define TVIF_STATE 0x8
#endif
#ifndef TVIF_TEXT
#define TVIF_TEXT 0x1
#endif
#ifndef TVIS_BOLD
#define TVIS_BOLD 0x10
#endif
#ifndef TVIS_CUT
#define TVIS_CUT 0x4
#endif
#ifndef TVIS_EXPANDED
#define TVIS_EXPANDED 0x20
#endif
#ifndef TVIS_SELECTED
#define TVIS_SELECTED 0x2
#endif
#ifndef TVIS_STATEIMAGEMASK
#define TVIS_STATEIMAGEMASK 0xF000
#endif
#ifndef TVI_FIRST
#define TVI_FIRST ((HTREEITEM)(ULONG_PTR)-0xffff)
#endif
#ifndef TVI_ROOT
#define TVI_ROOT ((HTREEITEM)(ULONG_PTR)-0x10000)
#endif
#ifndef TVM_CREATEDRAGIMAGE
#define TVM_CREATEDRAGIMAGE (TV_FIRST+18)
#endif
#ifndef TVM_DELETEITEM
#define TVM_DELETEITEM (TV_FIRST+1)
#endif
#ifndef TVM_EDITLABEL
#define TVM_EDITLABEL (TV_FIRST+14)
#endif
#ifndef TVM_ENDEDITLABELNOW
#define TVM_ENDEDITLABELNOW (TV_FIRST+22)
#endif
#ifndef TVM_ENSUREVISIBLE
#define TVM_ENSUREVISIBLE (TV_FIRST+20)
#endif
#ifndef TVM_EXPAND
#define TVM_EXPAND (TV_FIRST+2)
#endif
#ifndef TVM_GETCOUNT
#define TVM_GETCOUNT (TV_FIRST+5)
#endif
#ifndef TVM_GETEDITCONTROL
#define TVM_GETEDITCONTROL (TV_FIRST+15)
#endif
#ifndef TVM_GETIMAGELIST
#define TVM_GETIMAGELIST (TV_FIRST+8)
#endif
#ifndef TVM_GETINDENT
#define TVM_GETINDENT (TV_FIRST+6)
#endif
#ifndef TVM_GETITEM
#define TVM_GETITEM (TV_FIRST+12)
#endif
#ifndef TVM_GETITEMRECT
#define TVM_GETITEMRECT (TV_FIRST+4)
#endif
#ifndef TVM_GETNEXTITEM
#define TVM_GETNEXTITEM (TV_FIRST+10)
#endif
#ifndef TVM_GETVISIBLECOUNT
#define TVM_GETVISIBLECOUNT (TV_FIRST+16)
#endif
#ifndef TVM_HITTEST
#define TVM_HITTEST (TV_FIRST+17)
#endif
#ifndef TVM_INSERTITEM
#define TVM_INSERTITEM (TV_FIRST+0)
#endif
#ifndef TVM_SELECTITEM
#define TVM_SELECTITEM (TV_FIRST+11)
#endif
#ifndef TVM_SETIMAGELIST
#define TVM_SETIMAGELIST (TV_FIRST+9)
#endif
#ifndef TVM_SETINDENT
#define TVM_SETINDENT (TV_FIRST+7)
#endif
#ifndef TVM_SETITEM
#define TVM_SETITEM (TV_FIRST+13)
#endif
#ifndef TVM_SORTCHILDREN
#define TVM_SORTCHILDREN (TV_FIRST+19)
#endif
#ifndef TVN_BEGINDRAG
#define TVN_BEGINDRAG (TVN_FIRST-7)
#endif
#ifndef TVN_BEGINLABELEDIT
#define TVN_BEGINLABELEDIT (TVN_FIRST-10)
#endif
#ifndef TVN_BEGINRDRAG
#define TVN_BEGINRDRAG (TVN_FIRST-8)
#endif
#ifndef TVN_ENDLABELEDIT
#define TVN_ENDLABELEDIT (TVN_FIRST-11)
#endif
#ifndef TVN_FIRST
#define TVN_FIRST (0U-400U)
#endif
#ifndef TVN_GETDISPINFO
#define TVN_GETDISPINFO (TVN_FIRST-3)
#endif
#ifndef TVN_ITEMEXPANDED
#define TVN_ITEMEXPANDED (TVN_FIRST-6)
#endif
#ifndef TVN_ITEMEXPANDING
#define TVN_ITEMEXPANDING (TVN_FIRST-5)
#endif
#ifndef TVN_SELCHANGED
#define TVN_SELCHANGED (TVN_FIRST-2)
#endif
#ifndef TVN_SELCHANGING
#define TVN_SELCHANGING (TVN_FIRST-1)
#endif
#ifndef TVSIL_NORMAL
#define TVSIL_NORMAL 0
#endif
#ifndef TVSIL_STATE
#define TVSIL_STATE 2
#endif
#ifndef TVS_EDITLABELS
#define TVS_EDITLABELS 0x8
#endif
#ifndef TVS_HASBUTTONS
#define TVS_HASBUTTONS 0x1
#endif
#ifndef TVS_HASLINES
#define TVS_HASLINES 0x2
#endif
#ifndef TVS_LINESATROOT
#define TVS_LINESATROOT 0x4
#endif
#ifndef TVS_SHOWSELALWAYS
#define TVS_SHOWSELALWAYS 0x20
#endif
#ifndef TV_DISPINFO
#define TV_DISPINFO NMTVDISPINFO
#endif
#ifndef TV_FIRST
#define TV_FIRST 0x1100
#endif
#ifndef TV_HITTESTINFO
#define TV_HITTESTINFO TVHITTESTINFO
#endif
#ifndef TV_INSERTSTRUCT
#define TV_INSERTSTRUCT TVINSERTSTRUCT
#endif
#ifndef TV_ITEM
#define TV_ITEM TVITEM
#endif
#ifndef VER_PLATFORM_WIN32_NT
#define VER_PLATFORM_WIN32_NT 2
#endif
#ifndef VER_PLATFORM_WIN32_WINDOWS
#define VER_PLATFORM_WIN32_WINDOWS 1
#endif
#ifndef VIETNAMESE_CHARSET
#define VIETNAMESE_CHARSET 163
#endif
#ifndef VK_ADD
#define VK_ADD 0x6B
#endif
#ifndef VK_BACK
#define VK_BACK 0x08
#endif
#ifndef VK_CONTROL
#define VK_CONTROL 0x11
#endif
#ifndef VK_DELETE
#define VK_DELETE 0x2E
#endif
#ifndef VK_DOWN
#define VK_DOWN 0x28
#endif
#ifndef VK_END
#define VK_END 0x23
#endif
#ifndef VK_ESCAPE
#define VK_ESCAPE 0x1B
#endif
#ifndef VK_F1
#define VK_F1 0x70
#endif
#ifndef VK_F10
#define VK_F10 0x79
#endif
#ifndef VK_F2
#define VK_F2 0x71
#endif
#ifndef VK_F3
#define VK_F3 0x72
#endif
#ifndef VK_F4
#define VK_F4 0x73
#endif
#ifndef VK_F5
#define VK_F5 0x74
#endif
#ifndef VK_F9
#define VK_F9 0x78
#endif
#ifndef VK_HOME
#define VK_HOME 0x24
#endif
#ifndef VK_INSERT
#define VK_INSERT 0x2D
#endif
#ifndef VK_LBUTTON
#define VK_LBUTTON 0x01
#endif
#ifndef VK_LEFT
#define VK_LEFT 0x25
#endif
#ifndef VK_MBUTTON
#define VK_MBUTTON 0x04
#endif
#ifndef VK_MENU
#define VK_MENU 0x12
#endif
#ifndef VK_NEXT
#define VK_NEXT 0x22
#endif
#ifndef VK_PRIOR
#define VK_PRIOR 0x21
#endif
#ifndef VK_RBUTTON
#define VK_RBUTTON 0x02
#endif
#ifndef VK_RETURN
#define VK_RETURN 0x0D
#endif
#ifndef VK_RIGHT
#define VK_RIGHT 0x27
#endif
#ifndef VK_SHIFT
#define VK_SHIFT 0x10
#endif
#ifndef VK_SPACE
#define VK_SPACE 0x20
#endif
#ifndef VK_SUBTRACT
#define VK_SUBTRACT 0x6D
#endif
#ifndef VK_TAB
#define VK_TAB 0x09
#endif
#ifndef VK_UP
#define VK_UP 0x26
#endif
#ifndef VS_VERSION_INFO
#define VS_VERSION_INFO 1
#endif
#ifndef WAIT_OBJECT_0
#define WAIT_OBJECT_0 ((STATUS_WAIT_0) + 0)
#endif
#ifndef WAVE_FORMAT_MPEGLAYER3
#define WAVE_FORMAT_MPEGLAYER3 0x0055
#endif
#ifndef WAVE_FORMAT_PCM
#define WAVE_FORMAT_PCM 1
#endif
#ifndef WAVE_MAPPER
#define WAVE_MAPPER ((UINT)-1)
#endif
#ifndef WA_INACTIVE
#define WA_INACTIVE 0
#endif
#ifndef WHDR_BEGINLOOP
#define WHDR_BEGINLOOP 0x00000004
#endif
#ifndef WHDR_DONE
#define WHDR_DONE 0x00000001
#endif
#ifndef WHDR_ENDLOOP
#define WHDR_ENDLOOP 0x00000008
#endif
#ifndef WHDR_PREPARED
#define WHDR_PREPARED 0x00000002
#endif
#ifndef WHITE_BRUSH
#define WHITE_BRUSH 0
#endif
#ifndef WM_ACTIVATE
#define WM_ACTIVATE 0x0006
#endif
#ifndef WM_ACTIVATEAPP
#define WM_ACTIVATEAPP 0x001C
#endif
#ifndef WM_ASKCBFORMATNAME
#define WM_ASKCBFORMATNAME 0x030C
#endif
#ifndef WM_CANCELJOURNAL
#define WM_CANCELJOURNAL 0x004B
#endif
#ifndef WM_CANCELMODE
#define WM_CANCELMODE 0x001F
#endif
#ifndef WM_CAPTURECHANGED
#define WM_CAPTURECHANGED 0x0215
#endif
#ifndef WM_CHANGECBCHAIN
#define WM_CHANGECBCHAIN 0x030D
#endif
#ifndef WM_CHAR
#define WM_CHAR 0x0102
#endif
#ifndef WM_CHARTOITEM
#define WM_CHARTOITEM 0x002F
#endif
#ifndef WM_CHILDACTIVATE
#define WM_CHILDACTIVATE 0x0022
#endif
#ifndef WM_CLEAR
#define WM_CLEAR 0x0303
#endif
#ifndef WM_CLOSE
#define WM_CLOSE 0x0010
#endif
#ifndef WM_COMMAND
#define WM_COMMAND 0x0111
#endif
#ifndef WM_COMMNOTIFY
#define WM_COMMNOTIFY 0x0044
#endif
#ifndef WM_COMPACTING
#define WM_COMPACTING 0x0041
#endif
#ifndef WM_COMPAREITEM
#define WM_COMPAREITEM 0x0039
#endif
#ifndef WM_CONTEXTMENU
#define WM_CONTEXTMENU 0x007B
#endif
#ifndef WM_COPY
#define WM_COPY 0x0301
#endif
#ifndef WM_COPYDATA
#define WM_COPYDATA 0x004A
#endif
#ifndef WM_CREATE
#define WM_CREATE 0x0001
#endif
#ifndef WM_CTLCOLORBTN
#define WM_CTLCOLORBTN 0x0135
#endif
#ifndef WM_CTLCOLORDLG
#define WM_CTLCOLORDLG 0x0136
#endif
#ifndef WM_CTLCOLOREDIT
#define WM_CTLCOLOREDIT 0x0133
#endif
#ifndef WM_CTLCOLORLISTBOX
#define WM_CTLCOLORLISTBOX 0x0134
#endif
#ifndef WM_CTLCOLORMSGBOX
#define WM_CTLCOLORMSGBOX 0x0132
#endif
#ifndef WM_CTLCOLORSCROLLBAR
#define WM_CTLCOLORSCROLLBAR 0x0137
#endif
#ifndef WM_CTLCOLORSTATIC
#define WM_CTLCOLORSTATIC 0x0138
#endif
#ifndef WM_CUT
#define WM_CUT 0x0300
#endif
#ifndef WM_DEADCHAR
#define WM_DEADCHAR 0x0103
#endif
#ifndef WM_DELETEITEM
#define WM_DELETEITEM 0x002D
#endif
#ifndef WM_DESTROY
#define WM_DESTROY 0x0002
#endif
#ifndef WM_DESTROYCLIPBOARD
#define WM_DESTROYCLIPBOARD 0x0307
#endif
#ifndef WM_DEVICECHANGE
#define WM_DEVICECHANGE 0x0219
#endif
#ifndef WM_DEVMODECHANGE
#define WM_DEVMODECHANGE 0x001B
#endif
#ifndef WM_DISPLAYCHANGE
#define WM_DISPLAYCHANGE 0x007E
#endif
#ifndef WM_DRAWCLIPBOARD
#define WM_DRAWCLIPBOARD 0x0308
#endif
#ifndef WM_DRAWITEM
#define WM_DRAWITEM 0x002B
#endif
#ifndef WM_DROPFILES
#define WM_DROPFILES 0x0233
#endif
#ifndef WM_ENABLE
#define WM_ENABLE 0x000A
#endif
#ifndef WM_ENDSESSION
#define WM_ENDSESSION 0x0016
#endif
#ifndef WM_ENTERIDLE
#define WM_ENTERIDLE 0x0121
#endif
#ifndef WM_ENTERMENULOOP
#define WM_ENTERMENULOOP 0x0211
#endif
#ifndef WM_ENTERSIZEMOVE
#define WM_ENTERSIZEMOVE 0x0231
#endif
#ifndef WM_ERASEBKGND
#define WM_ERASEBKGND 0x0014
#endif
#ifndef WM_EXITMENULOOP
#define WM_EXITMENULOOP 0x0212
#endif
#ifndef WM_EXITSIZEMOVE
#define WM_EXITSIZEMOVE 0x0232
#endif
#ifndef WM_FONTCHANGE
#define WM_FONTCHANGE 0x001D
#endif
#ifndef WM_GETDLGCODE
#define WM_GETDLGCODE 0x0087
#endif
#ifndef WM_GETFONT
#define WM_GETFONT 0x0031
#endif
#ifndef WM_GETHOTKEY
#define WM_GETHOTKEY 0x0033
#endif
#ifndef WM_GETICON
#define WM_GETICON 0x007F
#endif
#ifndef WM_GETMINMAXINFO
#define WM_GETMINMAXINFO 0x0024
#endif
#ifndef WM_GETTEXT
#define WM_GETTEXT 0x000D
#endif
#ifndef WM_GETTEXTLENGTH
#define WM_GETTEXTLENGTH 0x000E
#endif
#ifndef WM_HELP
#define WM_HELP 0x0053
#endif
#ifndef WM_HOTKEY
#define WM_HOTKEY 0x0312
#endif
#ifndef WM_HSCROLL
#define WM_HSCROLL 0x0114
#endif
#ifndef WM_HSCROLLCLIPBOARD
#define WM_HSCROLLCLIPBOARD 0x030E
#endif
#ifndef WM_ICONERASEBKGND
#define WM_ICONERASEBKGND 0x0027
#endif
#ifndef WM_IME_CHAR
#define WM_IME_CHAR 0x0286
#endif
#ifndef WM_IME_COMPOSITION
#define WM_IME_COMPOSITION 0x010F
#endif
#ifndef WM_IME_COMPOSITIONFULL
#define WM_IME_COMPOSITIONFULL 0x0284
#endif
#ifndef WM_IME_CONTROL
#define WM_IME_CONTROL 0x0283
#endif
#ifndef WM_IME_ENDCOMPOSITION
#define WM_IME_ENDCOMPOSITION 0x010E
#endif
#ifndef WM_IME_KEYDOWN
#define WM_IME_KEYDOWN 0x0290
#endif
#ifndef WM_IME_KEYUP
#define WM_IME_KEYUP 0x0291
#endif
#ifndef WM_IME_NOTIFY
#define WM_IME_NOTIFY 0x0282
#endif
#ifndef WM_IME_SELECT
#define WM_IME_SELECT 0x0285
#endif
#ifndef WM_IME_SETCONTEXT
#define WM_IME_SETCONTEXT 0x0281
#endif
#ifndef WM_IME_STARTCOMPOSITION
#define WM_IME_STARTCOMPOSITION 0x010D
#endif
#ifndef WM_INITDIALOG
#define WM_INITDIALOG 0x0110
#endif
#ifndef WM_INITMENU
#define WM_INITMENU 0x0116
#endif
#ifndef WM_INITMENUPOPUP
#define WM_INITMENUPOPUP 0x0117
#endif
#ifndef WM_INPUTLANGCHANGE
#define WM_INPUTLANGCHANGE 0x0051
#endif
#ifndef WM_INPUTLANGCHANGEREQUEST
#define WM_INPUTLANGCHANGEREQUEST 0x0050
#endif
#ifndef WM_KEYDOWN
#define WM_KEYDOWN 0x0100
#endif
#ifndef WM_KEYUP
#define WM_KEYUP 0x0101
#endif
#ifndef WM_KILLFOCUS
#define WM_KILLFOCUS 0x0008
#endif
#ifndef WM_LBUTTONDBLCLK
#define WM_LBUTTONDBLCLK 0x0203
#endif
#ifndef WM_LBUTTONDOWN
#define WM_LBUTTONDOWN 0x0201
#endif
#ifndef WM_LBUTTONUP
#define WM_LBUTTONUP 0x0202
#endif
#ifndef WM_MBUTTONDBLCLK
#define WM_MBUTTONDBLCLK 0x0209
#endif
#ifndef WM_MBUTTONDOWN
#define WM_MBUTTONDOWN 0x0207
#endif
#ifndef WM_MBUTTONUP
#define WM_MBUTTONUP 0x0208
#endif
#ifndef WM_MDIACTIVATE
#define WM_MDIACTIVATE 0x0222
#endif
#ifndef WM_MDICASCADE
#define WM_MDICASCADE 0x0227
#endif
#ifndef WM_MDICREATE
#define WM_MDICREATE 0x0220
#endif
#ifndef WM_MDIDESTROY
#define WM_MDIDESTROY 0x0221
#endif
#ifndef WM_MDIGETACTIVE
#define WM_MDIGETACTIVE 0x0229
#endif
#ifndef WM_MDIICONARRANGE
#define WM_MDIICONARRANGE 0x0228
#endif
#ifndef WM_MDIMAXIMIZE
#define WM_MDIMAXIMIZE 0x0225
#endif
#ifndef WM_MDINEXT
#define WM_MDINEXT 0x0224
#endif
#ifndef WM_MDIREFRESHMENU
#define WM_MDIREFRESHMENU 0x0234
#endif
#ifndef WM_MDIRESTORE
#define WM_MDIRESTORE 0x0223
#endif
#ifndef WM_MDISETMENU
#define WM_MDISETMENU 0x0230
#endif
#ifndef WM_MDITILE
#define WM_MDITILE 0x0226
#endif
#ifndef WM_MEASUREITEM
#define WM_MEASUREITEM 0x002C
#endif
#ifndef WM_MENUCHAR
#define WM_MENUCHAR 0x0120
#endif
#ifndef WM_MENUSELECT
#define WM_MENUSELECT 0x011F
#endif
#ifndef WM_MOUSEACTIVATE
#define WM_MOUSEACTIVATE 0x0021
#endif
#ifndef WM_MOUSEHOVER
#define WM_MOUSEHOVER 0x02A1
#endif
#ifndef WM_MOUSELEAVE
#define WM_MOUSELEAVE 0x02A3
#endif
#ifndef WM_MOUSEMOVE
#define WM_MOUSEMOVE 0x0200
#endif
#ifndef WM_MOUSEWHEEL
#define WM_MOUSEWHEEL 0x020A
#endif
#ifndef WM_MOVE
#define WM_MOVE 0x0003
#endif
#ifndef WM_MOVING
#define WM_MOVING 0x0216
#endif
#ifndef WM_NCACTIVATE
#define WM_NCACTIVATE 0x0086
#endif
#ifndef WM_NCCALCSIZE
#define WM_NCCALCSIZE 0x0083
#endif
#ifndef WM_NCCREATE
#define WM_NCCREATE 0x0081
#endif
#ifndef WM_NCDESTROY
#define WM_NCDESTROY 0x0082
#endif
#ifndef WM_NCHITTEST
#define WM_NCHITTEST 0x0084
#endif
#ifndef WM_NCLBUTTONDBLCLK
#define WM_NCLBUTTONDBLCLK 0x00A3
#endif
#ifndef WM_NCLBUTTONDOWN
#define WM_NCLBUTTONDOWN 0x00A1
#endif
#ifndef WM_NCLBUTTONUP
#define WM_NCLBUTTONUP 0x00A2
#endif
#ifndef WM_NCMBUTTONDBLCLK
#define WM_NCMBUTTONDBLCLK 0x00A9
#endif
#ifndef WM_NCMBUTTONDOWN
#define WM_NCMBUTTONDOWN 0x00A7
#endif
#ifndef WM_NCMBUTTONUP
#define WM_NCMBUTTONUP 0x00A8
#endif
#ifndef WM_NCMOUSEMOVE
#define WM_NCMOUSEMOVE 0x00A0
#endif
#ifndef WM_NCPAINT
#define WM_NCPAINT 0x0085
#endif
#ifndef WM_NCRBUTTONDBLCLK
#define WM_NCRBUTTONDBLCLK 0x00A6
#endif
#ifndef WM_NCRBUTTONDOWN
#define WM_NCRBUTTONDOWN 0x00A4
#endif
#ifndef WM_NCRBUTTONUP
#define WM_NCRBUTTONUP 0x00A5
#endif
#ifndef WM_NEXTDLGCTL
#define WM_NEXTDLGCTL 0x0028
#endif
#ifndef WM_NEXTMENU
#define WM_NEXTMENU 0x0213
#endif
#ifndef WM_NOTIFY
#define WM_NOTIFY 0x004E
#endif
#ifndef WM_NOTIFYFORMAT
#define WM_NOTIFYFORMAT 0x0055
#endif
#ifndef WM_NULL
#define WM_NULL 0x0000
#endif
#ifndef WM_PAINT
#define WM_PAINT 0x000F
#endif
#ifndef WM_PAINTCLIPBOARD
#define WM_PAINTCLIPBOARD 0x0309
#endif
#ifndef WM_PAINTICON
#define WM_PAINTICON 0x0026
#endif
#ifndef WM_PALETTECHANGED
#define WM_PALETTECHANGED 0x0311
#endif
#ifndef WM_PALETTEISCHANGING
#define WM_PALETTEISCHANGING 0x0310
#endif
#ifndef WM_PARENTNOTIFY
#define WM_PARENTNOTIFY 0x0210
#endif
#ifndef WM_PASTE
#define WM_PASTE 0x0302
#endif
#ifndef WM_POWER
#define WM_POWER 0x0048
#endif
#ifndef WM_POWERBROADCAST
#define WM_POWERBROADCAST 0x0218
#endif
#ifndef WM_PRINT
#define WM_PRINT 0x0317
#endif
#ifndef WM_PRINTCLIENT
#define WM_PRINTCLIENT 0x0318
#endif
#ifndef WM_QUERYDRAGICON
#define WM_QUERYDRAGICON 0x0037
#endif
#ifndef WM_QUERYENDSESSION
#define WM_QUERYENDSESSION 0x0011
#endif
#ifndef WM_QUERYNEWPALETTE
#define WM_QUERYNEWPALETTE 0x030F
#endif
#ifndef WM_QUERYOPEN
#define WM_QUERYOPEN 0x0013
#endif
#ifndef WM_QUEUESYNC
#define WM_QUEUESYNC 0x0023
#endif
#ifndef WM_QUIT
#define WM_QUIT 0x0012
#endif
#ifndef WM_RBUTTONDBLCLK
#define WM_RBUTTONDBLCLK 0x0206
#endif
#ifndef WM_RBUTTONDOWN
#define WM_RBUTTONDOWN 0x0204
#endif
#ifndef WM_RBUTTONUP
#define WM_RBUTTONUP 0x0205
#endif
#ifndef WM_RENDERALLFORMATS
#define WM_RENDERALLFORMATS 0x0306
#endif
#ifndef WM_RENDERFORMAT
#define WM_RENDERFORMAT 0x0305
#endif
#ifndef WM_SETCURSOR
#define WM_SETCURSOR 0x0020
#endif
#ifndef WM_SETFOCUS
#define WM_SETFOCUS 0x0007
#endif
#ifndef WM_SETFONT
#define WM_SETFONT 0x0030
#endif
#ifndef WM_SETHOTKEY
#define WM_SETHOTKEY 0x0032
#endif
#ifndef WM_SETICON
#define WM_SETICON 0x0080
#endif
#ifndef WM_SETREDRAW
#define WM_SETREDRAW 0x000B
#endif
#ifndef WM_SETTEXT
#define WM_SETTEXT 0x000C
#endif
#ifndef WM_SHOWWINDOW
#define WM_SHOWWINDOW 0x0018
#endif
#ifndef WM_SIZE
#define WM_SIZE 0x0005
#endif
#ifndef WM_SIZECLIPBOARD
#define WM_SIZECLIPBOARD 0x030B
#endif
#ifndef WM_SIZING
#define WM_SIZING 0x0214
#endif
#ifndef WM_SPOOLERSTATUS
#define WM_SPOOLERSTATUS 0x002A
#endif
#ifndef WM_STYLECHANGED
#define WM_STYLECHANGED 0x007D
#endif
#ifndef WM_STYLECHANGING
#define WM_STYLECHANGING 0x007C
#endif
#ifndef WM_SYSCHAR
#define WM_SYSCHAR 0x0106
#endif
#ifndef WM_SYSCOLORCHANGE
#define WM_SYSCOLORCHANGE 0x0015
#endif
#ifndef WM_SYSCOMMAND
#define WM_SYSCOMMAND 0x0112
#endif
#ifndef WM_SYSDEADCHAR
#define WM_SYSDEADCHAR 0x0107
#endif
#ifndef WM_SYSKEYDOWN
#define WM_SYSKEYDOWN 0x0104
#endif
#ifndef WM_SYSKEYUP
#define WM_SYSKEYUP 0x0105
#endif
#ifndef WM_TCARD
#define WM_TCARD 0x0052
#endif
#ifndef WM_TIMECHANGE
#define WM_TIMECHANGE 0x001E
#endif
#ifndef WM_TIMER
#define WM_TIMER 0x0113
#endif
#ifndef WM_UNDO
#define WM_UNDO 0x0304
#endif
#ifndef WM_USER
#define WM_USER 0x0400
#endif
#ifndef WM_USERCHANGED
#define WM_USERCHANGED 0x0054
#endif
#ifndef WM_VKEYTOITEM
#define WM_VKEYTOITEM 0x002E
#endif
#ifndef WM_VSCROLL
#define WM_VSCROLL 0x0115
#endif
#ifndef WM_VSCROLLCLIPBOARD
#define WM_VSCROLLCLIPBOARD 0x030A
#endif
#ifndef WM_WINDOWPOSCHANGED
#define WM_WINDOWPOSCHANGED 0x0047
#endif
#ifndef WM_WINDOWPOSCHANGING
#define WM_WINDOWPOSCHANGING 0x0046
#endif
#ifndef WM_WININICHANGE
#define WM_WININICHANGE 0x001A
#endif
#ifndef WS_BORDER
#define WS_BORDER 0x00800000
#endif
#ifndef WS_CAPTION
#define WS_CAPTION 0x00C00000
#endif
#ifndef WS_CHILD
#define WS_CHILD 0x40000000
#endif
#ifndef WS_CLIPCHILDREN
#define WS_CLIPCHILDREN 0x02000000
#endif
#ifndef WS_DISABLED
#define WS_DISABLED 0x08000000
#endif
#ifndef WS_DLGFRAME
#define WS_DLGFRAME 0x00400000
#endif
#ifndef WS_EX_APPWINDOW
#define WS_EX_APPWINDOW 0x00040000
#endif
#ifndef WS_EX_CLIENTEDGE
#define WS_EX_CLIENTEDGE 0x00000200
#endif
#ifndef WS_EX_CONTROLPARENT
#define WS_EX_CONTROLPARENT 0x00010000
#endif
#ifndef WS_EX_DLGMODALFRAME
#define WS_EX_DLGMODALFRAME 0x00000001
#endif
#ifndef WS_EX_LAYOUTRTL
#define WS_EX_LAYOUTRTL 0x00400000
#endif
#ifndef WS_EX_RTLREADING
#define WS_EX_RTLREADING 0x00002000
#endif
#ifndef WS_EX_TOOLWINDOW
#define WS_EX_TOOLWINDOW 0x00000080
#endif
#ifndef WS_EX_WINDOWEDGE
#define WS_EX_WINDOWEDGE 0x00000100
#endif
#ifndef WS_GROUP
#define WS_GROUP 0x00020000
#endif
#ifndef WS_HSCROLL
#define WS_HSCROLL 0x00100000
#endif
#ifndef WS_MAXIMIZEBOX
#define WS_MAXIMIZEBOX 0x00010000
#endif
#ifndef WS_MINIMIZEBOX
#define WS_MINIMIZEBOX 0x00020000
#endif
#ifndef WS_OVERLAPPED
#define WS_OVERLAPPED 0x00000000
#endif
#ifndef WS_OVERLAPPEDWINDOW
#define WS_OVERLAPPEDWINDOW (WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_THICKFRAME | WS_MINIMIZEBOX | WS_MAXIMIZEBOX)
#endif
#ifndef WS_POPUP
#define WS_POPUP 0x80000000
#endif
#ifndef WS_SYSMENU
#define WS_SYSMENU 0x00080000
#endif
#ifndef WS_TABSTOP
#define WS_TABSTOP 0x00010000
#endif
#ifndef WS_THICKFRAME
#define WS_THICKFRAME 0x00040000
#endif
#ifndef WS_VISIBLE
#define WS_VISIBLE 0x10000000
#endif
#ifndef WS_VSCROLL
#define WS_VSCROLL 0x00200000
#endif
#ifndef environ
#define environ _environ
#endif
#ifndef errno
#define errno (*_errno())
#endif

#endif
