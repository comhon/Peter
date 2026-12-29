#include "Main.h"

/***************************************************************************\
*																			*
*						Provádění programu - zvuk							*
*																			*
\***************************************************************************/

// The original played the sound through the Windows waveOut (and DirectSound, which is not used here).  The mixing of the
// channels is the program's own; the finished buffers go to the platform (PlatAudio*), which plays them in order.

// obsluha přehrávání zvuku
bool		WaveOut = false;				// zvukové výstupní zařízení je otevřeno
BYTE*		SoundBuf[SOUNDBUFFERU];			// zvukové buffery
int			SoundKanalu = 0;				// počet aktivních zvukových kanálů
SOUNDCHAN*	SoundChan;						// buffer zvukových kanálů
int			SoundError = -1;				// povolení opakovaného otevření zvuku (při < 0)
bool		WaveFormatPCM = true;			// je přehráván formát PCM (vlastní obsluha)
char*		WaveData2 = NULL;				// ukazatel dat pro nestandardní formát
int			WaveSize2 = 0;					// čítač dat pro nestandardní formát
int			WaveLoop = 1;					// čítač opakování pro nestandardní formát
CSound		Sound2;							// přehrávaný nestandardní zvuk, naposledy zadaný zvuk
CSound		SoundDec;						// rozbalený nestandardní zvuk (PCM)
double		WaveBeg2 = 0;					// posunutý offset pro nestandardní formát (sekund)
bool		SoundPausing = false;			// příznak pauzy zvuku
int			SoundBlokSize = 1024;			// zarovnávání velikosti bloku nestandardního formátu
int			BytesPerSec = 22050;			// přenosová rychlost pro nestandardní formát
int			SoundBufSize = SOUNDBUFSIZE;	// velikost bufferu nestandardního formátu
WORD		SoundID = 0;					// rozlišovací kód zvuku

/***************************************************************************\
*																			*
*								obsluha zvuku								*
*																			*
\***************************************************************************/

/////////////////////////////////////////////////////////////////////////////
// deinicializace zvuku

void TermDirectSound()
{
	PlatAudioClose();
	WaveOut = false;
}

/////////////////////////////////////////////////////////////////////////////
// otevření zvukového kanálu

void PlaySoundOpen(CSound sound, int loop, bool stop, double volume, double balance, double speed)
{
// kontrola velikosti dat
	if (sound.Size() <= 0) return;

// korekce počtu opakování
	if ((loop < 1) || (loop > 100000)) loop = BigInt;

// zastavení přehrávání, bude-li nebo byl-li jiný formát než PCM
	if (!WaveFormatPCM || (sound.Format() != WAVE_FORMAT_PCM))
	{
		PlaySoundStop();
	}

// obsluha nestandardního formátu (rozbalí se na PCM a přehraje se přímo)
	if (sound.Format() != WAVE_FORMAT_PCM)
	{

// povolení otevření zvuku
		if (SoundError > 0) return;

// rozbalení zvuku
		CSound dec = sound;
		dec.DeComp();

		if ((dec.Format() != WAVE_FORMAT_PCM) ||
			(dec.Size() <= dec.SizeHead()) ||
			!PlatAudioOpen(dec.Samples(), dec.Channels(), dec.Bits()))
		{
			SoundError = SOUNDERRORWAIT;
			return;
		}

// příznak přehrávání zvuku
		WaveOut = true;
		WaveFormatPCM = false;
		Sound2 = sound;
		SoundDec = dec;

// příprava zarovnávání dat a velikosti bufferu
		BytesPerSec = dec.DataRate();
		SoundBlokSize = dec.Align();
		if (BytesPerSec <= 2) BytesPerSec = 2;
		if (SoundBlokSize < 2) SoundBlokSize = 2;
		SoundBufSize = (SOUNDBUFSIZE + SoundBlokSize-1) / SoundBlokSize * SoundBlokSize;

// příprava ukazatelů dat
		WaveBeg2 = 0;
		WaveLoop = loop;
		WaveData2 = (char*)dec.DataData() + dec.SizeHead();
		WaveSize2 = dec.Size() - dec.SizeHead();
		if (WaveSize2 < 0)
		{
			WaveSize2 = 0;
			WaveLoop = 0;
		}
		return;
	}

// bude formát PCM
	WaveFormatPCM = true;
	Sound2 = sound;

// odpauzování
	SoundPause(false);

// příprava balance
	if (balance < -1) balance = -1;
	if (balance > 1) balance = 1;
	
	double left = 1;
	double right = 1;
	if (balance > 0)
	{
		left = 1 - balance;
	}
	else
	{
		right = 1 + balance;
	}

// příprava hlasitosti
	volume = fabs(volume);
	if (volume > 1) volume = 1;
	left *= volume;
	right *= volume;

// rychlost přehrávání v bajtech na vzorek
	speed = fabs(speed);
	double speedB = speed * sound.DataRate() / SOUNDOUTRATE;
	if (speedB >= sound.Size()) speedB = sound.Size();

// příprava proměnných k prohledání tabulky kanálů
	int i = MAXSOUNDKANALU;			// čítač testovaných kanálů
	int cit = SoundKanalu;			// čítač zbylých aktivních kanálů
	int min = BigInt;				// velikost dat volného kanálu
	int index = 0;					// index nalezeného volného kanálu
	SOUNDCHAN* sndchan = SoundChan;	// ukazatel kanálů

// nalezení zvuku, zda je již přehráván, nalezení nejstaršího zvuku
	for (; (i > 0) && (cit > 0); i--)
	{
		if (sndchan->Num > 0)
		{
			cit--;

			if ((sndchan->Sound == sound) && (sndchan->SoundID == SoundID))
			{

// při zastavení přehrávání zvuku inicializace od začátku zvuku
				if (stop)
				{
					sndchan->Offset = 0;
				}

// nastavení nových parametrů zvuku
				sndchan->Left = left;
				sndchan->Right = right;
				sndchan->SpeedB = speedB;
				sndchan->Loop = loop;

				return;
			}
		}

// nalezení volného kanálu (s nejmenšími zbylými daty)
		if (sndchan->Num == 0)
		{
			if (min > 0)
			{
				index = MAXSOUNDKANALU-i;
				min = 0;
			}
		}
		else
		{
			int nn = sndchan->Num - Round(sndchan->Offset);

			if (nn < min)
			{
				index = MAXSOUNDKANALU-i;
				min = nn;
			}
		}

// zvýšení ukazatele v bufferu
		sndchan++;
	}

// korekce volného kanálu, je-li k dispozici nějaký nepoužitý kanál
	if ((i > 0) && (SoundChan[index].Num > 0)) index = MAXSOUNDKANALU-i;

// zvýšení čítače kanálů, pokud byl kanál volný
	sndchan = SoundChan + index;
	if (sndchan->Num == 0) SoundKanalu++;

// nastavení ukazatelů pro nový kanál
	sndchan->Num = sound.Size();
	sndchan->Data = sound.DataData();
	sndchan->Left = left;
	sndchan->Right = right;
	sndchan->Offset = 0;
	sndchan->SpeedB = speedB;
	sndchan->Loop = loop;
	sndchan->Sound = sound;
	sndchan->SoundID = SoundID;

// otevření výstupního zařízení
	if (!WaveOut)
	{

// povolení otevření zvuku
		if (SoundError > 0) return;

		if (!PlatAudioOpen(SOUNDOUTRATE, 2, 16))
		{
			sndchan->Num = 0;
			SoundKanalu = 0;
			SoundError = SOUNDERRORWAIT;
			return;
		}
		WaveOut = true;
	}
}


/////////////////////////////////////////////////////////////////////////////
// uzavření zvukového kanálu

void PlaySoundClose(CSound sound)
{
// nestandardní zvuk
	if (!WaveFormatPCM)
	{
		if (Sound2 == sound)
		{
			PlaySoundStop();
		}
		return;
	}

// příprava proměnných k prohledání tabulky kanálů
	int i = MAXSOUNDKANALU;			// čítač testovaných kanálů
	int cit = SoundKanalu;			// čítač zbylých aktivních kanálů
	SOUNDCHAN* sndchan = SoundChan;	// ukazatel kanálů

// nalezení zvuku
	for (; (i > 0) && (cit > 0); i--)
	{
		if (sndchan->Num > 0)
		{
			cit--;

			if ((sndchan->Sound == sound) && (sndchan->SoundID == SoundID))
			{

// zrušení zvuku v kanálu
				sndchan->Num = 0;
				sndchan->Sound.Empty();
				SoundKanalu--;
				return;
			}
		}

// zvýšení ukazatele v bufferu
		sndchan++;
	}
}


/////////////////////////////////////////////////////////////////////////////
// nastavení pozice přehrávání zvuku (v sekundách)

void SetSoundPos(double pos)
{
// v pauze se pozice nenastavuje
	if (SoundPausing) return;

// korekce pozice
	if (pos < 0) pos = 0;

// pozice zvuku v nestandardním formátu
	if (!WaveFormatPCM)
	{

// zvuk není přehráván
		if (!WaveOut) return;

		int total = SoundDec.Size() - SoundDec.SizeHead();
		double len = (double)total / BytesPerSec;							// délka zvuku celkem (v sekundách)
		if (pos > len) pos = len;											// omezení maximální pozice

		int n = Round(BytesPerSec * pos + SoundBlokSize/2) / SoundBlokSize * SoundBlokSize;		// nový offset zarovnaný na blok
		if (n < 0) n = 0;
		if (n > total) n = total;											// omezení offsetu
	
		WaveData2 = (char*)SoundDec.DataData() + SoundDec.SizeHead() + n;	// nová adresa dat
		WaveSize2 = total - n;												// nová velikost dat
		WaveBeg2 = (double)n / BytesPerSec;									// fiktivní offset začátku skladby

		if (WaveSize2 < 0)
		{
			WaveSize2 = 0;
			WaveLoop = 0;
		}

		PlatAudioReset();													// zahodí se naplánovaná data
		return;
	}

// pozice zvuku ve standardním formátu
	int i = MAXSOUNDKANALU;			// čítač testovaných kanálů
	int cit = SoundKanalu;			// čítač zbylých aktivních kanálů
	SOUNDCHAN* sndchan = SoundChan;	// ukazatel kanálů

	for (; (i > 0) && (cit > 0); i--)
	{
		if (sndchan->Num > 0)
		{
			cit--;
			if ((sndchan->Sound == Sound2) && (sndchan->SoundID == SoundID))
			{
				double len = (double)(Sound2.Size()) / Sound2.DataRate();
				if (pos > len) pos = len;
				int n = Round(Sound2.DataRate() * pos);
				if (n > Sound2.Size()) n = Sound2.Size();
				sndchan->Offset = (n & ~(Sound2.Align()-1));
				return;
			}
		}
		sndchan++;
	}
	return;
}


/////////////////////////////////////////////////////////////////////////////
// zjištění pozice přehrávání zvuku

double GetSoundPos()
{
// pozice zvuku v nestandardním formátu
	if (!WaveFormatPCM)
	{
		if (!WaveOut) return 0;
		return ((double)PlatAudioPosition() / SoundDec.Samples()) + WaveBeg2;
	}

// obsluha naposledy zadaného zvuku
	int i = MAXSOUNDKANALU;			// čítač testovaných kanálů
	int cit = SoundKanalu;			// čítač zbylých aktivních kanálů
	SOUNDCHAN* sndchan = SoundChan;	// ukazatel kanálů

	for (; (i > 0) && (cit > 0); i--)
	{
		if (sndchan->Num > 0)
		{
			cit--;
			if ((sndchan->Sound == Sound2) && (sndchan->SoundID == SoundID))
			{
				int n = Round(sndchan->Offset);
				if (n < 0) n = 0;
				if (n > Sound2.Size()) n = Sound2.Size();
				return ((double)n / Sound2.DataRate());
			}
		}
		sndchan++;
	}
	return 0;
}


/////////////////////////////////////////////////////////////////////////////
// zastavení přehrávání zvuků

void PlaySoundStop()
{
// je výstupní zařizení otevřeno?
	if (WaveOut)
	{
		PlatAudioClose();
		WaveOut = false;
	}

// uvolnění všech kanálů
	SOUNDCHAN* sndchan = SoundChan;	// ukazatel kanálů
	for (int i = MAXSOUNDKANALU; i > 0; i--)
	{
		sndchan->Num = 0;
		sndchan->Sound.Empty();
		sndchan++;
	}
	Sound2.Empty();
	SoundDec.Empty();
	SoundKanalu = 0;
	WaveSize2 = 0;
	WaveLoop = 0;
	SoundPausing = false;
}


/////////////////////////////////////////////////////////////////////////////
// pauza přehrávání zvuku

void SoundPause(bool pause)
{
	if (WaveOut && (pause != SoundPausing))
	{
		SoundPausing = pause;
		PlatAudioPause(pause);
	}
}


/////////////////////////////////////////////////////////////////////////////
// zápis zvuku do bufferu (vrací počet zapsaných vzorků, tj. v násobcích 4 bajtů)

int _fastcall SoundWriteBuf(SOUNDCHAN* snd, short* dst, int num)
{
#define MAXDATA 0x7fff

// čítač uložených vzorků
	int result = 0;

// velikost bufferu
	int n = snd->Num;

// adresa bufferu
	BYTE* src = snd->Data;

// hlasitost kanálů
	double left = snd->Left;
	double right = snd->Right;

// offset dat
	double offset = snd->Offset;

// rychlost dat
	double speedB = snd->SpeedB;

// příznak typu zvuku
	int typ = 0;

#define SOUND8BIT	0
#define SOUND16BIT	1
	if (snd->Sound.Bits() == 16) typ |= SOUND16BIT;
	
#define SOUNDMONO	0
#define SOUNDSTEREO	2
	if (snd->Sound.Stereo()) typ |= SOUNDSTEREO;

// rozlišení typu zvuku
	switch (typ)
	{
	case SOUND8BIT | SOUNDMONO:
		for (; num > 0; num--)
		{
			int off = Round(offset);

			if ((DWORD)off < (DWORD)n)
			{
				int data0 = (short)(char)(src[off] - 128) * 256;

				int data = Round(data0 * left) + dst[0];
				if (data > MAXDATA) data = MAXDATA;
				if (data < -MAXDATA) data = -MAXDATA;
				dst[0] = (short)data;

				data = Round(data0 * right) + dst[1];
				if (data > MAXDATA) data = MAXDATA;
				if (data < -MAXDATA) data = -MAXDATA;
				dst[1] = (short)data;

			}
			else
			{
				break;
			}

			dst++;
			dst++;

			result++;
			offset += speedB;
		}
		break;

	case SOUND8BIT | SOUNDSTEREO:
		for (; num > 0; num--)
		{
			int leftoff = Round(offset) & ~1;
			if ((DWORD)leftoff < (DWORD)n)
			{
				int data = Round(((short)(char)(src[leftoff] - 128)
							* 256) * left) + *dst;
				if (data > MAXDATA) data = MAXDATA;
				if (data < -MAXDATA) data = -MAXDATA;
				*dst = (short)data;
			}
			dst++;

			int rightoff = leftoff | 1;
			if ((DWORD)rightoff < (DWORD)n)
			{
				int data = Round(((short)(char)(src[rightoff] - 128)
							* 256) * right) + *dst;
				if (data > MAXDATA) data = MAXDATA;
				if (data < -MAXDATA) data = -MAXDATA;
				*dst = (short)data;
			}
			else
			{
				if ((DWORD)leftoff >= (DWORD)n) break;
			}
			dst++;

			result++;
			offset += speedB;
		}
		break;

	case SOUND16BIT | SOUNDMONO:
		n--; if (n <= 0) break;

		for (; num > 0; num--)
		{
			int off = Round(offset) & ~1;
			if ((DWORD)off < (DWORD)n)
			{
				int data = Round(*(short*)(src + off) * left) + dst[0];
				if (data > MAXDATA) data = MAXDATA;
				if (data < -MAXDATA) data = -MAXDATA;
				dst[0] = (short)data;

				data = Round(*(short*)(src + off) * right) + dst[1];
				if (data > MAXDATA) data = MAXDATA;
				if (data < -MAXDATA) data = -MAXDATA;
				dst[1] = (short)data;
			}
			else
			{
				break;
			}
			dst++;
			dst++;

			result++;
			offset += speedB;
		}
		break;

	case SOUND16BIT | SOUNDSTEREO:
		n--; if (n <= 0) break;

		for (; num > 0; num--)
		{
			int leftoff = Round(offset) & ~3;
			if ((DWORD)leftoff < (DWORD)n)
			{
				int data = Round(*(short*)(src + leftoff) * left) + *dst;
				if (data > MAXDATA) data = MAXDATA;
				if (data < -MAXDATA) data = -MAXDATA;
				*dst = (short)data;
			}
			dst++;

			int rightoff = leftoff + 2;
			if ((DWORD)rightoff < (DWORD)n)
			{
				int data = Round(*(short*)(src + rightoff) * right) + *dst;
				if (data > MAXDATA) data = MAXDATA;
				if (data < -MAXDATA) data = -MAXDATA;
				*dst = (short)data;
			}
			else
			{
				if ((DWORD)leftoff >= (DWORD)n) break;
			}
			dst++;

			result++;
			offset += speedB;
		}
		break;

	default:
		ASSERTERROR;
	}

	snd->Offset = offset;
	return result;
}


/////////////////////////////////////////////////////////////////////////////
// obsluha přehrávání zvuku na pozadí

void PlaySoundBack()
{
// čítač povolení otevření zvuku
	SoundError--;

	if (SoundPausing) return;

// obsluha nestandardního formátu
	if (!WaveFormatPCM)
	{

// test, zda probíhá zvukový výstup
		if (WaveOut)
		{

// ukončení přehrávání
			if ((WaveSize2 <= 0) && (WaveLoop <= 0) && (PlatAudioPending() <= 0))
			{
				PlaySoundStop();
				return;
			}
		
// předání dat zařízení
			while (((WaveSize2 > 0) || (WaveLoop > 0)) && (PlatAudioPending() < SOUNDBUFFERU))
			{
				int size = WaveSize2;
				if (size > SoundBufSize) size = SoundBufSize;
				if (size > 0) PlatAudioWrite(WaveData2, size);
				WaveSize2 -= size;
				WaveData2 += size;

// obsluha opakování zvuku
				if (WaveSize2 <= 0)
				{
					WaveLoop--;
					if (WaveLoop > 0)
					{
						WaveData2 = (char*)SoundDec.DataData() + SoundDec.SizeHead();		// nová adresa dat
						WaveSize2 = SoundDec.Size() - SoundDec.SizeHead();					// nová velikost dat
						WaveBeg2 = 0;														// fiktivní offset začátku skladby
						if (WaveSize2 <= 0) WaveLoop = 0;
					}
				}
			}
		}
		return;
	}

// test, zda jsou nějaké aktivní kanály (a příp. uzavření výstupu)
	if (SoundKanalu <= 0)
	{
		if (WaveOut)
		{
			if (PlatAudioPending() > 0) return;
			PlaySoundStop();
		}
		return;
	}

	if (!WaveOut) return;

// naplnění volných bufferů
	for (int b = SOUNDBUFFERU; (b > 0) && (SoundKanalu > 0) && (PlatAudioPending() < SOUNDBUFFERU); b--)
	{

// adresa dat bufferu
		BYTE* buf = SoundBuf[SOUNDBUFFERU-b];

// vymazání bufferu
		MemFill(buf, SOUNDBUFSIZE, 0);

// příprava proměnných k prohledání tabulky kanálů
		int cit = SoundKanalu;			// čítač zbylých aktivních kanálů
		int i = MAXSOUNDKANALU;			// čítač testovaných kanálů
		SOUNDCHAN* sndchan = SoundChan;	// ukazatel kanálů

// nalezení aktivního zvukového kanálu
		for (; (i > 0) && (cit > 0) && !Pause; i--)
		{
			if (sndchan->Num > 0)
			{
				cit--;

// zápis dat do bufferu
				int num = SOUNDBUFSIZE/4;
				short* buf2 = (short*)buf;

				int n = SoundWriteBuf(sndchan, buf2, num);

				num -= n;
				buf2 += n*2;

// ukončení zvuku
				while ((DWORD)Round(sndchan->Offset) >= (DWORD)sndchan->Num)
				{
					sndchan->Loop--;

					if (sndchan->Loop > 0)
					{
						sndchan->Offset = 0;

						if (num > 0)
						{
							n = SoundWriteBuf(sndchan, buf2, num);
							num -= n;
							buf2 += n*2;
						}
						else
						{
							break;
						}
					}
					else
					{
						SoundKanalu--;
						sndchan->Sound.Empty();
						sndchan->Num = 0;
						break;
					}
				}
			}

// zvýšení ukazatele v bufferu kanálů
			sndchan++;
		}

// předání bufferu přehrávacímu zařízení
		PlatAudioWrite(buf, SOUNDBUFSIZE);
	}
}
	

/***************************************************************************\
*																			*
*									funkce									*
*																			*
\***************************************************************************/

/////////////////////////////////////////////////////////////////////////////
// funkce s návratem zvuku

void _fastcall FSoundFunc(CSound& sound)
{
// úschova indexu volané funkce
	int data = ExecItem[-1].Data;

// úschova indexu proměnné s návratovou hodnotou
	int res = ExecItem[-1].List;

// inicializace lokálních proměnných
	FCommand();

// úschova ukazatele programu
	EXECITEM* oldexe = ExecItem;

// nová adresa programu
	ExecItem = ProgBuf + data;

// kontrola hloubky vnoření
	Hloubka--;
	if (Hloubka >= 0)
	{

// vyvolání funkce
		FCommand();
	}
	Hloubka++;

// návrat adresy programu
	ExecItem = oldexe;

// zrušení požadavku o přerušení
	Break &= ~(BREAKFUNC | BREAKWHILE);

// návrat výsledku operace
	sound = Sound[Sound.Num() - res];

// zrušení lokálních proměnných
	FCommand();
}


/***************************************************************************\
*																			*
*								proměnné									*
*																			*
\***************************************************************************/

/////////////////////////////////////////////////////////////////////////////
// prázdný zvuk

void _fastcall FSoundEmpty(CSound& sound) { sound.Empty(); };


/////////////////////////////////////////////////////////////////////////////
// globální zvuk (Data = index)

void _fastcall FSoundObj(CSound& sound)
{
// index zvuku
	int inx = ExecItem[-1].Data;

// nastavení zvuku
	sound = Sound[inx];
}


/////////////////////////////////////////////////////////////////////////////
// globalní zvuk v seznamu (Data = index, List = seznam)

void _fastcall FSoundObjList(CSound& sound)
{
// index seznamu
	int list = ExecItem[-1].List;

// index zvuku, inkrementace indexu seznamu
	int inx = ExecItem[-1].Data;
	inx += List.AutoIncInx(list);

// nastavení zvuku
	sound = Sound[inx];
}


/////////////////////////////////////////////////////////////////////////////
// lokální zvuk (Data = index)

void _fastcall FSoundLoc(CSound& sound)
{
// index zvuku
	int inx = Sound.Num() - ExecItem[-1].Data;

// nastavení zvuku
	sound = Sound[inx];
}


/////////////////////////////////////////////////////////////////////////////
// lokální zvuk v seznamu (Data = index, List = seznam)

void _fastcall FSoundLocList(CSound& sound)
{
// index seznamu
	int list = List.Num() - ExecItem[-1].List;

// index zvuku, inkrementace indexu seznamu
	int inx = Sound.Num() - ExecItem[-1].Data;
	inx += List.AutoIncInx(list);

// nastavení zvuku
	sound = Sound[inx];
}


/***************************************************************************\
*																			*
*								konverze									*
*																			*
\***************************************************************************/

/////////////////////////////////////////////////////////////////////////////
// konverze na 8 bitů

void _fastcall FSoundConv8Bit(CSound& sound)
{
// načtení zvuku ke konverzi
	FSound(sound);

// konverze na 8 bitů
	sound.Conv8Bit();
}


/////////////////////////////////////////////////////////////////////////////
// konverze na 16 bitů

void _fastcall FSoundConv16Bit(CSound& sound)
{
// načtení zvuku ke konverzi
	FSound(sound);

// konverze na 16 bitů
	sound.Conv16Bit();
}


/////////////////////////////////////////////////////////////////////////////
// konverze na stereo

void _fastcall FSoundConvStereo(CSound& sound)
{
// načtení zvuku ke konverzi
	FSound(sound);

// konverze na stereo
	sound.ConvStereo();
}


/////////////////////////////////////////////////////////////////////////////
// konverze na mono

void _fastcall FSoundConvMono(CSound& sound)
{
// načtení zvuku ke konverzi
	FSound(sound);

// konverze na mono
	sound.ConvMono();
}


/////////////////////////////////////////////////////////////////////////////
// konverze na frekvenci 11025

void _fastcall FSoundConv11025(CSound& sound)
{
// načtení zvuku ke konverzi
	FSound(sound);

// konverze na frekvenci 11025
	sound.ConvRate(11025);
}


/////////////////////////////////////////////////////////////////////////////
// konverze na frekvenci 22050

void _fastcall FSoundConv22050(CSound& sound)
{
// načtení zvuku ke konverzi
	FSound(sound);

// konverze na frekvenci 22050
	sound.ConvRate(22050);
}


/////////////////////////////////////////////////////////////////////////////
// konverze na frekvenci 44100

void _fastcall FSoundConv44100(CSound& sound)
{
// načtení zvuku ke konverzi
	FSound(sound);

// konverze na frekvenci 44100
	sound.ConvRate(44100);
}

/////////////////////////////////////////////////////////////////////////////
// součet jednoho zvuku - ponechá se beze změny

void _fastcall FSoundAdd1(CSound& sound) { FSound(sound); }


/////////////////////////////////////////////////////////////////////////////
// součet zvuků (Data = počet zvuků - 1)

void _fastcall FSoundAdd(CSound& sound)
{
// příprava počtu prvků
	int i = ExecItem[-1].Data;

// načtení prvního zvuku
	if (i >= 0) FSound(sound);

// pomocný buffer zvuku
	CSound sound2;

// cyklus přes všechny zvuky
	for (; i > 0; i--)
	{

// načtení dalšího zvuku
		FSound(sound2);
		sound.Add(sound2);
	}
}


/////////////////////////////////////////////////////////////////////////////
// konverze rychlosti zvuku

void _fastcall FSoundSpeed(CSound& sound)
{
// načtení vstupního zvuku
	FSound(sound);

// načtení koeficientu převodu
	double koef = FNum();

// konverze rychlosti zvuku
	sound.ConvSpeed(koef);
}


/////////////////////////////////////////////////////////////////////////////
// tónový generátor

void _fastcall FTonGen(CSound& sound)
{
// načtení frekvence
	double freq = FNum();

// načtení délky
	double len = FNum();

// vygenerování tónu
	sound.TonGen(freq, len);
}

/////////////////////////////////////////////////////////////////////////////
// načtení zvuku ze souboru

void _fastcall FGetFileSound(CSound& sound)
{
	sound.Empty();
	sound.LoadFile();
}

/////////////////////////////////////////////////////////////////////////////
// dekomprimace zvuku

void _fastcall FSoundConvPCM(CSound& sound)
{
// načtení vstupního zvuku
	FSound(sound);

// dekomprese zvuku
	sound.DeComp();
}
