
#include "Main.h"

/***************************************************************************\
*																			*
*							Provádìní programu								*
*																			*
\***************************************************************************/

#pragma optimize("t", on)			// optimalizace na maximální rychlost

// buffer provádìného programu
int			ProgStart = 0;		// index volání hlavní funkce
EXECITEM*	ProgBuf = NULL;		// buffer programu
int			ProgNum = 0;		// poèet položek programu
int			ProgMax = 0;		// velikost bufferu programu
EXECITEM*	ExecItem = NULL;	// ukazatel provádìného programu
int			Hloubka = MAXHLOUBKA;	// hloubka vnoøení do funkcí

// buffer obrázkù
BYTE*	BackBuf = NULL;			// buffer obrázku pozadí
BYTE*	PicBuf = NULL;			// buffer obrázku sestavy (s ikonami)
BYTE*	TextBuf = NULL;			// buffer pro výstup textu

// aktualizace pøekreslení ikon
bool*	AktBuf;					// buffer požadavkù k pøekreslení ikon

int		AktLeft;				// levý okraj k pøekreslení - vèetnì (v bodech)
int		AktTop;					// horní okraj k pøekreslení - vèetnì (v bodech)
int		AktRight;				// pravý okraj k pøekreslení - bez (v bodech)
int		AktBottom;				// dolní okraj k pøekreslení - bez (v bodech)

bool	IsOverlay = false;		// zobrazeno pøekryvné okno Windows (otevøení souborù atd.)

// aktivní zobrazená plocha
int		WidthN = 0;				// šíøka plochy v ikonách
int		HeightN = 0;			// výška plochy v ikonách
int		Width = 0;				// šíøka plochy v bodech
int		Height = 0;				// výška plochy v bodech
int		WidthByte = 0;			// délka linky v bajtech
int		RowByte = 0;			// délka øádku ikon v bajtech

// výstupní buffer
bool	DispBufUse = false;		// používá se výstupní buffer (je jiné mìøítko než 1:1)
bool	DispBufUse2 = false;	// používá se výstupní buffer v TRUE COLOR (je mìøítko 2:1)
BYTE*	DispBuf = NULL;			// výstupní buffer
int		DispBufSize = 0;		// aktuální velikost výstupního bufferu
int*	DispMapX = NULL;		// buffer mapování z bodu obrázku na výstupní bod
int*	DispMapY = NULL;		// buffer mapování z linky obrázku na výstupní linku
int*	DispRemapX = NULL;		// buffer zpìtného mapování výstupního bodu na offset v lince obrázku
int*	DispRemapY = NULL;		// buffer zpìtného mapování výstupní linky na offset v obrázku

int		DispLeft = 0;			// levý okraj k zobrazení v oknì
int		DispTop = 0;			// horní okraj k zobrazení v oknì
int		DispWidth = 1;			// zobrazená šiøka v bodech
int		DispWidthByte = 0;		// šíøka linky výstupního bufferu v bajtech
int		DispHeight = 1;			// zobrazená výška v bodech

double	Meritko = 1;			// aktuální mìøítko zobrazení
double	Meritko0 = 1;			// uschované mìøítko zobrazení pro normální okno

// zobrazení textu
int		GraphAreaWidth = 0;		// šíøka pole k zobrazení textu centrovanì (v bodech)

// stavový øádek
bool	CaptionAkt = false;		// požadavek k pøekreslení nadpisu okna
CString	CaptionText;			// nový text titulku k nastavení
bool	StatusAkt = false;		// požadavek k pøekreslení stavového øádku
CString	StatusText;				// nový stavový text k nastavení

// buffer sprajtù
CBufInt	SpriteVisible;			// buffer indexù viditelných sprajtù
CBufInt	SpriteMoving;			// buffer indexù pohybujících se sprajtù
CBufInt	SpriteKlid;				// buffer sprajtù animovaných v klidu
CBufInt	SpriteDispReq;			// buffer sprajtù vyžadujících pøekreslení
CBufInt	SpriteDispLevel;		// hladiny sprajtù vyžadujících pøekreslení
CBufReal SpriteDispY;			// souøadnice sprajtù Y 

int		SpriteWinX1 = 0;		// levý okraj okna sprajtù
int		SpriteWinY1 = 0;		// dolní okraj okna sprajtù
int		SpriteWinX2 = 1000000*ICONWIDTH;	// pravý okraj okna sprajtù
int		SpriteWinY2 = 1000000*ICONHEIGHT;	// horní okraj okna sprajtù

int		WhileOut = WHILEOUT;	// èítaè time-out cyklu
int		ReDispOut = REDISPOUT;	// èítaè time-out pøekreslení displeje

// obsluha èasovaèe
UINT	TimerID = 0;			// ID èasovaèe

bool	Pause = false;			// pøíznak zapaouzování programu
volatile int Break;				// pøíznaky pøerušení (0 = není pøerušení)

double		MouseX = 0;			// souøadnice myši X (v ikonových souøadnicích)
double		MouseY = 0;			// souøadnice myši Y (v ikonových souøadnicích)

// obsluha CD
UINT	CDDevice = 0;			// ID zaøízení MCI pro pøehrávání CD (0=není otevøeno)
int		CDError = -1;			// èítaè pro nový pokus pøi chybì (musí být < 0)
int		CDValidTime = 0;		// èítaè platnosti údajù o CD (musí být > 0)
bool	CDDiskValid = false;	// údaje o disku jsou platné, pøíznak vložení disku
int		CDStart = 2000;			// startovací pozice CD v ms
int		CDLength = CDDEFLENGTH;	// délka CD v ms
int		CDTracks = 1;			// poèet stop CD
int		CDPos = 0;				// pøehrávaná pozice CD v ms
int		CDTrack = 1;			// pøehrávaná stopa
int		CDTrackLength = CDDEFLENGTH;// délka pøehrávané stopy v ms
int		CDTrackPos = 0;			// pozice v pøehrávané stopì v ms
bool	CDPlaing = false;		// pøíznak pøehrávání CD
bool	CDPausing = false;		// pøíznak pauzy CD

// obsluha klávesnice
int		KeyBufWrite = 0;		// ukládací index do bufferu klávesnice
int		KeyBufRead = 0;			// ètecí index z bufferu klávesnice
int		KeyBuf[KEYBUFSIZE];		// buffer klávesnice

int		CharBufWrite = 0;		// ukládací index do bufferu znakù
int		CharBufRead = 0;		// ètecí index z bufferu znakù
int		CharBuf[KEYBUFSIZE];	// buffer znakù

bool	CtrlAgain = false;		// pøíznak opakovaného stisku Ctrl

int		KeyMapNum = 0;			// poèet stisknutých kláves
bool	KeyMap[KEYMAPSIZE];		// mapa stisknutých kláves

bool	NumLock = false;		// stav Num Lock
bool	CapsLock = false;		// stav Caps Lock
bool	ScrollLock = false;		// stav Scroll Lock
bool	InsertLock = false;		// stav Insert

bool	AktNumLock = false;		// požadavek nastavení Num Lock
bool	AktCapsLock = false;	// požadavek nastavení Caps Lock
bool	AktScrollLock = false;	// požadavek nastavení Scroll Lock
bool	AktInsertLock = false;	// požadavek nastavení Insert

// obsluha souborù
bool	FileError = false;		// pøíznak chyby souborù
int		FileCloseTime = 0;		// èítaè èasu pro uzavøení souborù
int		FileTextNLen = 10;		// délka textu s pevnou délkou
bool	FileTextUnicode = false; // text je v kódu UNICODE

CString	FileRead;				// jméno souboru pro ètení
void*	FileReadHandle = NULL;	// handle souboru pro ètení (NULL=není)
int		FileReadOff = 0;		// offset v souboru pro ètení
BYTE*	FileReadBuf = NULL;		// buffer pro ètení
int		FileReadBufOff = 0;		// offset bufferu pro ètení
int		FileReadBufN = 0;		// poèet bajtù v bufferu pro ètení

CString	FileWrite;				// jméno souboru pro zápis
void*	FileWriteHandle = NULL;	// handle souboru pro zápis (NULL=není)
int		FileWriteOff = 0;		// offset v souboru pro zápis
BYTE*	FileWriteBuf = NULL;	// buffer pro zápis
int		FileWriteBufOff = 0;	// offset bufferu pro zápis
int		FileWriteBufN = 0;		// poèet bajtù v bufferu pro zápis

CString	AliasName;				// jméno souboru ALIASES
CString	AliasKey;				// klíè ALIASES
CString	AliasGroup;				// skupina ALIASES

__int64	DiskSize = 0;			// velikost disku (z funkce GetDiskSpace)
__int64	DiskFree = 0;			// volné místo disku (z funkce GetDiskSpace)
__int64	DiskFreeUser = 0;		// volné místo uživatele (z funkce GetDiskSpace)

// konzola
bool	ConsoleOn = false;		// pøíznak režimu konzoly
bool	NewConsole = false;		// byla vytvoøena nová konzola

// joystick
int		JoystickNext[MAXJOYSTICK];	// èítaè do dalšího testu (musí být < 0)
bool	JoystickValid[MAXJOYSTICK];	// pøíznak platnosti údajù joysticku
int		JoystickOldX[MAXJOYSTICK];	// stará souøadnice X
int		JoystickOldY[MAXJOYSTICK];	// stará souøadnice Y
int		JoystickOldZ[MAXJOYSTICK];	// stará souøadnice Z
double	JoystickX[MAXJOYSTICK];		// souøadnice X
double	JoystickY[MAXJOYSTICK];		// souøadnice Y
double	JoystickZ[MAXJOYSTICK];		// souøadnice Z
bool	Joystick1[MAXJOYSTICK];		// tlaèítko 1
bool	Joystick2[MAXJOYSTICK];		// tlaèítko 2
bool	Joystick3[MAXJOYSTICK];		// tlaèítko 3
bool	Joystick4[MAXJOYSTICK];		// tlaèítko 4

// prvky oken
CString ButtonClassName(_T("Button"));
CString EditClassName(_T("Edit"));
CString RichEditClassName(_T("RichEdit"));
CString ListBoxClassName(_T("Listbox"));
CString ComboBoxClassName(_T("Combobox"));
CString StaticClassName(_T("Static"));
CString TabsClassName(_T("SysTabControl32"));

bool	DialogGraph = false;		// je grafické pozadí hlavního dialogového okna

bool	DialogMode = false;			// dialogový mód hlavního okna
int		DialogParent = 0;			// aktivní rodièovské okno
int		WindowID = -1;				// aktivní prvek (-1 = neplatný)
int		WindowFocus = 0;			// prvek s fokusem (-1 = není nebo neznámý)
int		ButtonEsc = -1;				// tlaèítko pro Esc

int		StdColorBtnText;			// systémová barva textu tlaèítek
int		StdColorBtnFace;			// systémová barva podkladu tlaèítek
void*	StdBrushBtn;				// štìtec pozadí tlaèítek

int		StdColorWindowText;			// systémová barva textu editoru
int		StdColorWindow;				// systémová barva podkladu editoru
void*	StdBrushWindow;				// štìtec pozadí editoru

int		StdColorHighlightText;		// systémová barva textu kurzoru
int		StdColorHighlight;			// systémová barva pozadí kurzoru
void*	StdBrushHighlight;			// štìtec pozadí kurzoru

// správce fontù
int			FontNext = FONTTABSTD;	// index pøíštího volného fontu k uložení
FONTITEM*	FontTab = NULL;			// tabulka fontù
void*		FontDefault = NULL;		// implicitní systémový font (pøi chybì fontù)
CString		UserFont(_T("Impact"));	// uživatelský font
CString		FontList;				// seznam systémových fontù

// DirectPlay
// (DirectPlay, WSA/UDP, serial ports and the mixer are not in the port)

// obsluha DDE
CString		DDEDefApp;				// implicitní jméno aplikace pro DDE

DDEAPPITEM*	DDEAppList = NULL;		// seznam aplikací
int			DDEAppNum = 0;			// poèet aplikací
int			DDEAppMax = 0;			// velikost bufferu aplikací
bool		DDEAppLoad = false;		// naèítá se seznam aplikací

int			DDEAppAkt = -1;			// aktivní aplikace (-1=všechny)
CString		DDEAppAktName;			// jméno aktivní aplikace

DDESERVITEM* DDEServList = NULL;	// seznam severù
int			DDEServNum = 0;			// poèet serverù
int			DDEServMax = 0;			// velikost bufferu serverù
int			DDEServAkt = -1;		// aktivní server (-1=všechny)

DDETOPITEM*	DDETopList = NULL;		// seznam témat
int			DDETopNum = 0;			// poèet témat
int			DDETopMax = 0;			// velikost bufferu témat
int			DDETopAkt = -1;			// aktivní téma (-1=všechny)

DDEDATAITEM* DDEDataList = NULL;	// seznam datových položek
int			DDEDataNum = 0;			// poèet datových položek
int			DDEDataMax = 0;			// velikost bufferu datových položek
int			DDEDataAkt = -1;		// aktivní položka (-1=všechny)

// obsluha DLL
void*		DLLMemoryRead = NULL;	// ukazatel ètení z pamìti
void*		DLLMemoryWrite = NULL;	// ukazatel zápisu do pamìti
int			DLLMemoryTextNLen = 0;	// délka textu s pevnou délkou

// konfigurace
CString		INIFile;				// jméno konfiguraèního souboru
CString		INISection(_T("Main"));	// jméno konfiguraèní sekce
CString		INIKey(_T("Config"));	// jméno konfiguraèního parametru
int			REGKey = 1;				// skupina registrù (1=CURRENT_USER, 2=LOCAL_MACHINE)
CString		REGSubkey(_T("Software\\")); // jméno klíèe
CString		REGValue(_T("Config"));	// jméno položky


/***************************************************************************\
*																			*
*								obsluha DDE									*
*																			*
\***************************************************************************/

/////////////////////////////////////////////////////////////////////////////
// zrušení seznamu serverù

void DDEAppListTerm()
{
	int i;

// zrušení seznamu položek
	for (i = DDEDataNum-1; i >= 0; i--)
	{
		DDEDataList[i].DataName.Term();
		DDEDataList[i].DataText.Term();
		DDEDataList[i].DataIcon.Term();
		DDEDataList[i].DataPicture.Term();
		DDEDataList[i].DataSound.Term();
		DDEDataList[i].DataMusic.Term();
		DDEDataList[i].DataSprite.Term();
	}

	MemFree(DDEDataList);
	DDEDataList = NULL;
	DDEDataNum = 0;
	DDEDataMax = 0;

// zrušení seznamu témat
	for (i = DDETopNum-1; i >= 0; i--)
	{
		DDETopList[i].TopicName.Term();
	}

	MemFree(DDETopList);
	DDETopList = NULL;
	DDETopNum = 0;
	DDETopMax = 0;

// zrušení seznamu serverù
	for (i = DDEServNum-1; i >= 0; i--)
	{
		DDEServList[i].ServName.Term();
		DDEServList[i].Execute.Term();
	}
	
	MemFree(DDEServList);
	DDEServList = NULL;
	DDEServNum = 0;
	DDEServMax = 0;

// zrušení seznamu aplikací
	for (i = DDEAppNum-1; i >= 0; i--)
	{
		DDEAppList[i].AppName.Term();
	}

	MemFree(DDEAppList);
	DDEAppList = NULL;
	DDEAppNum = 0;
	DDEAppMax = 0;
}

/////////////////////////////////////////////////////////////////////////////
// naètení seznamu aplikací a témat


void DDEAppListLoad()
{ }

void DirectPlayUninit() { }
void COMUninit() { }
void WSADeinitialize() { }
void CloseUDP() { }
void MixCtrlTerm() { }



/***************************************************************************\
*																			*
*									Dialogy									*
*																			*
\***************************************************************************/

/////////////////////////////////////////////////////////////////////////////
// režim dialogu

void DialogOn(bool on)
{
	if (on == DialogMode) return;
	DialogMode = on;

	WidgetInvalidate(NULL);
}


/////////////////////////////////////////////////////////////////////////////
// vytvoøení nového okna

void WindowNew(int typ, int styl)
{
// vypnutí celoobrazovkového módu
	WindowID = Win.New();
	WINITEM* item = &Win[WindowID];
	item->Parent = DialogParent;
	item->Typ = typ;
	item->FontCol = StdColorBtnText;
	item->FontBack = StdColorBtnFace;
	item->FontBrush = StdBrushBtn;
	item->HasBorder = true;
	item->HasCaption = true;
	item->HasSize = false;
	item->MayClose = true;
	item->AlwaysTop = false;

	WINITEM* parent = &Win[DialogParent];
	item->Left = parent->Left;
	item->Top = parent->Top;
	item->Width = parent->Width;
	item->Height = parent->Height;

	parent->Disable = true;

	if (item->Width >= 2*ICONWIDTH)
	{
		item->Left += ICONWIDTH/2;
		item->Width -= ICONWIDTH;
	}

	if (item->Height >= 2*ICONHEIGHT)
	{
		item->Top += ICONHEIGHT/2;
		item->Height -= ICONHEIGHT;
	}

	item->Wnd = WidgetCreate(item, true);

	DialogParent = WindowID;
	WindowFocus = WindowID;

	ReqClose = false;

	InitClientRect(item);

	WidgetFocus(item);
	WidgetEnable(parent, false);
}


/////////////////////////////////////////////////////////////////////////////
// vytvoøení fontu (nutné uvolnìní pomocí FreeFont)

void* GetFont(bool bold, bool italic, bool underline, bool strikeout, bool serif, bool fixed, int height, double width, double angle)
{
// sada znakù
	DWORD charset = CharSet;
	if (charset == DefCharSet) charset = DEFAULT_CHARSET;

// korekce výšky
	if (height < 0) height = -height;

// nalezení existujícího fontu v tabulce
	int i;
	for (i = 0; i < FONTTABSIZE; i++)
	{
		FONTITEM* item = FontTab + i;
		if (item->Font == NULL) break;

		if ((item->Bold == bold) &&
			(item->Italic == italic) &&
			(item->Underline == underline) &&
			(item->Strikeout == strikeout) &&
			(item->Serif == serif) &&
			(item->Fixed == fixed) &&
			(item->Height == height) &&
			(item->Width == width) &&
			(item->Angle == angle) &&
			(item->CharSet == charset) &&
			(
				!fixed ||
				!serif ||
				(item->UserFont == UserFont)
			))
		{
			item->Used++;
			return item->Font;
		}
	}

// nalezení volné položky k uložení fontu
	FONTITEM* item;
	for (i = FONTTABSIZE-FONTTABSTD; i > 0; i--)
	{
		item = FontTab + FontNext;
		if (item->Used == 0) break;
		FontNext++;
		if (FontNext >= FONTTABSIZE) FontNext = FONTTABSTD;
	}
	
	item = FontTab + FontNext;

// uložení informací o fontu (font je urèen indexem v tabulce, vykreslení písma je v platformní vrstvì)
	item->Bold = bold;
	item->Italic = italic;
	item->Underline = underline;
	item->Strikeout = strikeout;
	item->Serif = serif;
	item->Fixed = fixed;
	item->Height = height;
	item->Width = width;
	item->Angle = angle;
	item->Font = (void*)(intptr_t)(FontNext + 1);
	item->CharSet = charset;
	item->UserFont = UserFont;
	item->Used = 1;

	void* font = item->Font;

// ukazatel pøíští položky
	FontNext++;
	if (FontNext >= FONTTABSIZE) FontNext = FONTTABSTD;

// návrat fontu
	return font;
}


/////////////////////////////////////////////////////////////////////////////
// uvolnìní fontu pøidìleného s GetFont

void FreeFont(void* font)
{
	if (font == NULL) return;

	for (int i = 0; i < FONTTABSIZE; i++)
	{
		FONTITEM* item = FontTab + i;
		if (item->Font == NULL) break;

		if ((item->Font == font) && (item->Used > 0))
		{
			item->Used--;
			return;
		}
	}
}


/////////////////////////////////////////////////////////////////////////////
// aktualizace fontu prvku

void WindowSetFont(WINITEM* item)
{
	if ((item->Typ != WINITEM_WINICON) && (item->Typ != WINITEM_WINPIC))
	{
		void* oldfont = item->Font;
		item->Font =  GetFont(item->Bold, item->Italic, item->Underline, item->Strikeout,
					item->Serif, item->Fixed, item->FontHeight, item->FontWidth, item->Angle);
		WidgetSetFont(item);
		FreeFont(oldfont);
	}
}


/////////////////////////////////////////////////////////////////////////////
// vytvoøení prvku okna

void WindowItemNew(int typ, CString& classname, int width, int height, int style, int exstyle)
{
// vytvoøení nového prvku
	WindowID = Win.New();
	WINITEM* item = &Win[WindowID];

// zapnutí dialogového módu hlavního okna
	if (DialogParent == 0) DialogOn(true);

// adresa rodièe
	WINITEM* parent = &Win[DialogParent];

// zaøazení do øetìzce prvkù
	item->Prev = parent->Prev;
	item->Next = DialogParent;
	parent->Prev = WindowID;
	Win[item->Prev].Next = WindowID;

// inicializace parametrù
	item->Parent = DialogParent;
	item->Typ = typ;
	item->Left = (parent->ClientWidth - width)/2;
	item->Top = (parent->ClientHeight - height)/2;
	item->Width = width;
	item->Height = height;
	item->TabStop = ((style & WS_TABSTOP) != 0);
	item->HasCaption = false;
	item->HasSize = false;
	item->MayClose = true;
	item->AlwaysTop = false;
	item->HasBorder = ((exstyle & WS_EX_CLIENTEDGE) != 0);

	switch (typ)
	{
	case WINITEM_TABLE:
		item->TabHead = ((style & LVS_NOCOLUMNHEADER) == 0);

	case WINITEM_EDIT:
	case WINITEM_MEMO:
	case WINITEM_LISTBOX:
	case WINITEM_LISTEDIT:
	case WINITEM_COMBOBOX:
	case WINITEM_COMBOEDIT:
	case WINITEM_RICHEDIT:
	case WINITEM_RICHMEMO:
		item->FontCol = StdColorWindowText;
		item->FontBack = StdColorWindow;
		item->FontBrush = StdBrushWindow;
		break;

	default:
		item->FontCol = StdColorBtnText;
		item->FontBack = StdColorBtnFace;
		item->FontBrush = StdBrushBtn;
	}

// vytvoøení prvku
	item->Wnd = WidgetCreate(item, false, style, exstyle);

// inicializace prvku
	if (item->Wnd != NULL)
	{
		WidgetInit(item);
	}

// nastavení fontu
	WindowSetFont(item);

// zjištìní klientské šíøky a výšky
	InitClientRect(item);

// zamìøení fokusu
	if (WindowFocus == DialogParent) FocusNext();
}


/////////////////////////////////////////////////////////////////////////////
// zrušení prvku

void WindowDel(int inx)
{
// nelze zrušit hlavní okno
	if (inx == 0) return;

// zrušení èísla aktuálního prvku
	if (WindowID == inx) WindowID = -1;

// okno musí být platné
	if (Win.IsNotValid(inx)) return;

// adresa prvku
	WINITEM* item = &Win[inx];

// rušení evidence prvku okna v rodièovském oknì
	if ((item->Typ != WINITEM_WINDOW) && (item->Typ != WINITEM_WINDOWRO))
	{
		WidgetDestroy(item);

		if (inx == WindowFocus)
		{
			FocusNext();
		}

		Win[item->Prev].Next = item->Next;
		Win[item->Next].Prev = item->Prev;

		if ((item->Parent == 0) &&
			(item->Next == item->Prev))
		{
			DialogOn(false);
		}
	}

// zrušení okna vèetnì jeho potomkù
	else
	{
		for (int i = Win.Max() - 1; i >= 0; i--)
		{
			if (Win.IsValid(i) && (Win[i].Parent == inx))
			{
				WindowDel(i);
			}
		}

		WidgetEnable(&Win[item->Parent], true);

		WidgetDestroy(item);
		DialogParent = item->Parent;
		WindowFocus = DialogParent;
		Win[DialogParent].Disable = false;
		WidgetFocus(&Win[DialogParent]);
		ReqClose = false;
	}

// zrušení položky okna
	Win.Del(inx);

// po zrušení všech prvkù návrat focusu na hlavní okno
	if (Win.Num() == 1)
	{
		WidgetFocus(&Win[0]);
	}
}


/////////////////////////////////////////////////////////////////////////////
// posun fokusu na další prvek

void FocusNext()
{
// výchozí prvek
	int foc = WindowFocus;
	if (Win.IsNotValid(foc)) foc = DialogParent;
	int foc0 = foc;

// nalezení dalšího prvku
	for (;;)
	{
		foc = Win[foc].Next;
		if (foc == foc0) break;
		if ((Win[foc].TabStop) && (Win[foc].Show) && (!Win[foc].Disable || 
			(Win[foc].Typ == WINITEM_EDIT) || 
			(Win[foc].Typ == WINITEM_MEMO) || 
			(Win[foc].Typ == WINITEM_RICHEDIT) ||
			(Win[foc].Typ == WINITEM_RICHMEMO))) break;
	}

// korekce pro pøepínaè
	if (Win[foc].Typ == WINITEM_BUTTONRADIO2)
	{
		foc0 = foc;

		do 
		{
			if (Win[foc0].Check && !Win[foc0].Disable) foc = foc0;
			foc0 = Win[foc0].Next;

		} while (Win[foc0].Typ == WINITEM_BUTTONRADIO);
	}

// nastavení fokusu na prvek
	WindowFocus = foc;
	WidgetFocus(&Win[foc]);
}


/////////////////////////////////////////////////////////////////////////////
// posun fokusu na pøedchozí prvek

void FocusPrev()
{
// výchozí prvek
	int foc = WindowFocus;
	if (Win.IsNotValid(foc)) foc = DialogParent;
	int foc0 = foc;

// posun na zaèátek pøepínaèù
	while (Win[foc].Typ == WINITEM_BUTTONRADIO)
	{
		foc = Win[foc].Prev;
	}

// nalezení pøedchozího prvku
	for (;;)
	{
		foc = Win[foc].Prev;
		if (foc == foc0) break;
		if ((Win[foc].TabStop) && (Win[foc].Show) && (!Win[foc].Disable ||
			(Win[foc].Typ == WINITEM_EDIT) || 
			(Win[foc].Typ == WINITEM_MEMO) || 
			(Win[foc].Typ == WINITEM_RICHEDIT) ||
			(Win[foc].Typ == WINITEM_RICHMEMO))) break;
	}

// korekce pro pøepínaè
	if (Win[foc].Typ == WINITEM_BUTTONRADIO2)
	{
		foc0 = foc;

		do
		{
			if (Win[foc0].Check && !Win[foc0].Disable) foc = foc0;
			foc0 = Win[foc0].Next;

		} while (Win[foc0].Typ == WINITEM_BUTTONRADIO);
	}

// nastavení fokusu na prvek
	WindowFocus = foc;
	WidgetFocus(&Win[foc]);
}


/////////////////////////////////////////////////////////////////////////////
// posun fokusu na další pøepínaè

void RadioNext()
{
	int foc = WindowFocus;
	if (Win.IsNotValid(foc)) return;
	int foc0 = foc;

	switch (Win[foc].Typ)
	{
	case WINITEM_BUTTONRADIO:
	case WINITEM_BUTTONRADIO2:
		do {
			foc = Win[foc].Next;

			if (Win[foc].Typ != WINITEM_BUTTONRADIO)
			{
				do {
					foc = Win[foc].Prev;
				} while (Win[foc].Typ == WINITEM_BUTTONRADIO);

				if (Win[foc].Typ != WINITEM_BUTTONRADIO2)
				{
					foc = Win[foc].Next;
				}
			}

		} while ((foc != foc0) && (Win[foc].Disable));

		RadioSet(foc);
		WindowFocus = foc;
		WidgetFocus(&Win[foc]);
		break;

	case WINITEM_BUTTON:
	case WINITEM_BUTTONICON:
	case WINITEM_BUTTONCHECK2:
	case WINITEM_DEFBUTTON:
		do {
			foc = Win[foc].Next;

			if ((Win[foc].Typ != WINITEM_BUTTON) &&
				(Win[foc].Typ != WINITEM_BUTTONICON) &&
				(Win[foc].Typ != WINITEM_BUTTONCHECK2) &&
				(Win[foc].Typ != WINITEM_DEFBUTTON))
			{
				do {
					foc = Win[foc].Prev;
				} while ((Win[foc].Typ == WINITEM_BUTTON) ||
						(Win[foc].Typ == WINITEM_BUTTONICON) ||
						(Win[foc].Typ == WINITEM_BUTTONCHECK2) ||
						(Win[foc].Typ == WINITEM_DEFBUTTON));

				foc = Win[foc].Next;
			}

		} while ((foc != foc0) && (Win[foc].Disable));

		WindowFocus = foc;
		WidgetFocus(&Win[foc]);
		break;
	}
}

/////////////////////////////////////////////////////////////////////////////
// posun fokusu na pøedchozí pøepínaè

void RadioPrev()
{
	int foc = WindowFocus;
	if (Win.IsNotValid(foc)) return;
	int foc0 = foc;

	switch (Win[foc].Typ)
	{
	case WINITEM_BUTTONRADIO2:
		do {
			foc = Win[foc].Next;
		} while (Win[foc].Typ == WINITEM_BUTTONRADIO);
		foc = Win[foc].Prev;

		if (!Win[foc].Disable)
		{
			RadioSet(foc);
			WindowFocus = foc;
			WidgetFocus(&Win[foc]);
			break;
		}

	case WINITEM_BUTTONRADIO:
		do {
			foc = Win[foc].Prev;

			if ((Win[foc].Typ != WINITEM_BUTTONRADIO) &&
				(Win[foc].Typ != WINITEM_BUTTONRADIO2))
			{
				do {
					foc = Win[foc].Next;
				} while (Win[foc].Typ == WINITEM_BUTTONRADIO);
				foc = Win[foc].Prev;
			}
		} while ((foc != foc0) && (Win[foc].Disable));

		RadioSet(foc);
		WindowFocus = foc;
		WidgetFocus(&Win[foc]);
		break;

	case WINITEM_BUTTON:
	case WINITEM_BUTTONICON:
	case WINITEM_BUTTONCHECK2:
	case WINITEM_DEFBUTTON:
		do {
			foc = Win[foc].Prev;

			if ((Win[foc].Typ != WINITEM_BUTTON) &&
				(Win[foc].Typ != WINITEM_BUTTONICON) &&
				(Win[foc].Typ != WINITEM_BUTTONCHECK2) &&
				(Win[foc].Typ != WINITEM_DEFBUTTON))
			{
				do {
					foc = Win[foc].Next;
				} while ((Win[foc].Typ == WINITEM_BUTTON) ||
						(Win[foc].Typ == WINITEM_BUTTONICON) ||
						(Win[foc].Typ == WINITEM_BUTTONCHECK2) ||
						(Win[foc].Typ == WINITEM_DEFBUTTON));
				foc = Win[foc].Prev;
			}
		} while ((foc != foc0) && (Win[foc].Disable));

		WindowFocus = foc;
		WidgetFocus(&Win[foc]);
		break;
	}
}

/////////////////////////////////////////////////////////////////////////////
// nastavení pøepínaèe

void RadioSet(int inx)
{
	if (Win.IsNotValid(inx)) return;
	WINITEM* item = &Win[inx];

	ProgramFill = true;

	if ((item->Typ == WINITEM_BUTTONRADIO) ||
		(item->Typ == WINITEM_BUTTONRADIO2))
	{
		item->Check = true;;
		item->Check3 = false;
		WidgetSetCheck(item, 1);

		while (item->Typ == WINITEM_BUTTONRADIO)
		{
			item = &Win[item->Prev];

			if ((item->Typ == WINITEM_BUTTONRADIO) ||
				(item->Typ == WINITEM_BUTTONRADIO2))
			{
				item->Check = false;;
				item->Check3 = false;
				WidgetSetCheck(item, 0);
			}
		}

		item = &Win[inx];
		for (;;)
		{
			item = &Win[item->Next];

			if (item->Typ == WINITEM_BUTTONRADIO)
			{
				item->Check = false;;
				item->Check3 = false;
				WidgetSetCheck(item, 0);
			}
			else
			{
				break;
			}
		}
	}

	ProgramFill = false;
}


/***************************************************************************\
*																			*
*									Joystick								*
*																			*
\***************************************************************************/

/////////////////////////////////////////////////////////////////////////////
// aktualizace údajù o joysticku

void AktJoystick(int inx)
{ }


/***************************************************************************\
*																			*
*									konzola									*
*																			*
\***************************************************************************/

/////////////////////////////////////////////////////////////////////////////
// zapnutí/vypnutí konzoly

void ConsoleOnSet(bool on)
{ ConsoleOn = on; }


/////////////////////////////////////////////////////////////////////////////
// výstup textu na konzolu

void ConsoleOut(const CString& text)
{ fputs(text, stdout); fflush(stdout); }


/////////////////////////////////////////////////////////////////////////////
// výstup chybového textu na konzolu

void ConsoleErr(const CString& text)
{ fputs(text, stderr); fflush(stderr); }


/////////////////////////////////////////////////////////////////////////////
// vstup textu z konzoly

void ConsoleIn(CString& text)
{
	char buf[1024];
	buf[0] = 0;
	if (fgets(buf, sizeof(buf), stdin) == NULL) buf[0] = 0;
	int n = (int)strlen(buf);
	while (n > 0 && (buf[n-1] == 10 || buf[n-1] == 13)) buf[--n] = 0;
	text = buf;
}


/***************************************************************************\
*																			*
*							obsluha CD diskù								*
*																			*
\***************************************************************************/

/////////////////////////////////////////////////////////////////////////////
// zahájení pøehrávání od zvolené stopy

void CDPlay(int stopa)
{ }


/////////////////////////////////////////////////////////////////////////////
// nastavení stopy

void CDSetTrack(int stopa)
{ }


/////////////////////////////////////////////////////////////////////////////
// zastavení pøehrávání CD

void CDStop()
{ }
 

/////////////////////////////////////////////////////////////////////////////
// vysunutí CD

void CDEject(bool eject)
{ }


/////////////////////////////////////////////////////////////////////////////
// pauza CD

void CDPause()
{ }


/////////////////////////////////////////////////////////////////////////////
// nastavení pozice CD v ms

void CDSetPos(int pozice)
{ }


/////////////////////////////////////////////////////////////////////////////
// nastavení pozice v aktivní stopì CD v ms

void CDSetTrackPos(int pozice)
{ }


/////////////////////////////////////////////////////////////////////////////
// uzavøení ovladaèe CD

void CDClose()
{ }

/////////////////////////////////////////////////////////////////////////////
// otevøení ovladaèe CD

bool CDOpen()
{ return false; }


/////////////////////////////////////////////////////////////////////////////
// aktualizace údajù o CD disku

bool CDAkt()
{ return false; }


/////////////////////////////////////////////////////////////////////////////
// obsluha CD na pozadí

void PlayCDBack()
{
	CDError--;
	CDValidTime--;

	if (CDValidTime == -CDCLOSETIME)
	{
		CDClose();
	}

	if ((CDDevice != 0) && CDPlaing && (CDValidTime > 1))
	{
		CDPos += 55;
		if (CDPos > CDLength) CDPos = CDLength;
		CDTrackPos += 55;
		if (CDTrackPos > CDTrackLength) CDTrackPos = CDTrackLength;
	}
}


/***************************************************************************\
*																			*
*							obsluha souborù									*
*																			*
\***************************************************************************/


/////////////////////////////////////////////////////////////////////////////
// zjištìní informací o velikosti a volném místu aktivního disku

void GetDiskSpace()
{
	{
		DWORD sectc;
		DWORD bytes;
		DWORD freec;
		DWORD sizec;

		if (!PlatDiskFree(&sectc, &bytes, &freec, &sizec))
		{
			sectc = 0;
			bytes = 0;
			freec = 0;
			sizec = 0;
		}

		DiskSize = (__int64)sectc * bytes * sizec;
		DiskFree = (__int64)sectc * bytes * freec;
		DiskFreeUser = DiskFree;
	}
}


/////////////////////////////////////////////////////////////////////////////
// otevøení souboru pro ètení

bool FileReadOpen()
{
	FileCloseTime = FILECLOSETIME;

	if (FileReadHandle != NULL) return true;

	if (FileRead.IsEmpty())
	{
		FileError = true;
		return false;
	}

	FileReadHandle = PlatFOpen(FileRead, "rb");

	if (FileReadHandle == NULL)
	{
		FileError = true;
		return false;
	}

	if (FileReadBuf == NULL)
	{
		FileReadBuf = (BYTE*)MemGet(FILEBUFFER);
	}

	return true;
}


/////////////////////////////////////////////////////////////////////////////
// otevøení souboru pro zápis

bool FileWriteOpen()
{
	if (FileWriteBufN == 0) FileWriteBufOff = FileWriteOff;

	FileCloseTime = FILECLOSETIME;

	if (FileWriteHandle != NULL) return true;

	if (FileWrite.IsEmpty())
	{
		FileError = true;
		return false;
	}

	FileWriteHandle = PlatFOpen(FileWrite, "r+b");				// existing file is not shortened
	if (FileWriteHandle == NULL) FileWriteHandle = PlatFOpen(FileWrite, "w+b");

	if (FileWriteHandle == NULL)
	{
		FileError = true;
		return false;
	}

	if (FileWriteBuf == NULL)
	{
		FileWriteBuf = (BYTE*)MemGet(FILEBUFFER);
	}

	return true;
}


/////////////////////////////////////////////////////////////////////////////
// vyprázdnìní zápisového bufferu

bool FileWriteFlush()
{
	bool result = true;

	if (FileWriteBufN != 0)
	{
		if (!FileWriteOpen() || 
			(fseek((FILE*)FileWriteHandle, FileWriteBufOff, SEEK_SET) != 0) ||
			((int)fwrite(FileWriteBuf, 1, FileWriteBufN, (FILE*)FileWriteHandle) != FileWriteBufN) ||
			(fflush((FILE*)FileWriteHandle) != 0))
		{
			result = false;
			FileError = true;
		}
		FileWriteBufN = 0;
	}

	FileWriteBufOff = FileWriteOff;
	return result;
}


/////////////////////////////////////////////////////////////////////////////
// zápis bajtu do výstupního souboru

void _fastcall FileWriteBlok(BYTE* buf, int size)
{
	for (; size > 0; size--)
	{
		FileWriteByte(*buf);
		buf++;
	}
}

void FileWriteDWord(DWORD data)
{
	FileWriteWord(LOWORD(data));
	FileWriteWord(HIWORD(data));
}

void FileWriteWord(WORD data)
{
	FileWriteByte((BYTE)data);
	FileWriteByte((BYTE)(data >> 8));
}

void FileWriteByte(BYTE data)
{
	if (!FileWriteOpen()) return;

	int off = FileWriteOff - FileWriteBufOff;

	if (((DWORD)off <= (DWORD)FileWriteBufN) && (off < FILEBUFFER))
	{
		FileWriteOff++;
		FileWriteBuf[off] = data;
		off++;
		if (off > FileWriteBufN) FileWriteBufN = off;
	}
	else
	{
		if (FileWriteFlush())
		{
			FileWriteOff++;
			FileWriteBuf[0] = data;
			FileWriteBufN = 1;
		}
	}
}


/////////////////////////////////////////////////////////////////////////////
// ètení bajtu ze vstupního souboru

WORD FileReadWord()
{
	BYTE data1 = FileReadByte();
	BYTE data2 = FileReadByte();

	return (WORD)(data1 + data2*256);
}


BYTE FileReadByte()
{
	if (!FileReadOpen()) return 0;

	int off = FileReadOff - FileReadBufOff;

	if ((DWORD)off < (DWORD)FileReadBufN)
	{
		FileReadOff++;
		return FileReadBuf[off];
	}

	FileReadBufN = 0;
	FileReadBufOff = FileReadOff - FILEBUFFER/4;
	if (FileReadBufOff < 0) FileReadBufOff = 0;

	DWORD read = 0;

	if (fseek((FILE*)FileReadHandle, FileReadBufOff, SEEK_SET) != 0)
	{
		FileError = true;
	}
	else
	{
		read = (DWORD)fread(FileReadBuf, 1, FILEBUFFER, (FILE*)FileReadHandle);
	}

	FileReadBufN = (int)read;

	off = FileReadOff - FileReadBufOff;
	FileReadOff++;

	if ((DWORD)off < (DWORD)FileReadBufN) return FileReadBuf[off];

	FileError = true;
	return 0;
}

/////////////////////////////////////////////////////////////////////////////
//naètení bloku ze souboru

void FileReadBlok(BYTE* buf, int size)
{
// otevøení souboru
	if (!FileReadOpen()) return;

// kontrola velikosti dat
	if (size <= 0)
	{
		FileReadOff += size;
		return;
	}

// naètení velkého bloku dat
	DWORD read = 0;
	if (size >= FILEBUFFER)
	{
		if ((fseek((FILE*)FileReadHandle, FileReadOff, SEEK_SET) != 0) ||
			((int)(read = (DWORD)fread(buf, 1, size, (FILE*)FileReadHandle)) != size))
		{
			FileError = true;
		}
		else
		{
			FileReadOff += size;
		}
		return;
	}

// pøenos bloku dat z bufferu
	for (int i = 4; i > 0; i--)
	{
		int off = FileReadOff - FileReadBufOff;
		if ((DWORD)off < (DWORD)FileReadBufN)
		{
			int num = FileReadBufN - off;
			if (num > size) num = size;
			MemCopy(buf, FileReadBuf + off, num);
			FileReadOff += num;
			size -= num;
			if (size == 0) return;
			buf += num;
		}
		
// naètení dalšího bloku dat do bufferu
		FileReadBufN = 0;
		FileReadBufOff = FileReadOff - FILEBUFFER/4;
		if (FileReadBufOff < 0) FileReadBufOff = 0;

		read = 0;
		if (fseek((FILE*)FileReadHandle, FileReadBufOff, SEEK_SET) != 0)
		{
			FileError = true;
		}
		else
		{
			read = (DWORD)fread(FileReadBuf, 1, FILEBUFFER, (FILE*)FileReadHandle);
		}

		FileReadBufN = (int)read;
		if (FileReadBufN == 0) return;
	}
}


/////////////////////////////////////////////////////////////////////////////
// uzavøení souborù

void FileClose()
{
	if (FileReadHandle != NULL)
	{
		if (fclose((FILE*)FileReadHandle) != 0) FileError = true;
		FileReadHandle = NULL;
		FileReadBufN = 0;
	}

	if (FileWriteHandle != NULL)
	{
		FileWriteFlush();
		if (fclose((FILE*)FileWriteHandle) != 0) FileError = true;
		FileWriteHandle = NULL;
	}
}

/////////////////////////////////////////////////////////////////////////////
// pøíprava jména ALIAS (musí být oøezané mezery ze zaèátku a konce!)

void _fastcall InitAlias(CString name)
{
// odstranìní "\" z konce
	if (name.LastChar() == _T('\\')) name.Delete(name.Length() - 1);

// nalezení konce cesty
	int pos = name.RevFind(_T('\\')) + 1;
	if (pos == 0) pos = name.RevFind(_T(':')) + 1;

// jméno klíèe a ALIASES
	AliasKey = name.Right(name.Length() - pos);
	AliasName = name.Left(pos) + _T("ALIASES.INI");

// korekce na plné jméno souboru
	TCHAR buf[1024];
	buf[0] = 0;
	int len = PlatFullPath(AliasName, buf, 1023);
	if ((len > 0) && (len < 1024))
	{
		AliasName.Term();
		AliasName.Init(buf, len);
	}
}

/////////////////////////////////////////////////////////////////////////////
// inicializace skupiny ALIASES

void _fastcall InitAliasGroup(int lan)
{
	CString temp;
	temp.Int(JazykInfo[lan].LangID);
	AliasGroup = _T("LANGID ");
	AliasGroup += temp;
}

/***************************************************************************\
*																			*
*							provádìní programu								*
*																			*
\***************************************************************************/

/////////////////////////////////////////////////////////////////////////////
// inicializace výstupního bufferu

void InitDispBuf()
{
// pøíznak, zda se používá výstupní buffer
	DispBufUse = ((DispWidth != Width) || (DispHeight != Height));
	DispBufUse2 = (((2*DispWidth) == Width) && ((2*DispHeight) == Height));

	if (DispBufUse)
	{

// pøíprava velikosti výstupního bufferu
		int oldsize = DispBufSize;				// pùvodní velikost bufferu
		DispBufSize = DispWidthByte * DispHeight;	// velikost bufferu v bajtech
		if (DispBufUse2) DispBufSize *= 4;		// korekce pro TRUE COLOR

// zvìtšení bufferu
		if (DispBufSize > oldsize)
		{
			MemFree(DispBuf);
			DispBuf = (BYTE*)MemGet(DispBufSize * sizeof(BYTE));
		}

// buffer mapování bodu obrázku na výstupní bod
		int i;
		MemFree(DispMapX);
		DispMapX = (int*)MemGet(Width * sizeof(int));

		for (i = 0; i < Width; i++)
		{
			int off = RoundM(i * Meritko);
			if (off >= DispWidth) off = DispWidth - 1;
			DispMapX[i] = off;
		}

// buffer mapování linky obrázku na výstupní linku
		MemFree(DispMapY);
		DispMapY = (int*)MemGet(Height * sizeof(int));

		for (i = 0; i < Height; i++)
		{
			int off = RoundM(i * Meritko);
			if (off >= DispHeight) off = DispHeight - 1;
			DispMapY[i] = off;
		}

// buffer zpìtného mapování výstupního bodu na offset v lince obrázku
		MemFree(DispRemapX);
		DispRemapX = (int*)MemGet(DispWidth * sizeof(int));

		for (i = 0; i < DispWidth; i++)
		{
			int off = RoundM(i / Meritko);
			if (off >= Width) off = Width - 1;
			DispRemapX[i] = off;
		}

// buffer zpìtného mapování výstupní linky na offset v obrázku
		MemFree(DispRemapY);
		DispRemapY = (int*)MemGet(DispHeight * sizeof(int));

		for (i = 0; i < DispHeight; i++)
		{
			int off = RoundM(i / Meritko);
			if (off >= Height) off = Height - 1;
			DispRemapY[i] = (Height - 1 - off) * WidthByte;
		}
	}
}


/////////////////////////////////////////////////////////////////////////////
// inicializace informací o ploše

void ExecInitMap()
{
	int oldwidth = Width;
	int oldheight = Height;
	int oldsize = WidthByte * oldheight;

	CMap* map = &Map[0];
	WidthN = map->Width();				// šíøka plochy v ikonách
	Width = WidthN * ICONWIDTH;			// šíøka plochy v bodech
	WidthByte = (Width + 3) & ~3;		// délka linky v bajtech
	RowByte = WidthByte * ICONHEIGHT;	// délka øádku ikon v bajtech
	HeightN = map->Height();			// výška plochy v ikonách
	Height = HeightN * ICONHEIGHT;		// výška plochy v bodech

	int size = WidthByte * Height;
	if (size > oldsize)
	{
		MemFree(BackBuf);
		MemFree(PicBuf);
		MemFree(TextBuf);
		MemFree(AktBuf);

		BackBuf = (BYTE*)MemGet(size * sizeof(BYTE));
		PicBuf = (BYTE*)MemGet(size * sizeof(BYTE));
		TextBuf = (BYTE*)MemGet(size * sizeof(BYTE));
		AktBuf = (bool*)MemGet(size * sizeof(bool));
	}

	if ((oldwidth != Width) || (oldheight != Height))
	{
		MemFill(BackBuf, size, BlackCol);

		InitDispBuf();
	}

	DispLeft = 0;
	DispTop = 0;
	AktAllIcon();

// --------------------- vypnuto pro MINI verzi --------------------
#ifndef _MINI

//	RecalcD3D();

#endif // _MINI
// --------------------- konec vypnutí pro MINI verzi -------------------
}


/////////////////////////////////////////////////////////////////////////////
// nastavování rozmìrù hlavního okna

void OnSizing(RECT* rc, int side)
{
// the resizing of the window is limited by the platform layer (it keeps the aspect of the picture)
}


/////////////////////////////////////////////////////////////////////////////
// aktualizace rozmìrù okna

void _fastcall OnSize(WINITEM* item)
{
// pøesun stavového øádku
// inicializace klientských rozmìrù
	InitClientRect(item);

// urèení nového mìøítka
	if (item == &Win[0])
	{
		Meritko = (double)(ClientWidth+4) / (double)Width;
		double m = (double)(ClientHeight+4) / (double)Height;
		if (m < Meritko) Meritko = m;

// zarovnání mìøítka
		if (!FullScreen)
		{
			Meritko = (double)(int)(MODULMERITKA*Meritko)/MODULMERITKA;
		}
		else
		{
			Meritko = (double)(int)(MODULMERITKA2*Meritko)/MODULMERITKA2;
		}

		if (Meritko < (double)1/ICONWIDTH) Meritko = (double)1/ICONWIDTH;
		if (!FullScreen && !PlatWindowMaximized()) Meritko0 = Meritko;

// pøíprava rozmìrù k zobrazení
		int oldwidth = DispWidth;
		int oldheight = DispHeight;

		DispWidth = Round(Width*Meritko);
		DispWidthByte = (DispWidth + 3) & ~3;
		DispHeight = Round(Height*Meritko);
		DispLeft = (ClientWidth - DispWidth)/2;
		DispTop = (ClientHeight - DispHeight)/2;

// aktualizace bufferu zobrazení
		if ((oldwidth != DispWidth) || (oldheight != DispHeight))
		{
			InitDispBuf();
		}
	}

// pøekreslení okna
	RePaint(item);
}


/////////////////////////////////////////////////////////////////////////////
// nastavení požadavku pøekreslení všech ikon

void AktAllIcon()
{
	MemFill(AktBuf, HeightN*WidthN*sizeof(bool), true);
}


/////////////////////////////////////////////////////////////////////////////
// nastavení požadavku pøekreslení ikony (s kontrolou souøadnic)

void _fastcall AktIcon(int x, int y)
{
	if (((DWORD)x < (DWORD)WidthN) && ((DWORD)y < (DWORD)HeightN))
	{
		SetAktIcon(x, y, true);
	}
}


/////////////////////////////////////////////////////////////////////////////
// nastavení požadavku pøekreslení ikony v intervalu (vèetnì koncových bodù)

void _fastcall AktIconBoxG(int x1, int y1, int x2, int y2)
{
	AktIconBox(x1/ICONWIDTH, y1/ICONHEIGHT, x2/ICONWIDTH, y2/ICONHEIGHT);
}

void _fastcall AktIconBox(int x1, int y1, int x2, int y2)
{
	if (x1 < 0) x1 = 0;
	x2++;
	int widthn = WidthN;
	if (x2 > widthn) x2 = widthn;
	x2 -= x1;

	if (x2 > 0)
	{
		if (y1 < 0) y1 = 0;
		y2++;
		if (y2 > HeightN) y2 = HeightN;
		y2 -= y1;

		bool* buf = AktBuf + x1 + widthn*y1;

		for (; y2 > 0; y2--)
		{
			MemFill(buf, x2*sizeof(bool), true);
			buf += widthn;
		}
	}
}


/////////////////////////////////////////////////////////////////////////////
// vykreslení sprajtu do výstupní plochy (pozadí musí být vykresleno)

void SpritePaint(int index)
{
// adresa sprajtu
	CSprite* sprite = &Sprite[index];

// jen pokud je sprajt viditelný
	if (!sprite->Visible()) return;

// okno k zobrazení sprajtu
	int x1 = SpriteWinX1;
	if (x1 < 0) x1 = 0;
	if (x1 > Width) x1 = Width;

	int y1 = SpriteWinY1;
	if (y1 < 0) y1 = 0;
	if (y1 > Height) y1 = Height;

	int x2 = SpriteWinX2;
	if (x2 < 0) x2 = 0;
	if (x2 > Width) x2 = Width;

	int y2 = SpriteWinY2;
	if (y2 < 0) y2 = 0;
	if (y2 > Height) y2 = Height;

	if (x1 > x2)
	{
		int tmp = x2;
		x2 = x1;
		x1 = tmp;
	}

	if (y1 > y2)
	{
		int tmp = y2;
		y2 = y1;
		y1 = tmp;
	}

	if ((x1 >= x2) || (y1 >= y2)) return;

// zadaná fáze sprajtu (není-li obsloužena pohybem)
	if ((sprite->Timer() <= 0) && 
		!sprite->Moving() && 
		!sprite->KlidMove() &&
		((DWORD)sprite->FazeNext() < (DWORD)sprite->Faze()))
	{
		sprite->FazeN(sprite->FazeNext());
		sprite->FazeNext(-1);
	}

// adresa aktivního obrázku, adresa dat obrázku
	PICTUREDATA* pic = sprite->AktPicData();
	BYTE* src = pic->Data;

// pøednastavení šíøky a výšky k zobrazení
	int widthbyte = pic->Width;
	int width = widthbyte;
	int height = pic->Height;

// levý okraj k zobrazení
	int left = sprite->X();
	if (left < x1)
	{
		width -= x1 - left;
		src += x1 - left;
		left = x1;
	}

// pravý okraj k zobrazení
	int right = left + width;
	if (right > x2)
	{
		width -= right - x2;
		right = x2;
	}

// kontrola šíøky k vykreslení
	if (width <= 0) return;

// dolní okraj k zobrazení (s nulou nahoøe)
	int bottom = Height - sprite->Y();
	if (bottom > Height - y1)
	{
		height -= bottom - (Height - y1);
		src += (bottom - (Height - y1))*widthbyte;
		bottom = Height - y1;
	}

// horní okraj k zobrazení (nula nahoøe)
	int top = bottom - height;
	if (top < Height - y2)
	{
		height -= Height - y2 - top;
		top = Height - y2;
	}

// kontrola výšky k vykreslení
	if (height <= 0) return;

// zajištìní zmapování obrázku
	if (pic->Param == PicParamNone)
	{
		bool backcol = false;
		bool piccol = false;
		BYTE* data = pic->Data;

		for (int n = widthbyte * pic->Height; n > 0; n--)
		{
			if (*data == BackCol)
			{
				backcol = true;
				if (piccol) break;
			}
			else
			{
				if (*data == ShadCol)
				{
					backcol = true;
					piccol = true;
					break;
				}

				piccol = true;
				if (backcol) break;
			}
			data++;
		}

		int param = PicParamBack;
		if (piccol)
		{
			if (backcol)
			{
				param = PicParamMix;
			}
			else
			{
				param = PicParamPic;
			}
		}
		pic->Param = param;
	}

// cílová adresa k dekódování obrázku
	BYTE* dst = PicBuf + left + (Height - bottom)*WidthByte;

// pøírustek adresy
	int srcinc;
	int dstinc;

	int height0 = height;

// rozlišení typu obrázku
	switch(pic->Param)
	{

// pouze obrázek bez pozadí
	case PicParamPic:
		dstinc = WidthByte;
		for (; height > 0; height--)
		{
			MemCopy(dst, src, width);
			src += widthbyte;
			dst += dstinc;
		}
		break;

// mixovaný obrázek s pozadím
	case PicParamMix:
		dstinc = WidthByte - width;
		srcinc = widthbyte - width;

		for (; height > 0; height--)
		{
			for (int j = width; j > 0; j--)
			{
				BYTE c = *src;
				if (c != BackCol)
				{
					if (c == ShadCol) c = Shadows[*dst];
					*dst = c;
				}
				src++;
				dst++;
			}
			src += srcinc;
			dst += dstinc;
		}
		break;
	}

// stavový indikátor
	if (sprite->IsStatus() && (width >= 3) && (height0 >= 5))
	{
		int status0;

		if (sprite->Status() <= 0)
		{
			status0 = 0;
		}
		else
		{
			if (sprite->Status() >= 1)
			{
				status0 = width;
			}
			else
			{
				status0 = Round(width * sprite->Status());
			}
		}

		dst = PicBuf + left + (Height - bottom)*WidthByte;

		BYTE col = WhiteCol;

		MemFill(dst, width, col);
		dst += WidthByte;

		for (height = height0 - 4; height > 0; height--)
		{
			*dst = col;
			dst[width-1] = col;
			dst += WidthByte;
		}

		if (sprite->Status() >= 0.5)
		{
			col = GreenCol;
		}
		else
		{
			if (sprite->Status() >= 0.25)
			{
				col = YellowCol;
			}
			else
			{
				col = RedCol;
			}
		}

		for (height = 3; height > 0; height--)
		{
			MemFill(dst, status0, col);
			MemFill(dst + status0, width - status0, BlackCol);
			dst += WidthByte;
		}
	}

// aktualizace plochy k pøekreslení
	if (left < AktLeft) AktLeft = left;
	if (right > AktRight) AktRight = right;
	if (top < AktTop) AktTop = top;
	if (bottom > AktBottom) AktBottom = bottom;
}


/////////////////////////////////////////////////////////////////////////////
// zajištìní vymazání sprajtu (požadavek pøekreslení ikon)

void _fastcall SpriteClear(int index)
{
// adresa sprajtu
	CSprite* sprite = &Sprite[index];

// jen pokud je sprajt viditelný
	if (sprite->Visible())
	{
		AktIconBoxG(sprite->X(), sprite->Y(), sprite->X() + sprite->Width(), 
							sprite->Y() + sprite->Height());
	}
}


/////////////////////////////////////////////////////////////////////////////
// požadavek k pøekreslení sprajtu

void _fastcall AktSprite(int index)
{
// adresa sprajtu
	CSprite* sprite = &Sprite[index];

// jen není-li ještì zapnut požadavek pøekreslení sprajtu
	if (!sprite->DispReq())
	{

// zapnutí požadavku o pøekreslení sprajtu
		sprite->DispReq(true);

// hladina pøidávaného sprajtu
		int level = sprite->Level();
		double y = sprite->AktY();

// nalezení pozice k vložení do tabulky (dole vyšší hladina a nižší souøadnice Y)
		int i = SpriteDispLevel.Num();
		int* data = SpriteDispLevel.Data() + i - 1;
		double* data2 = SpriteDispY.Data() + i - 1;

		for (; i > 0; i--)
		{
			if (*data > level) break;
			if (*data == level)
			{
				if (*data2 <= y) break;
			}
			data--;
			data2--;
		}

// zaøazení sprajtu do tabulky
		SpriteDispLevel.Insert(i, level);
		SpriteDispY.Insert(i, y);
		SpriteDispReq.Insert(i, index);
	}
}


/////////////////////////////////////////////////////////////////////////////
// ukonèení animace v klidu

void _fastcall SpriteKlidMoveEnd(int index)
{
// adresa sprajtu
	CSprite* sprite = &Sprite[index];

// jen je-li animace v klidu
	if (sprite->KlidMove())
	{

// zrušení pøíznaku pohybu
		sprite->KlidMove(false);

// vypuštìní sprajtu z tabulky
		int i = SpriteKlid.Num()-1;
		int* data = SpriteKlid.Data() + i;
		for (; i >= 0; i--)
		{
			if (*data == index) SpriteKlid.DelItem(i);
			data--;
		}
	}
}


/////////////////////////////////////////////////////////////////////////////
// zahájení animace v klidu

void _fastcall SpriteKlidMoveBeg(int index)
{
// adresa sprajtu
	CSprite* sprite = &Sprite[index];

// jen není-li animace v klidu a je-li více fází klidu
	if (!sprite->KlidMove() && (sprite->Klid() > 1))
	{

// nastavení pøíznaku pohybu
		sprite->KlidMove(true);

// zaøazení do tabulky pohybu v klidu
		SpriteKlid.Add(index);

// èas do další animace
		if (sprite->Timer() <= 0)
		{
			sprite->Timer((sprite->Delay() + 22)/55);
		}
	}
}


/////////////////////////////////////////////////////////////////////////////
// aktualizace zobrazení sprajtù s kladnou hladinou (zobrazuje se v poøadí shora dolù - dole vyšší hladina)

void AktDispSprite()
{
	for (int i = SpriteDispReq.Num() - 1; i >= 0; i--)
	{
		int index = SpriteDispReq[i];
		if (Sprite[index].Level() >= 0)
		{
			Sprite[index].DispReq(false);
			SpritePaint(index);
		}
	}
	SpriteDispReq.Del(SpriteDispReq.Num());
	SpriteDispLevel.Del(SpriteDispLevel.Num());
	SpriteDispY.Del(SpriteDispY.Num());
}


/////////////////////////////////////////////////////////////////////////////
// aktualizace zobrazení sprajtù se zápornou hladinou (zobrazuje se v poøadí shora dolù - dole vyšší hladina)

void AktDispSpriteNeg()
{
	for (int i = SpriteDispReq.Num() - 1; i >= 0; i--)
	{
		int index = SpriteDispReq[i];
		if (Sprite[index].Level() < 0)
		{
			Sprite[index].DispReq(false);
			SpritePaint(index);
		}
	}
}


/////////////////////////////////////////////////////////////////////////////
// zahájení pøesunu sprajtu na pozici

void SpriteMove(int index, double cilx, double cily)
{
// adresa sprajtu
	CSprite* sprite = &Sprite[index];

// nastavení nové cílové pozice sprajtu
	sprite->CilX(cilx);
	sprite->CilY(cily);

// pøepoèet souøadnic X a Y na body
	int xN = Round(cilx*ICONWIDTH);
	int yN = Round(cily*ICONHEIGHT);

// sprajt není viditelný - pøesun se dìlá skokem
	if (!sprite->Visible())
	{
		sprite->AktX(cilx);
		sprite->AktY(cily);
		sprite->X(xN);
		sprite->Y(yN);
		return;
	}

// bodové souøadnice nezmìnìny - pøesun se nedìlá (rychlé ukonèení pohybu)
	if ((xN == sprite->X()) && (yN == sprite->Y()))
	{
		SpriteClear(index);	// vymazání kvùli správnému kreslení stínu

		sprite->AktX(cilx);
		sprite->AktY(cily);

		if (sprite->Moving())
		{
			sprite->KrokCit(-1);
			sprite->Moving(false);

			for (int j = SpriteMoving.Num()-1; j >= 0; j--)
			{
				if (SpriteMoving[j] == index)
				{
					SpriteMoving.DelItem(j);
					break;
				}
			}
		}

		if (sprite->Klid() == 1) sprite->FazeN(0);

		AktSprite(index);
		SpriteKlidMoveBeg(index);
		return;
	}

// ukonèení animace v klidu
	SpriteKlidMoveEnd(index);

// výpoèet úhlového smìru pohybu
	double dx = cilx - sprite->AktX();		// rozdíl souøadnic X v políèkách
	double dy = cily - sprite->AktY();		// rozdíl souøadnic Y v políèkách
	double smer = atan2(dy, dx);			// úhel smìru

// výpoèet indexu smìru pohybu
	double dsmer = pi2/sprite->Smer();		// pøírustek úhlu smìru
	int smerN = Round(smer/dsmer);			// index smìru
	while (smerN >= sprite->Smer()) smerN -= sprite->Smer();
	while (smerN < 0) smerN += sprite->Smer();
	sprite->SmerN(smerN);					// nastavení indexu smìru
	sprite->SmerR(dsmer*smerN);				// nastavení úhlu smìru

// uložení sprajtu do tabulky pohybujících se sprajtù
	if (!sprite->Moving())
	{
		sprite->Moving(true);
		sprite->Timer(1);
		SpriteMoving.Add(index);
	}

// nastavení fáze animace (aby byla hned první fáze pohybu)
	if ((sprite->FazeN() < sprite->Klid()) &&
		(sprite->Faze() > sprite->Klid()))
	{
		sprite->FazeN(sprite->Klid()-1);
	}

// poèet krokù na urazení vzdálenosti
	int krokcit = Round(sqrt(dx*dx + dy*dy) * sprite->Kroku());
	sprite->KrokCit(krokcit);

// pøesun na novou pozici ihned
	if (krokcit == 0)
	{
		krokcit++;

		if (sprite->Kroku() == 0)
		{
			SpriteClear(index);
			sprite->KrokCit(-1);
			sprite->AktX(cilx);
			sprite->AktY(cily);
			sprite->X(xN);
			sprite->Y(yN);
			sprite->Moving(false);

			for (int k = SpriteMoving.Num()-1; k >= 0; k--)
			{
				if (SpriteMoving[k] == index)
				{
					SpriteMoving.DelItem(k);
					break;
				}
			}

			AktSprite(index);
			SpriteKlidMoveBeg(index);
			return;
		}
	}

// pøírustek souøadnic
	sprite->dX(dx/krokcit);
	sprite->dY(dy/krokcit);
}


/////////////////////////////////////////////////////////////////////////////
// nastavení smìru sprajtu

void SetSpriteSmer(int index, double smer)
{
// adresa sprajtu
	CSprite* sprite = &Sprite[index];

// lokální promìnné
	int smernum = sprite->Smer();		// poèet smìrù
	double dsmer = pi2/smernum;			// pøírustek smìru

// výpoèet indexu smìru
	int smerN = Round(smer/dsmer);
	while (smerN >= smernum) smerN -= smernum;
	while (smerN < 0) smerN += smernum;

// nastavení nového smìru (pokud se zmìnil)
	if (sprite->SmerN() != smerN)
	{
		sprite->SmerN(smerN);
		sprite->SmerR(dsmer*smerN);
		SpriteClear(index);		// vymazání a pøekreslení sprajtu
	}
}


/////////////////////////////////////////////////////////////////////////////
// nastavení viditelnosti sprajtu

void SetSpriteVisible(int index, bool visible)
{
// adresa sprajtu
	CSprite* sprite = &Sprite[index];

// kontrola, zda je zmìna
	if (sprite->Visible() == visible) return;

// zapnutí viditelnosti
	if (visible)
	{
		sprite->Visible(true);
		SpriteVisible.Add(index);
		SpriteKlidMoveBeg(index);
		SpriteClear(index);		// musí se pøekreslit i sprajty nad/pod
	}
	else

// vypnutí viditelnosti
	{
		SpriteClear(index);		// vymazání - ještì musí být viditelný!
		sprite->Visible(false);

// zrušení z bufferu viditelných sprajtù
		for (int i = SpriteVisible.Num()-1; i >= 0; i--)
		{
			if (SpriteVisible[i] == index)
			{
				SpriteVisible.DelItem(i);
				break;
			}
		}

// ukonèení animace v klidu
		SpriteKlidMoveEnd(index);

// zrychlené dokonèení pohybu
		if (sprite->Moving())
		{
			sprite->KrokCit(-1);
			sprite->AktX(sprite->CilX());
			sprite->X(Round(sprite->AktX()*ICONWIDTH));
			sprite->AktY(sprite->CilY());
			sprite->Y(Round(sprite->AktY()*ICONHEIGHT));
			sprite->Moving(false);

			for (int j = SpriteMoving.Num()-1; j >= 0; j--)
			{
				if (SpriteMoving[j] == index)
				{
					SpriteMoving.DelItem(j);
					break;
				}
			}
		}

// korekce fáze na klidovou
		while (sprite->FazeN() >= sprite->Klid())
		{
			sprite->FazeN(sprite->FazeN() - sprite->Klid());
		}
	}
}


/////////////////////////////////////////////////////////////////////////////
// nastavení sprajtu

void SetSprite(int inx, const CSprite& src)
{
	CSprite* dst = &Sprite[inx];

	if (src != *dst)
	{
		if (dst->Visible())
		{
			if ((dst->Klid() > 1) && (src.Klid() == 1))
			{
				SpriteKlidMoveEnd(inx);
			}

			SpriteClear(inx);
		}

		if (dst->FazeN() >= dst->Klid())
		{
			dst->FazeN(dst->FazeN() - dst->Klid() + src.Klid());

			if (dst->FazeN() >= src.Faze())
			{
				dst->FazeN(src.Klid());
			}
		}
		else
		{
			if (dst->FazeN() >= src.Klid())
			{
				dst->FazeN(0);
			}
		}

		*dst = src;

		if (dst->FazeN() >= dst->Faze())
		{
			dst->FazeN(0);
		}

		SetSpriteSmer(inx, dst->SmerR());

		if (dst->Visible())
		{
			SpriteKlidMoveBeg(inx);
		}
	}
}


/////////////////////////////////////////////////////////////////////////////
// aktualizaèní pøekreslení jedné ikony

void AktDispIcon0(int x, int y)
{	
// adresa ikony
	CIcon* ico = &(Map[0].At(x, y).Icon);
	ico->DeComp();
	ICONDATA* icon = ico->Data();

// adresa v bufferech
	int off = x*ICONWIDTH + y*RowByte;
	BYTE* dst = PicBuf + off;
	BYTE* src = icon->Data;

	int dstinc = WidthByte;			// pøírustek cílové adresy
	int i = ICONHEIGHT;

// rozlišení typu ikony
	switch(icon->Param)
	{

// pouze obrázek bez pozadí
	case PicParamPic:
#ifdef _M_IX86
		dstinc -= ICONWIDTH;

		_asm {
			push	esi
			push	edi

			mov		ecx,ICONHEIGHT
			mov		edx,dstinc
			mov		esi,src
			mov		edi,dst

X1:			movs	dword ptr [edi],[esi]
			movs	dword ptr [edi],[esi]
			movs	dword ptr [edi],[esi]
			movs	dword ptr [edi],[esi]
			movs	dword ptr [edi],[esi]
			movs	dword ptr [edi],[esi]
			movs	dword ptr [edi],[esi]
			movs	dword ptr [edi],[esi]

			add		edi,edx
			loop	X1

			pop		edi
			pop		esi
		}
#else
		for (; i > 0; i--)
		{
			MemCopy(dst, src, ICONWIDTH);
			src += ICONWIDTH;
			dst += dstinc;
		}
#endif
		break;

// mixovaný obrázek s pozadím
	case PicParamMix:
		dstinc -= ICONWIDTH;

#ifdef _M_IX86
		_asm {

			push	esi
			push	edi
			push	ebx

			mov		ebx,Shadows
			mov		edx,ICONHEIGHT
			mov		esi,src
			mov		edi,dst
			xor		ecx,ecx

X2:			mov		cl,ICONWIDTH/2
X3:			lods	word ptr [esi]
			cmp		al,1
			jb		X41
			jne		X40
			mov		al,[edi]
			xlat	byte ptr [ebx]
X40:		mov		[edi],al
X41:		inc		edi
			cmp		ah,1
			jb		X43
			jne		X42
			mov		al,[edi]
			xlat	byte ptr [ebx]
			mov		ah,al
X42:		mov		[edi],ah
X43:		inc		edi
			loop	X3
			add		edi,dstinc
			dec		edx
			jnz		X2

			pop		ebx
			pop		edi
			pop		esi
		}
#else
		for (; i > 0; i--)
		{
			for (int j = ICONWIDTH; j > 0; j--)
			{
				BYTE c = *src;
				if (c != BackCol)
				{
					if (c == ShadCol) c = Shadows[*dst];
					*dst = c;
				}
				src++;
				dst++;
//				back++;
			}
			dst += dstinc;
//			back += dstinc;
		}
#endif
		break;

// pouze pozadí
	case PicParamBack:
		break;

// neznámý obsah (zajistí zmapování)
	default:
		{
			bool backcol = false;
			bool piccol = false;
			dstinc -= ICONWIDTH;

			for (; i > 0; i--)
			{
				for (int j = ICONWIDTH; j > 0; j--)
				{
					if (*src == BackCol)
					{
						backcol = true;
					}
					else
					{
						if (*src == ShadCol)
						{
							backcol = true;
							*dst = Shadows[*dst];
						}
						else
						{
							*dst = *src;
						}
						piccol = true;
					}
					src++;
					dst++;
				}
				dst += dstinc;
			}

			int param = PicParamBack;
			if (piccol)
			{
				if (backcol)
				{
					param = PicParamMix;
				}
				else
				{
					param = PicParamPic;
				}
			}
			icon->Param = param;
		}
	}
}


/////////////////////////////////////////////////////////////////////////////
// aktualizaèní pøekreslení jednoho pozadí

void AktDispBack0(int x, int y)
{	
// okraje k zobrazení pozadí
	int left = x*ICONWIDTH;

// adresa v bufferech
	int off = left + y*RowByte;
	BYTE* back = BackBuf + off;
	BYTE* dst = PicBuf + off;

	int dstinc = WidthByte;			// pøírustek cílové adresy

// adresa ikony
	CIcon* ico = &(Map[0].At(x, y).Icon);
	ico->DeComp();
	ICONDATA* icon = ico->Data();

// vykreslení pozadí (kromì plné ikony)
	if (icon->Param != PicParamPic)
	{
#ifdef _M_IX86
		dstinc -= ICONWIDTH;

		_asm {
			push	esi
			push	edi

			mov		ecx,ICONHEIGHT
			mov		edx,dstinc
			mov		esi,back
			mov		edi,dst

X5:			movs	dword ptr [edi],[esi]
			movs	dword ptr [edi],[esi]
			movs	dword ptr [edi],[esi]
			movs	dword ptr [edi],[esi]
			movs	dword ptr [edi],[esi]
			movs	dword ptr [edi],[esi]
			movs	dword ptr [edi],[esi]
			movs	dword ptr [edi],[esi]

			add		edi,edx
			add		esi,edx
			loop	X5

			pop		edi
			pop		esi
		}
#else
		for (int i = ICONHEIGHT; i > 0; i--)
		{
			MemCopy(dst, back, ICONWIDTH);
			back += dstinc;
			dst += dstinc;
		}
#endif
	}
}


/////////////////////////////////////////////////////////////////////////////
// aktualizace pøekreslení ikon

void AktDispIcon()
{
	bool* buf = AktBuf + WidthN*HeightN - 1;

	for (int y = HeightN-1; y >= 0; y--)
	{
		for (int x = WidthN-1; x >= 0; x--)
		{
			if (*buf)
			{
				*buf = false;
				AktDispIcon0(x, y);
			}
			buf--;
		}
	}
}


/////////////////////////////////////////////////////////////////////////////
// aktualizace pøekreslení pozadí

void AktDispBack()
{
	bool* buf = AktBuf + WidthN*HeightN - 1;

	for (int y = HeightN-1; y >= 0; y--)
	{
		for (int x = WidthN-1; x >= 0; x--)
		{
			if (*buf)
			{
				AktDispBack0(x, y);
			}
			buf--;
		}
	}
}


/////////////////////////////////////////////////////////////////////////////
// aktualizace pøíznakù pøekreslování (pro pøekreslení stínù sprajtù)

void AktAktDisp0(int x, int y)
{
// okraje k zobrazení
	int left = x*ICONWIDTH;
	int bottom = Height - y*ICONHEIGHT;

// aktualizace plochy k pøekreslení
	if (left < AktLeft) AktLeft = left;
	int right = left + ICONWIDTH;
	if (right > AktRight) AktRight = right;

	if (bottom > AktBottom) AktBottom = bottom;
	int top = bottom - ICONHEIGHT;
	if (top < AktTop) AktTop = top;

// kontrola, zda je potøebné pøekreslení sprajtù
	for (int i = SpriteVisible.Num()-1; i >= 0; i--)
	{
		int index = SpriteVisible[i];		// index sprajtu
		CSprite* sprite = &Sprite[index];		// adresa sprajtu

		if ((right > sprite->X()) &&
			(left < sprite->X() + sprite->Width()) &&
			(Height - top > sprite->Y()) &&
			(Height - bottom < sprite->Y() + sprite->Height()))
		{

// požadavek k pøekreslení sprajtu, není-li ještì nastaven
			if (!sprite->DispReq())
			{
				AktSprite(index);

// požadavek k pøekreslení ikon pod sprajtem
				int x1 = sprite->X()/ICONWIDTH;
				if (x1 < 0) x1 = 0;

				int x2 = (sprite->X() + sprite->Width())/ICONWIDTH + 1;
				if (x2 > WidthN) x2 = WidthN;

				if (x2 > x1)
				{
					int y1 = sprite->Y()/ICONHEIGHT;
					if (y1 < 0) y1 = 0;

					int y2 = (sprite->Y() + sprite->Height())/ICONHEIGHT + 1;
					if (y2 > HeightN) y2 = HeightN;

					for (int y0 = y1; y0 < y2; y0++)
					{
						for (int x0 = x1; x0 < x2; x0++)
						{
							bool* buf = AktBuf + WidthN*y0 + x0;

							if (!*buf)
							{
								*buf = true;
								AktAktDisp0(x0, y0);
							}
						}
					}
				}
			}
		}
	}
}


void AktAktDisp()
{
	bool* buf = AktBuf + WidthN*HeightN - 1;

	for (int y = HeightN-1; y >= 0; y--)
	{
		for (int x = WidthN-1; x >= 0; x--)
		{
			if (*buf)
			{
				AktAktDisp0(x, y);
			}
			buf--;
		}
	}
}

/////////////////////////////////////////////////////////////////////////////
// aktualizaèní pøekreslení okna

// lokální promìnné pro pøekrývané zobrazení
BYTE* RDsrcbuf = NULL;						// adresa bufferu s daty
int RDsrcleft = 0;							// souøadnice X dat v bufferu
int RDsrctop = 0;							// souøadnice Y dat v bufferu
int RDsrcheight = 0;						// výška dat v bufferu
int RDwidthbyte = 0;						// délka linky bufferu v bajtech
int RDwinitem = 0;							// ukazatel indexu položky

// zobrazení bez filtrace
void RDdisp(int left, int top, int width, int height)
{
	if ((width > 0) && (height > 0))
	{
		const BYTE* data = RDsrcbuf + RDwidthbyte*(RDsrcheight - ((top - RDsrctop) + height));	// adresa dat v bufferu

		if (DispBufUse2)
		{
			PlatBlit(left, top, width, height, data, left - RDsrcleft, RDwidthbyte, 32, NULL);
		}
		else
		{
			PlatBlit(left, top, width, height, data, left - RDsrcleft, RDwidthbyte, 8, (const BYTE*)StdBitmapInfo->bmiColors);
		}
	}
}

// zobrazení s filtrací pøes dialogové prvky
void RDdisp2(int left, int top, int width, int height)
{
	if (!DialogMode)
	{
		RDdisp(left, top, width, height);
		return;
	}

	if ((width > 0) && (height > 0))
	{
		RDwinitem++;

		if (RDwinitem >= Win.Max())
		{
			RDdisp(left, top, width, height);
		}
		else
		{
			WINITEM* item = Win.Data() + RDwinitem;

			if (Win.IsValid(RDwinitem) && (item->Parent == 0) && (item->Typ != WINITEM_GROUP) && item->Show)
			{
				int left2 = item->Left;
				int top2 = item->Top;
				int width2 = item->Width;
				int height2 = item->Height;
				int right2 = left2 + width2;
				int bottom2 = top2 + height2;

				int typ2 = item->Typ;

				int right = left + width;
				int bottom = top + height;

// není pøekryv
				if ((right <= left2) ||
					(left >= right2) ||
					(top >= bottom2) ||
					(bottom <= top2))
				{
					RDdisp2(left, top, width, height);
				}
				else
				{

// je pøekryv
					RDdisp2(left, top, width, top2 - top);			// horní pás
					RDdisp2(left, bottom2, width, bottom - bottom2);// dolní pás

					if (top2 > top) top = top2;
					if (bottom2 < bottom) bottom = bottom2;
					height = bottom - top;

					RDdisp2(left, top, left2 - left, height);		// levý pás
					RDdisp2(right2, top, right - right2, height);	// pravý pás			
				}
			}
			else

// není platný prvek, další prvek
			{
				RDdisp2(left, top, width, height);
			}
		}

		RDwinitem--;
	}
}

// --------------------- vypnuto pro MINI verzi --------------------
#ifndef _MINI

// zobrazení s filtrací pøes 3D okno
void RDdisp3(int left, int top, int width, int height)
{
	if ((width > 0) && (height > 0))
	{
		int right = left + width;
		int bottom = top + height;
		int right2 = D3DLeft + D3DWidth;
		int bottom2 = D3DTop + D3DHeight;

		if ((right <= D3DLeft) ||
			(left >= right2) ||
			(top >= bottom2) ||
			(bottom <= D3DTop))
		{
			RDdisp2(left, top, width, height);
		}
		else
		{
			RDdisp2(left, top, width, D3DTop - top);	// horní pás
			RDdisp2(left, bottom2, width, bottom - bottom2); // dolní pás

			if (D3DTop > top) top = D3DTop;
			if (bottom2 < bottom) bottom = bottom2;
			height = bottom - top;

			RDdisp2(left, top, D3DLeft - left, height);	// levý pás
			RDdisp2(right2, top, right - right2, height); // pravý pás
		}
	}
}

#endif // _MINI
// --------------------- konec vypnutí pro MINI verzi -------------------

void ReDisp()
{
// obsluha konzoly
	if (ConsoleOn)
	{
		if (CaptionAkt)
		{
			CaptionAkt = false;
			int crlf = CaptionText.Find(13);
			if (crlf >= 0) CaptionText.Delete(crlf);
			SetCaptionText(CaptionText);
		}
	
		ReDispOut = REDISPOUT;
		return;
	}

// zapnutí hlavního okna
	if (!MainFrameVisible)
	{
		MainFrameShow();
		return;
	}

// aktualizaèní vykreslení ikon a sprajtù
	if (!DialogMode || DialogGraph)
	{
		AktAktDisp();
		AktDispBack();
		AktDispSpriteNeg();
		AktDispIcon();
		AktDispSprite();
	}

// zmìna textu nadpisu okna
	if (CaptionAkt)
	{
		CaptionAkt = false;
		int crlf = CaptionText.Find(13);
		if (crlf >= 0) CaptionText.Delete(crlf);
		SetCaptionText(CaptionText);
	}

// zmìna textu stavového øádku
	if (StatusAkt)
	{
		StatusAkt = false;
		int crlf = StatusText.Find(13);
		if (crlf >= 0) StatusText.Delete(crlf);
		if (StatusText.IsEmpty() || FullScreen) SetStatusVisible(false);
		SetStatusText(StatusText);
		if (StatusText.IsNotEmpty() && !FullScreen) SetStatusVisible(true);
	}

#ifndef _MINI
	if (FullScreen && D3D && !D3D2D)
	{
		ReDispOut = REDISPOUT;
		return;
	}
#endif // _MINI

// kontrola, zda je potøeba provádìt obsluhu pøekreslení
	if ((AktLeft < AktRight) &&
		(AktTop < AktBottom) &&
		(!DialogMode || DialogGraph)
#ifndef _MINI
		&& (!D3D || D3D2D)
#endif // _MINI
		)
	{
// šíøka a výška úseku obrázku k vykreslení
		int width = AktRight - AktLeft;
		int height = AktBottom - AktTop;

// pøíprava parametrù, není-li výstupní buffer
		int leftdst0 = AktLeft;
		int topdst0 = AktTop;
		int widthsrc = Width;
		int widthdst = width;
		int heightdst = height;

		RDsrcbuf = PicBuf;
		RDsrcleft = DispLeft;
		RDsrctop = DispTop;
		RDsrcheight = Height;
		RDwidthbyte = Width;

// bude vykreslování pomocí výstupního bufferu
		if (DispBufUse)
		{

// pøíprava ukazatelù
			leftdst0 = 0;
			if (AktLeft > 0)
			{
				leftdst0 = DispMapX[AktLeft-1];
			}

			topdst0 = 0;
			if (AktTop > 0)
			{
				topdst0 = DispMapY[AktTop-1];
			}

			if (AktRight >= (Width - 1))
			{
				widthdst = DispWidth;
			}
			else
			{
				widthdst = DispMapX[AktRight+1];
			}
			widthdst -= leftdst0;

			if (AktBottom >= (Height - 1))
			{
				heightdst = DispHeight;
			}
			else
			{
				heightdst = DispMapY[AktBottom+1];
			}
			heightdst -= topdst0;

// cyklus pøes všechny linky
			if ((widthdst > 0) && (heightdst > 0))
			{
				if (DispBufUse2)
				{
					RDwidthbyte = (widthdst << 2);
				}
				else
				{
					RDwidthbyte = (widthdst + 3) & ~3;
				}

				BYTE* dst0 = DispBuf + (heightdst-1)*RDwidthbyte;
				int topdst = topdst0;

				for (int i = 0; i < heightdst; i++)
				{
					BYTE* dst = dst0;
					BYTE* src = PicBuf + DispRemapY[topdst];
					int leftdst = leftdst0;

// cyklus pøes body na lince
					if (DispBufUse2)
					{
						for (int j = widthdst; j > 0; j--)
						{
							int srcadr = DispRemapX[leftdst];

							RGBQUAD* rgb = StdBitmapInfo->bmiColors + src[srcadr];

							int r = rgb->rgbRed;
							int g = rgb->rgbGreen;
							int b = rgb->rgbBlue;

							rgb = StdBitmapInfo->bmiColors + src[srcadr + 1];

							r += rgb->rgbRed;
							g += rgb->rgbGreen;
							b += rgb->rgbBlue;

							rgb = StdBitmapInfo->bmiColors + src[srcadr - Width];

							r += rgb->rgbRed;
							g += rgb->rgbGreen;
							b += rgb->rgbBlue;

							rgb = StdBitmapInfo->bmiColors + src[srcadr - Width + 1];

							r += rgb->rgbRed;
							g += rgb->rgbGreen;
							b += rgb->rgbBlue;

							*dst = (BYTE)(b >> 2);
							dst++;

							*dst = (BYTE)(g >> 2);
							dst++;

							*dst = (BYTE)(r >> 2);
							dst++;

							*dst = 0;
							dst++;

							leftdst++;
						}
					}
					else
					{
						for (int j = widthdst; j > 0; j--)
						{
							*dst = src[DispRemapX[leftdst]];
							dst++;
							leftdst++;
						}
					}

					dst0 -= RDwidthbyte;
					topdst++;
				}
			}

			widthsrc = widthdst;
			RDsrcbuf = DispBuf;
			RDsrcleft = DispLeft+leftdst0;
			RDsrctop = DispTop+topdst0;
			RDsrcheight = heightdst;
		}

// vykreslení plochy
		StdBitmapInfo->bmiHeader.biWidth = widthsrc; // šíøka plochy v bodech
		leftdst0 += DispLeft;
		topdst0 += DispTop;

		RDwinitem = 0;							// adresa hlavního okna

// --------------------- vypnuto pro MINI verzi --------------------
#ifndef _MINI

		if (D3D)
		{
			RDdisp3(leftdst0, topdst0, widthdst, heightdst);
		}
		else

#endif // _MINI
// --------------------- konec vypnutí pro MINI verzi -------------------

		{
			RDdisp2(leftdst0, topdst0, widthdst, heightdst);
		}

// zobrazení nakresleného
		PlatPresent();

// zneplatnìní aktualizaèní oblasti
		AktLeft = Width;
		AktTop = Height;
		AktRight = 0;
		AktBottom = 0;
	}

// èítaè pro time-out pøekreslení displeje
	ReDispOut = REDISPOUT;
}


/////////////////////////////////////////////////////////////////////////////
// pøekreslení celého okna (po zprávì WM_PAINT)

void _fastcall OnPaint(WINITEM* item, int inx)
{
// pøekreslení obsahu okna
	RePaint(item);

// v dialogovém módu pøekreslení rámeèkù
	if (DialogMode || (item != &Win[0]))
	{
		int i = Win.Max() - 1;
		WINITEM* itm = Win.Data() + i;

		for (; i >= 0; i--)
		{
			if (Win.IsValid(i) && (itm->Typ == WINITEM_GROUP) && (itm->Parent == inx))
			{
				WidgetInvalidate(itm);
			}
			itm--;
		}
	}
}


/////////////////////////////////////////////////////////////////////////////
// pøekreslení celého okna

COLORREF RPcolor = 0;					// barva k vymazání plochy (COLORREF)
int RPwinitem = 0;						// ukazatel indexu položky

// vymazání bez filtrace
void RPfill(const RECT& rc)
{
	if ((rc.right > rc.left) && (rc.bottom > rc.top))
	{
		PlatFillRect(rc.left, rc.top, rc.right - rc.left, rc.bottom - rc.top,
			((RPcolor & 0xff) << 16) | (RPcolor & 0xff00) | ((RPcolor >> 16) & 0xff));
	}
}

// vymazání s filtrací pøes dialogové prvky
void RPfill2(const RECT& rc)
{
	if (!DialogMode)
	{
		RPfill(rc);
	}

	if ((rc.right > rc.left) && (rc.bottom > rc.top))
	{
 		RPwinitem++;

		if (RPwinitem >= Win.Max())
		{
			RPfill(rc);
		}
		else
		{
			WINITEM* item = Win.Data() + RPwinitem;

			if (Win.IsValid(RPwinitem) && (item->Parent == 0) && (item->Typ != WINITEM_GROUP) && item->Show)
			{
				RECT rc2;
				rc2.left = item->Left;
				rc2.top = item->Top;
				rc2.right = rc2.left + item->Width;
				rc2.bottom = rc2.top + item->Height;

// není pøekryv
				if ((rc.right <= rc2.left) ||
					(rc.left >= rc2.right) ||
					(rc.top >= rc2.bottom) ||
					(rc.bottom <= rc2.top))
				{
					RPfill2(rc);
				}
				else
				{

// je pøekryv
					RECT rc3 = rc;
					rc3.bottom = rc2.top;
					RPfill2(rc3);					// horní pás

					rc3.bottom = rc.bottom;
					rc3.top = rc2.bottom;
					RPfill2(rc3);					// dolní pás

					rc3 = rc;
					if (rc2.top > rc.top)
					{
						rc3.top = rc2.top;
					}

					if (rc2.bottom < rc.bottom)
					{
						rc3.bottom = rc2.bottom;
					}

					rc3.right = rc2.left;
					RPfill2(rc3);					// levý pás

					rc3.right = rc.right;
					rc3.left = rc2.right;
					RPfill2(rc3);					// pravý pás
				}
			}
			else

// není platný prvek, další prvek
			{
				RPfill2(rc);
			}
		}

		RPwinitem--;
	}
}

// --------------------- vypnuto pro MINI verzi --------------------
#ifndef _MINI

// zobrazení s filtrací pøes 3D okno
void RPfill3(const RECT& rc)
{
	if ((rc.right > rc.left) && (rc.bottom > rc.top))
	{
		int right2 = D3DLeft + D3DWidth;
		int bottom2 = D3DTop + D3DHeight;

		if ((rc.right <= D3DLeft) ||
			(rc.left >= right2) ||
			(rc.top >= bottom2) ||
			(rc.bottom <= D3DTop))
		{
			RPfill2(rc);
		}
		else
		{
			RECT rc3 = rc;
			rc3.bottom = D3DTop;
			RPfill2(rc3);								// horní pás

			rc3.bottom = rc.bottom;
			rc3.top = bottom2;
			RPfill2(rc3);								 // dolní pás

			rc3 = rc;
			if (D3DTop > rc.top)
			{
				rc3.top = D3DTop;
			}

			if (bottom2 < rc.bottom)
			{
				rc3.bottom = bottom2;
			}

			rc3.right = D3DLeft;
			RPfill2(rc3);					// levý pás

			rc3.right = rc.right;
			rc3.left = right2;
			RPfill2(rc3);					// pravý pás
		}
	}
}

#endif // _MINI
// --------------------- konec vypnutí pro MINI verzi -------------------

void _fastcall RePaint(WINITEM* item)
{
// test, zda je okno již zapnuto
	if ((item == &Win[0]) && !MainFrameVisible) return;

	if (IsOverlay && FullScreen) return;

#ifndef _MINI
	if (FullScreen && D3D && !D3D2D && !Resizing)
	{
//		FPUFloat();
//		pD3Disp();
//		FPUDouble();
//		DispAnimate();
		return;
	}
#endif // _MINI

// barva k vymazání plochy
	if ((item == &Win[0]) && FullScreen && (!DialogMode || DialogGraph))
	{
		RPcolor = 0;
	}
	else
	{
		RPcolor = item->FontBack;

		if ((item->AlwaysTop &&
			!item->HasBorder &&
			!item->HasCaption))
		{
			RPcolor = 0;
		}
	}

// vymazání plochy v dialogovém módu
	RECT rc;
	rc.left = 0;
	rc.right = item->ClientWidth;
	rc.top = 0;
	RPwinitem = 0;

	if ((DialogMode && !DialogGraph) || (item != &Win[0]))
	{
		rc.bottom = item->ClientHeight;

#ifndef _MINI
		if (D3D)
		{
			RPfill3(rc);
		}
		else
#endif // _MINI

		{
			RPfill2(rc);
		}
	}
	else
	{

// vymazání plochy nahoøe
		rc.bottom = DispTop;
#ifndef _MINI
		if (D3D)
		{
			RPfill3(rc);
		}
		else
#endif // _MINI

		{
			RPfill2(rc);
		}

// vymazání plochy dole
		rc.top = DispTop + DispHeight;
		rc.bottom = ClientHeight;
#ifndef _MINI
		if (D3D)
		{
			RPfill3(rc);
		}
		else
#endif // _MINI

		{
			RPfill2(rc);
		}

// vymazání plochy vlevo
		rc.bottom = rc.top;
		rc.top = 0;
		rc.right = DispLeft;
#ifndef _MINI
		if (D3D)
		{
			RPfill3(rc);
		}
		else
#endif // _MINI

		{
			RPfill2(rc);
		}

// vymazání plochy vpravo
		rc.left = DispLeft + DispWidth;
		rc.right = ClientWidth;
#ifndef _MINI
		if (D3D)
		{
			RPfill3(rc);
		}
		else
#endif // _MINI

		{
			RPfill2(rc);
		}

// vymazání podkladu rámeèkù
		if (DialogMode)
		{
			COLORREF oldcolor = RPcolor;
			RPcolor = item->FontBack;

			int i = Win.Max() - 1;
			WINITEM* itm = Win.Data() + i;

			for (; i >= 0; i--)
			{
				if (Win.IsValid(i) && (itm->Typ == WINITEM_GROUP) && (itm->Parent == 0))
				{
					rc.left = itm->Left;
					rc.top = itm->Top;
					rc.right = rc.left + itm->Width;
					rc.bottom = rc.top + itm->Height;
#ifndef _MINI
					if (D3D)
					{
						RPfill3(rc);
					}
					else
#endif // _MINI

					{
						RPfill2(rc);
					}
				}
				itm--;
			}

			RPcolor = oldcolor;
		}
	}

// zobrazení nakresleného
	PlatPresent();

// požadavek k pøekreslení celého okna
	AktLeft = 0;				// levý okraj k pøekreslení
	AktTop = 0;					// horní okraj k pøekreslení
	AktRight = Width;			// pravý okraj k pøekreslení
	AktBottom = Height;			// spodní okraj k pøekreslení

// pøekreslení okna
	if (AktBuf != NULL)	ReDisp();		// pøekreslení okna
}


/////////////////////////////////////////////////////////////////////////////
// zjištìní pøíští fáze sprajtu (pro promìnnou fáze sprajtu)

int SpriteNextFaze(int index)
{
// adresa sprajtu
	CSprite* sprite = &Sprite[index];

// pøíští fáze
	int faze = sprite->FazeNext();
	if ((DWORD)faze < (DWORD)sprite->Faze()) return faze;

// aktuální fáze
	faze = sprite->FazeN();

// test, zda je sprajt v pohybu
	if (sprite->Moving())
	{

// test, zda bude dokonèen pohyb
		if (sprite->KrokCit() <= 0)
		{

// dokonèení pohybu
			if (faze >= sprite->Klid())
			{
				faze = faze - sprite->Klid();
			}
			faze = (faze+1) % sprite->Klid();
		}
		else

// pokraèování pohybu
		{
			faze = faze + 1;
			if (faze >= sprite->Faze())
			{
				faze = sprite->Klid();

				if (faze >= sprite->Faze())
				{
					faze = 0;
				}
			}
		}
	}
	else
	{

// obsluha pohybu sprajtù v klidu
		if (sprite->Klid() > 1)
		{
			faze = (faze + 1) % sprite->Klid();
		}
	}

	return faze;
}


/////////////////////////////////////////////////////////////////////////////
// obsluha èasovaèe

void BackTimer()
{
// zneplatnìní informací o myši
	MouseValid = false;

// zneplatnìní informací o joysticku
	for (int k = MAXJOYSTICK-1; k >= 0; k--)
	{
		JoystickValid[k] = false;
		JoystickNext[k]--;
	}

// obsluha pøehrávání zvuku na pozadí
	PlaySoundBack();

// obsluha hudby na pozadí
	PlayMusicBack();

// obsluha CD na pozadí
	PlayCDBack();

// uzavøení souborù
	if (FileCloseTime > 0)
	{
		FileCloseTime--;
		if (FileCloseTime == 0) FileClose();
	}


// v Pauze konec
	if (Pause) return;

// obsluha pohybu sprajtù
	for (int i = SpriteMoving.Num()-1; i >= 0; i--)
	{

// pøíprava parametrù sprajtu
		int index = SpriteMoving[i];
		CSprite* sprite = &Sprite[index];
//		SPRITEDATA* spritedata = sprite->Data();

// èítání èasu pro další fázi pohybu
		if (sprite->TimerDec())
		{

// zajištìní vymazání sprajtu na staré pozici
			SpriteClear(index);

// èítání krokù pro dokonèení pohybu
			if (sprite->KrokDec())
			{

// dokonèení pohybu
				sprite->AktX(sprite->CilX());
				sprite->X(Round(sprite->AktX()*ICONWIDTH));
				sprite->AktY(sprite->CilY());
				sprite->Y(Round(sprite->AktY()*ICONHEIGHT));

				if ((DWORD)sprite->FazeNext() < (DWORD)sprite->Faze())
				{
					sprite->FazeN(sprite->FazeNext());
					sprite->FazeNext(-1);
				}
				else
				{
					if (sprite->FazeN() >= sprite->Klid())
					{
						sprite->FazeN(sprite->FazeN() - sprite->Klid());
					}
					sprite->FazeN((sprite->FazeN()+1) % sprite->Klid());
				}

				if (sprite->Klid() > 1) SpriteKlid.Add(index);

				SpriteMoving.DelItem(i);
				sprite->Moving(false);
			}
			else

// pokraèování pohybu
			{
				sprite->AktX(sprite->AktX() + sprite->dX());
				sprite->X(Round(sprite->AktX()*ICONWIDTH));
				sprite->AktY(sprite->AktY() + sprite->dY());
				sprite->Y(Round(sprite->AktY()*ICONHEIGHT));
				
				sprite->Timer((sprite->Delay() + 22)/55);

				if ((DWORD)sprite->FazeNext() < (DWORD)sprite->Faze())
				{
					sprite->FazeN(sprite->FazeNext());
					sprite->FazeNext(-1);
				}
				else
				{
					sprite->FazeN(sprite->FazeN() + 1);
					if (sprite->FazeN() >= sprite->Faze())
					{
						sprite->FazeN(sprite->Klid());

						if (sprite->FazeN() >= sprite->Faze())
						{
							sprite->FazeN(0);
						}
					}
				}
			}

// požadavek k pøekreslení sprajtu
			AktSprite(index);
		}
	}

// obsluha pohybu sprajtù v klidu
	for (int j = SpriteKlid.Num()-1; j >= 0; j--)
	{

// pøíprava parametrù sprajtu
		int index = SpriteKlid[j];
		CSprite* sprite = &Sprite[index];
//		SPRITEDATA* spritedata = sprite->Data();

// zahájení pohybu v klidu
		if (!sprite->KlidMove())
		{
			sprite->KlidMove(true);
			sprite->Timer((sprite->Delay() + 22)/55);
		}
		else
		{

// èítání èasu pro další fázi pohybu
			if (sprite->TimerDec())
			{

// zajištìní vymazání sprajtu na pozici (a zajištìní pøekreslení)
				SpriteClear(index);

// posun fáze
				if ((DWORD)sprite->FazeNext() < (DWORD)sprite->Faze())
				{
					sprite->FazeN(sprite->FazeNext());
					sprite->FazeNext(-1);
				}
				else
				{
					sprite->FazeN((sprite->FazeN() + 1) % sprite->Klid());
				}
				sprite->Timer((sprite->Delay() + 22)/55);
			}
		}
	}

// èítání time-out pøekreslení displeje
	ReDispOut--;
	if (ReDispOut <= 0) ReDisp();
}


/////////////////////////////////////////////////////////////////////////////
// nastavení pøesmykaèe klávesnice

void SetKeyState(int index, bool state)
{
// the lock keys of the keyboard are not set on the port
}


/////////////////////////////////////////////////////////////////////////////
// test èasovaèe

BOOL TestTimer()
{
	return PlatTickPending();
}

/////////////////////////////////////////////////////////////////////////////
// naètení souøadnic myši

void GetAktMousePos()
{
	if (!MouseValid)
	{
		int x = 0;
		int y = 0;
		PlatMousePos(&x, &y);
		MouseMain.x = x;
		MouseMain.y = y;
		MouseScreen = MouseMain;

// souøadnice v oknì programu
		if (DialogParent != 0)
		{
			MouseMain.x -= Win[DialogParent].Left;
			MouseMain.y -= Win[DialogParent].Top;
		}
		MouseValid = true;
	}

	if ((DialogMode && !DialogGraph) || (DialogParent != 0))
	{
		MouseX = (double)MouseMain.x / ICONWIDTH;
		MouseY = (double)(Win[DialogParent].ClientHeight - 1 - MouseMain.y) / ICONHEIGHT;
	}
	else
	{
		MouseX = (MouseMain.x - DispLeft) / Meritko / ICONWIDTH;
		MouseY = (DispHeight - 1 - (MouseMain.y - DispTop)) / Meritko / ICONHEIGHT;
	}
}

/////////////////////////////////////////////////////////////////////////////
// èekání na signál od èasovaèe s obsluhou zpráv

void WaitTimer(bool wait)
{
// první obsluha èasovaèe, je-li požadováno èekání na hodiny
	if (wait) 
	{
		BackTimer();
		ReDisp();

// èekání na signál od èasovaèe (platformní vrstva zatím obsluhuje události okna)
		int ev = PlatPump(true);

		if (ev & PLAT_QUIT)
		{
			Break |= BREAKPROG;
			return;
		}

		if (ev & PLAT_TICK) WhileOut = WHILEOUT;
	}

// obsluha zbylých událostí
	int ev = PlatPump(false);

// obsluha èasovaèe
	if (ev & PLAT_TICK)
	{
		BackTimer();
		WhileOut = WHILEOUT;
	}

// ukonèení programu uzavøením okna
	if (ev & PLAT_QUIT)
	{
		Break |= BREAKPROG;
		return;
	}

// naètení souøadnic myši
	GetAktMousePos();

// inicializace koprocesoru
	FPUDouble();
}


/////////////////////////////////////////////////////////////////////////////
// èekání po zadanou dobu (poèet impulsù 55 ms)

void _fastcall TimeWait(int count)
{
	for (; ((count > 0) || Pause) && (Break == 0); count--)
	{
		WaitTimer(true);
	}
};


/////////////////////////////////////////////////////////////////////////////
// provádìní programu

void Exec()
{
#ifndef _MINI

// pøíprava konfiguraèních parametrù
	CString prog = ExeFileName;
	int pos = prog.RevFind('\\');
	if (pos < 0) pos = prog.RevFind('/');
	if (pos < 0) pos = prog.RevFind(':');
	if (pos >= 0) prog = prog.Right(prog.Length() - pos - 1);
	pos = prog.RevFind('.');
	if (pos >= 0) prog.Delete(pos);
	prog.LowerCase();
	TCHAR znak = prog.Get(0);
	if ((znak >= 'a') && (znak <= 'z'))
	{
		znak += ('A' - 'a');
		prog.Set(0, znak);
	}

	REGSubkey += prog;

// konfiguraèní soubor je ve složce programu (jméno programu .ini)
	INIFile.GetAktDir();
	if ((INIFile.LastChar() != '\\') && (INIFile.LastChar() != '/')) INIFile += '/';
	INIFile += prog;
	INIFile += ".ini";

#endif // _MINI

// pøíprava tabulky fontù (vlastní vykreslování písma je v platformní vrstvì)
	FontTab = (FONTITEM*)MemGet(FONTTABSIZE * sizeof(FONTITEM));
	MemFill(FontTab, FONTTABSIZE * sizeof(FONTITEM), 0);
	for (int ii = 0; ii < FONTTABSIZE; ii++)
	{
		FontTab[ii].UserFont.Init();
		FontTab[ii].CharSet = DEFAULT_CHARSET;
	}

	FontDefault = (void*)(intptr_t)3;				// tuèný standardní font

// standardní font tuèný
	FontTab[2].Bold = true;
	FontTab[2].Font = FontDefault;
	FontTab[2].Used = 0x40000000;

// standardní font normal
	FontTab[0].Font = (void*)(intptr_t)1;
	FontTab[0].Used = 0x40000000;

// standardní font fixed normal
	FontTab[1].Font = (void*)(intptr_t)2;
	FontTab[1].Fixed = true;
	FontTab[1].Used = 0x40000000;

// standardní font fixed tuèný
	FontTab[3].Font = (void*)(intptr_t)4;
	FontTab[3].Bold = true;
	FontTab[3].Fixed = true;
	FontTab[3].Used = 0x40000000;

	int i;

#ifndef _MINI
// pøíprava implicitního jména aplikace
	DDEDefApp = AktCaptionText;
#endif // _MINI

// inicializace informací o ploše
	ExecInitMap();

// inicializace bufferù zvuku
	for (i = 0; i < SOUNDBUFFERU; i++)
	{
		SoundBuf[i] = (BYTE*)MemGet(SOUNDBUFSIZE);
	}

	SoundChan = (SOUNDCHAN*)MemGet(MAXSOUNDKANALU * sizeof(SOUNDCHAN));
	MemFill(SoundChan, MAXSOUNDKANALU * sizeof(SOUNDCHAN), 0);
	for (i = 0; i < MAXSOUNDKANALU; i++)
	{
		SoundChan[i].Sound.Init();
	}

	for (i = 0; i < MAXJOYSTICK; i++)
	{
		JoystickNext[i] = -1;
		JoystickValid[i] = false;
		JoystickOldX[i] = -0x7fe00000;
		JoystickOldY[i] = -0x7fe00000;
		JoystickOldZ[i] = -0x7fe00000;
	}

#ifndef _MINI
// inicializace 3D grafiky
	Init3D();
#endif // _MINI

// zapnutí sprajtu 0 (Petøík)
	SetSpriteVisible(0, true);

// požadavek k pøekreslení okna
	AktAllIcon();				// aktualizovat všechny ikony

// the memory pointers of the programs start in the harmless buffer
	DLLMemoryRead = VMemPtr(0);
	DLLMemoryWrite = VMemPtr(0);

// inicializace èasovaèe
	PlatSetTimer(TimerConst);

// obsluha hlavní funkce
	ExecItem = ProgBuf + ProgStart;	// startovací adresa
	if (ProgNum > 0) FCommand();

// uzavøení souborù
	FileClose();

// zastavení pøehrávání zvukù
	PlaySoundStop();

// zastavení pøehrávání hudby
	MusicStop();

// uzavøení zvuku
	TermDirectSound();

#ifndef _MINI
// zrušení seznamu aplikací DDE
	DDEAppListTerm();

	DeSelectD3DDev();
#endif // _MINI

// ukonèení celoobrazovkového módu
	SetFullScreen(false);

#ifndef _MINI
	D3TermAll();
#endif // _MINI

// uzavøení okna (pokud ještì nebylo uzavøeno zvenku)
	PlatCloseWindow();

// zrušení èasovaèe
	PlatKillTimer();

// zrušení bufferu zvukových kanálù
	for (i = 0; i < MAXSOUNDKANALU; i++)
	{
		SoundChan[i].Sound.Term();
	}
	MemFree(SoundChan);

// zrušení fontù
	for (i = 0; i < FONTTABSIZE; i++)
	{
		FontTab[i].UserFont.Term();
	}
	MemFree(FontTab);
}
