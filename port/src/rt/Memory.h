
/***************************************************************************\
*																			*
*								Obsluha paměti								*
*																			*
\***************************************************************************/


extern bool MemoryOK;			// příznak platného správce paměti

/////////////////////////////////////////////////////////////////////////////
// inicializace správce paměti

bool MemInit();


/////////////////////////////////////////////////////////////////////////////
// ukončení správce paměti

void MemTerm();


/////////////////////////////////////////////////////////////////////////////
// přidělení bloku paměti (povolena 0) (NULL=chyba)

void* MemGet(int size);


/////////////////////////////////////////////////////////////////////////////
// uvolnění bloku paměti (povoleno NULL)

void MemFree(void* adr);


/////////////////////////////////////////////////////////////////////////////
// změna velikosti bloku paměti (povolena adresa NULL i velikost 0)

void* MemSize(void* adr, int size);


/////////////////////////////////////////////////////////////////////////////
// změna velikosti bufferu prvků (zadává se reference na ukazatel a počet prvků)

// The element of a growing buffer: the buffer pointer is read after the index has been calculated, because the calculation may
// move the buffer (data[NewItem()] reads the pointer first with the current C++ rules, the original compiler did it the other
// way round).
template <class T> inline T& GrowAt(T*& base, int index) { return base[index]; }

#define MemBuf(adr, items)	*((void**)&adr) = MemSize((void*)adr, (items) * sizeof(adr[0]))






/////////////////////////////////////////////////////////////////////////////
// the memory blocks of the programs (virtual 32 bit addresses, VMem.cpp)
DWORD VMemNew(int size);
void VMemFree(DWORD addr);
DWORD VMemResize(DWORD addr, int size);
void* VMemPtr(DWORD addr);							// pointer for an address (an invalid one gives a harmless buffer)
bool VMemRange(DWORD addr, size_t bytes);			// the bytes lie in a block
DWORD VMemAddr(const void* ptr);					// the address of a pointer given by VMemPtr (0 = none)

// vícetoková inkrementace čísla LONG INT

inline void LongIncrement(LONG* num)
{
	(*num)++;
}


/////////////////////////////////////////////////////////////////////////////
// vícetoková dekrementace čísla LONG INT (vrací true = výsledek je 0)

inline BOOL LongDecrement(LONG* num)
{
	return (--(*num) == 0);
}


/////////////////////////////////////////////////////////////////////////////
// naplnění bloku paměti konstantou

inline void MemFill(void* dst, int count, char val = 0)
{
#ifdef _OPTIM
	memset(dst, val, count);
#else
	for (; count > 0; count--)
	{
		*(char*)dst = val;
		dst = (char*)dst + 1;
	}
#endif
}


/////////////////////////////////////////////////////////////////////////////
// kopie bloku dat

inline void MemCopy(void* dst, const void* src, int count)
{
#ifdef _OPTIM
	memcpy(dst, src, count);
#else
	for (; count > 0; count--)
	{
		*(char*)dst = *(char*)src;
		dst = (char*)dst + 1;
		src = (char*)src + 1;
	}
#endif
}	


/////////////////////////////////////////////////////////////////////////////
// přesun bloku dat

inline void MemMove(void* dst, const void* src, int count)
{
	if ((dst <= src) || ((char*)dst >= ((char*)src + count)))
	{
#ifdef _OPTIM
		memcpy(dst, src, count);
#else
		for (; count > 0; count--)
		{
			*(char*)dst = *(char*)src;
			dst = (char*)dst + 1;
			src = (char*)src + 1;
		}
#endif
	}
	else
	{
		dst = (char*)dst + count - 1;
		src = (char*)src + count - 1;

		for (; count > 0; count--)
		{
			*(char*)dst = *(char*)src;
			dst = (char*)dst - 1;
			src = (char*)src - 1;
		}
	}
}


/////////////////////////////////////////////////////////////////////////////
// porovnání bloku dat (true=shoda)

inline BOOL MemCompare(const void* buf1, const void* buf2, int count)
{
#ifdef _OPTIM
	return memcmp(buf1, buf2, count) == 0;
#else
	for (; ((count > 0) && (*(char*)buf1 == *(char*)buf2)); count--)
	{
		buf1 = (char*)buf1 + 1;
		buf2 = (char*)buf2 + 1;
	}
	return (count == 0);
#endif
}
