// Built-in data of the runtime (what the original Loader carried as resources).
#include "Main.h"
#include <string.h>

#include "PalImpData.inc"				// IDN_PALIMP: the table that imports colors into the palette of programs (compressed)

BOOL PlatResource(int id, const char* type, const BYTE** data, int* size)
{
	if ((id == IDN_PALIMP) && (strcmp(type, "LOADER") == 0))
	{
		*data = PalImpData;
		*size = sizeof(PalImpData);
		return TRUE;
	}
	return FALSE;
}
