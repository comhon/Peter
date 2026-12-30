// Text of the platform layer: conversion between the code page of a program language and Unicode, case conversion and the
// comparison of texts.  The tables are generated (tools/gen_codepages.py); the comparison is a simple version of the
// Windows one (letters first without case and accents, then accents, then case; lower case first).
#include "PetBase.h"
#include <wctype.h>
#include "CodePages.inc"

static const CODEPAGETAB* FindPage(int page)
{
	for (size_t i = 0; i < sizeof(CodePageTabs) / sizeof(CodePageTabs[0]); i++)
		if (CodePageTabs[i].Page == page) return &CodePageTabs[i];
	return NULL;
}

static unsigned ByteToUni(const CODEPAGETAB* t, BYTE b)
{
	if (b < 0x80) return b;
	if (t == NULL) return b;						// unknown page: Latin-1
	return t->Tab[b - 0x80];
}

static int UniToByte(const CODEPAGETAB* t, unsigned u)
{
	if (u < 0x80) return (int)u;
	if (t == NULL) return (u < 0x100) ? (int)u : -1;
	for (int i = 0; i < 128; i++)
		if (t->Tab[i] == u) return 0x80 + i;
	return -1;
}

// page -> UTF-16 (srcLen chars, -1 = until 0); returns the number of characters, dst may be NULL
int PlatMultiToWide(int page, const char* src, int srcLen, WCHAR* dst, int dstLen)
{
	if (srcLen < 0) srcLen = (int)strlen(src) + 1;
	if (page == 65001)
	{
		int n = 0;
		for (int i = 0; i < srcLen; )
		{
			unsigned c = (BYTE)src[i++], u = c;
			int more = 0;
			if (c >= 0xf0) { u = c & 7; more = 3; } else if (c >= 0xe0) { u = c & 15; more = 2; } else if (c >= 0xc0) { u = c & 31; more = 1; }
			while (more-- > 0 && i < srcLen) u = (u << 6) | ((BYTE)src[i++] & 63);
			if (u >= 0x10000)
			{
				u -= 0x10000;
				if (dst && n + 1 < dstLen) { dst[n] = (WCHAR)(0xd800 + (u >> 10)); dst[n + 1] = (WCHAR)(0xdc00 + (u & 0x3ff)); }
				n += 2;
			}
			else
			{
				if (dst && n < dstLen) dst[n] = (WCHAR)u;
				n++;
			}
		}
		return n;
	}
	const CODEPAGETAB* t = FindPage(page);
	if (dst != NULL)
	{
		if (dstLen < srcLen) srcLen = dstLen;
		for (int i = 0; i < srcLen; i++) dst[i] = (WCHAR)ByteToUni(t, (BYTE)src[i]);
	}
	return srcLen;
}

int PlatWideToMulti(int page, const WCHAR* src, int srcLen, char* dst, int dstLen)
{
	if (srcLen < 0)
	{
		srcLen = 0;
		while (src[srcLen]) srcLen++;
		srcLen++;
	}
	if (page == 65001)
	{
		int n = 0;
		for (int i = 0; i < srcLen; i++)
		{
			unsigned u = src[i];
			if ((u >= 0xd800) && (u < 0xdc00) && (i + 1 < srcLen)) u = 0x10000 + ((u - 0xd800) << 10) + (src[++i] - 0xdc00);
			BYTE b[4]; int k = 0;
			if (u < 0x80) b[k++] = (BYTE)u;
			else if (u < 0x800) { b[k++] = (BYTE)(0xc0 | (u >> 6)); b[k++] = (BYTE)(0x80 | (u & 63)); }
			else if (u < 0x10000) { b[k++] = (BYTE)(0xe0 | (u >> 12)); b[k++] = (BYTE)(0x80 | ((u >> 6) & 63)); b[k++] = (BYTE)(0x80 | (u & 63)); }
			else { b[k++] = (BYTE)(0xf0 | (u >> 18)); b[k++] = (BYTE)(0x80 | ((u >> 12) & 63)); b[k++] = (BYTE)(0x80 | ((u >> 6) & 63)); b[k++] = (BYTE)(0x80 | (u & 63)); }
			for (int j = 0; j < k; j++) { if (dst && n < dstLen) dst[n] = (char)b[j]; n++; }
		}
		return n;
	}
	const CODEPAGETAB* t = FindPage(page);
	if (dst != NULL)
	{
		if (dstLen < srcLen) srcLen = dstLen;
		for (int i = 0; i < srcLen; i++)
		{
			int b = UniToByte(t, src[i]);
			dst[i] = (char)(b < 0 ? '?' : b);
		}
	}
	return srcLen;
}

// in place conversion of an 0 terminated text of the code page to upper / lower case
static void CaseConv(int page, char* txt, bool upper)
{
	const CODEPAGETAB* t = FindPage(page);
	for (; *txt; txt++)
	{
		unsigned u = ByteToUni(t, (BYTE)*txt);
		unsigned c = upper ? towupper(u) : towlower(u);
		int b = UniToByte(t, c);
		if (b >= 0) *txt = (char)b;
	}
}

void PlatUpper(int page, char* txt) { CaseConv(page, txt, true); }
void PlatLower(int page, char* txt) { CaseConv(page, txt, false); }

// the letter without the accent (Latin letters of the code pages; others stay)
static unsigned BaseLetter(unsigned u)
{
	static const char* l1 = "AAAAAAACEEEEIIIIDNOOOOO*OUUUUYTsaaaaaaaceeeeiiiidnooooo/ouuuuyty";
	if ((u >= 0xc0) && (u <= 0xff)) { char c = l1[u - 0xc0]; if (c != '*' && c != '/') return (unsigned)c; return u; }
	if ((u >= 0x100) && (u <= 0x17f))
	{
		static const char* a = "AaAaAaCcCcCcCcDdDdEeEeEeEeEeGgGgGgGgHhHhIiIiIiIiIiJjJjKkkLlLlLlLlLlNnNnNnnNnOoOoOoOoRrRrRrSsSsSsSsTtTtTtUuUuUuUuUuUuWwYyYZzZzZzs";
		if (u - 0x100 < strlen(a)) return (unsigned)a[u - 0x100];
	}
	return u;
}

static unsigned Fold(unsigned u)
{
	return towlower(BaseLetter(u));
}

// 1 = less, 2 = equal, 3 = greater (the values of the Windows function the original called)
int PlatCompare(int page, const char* a, int na, const char* b, int nb)
{
	const CODEPAGETAB* t = FindPage(page);
	int n = (na < nb) ? na : nb;
	for (int i = 0; i < n; i++)
	{
		unsigned ua = ByteToUni(t, (BYTE)a[i]), ub = ByteToUni(t, (BYTE)b[i]);
		unsigned fa = Fold(ua), fb = Fold(ub);
		if (fa != fb) return (fa < fb) ? 1 : 3;
	}
	if (na != nb) return (na < nb) ? 1 : 3;
	for (int i = 0; i < n; i++)							// accents
	{
		unsigned ua = ByteToUni(t, (BYTE)a[i]), ub = ByteToUni(t, (BYTE)b[i]);
		unsigned fa = towlower(ua), fb = towlower(ub);
		if (fa != fb) return (fa < fb) ? 1 : 3;
	}
	for (int i = 0; i < n; i++)							// case: lower case first
	{
		unsigned ua = ByteToUni(t, (BYTE)a[i]), ub = ByteToUni(t, (BYTE)b[i]);
		if (ua != ub) return (ua > ub) ? 1 : 3;
	}
	return 2;
}

int lstrlenW(const WCHAR* s)
{
	int n = 0;
	while (s[n]) n++;
	return n;
}

// the Windows code page that matches the language of the system (from the locale environment)
int PlatCodePage()
{
	const char* loc = getenv("LC_ALL");
	if ((loc == NULL) || (*loc == 0)) loc = getenv("LC_CTYPE");
	if ((loc == NULL) || (*loc == 0)) loc = getenv("LANG");
	if ((loc == NULL) || (*loc == 0)) return 1252;

	char lang[4] = { 0, 0, 0, 0 };
	for (int i = 0; i < 3 && loc[i] >= 'a' && loc[i] <= 'z'; i++) lang[i] = loc[i];

	static const struct { const char* lang; int page; } tab[] = {
		{ "cs", 1250 }, { "sk", 1250 }, { "pl", 1250 }, { "hu", 1250 }, { "ro", 1250 }, { "hr", 1250 }, { "sl", 1250 },
		{ "ru", 1251 }, { "bg", 1251 }, { "uk", 1251 }, { "sr", 1251 },
		{ "el", 1253 }, { "tr", 1254 }, { "he", 1255 }, { "ar", 1256 },
		{ "et", 1257 }, { "lv", 1257 }, { "lt", 1257 }, { "vi", 1258 } };
	for (unsigned i = 0; i < sizeof(tab)/sizeof(tab[0]); i++)
	{
		if (strcmp(tab[i].lang, lang) == 0) return tab[i].page;
	}
	return 1252;
}
