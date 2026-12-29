
#include "Main.h"

/***************************************************************************\
*																			*
*							Obsluha JPEG souboru							*
*																			*
\***************************************************************************/

#ifndef _MINI

// The original used the Independent JPEG Group library with changes that tied it to the Windows program; the port decodes
// with stb_image (public domain), which reads baseline and progressive files, and builds the same BMP the original made.
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_JPEG
#define STBI_NO_STDIO
#include "../third_party/stb_image.h"

namespace JPEG
{

BOOL Decomp(CBuf* outbuf)
{
// zbylá velikost souboru
	int size = PlatFileSize(FileReadHandle) - FileReadOff;
	if (size <= 0) return FALSE;

	BYTE* src = (BYTE*)MemGet(size);
	FileReadBlok(src, size);

	int w = 0, h = 0, n = 0;
	BYTE* pix = stbi_load_from_memory(src, size, &w, &h, &n, 3);
	MemFree(src);
	if ((pix == NULL) || (w <= 0) || (h <= 0))
	{
		if (pix) stbi_image_free(pix);
		return FALSE;
	}

// BMP 24 bitù, øádky po 4 bajtech, zdola nahoru
	int row = (w * 3 + 3) & ~3;
	int total = 14 + 40 + row * h;
	BYTE* bmp = (BYTE*)MemGet(total);
	MemFill(bmp, total, 0);
	bmp[0] = 'B'; bmp[1] = 'M';
	*(DWORD*)(bmp + 2) = (DWORD)total;
	*(DWORD*)(bmp + 10) = 54;
	BITMAPINFOHEADER* bi = (BITMAPINFOHEADER*)(bmp + 14);
	bi->biSize = 40;
	bi->biWidth = w;
	bi->biHeight = h;
	bi->biPlanes = 1;
	bi->biBitCount = 24;
	bi->biCompression = BI_RGB;
	bi->biSizeImage = row * h;
	for (int y = 0; y < h; y++)
	{
		BYTE* d = bmp + 54 + (h - 1 - y) * row;
		BYTE* s = pix + y * w * 3;
		for (int x = 0; x < w; x++)
		{
			d[0] = s[2];
			d[1] = s[1];
			d[2] = s[0];
			d += 3;
			s += 3;
		}
	}
	stbi_image_free(pix);

	outbuf->AdrSize(bmp, total);
	return TRUE;
}

}	// namespace JPEG

#endif // _MINI
