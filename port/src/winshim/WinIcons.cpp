#include "WinIcons.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <vector>
#include <map>
#include <algorithm>

namespace
{
	struct PetIconLayer { int color; const short* data; };
	struct PetIconDef { int index; int nLayers; const PetIconLayer* layers; };

#include "WinIconData.inc"

	// the colors of the names of the generator (tools/genicons.py): 0xRRGGBB
	enum { C_INK, C_INK2, C_PRIMARY, C_RED, C_BLUE, C_YELLOW, C_GREEN, C_CYAN, C_PURPLE, C_DKRED, C_WHITE, C_GRAY, C_ORANGE, C_SKY, C_WOOD, C_BADGE, C_ERASE, C_COUNT };
	const unsigned DarkPal[C_COUNT] =
	{
		0xe2e3da, 0xa9aea0, 0x9cd77d, 0xff6b6b, 0x6fb1ff, 0xffd84a, 0x4ddc6a, 0x4dd8e8, 0xc58cff, 0xe0676b, 0xffffff, 0x8d9286, 0xffa94d, 0x5ec8ff, 0xf4d9a6, 0xff5252, 0
	};
	const unsigned LightPal[C_COUNT] =
	{
		0x1a1c17, 0x5c6157, 0x2e6b10, 0xd32f2f, 0x1e63d6, 0xa67c00, 0x267a3c, 0x00838f, 0x8e3fcf, 0x8a1c1c, 0xffffff, 0x7a7f74, 0xc25e00, 0x5ec8ff, 0xf4d9a6, 0xd32f2f, 0
	};

	COLORREF Col(int c)
	{
		unsigned v = (PetSkinKindNow() == PETSKIN_LIGHT ? LightPal : DarkPal)[c < 0 || c >= C_COUNT ? 0 : c];
		return RGB((v >> 16) & 255, (v >> 8) & 255, v & 255);
	}

	int Mode = -1;

	const PetIconDef* Find(int index)
	{
		for (int i = 0; i < IconDefCount; i++) if (IconDefs[i].index == index) return &IconDefs[i];
		return NULL;
	}

	struct Edge { float x0, y0, x1, y1; int dir; };

	// the coverage (0..255) of a layer at a size: scan lines, 8 per pixel, the exact length of the spans in a line; the rule of the fill is non-zero
	void Coverage(const short* data, int size, std::vector<unsigned char>* out)
	{
		std::vector<Edge> edges;
		const float sc = size / 24.0f / 32.0f;
		const short* p = data;
		int nc = *p++;
		for (int c = 0; c < nc; c++)
		{
			int n = *p++;
			const short* q = p;
			for (int i = 0; i < n; i++)
			{
				const short* a = q + 2 * i; const short* b = q + 2 * ((i + 1) % n);
				Edge e = { a[0] * sc, a[1] * sc, b[0] * sc, b[1] * sc, 0 };
				if (e.y0 == e.y1) continue;
				e.dir = e.y1 > e.y0 ? 1 : -1;
				edges.push_back(e);
			}
			p += 2 * n;
		}
		const int SUB = 8;
		std::vector<float> acc((size_t)size * size, 0.0f);
		std::vector<std::pair<float, int> > xs;
		for (int sy = 0; sy < size * SUB; sy++)
		{
			float y = (sy + 0.5f) / SUB;
			xs.clear();
			for (size_t k = 0; k < edges.size(); k++)
			{
				const Edge& e = edges[k];
				if ((e.y0 <= y && e.y1 > y) || (e.y1 <= y && e.y0 > y))
					xs.push_back(std::make_pair(e.x0 + (y - e.y0) / (e.y1 - e.y0) * (e.x1 - e.x0), e.dir));
			}
			std::sort(xs.begin(), xs.end());
			int w = 0;
			int row = sy / SUB;
			for (size_t k = 0; k + 1 < xs.size(); k++)
			{
				w += xs[k].second;
				if (w == 0) continue;
				float xa = std::max(0.0f, xs[k].first), xb = std::min((float)size, xs[k + 1].first);
				if (xb <= xa) continue;
				int c0 = (int)xa, c1 = std::min(size - 1, (int)xb);
				for (int c = c0; c <= c1; c++)
				{
					float l = std::max(xa, (float)c), r = std::min(xb, (float)(c + 1));
					if (r > l) acc[(size_t)row * size + c] += (r - l) / SUB;
				}
			}
		}
		out->resize((size_t)size * size);
		for (size_t i = 0; i < acc.size(); i++) (*out)[i] = (unsigned char)std::min(255.0f, acc[i] * 255.0f + 0.5f);
	}

	const std::vector<unsigned char>& Cached(const short* data, int size)
	{
		static std::map<std::pair<const short*, int>, std::vector<unsigned char> > cache;
		std::pair<const short*, int> key(data, size);
		std::map<std::pair<const short*, int>, std::vector<unsigned char> >::iterator it = cache.find(key);
		if (it == cache.end()) { it = cache.insert(std::make_pair(key, std::vector<unsigned char>())).first; Coverage(data, size, &it->second); }
		return it->second;
	}
}

bool PetIconsMaterial()
{
	if (Mode < 0)
	{
		const char* s = getenv("PETER_ED_ICONS");
		Mode = PetSkinOn() ? 2 : 0;
		if (s && *s)
		{
			if (!strcmp(s, "classic") || !strcmp(s, "pixel") || !strcmp(s, "0")) Mode = 0;
			else if (!strcmp(s, "material") || !strcmp(s, "vector") || !strcmp(s, "1")) Mode = 1;
			else if (!strcmp(s, "mono") || !strcmp(s, "2")) Mode = 2;
		}
	}
	return Mode != 0;
}

bool PetIconHas(int index) { return PetIconsMaterial() && Find(index) != NULL; }

bool PetIconDraw(PetDC* dc, int index, int x, int y, int size, unsigned alpha)
{
	if (!PetIconsMaterial()) return false;
	const PetIconDef* d = Find(index);
	if (!d) return false;
	// the layers are put together in a buffer first (premultiplied colors): a layer of the color ERASE clears what is under it (the cut-out of a badge)
	const size_t n = (size_t)size * size;
	std::vector<float> rgb(n * 3, 0.0f), al(n, 0.0f);
	for (int l = 0; l < d->nLayers; l++)
	{
		const std::vector<unsigned char>& cov = Cached(d->layers[l].data, size);
		const int color = d->layers[l].color;
		COLORREF col = color == C_ERASE ? 0 : Col(Mode == 2 ? (int)C_INK : color);		// the mono set: everything in the color of the text
		const float cr = (float)GetRValue(col), cg = (float)GetGValue(col), cb = (float)GetBValue(col);
		for (size_t i = 0; i < n; i++)
		{
			if (!cov[i]) continue;
			const float c = cov[i] / 255.0f, k = 1.0f - c;
			if (color == C_ERASE) { rgb[i * 3] *= k; rgb[i * 3 + 1] *= k; rgb[i * 3 + 2] *= k; al[i] *= k; continue; }
			rgb[i * 3] = cr * c + rgb[i * 3] * k; rgb[i * 3 + 1] = cg * c + rgb[i * 3 + 1] * k; rgb[i * 3 + 2] = cb * c + rgb[i * 3 + 2] * k;
			al[i] = c + al[i] * k;
		}
	}
	for (int yy = 0; yy < size; yy++)
		for (int xx = 0; xx < size; xx++)
		{
			const size_t i = (size_t)yy * size + xx;
			if (al[i] <= 0.002f) continue;
			const float inv = 1.0f / al[i];
			const int r = std::min(255, (int)(rgb[i * 3] * inv + 0.5f)), g = std::min(255, (int)(rgb[i * 3 + 1] * inv + 0.5f)), b = std::min(255, (int)(rgb[i * 3 + 2] * inv + 0.5f));
			PetBlendPixel(dc, x + xx, y + yy, RGB(r, g, b), (unsigned)(al[i] * 255.0f + 0.5f) * alpha / 255);
		}
	return true;
}
