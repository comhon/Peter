
#include "Main.h"

/***************************************************************************\
*																			*
*						Provádìní programu - hudba							*
*																			*
\***************************************************************************/

#pragma optimize("t", on)			// optimalizace na maximální rychlost

// obsluha hudby
bool	MusicOpened = false;	// hudba je otevøena v platformní vrstvì
int		MusicDelka = MUSICMAXDELKA;	// délka hudby v ms
bool	MusicPlaing = false;	// pøíznak pøehrávání hudby (mùže být v pauze]
bool	MusicPausing = false;	// pøíznak pauzy hudby
bool	MusicLoop = false;		// pøíznak opakování skladby
bool	MusicEnd = false;		// pøíznak ukonèení pøehrávání

int		MusicAktPos = 0;		// aktuální pozice hudby
int		MusicStopPos = MUSICSTOPWAIT;	// èítaè pro zastavení hudby

int		MusicError = -1;		// povolení opakovaného otevøení hudby (pøi < 0)

// zahájení pøehrávání hudby
void MusicPlay(CMusic mus, bool loop)
{
// povolení otevøení hudby
	if (MusicError >= 0) return;

// zastavení pøehrávané hudby
	MusicStop();

// otevøení hudby v platformní vrstvì
	int length = 0;
	if (PlatMusicOpen(mus.DataData(), mus.Size(), &length))
	{
		MusicOpened = true;
		MusicDelka = length;
		if (MusicDelka < 1) MusicDelka = 1;
		if (MusicDelka > MUSICMAXDELKA) MusicDelka = MUSICMAXDELKA;

// pøehrátí souboru
		MusicLoop = loop;
		MusicPlaing = true;
		MusicStopPos = MUSICSTOPWAIT;

		bool oldpause = MusicPausing;

		MusicPausing = true;
		if (MusicAktPos > 0) SetMusicPos(MusicAktPos);
		if (!oldpause) MusicPause();
		return;
	}

// nastavení èítaèe pro další pokus o otevøení
	MusicError = MUSICERRORWAIT;
}


// ukonèení pøehrávání (obsluha hlášení)
void OnMusicEnd()
{
	MusicStopPos = MUSICSTOPWAIT;
	MusicError = -1;

	if (MusicPlaing)
	{
		if (MusicLoop)
		{
			MusicPausing = true;
			SetMusicPos(0);
			MusicPause();
		}
		else
		{
			MusicStop();
		}
	}
}


// nastavení pozice hudby v ms
void SetMusicPos(int pos)
{
	if (pos < 0) pos = 0;
	if (pos >= MusicDelka) pos = MusicDelka-1;
	MusicAktPos = pos;
	MusicStopPos = MUSICSTOPWAIT;

	if (MusicPlaing) PlatMusicSeek(pos);
}
 

// pauza pøehrávání
void MusicPause()
{
	MusicPausing = !MusicPausing;
	MusicStopPos = MUSICSTOPWAIT;

	if (MusicPlaing)
	{
		MusicError = -1;

		if (MusicPausing)
		{
			PlatMusicPause();
		}
		else
		{
			if (!PlatMusicPlay())
			{
				MusicPausing = true;
				MusicError = MUSICERRORWAIT;
			}
		}
	}
}


// ukonèení pøehrávání hudby (pøi volání z programu je vypnut ještì pøíznak pauzy)
void MusicStop()
{
// vypnutí pøíznaku pøehrávání
	MusicPlaing = false;
	MusicError = -1;

// uzavøení hudby
	if (MusicOpened)
	{
		PlatMusicClose();
		MusicOpened = false;
		MusicDelka = MUSICMAXDELKA;
		MusicAktPos = 0;
	}
}


// obsluha hudby na pozadí
void PlayMusicBack()
{
// èítaè povolení otevøení hudby
	MusicError--;

// ukonèení pøehrávání hudby (hlášení z platformní vrstvy)
	if (MusicPlaing && PlatMusicEnded()) MusicEnd = true;

	if (MusicEnd)
	{
		MusicEnd = false;
		OnMusicEnd();
	}

// naètení aktuální pozice hudby
	if (MusicPlaing)
	{
		int pos = PlatMusicPos();

		if (pos < 0) pos = 0;
		if (pos > MusicDelka) pos = MusicDelka;

		if (!MusicPausing && (pos > MusicDelka - 20) && (pos == MusicAktPos))
		{
			MusicStopPos--;
			if (MusicStopPos < 0) OnMusicEnd();
		}
		else
		{
			MusicAktPos = pos;
			MusicStopPos = MUSICSTOPWAIT;
		}

// nový pokus o odpauzování
		if ((MusicError == 0) && MusicPausing)
		{
			MusicPause();
		}
	}
}


/***************************************************************************\
*																			*
*									funkce									*
*																			*
\***************************************************************************/

/////////////////////////////////////////////////////////////////////////////
// funkce s návratem hudby

void _fastcall FMusicFunc(CMusic& music)
{
// úschova indexu volané funkce
	int data = ExecItem[-1].Data;

// úschova indexu promìnné s návratovou hodnotou
	int res = ExecItem[-1].List;

// inicializace lokálních promìnných
	FCommand();

// úschova ukazatele programu
	EXECITEM* oldexe = ExecItem;

// nová adresa programu
	ExecItem = ProgBuf + data;

// kontrola hloubky vnoøení
	Hloubka--;
	if (Hloubka >= 0)
	{

// vyvolání funkce
		FCommand();
	}
	Hloubka++;

// návrat adresy programu
	ExecItem = oldexe;

// zrušení požadavku o pøerušení
	Break &= ~(BREAKFUNC | BREAKWHILE);

// návrat výsledku operace
	music = Music[Music.Num() - res];

// zrušení lokálních promìnných
	FCommand();
}


/***************************************************************************\
*																			*
*								promìnné									*
*																			*
\***************************************************************************/

/////////////////////////////////////////////////////////////////////////////
// prázdná hudba

void _fastcall FMusicEmpty(CMusic& music) { music.Empty(); };


/////////////////////////////////////////////////////////////////////////////
// globální hudba (Data = index)

void _fastcall FMusicObj(CMusic& music)
{
// index hudby
	int inx = ExecItem[-1].Data;

// nastavení hudby
	music = Music[inx];
}


/////////////////////////////////////////////////////////////////////////////
// globalní hudba v seznamu (Data = index, List = seznam)

void _fastcall FMusicObjList(CMusic& music)
{
// index seznamu
	int list = ExecItem[-1].List;

// index hudby, inkrementace indexu seznamu
	int inx = ExecItem[-1].Data;
	inx += List.AutoIncInx(list);

// nastavení hudby
	music = Music[inx];
}


/////////////////////////////////////////////////////////////////////////////
// lokální hudba (Data = index)

void _fastcall FMusicLoc(CMusic& music)
{
// index hudby
	int inx = Music.Num() - ExecItem[-1].Data;

// nastavení hudby
	music = Music[inx];
}


/////////////////////////////////////////////////////////////////////////////
// lokální hudba v seznamu (Data = index, List = seznam)

void _fastcall FMusicLocList(CMusic& music)
{
// index seznamu
	int list = List.Num() - ExecItem[-1].List;

// index hudby, inkrementace indexu seznamu
	int inx = Music.Num() - ExecItem[-1].Data;
	inx += List.AutoIncInx(list);

// nastavení hudby
	music = Music[inx];
}

/////////////////////////////////////////////////////////////////////////////
// naètení hudby ze souboru

void _fastcall FGetFileMusic(CMusic& music)
{
	music.Empty();
	music.LoadFile();
}
