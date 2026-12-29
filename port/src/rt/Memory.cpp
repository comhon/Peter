#include "Main.h"

/***************************************************************************\
*																			*
*								Obsluha paměti								*
*																			*
\***************************************************************************/

// The original had its own allocator for small blocks (regions of pages obtained from the system heap, 32 bit
// addresses).  The port uses the C library: it is as fast for these purposes, it is correct on 64 bit systems and it
// can be replaced by a tracing allocator when looking for leaks.

bool MemoryOK = false;					// příznak platného správce paměti

bool MemInit()
{
	MemoryOK = true;
	return true;
}

void MemTerm()
{
	MemoryOK = false;
}

// chyba paměti
void MemErr()
{
	PlatMessage(JazykInfo[Jazyk].MemErrNadp, JazykInfo[Jazyk].MemErrText);
	Exit(EXITCODE_MEMERR);
}

// přidělení bloku paměti (povolena 0) NULL=chyba
void* MemGet(int size)
{
	ASSERT((size >= 0) && (size < 0x7ffffff0));
	if (size <= 0) size = 1;
	void* result = malloc((size_t)size);
	if (result == NULL) MemErr();
	return result;
}

// uvolnění bloku paměti (povoleno NULL)
void MemFree(void* adr)
{
	free(adr);
}

// změna velikosti bloku paměti (povolena adresa NULL i velikost 0)
void* MemSize(void* adr, int size)
{
	if (adr == NULL)
	{
		if (size <= 0) return NULL;
		return MemGet(size);
	}
	if (size <= 0)
	{
		free(adr);
		return NULL;
	}
	void* result = realloc(adr, (size_t)size);
	if (result == NULL) MemErr();
	return result;
}
