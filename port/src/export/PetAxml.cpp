// The binary manifest of an Android application (AXML): the strings can be replaced, everything else is kept.
#include "PetApk.h"
#include <string.h>

static uint32_t R32(const Bytes& b, size_t o) { return (uint32_t)b[o] | ((uint32_t)b[o + 1] << 8) | ((uint32_t)b[o + 2] << 16) | ((uint32_t)b[o + 3] << 24); }
static uint16_t R16(const Bytes& b, size_t o) { return (uint16_t)(b[o] | (b[o + 1] << 8)); }
static void W32(Bytes& b, uint32_t v) { for (int i = 0; i < 4; i++) b.push_back((uint8_t)(v >> (8 * i))); }
static void W16(Bytes& b, uint32_t v) { b.push_back((uint8_t)v); b.push_back((uint8_t)(v >> 8)); }

static std::string ToUtf8(const std::vector<uint16_t>& u)
{
	std::string s;
	for (size_t i = 0; i < u.size(); i++)
	{
		uint32_t c = u[i];
		if (c >= 0xd800 && c < 0xdc00 && i + 1 < u.size()) { c = 0x10000 + ((c - 0xd800) << 10) + (u[i + 1] - 0xdc00); i++; }
		if (c < 0x80) s += (char)c;
		else if (c < 0x800) { s += (char)(0xc0 | (c >> 6)); s += (char)(0x80 | (c & 63)); }
		else if (c < 0x10000) { s += (char)(0xe0 | (c >> 12)); s += (char)(0x80 | ((c >> 6) & 63)); s += (char)(0x80 | (c & 63)); }
		else { s += (char)(0xf0 | (c >> 18)); s += (char)(0x80 | ((c >> 12) & 63)); s += (char)(0x80 | ((c >> 6) & 63)); s += (char)(0x80 | (c & 63)); }
	}
	return s;
}
static std::vector<uint16_t> ToUtf16(const std::string& s)
{
	std::vector<uint16_t> u;
	for (size_t i = 0; i < s.size();)
	{
		uint32_t c = (uint8_t)s[i];
		int n = c < 0x80 ? 0 : c < 0xe0 ? 1 : c < 0xf0 ? 2 : 3;
		c = n == 0 ? c : c & (0x3f >> n);
		for (int k = 1; k <= n && i + k < s.size(); k++) c = (c << 6) | ((uint8_t)s[i + k] & 63);
		i += 1 + n;
		if (c >= 0x10000) { c -= 0x10000; u.push_back((uint16_t)(0xd800 + (c >> 10))); u.push_back((uint16_t)(0xdc00 + (c & 0x3ff))); }
		else u.push_back((uint16_t)c);
	}
	return u;
}

// the string pool that follows the header of a binary XML file (0x0003) or of a table of resources (resources.arsc, 0x0002): the strings that are equal to
// one of the old ones are replaced (and every one that begins with "unmatchedPrefix" and has no replacement gets "unmatchedValue": the labels of the
// languages that the editor does not know); the styles of the strings, if there are any, are kept as they are, the rest of the file is moved
static bool PoolReplace(Bytes* axml, const std::vector<std::pair<std::string, std::string> >& repl, const std::string& unmatchedPrefix, const std::string& unmatchedValue,
						bool needChange, std::string* err)
{
	Bytes& b = *axml;
	if (b.size() < 12 || (R16(b, 0) != 0x0003 && R16(b, 0) != 0x0002)) { *err = "not a binary manifest or a table of resources"; return false; }
	size_t p = R16(b, 2);
	if (p + 28 > b.size() || R16(b, p) != 0x0001) { *err = "the file has no string pool"; return false; }
	size_t poolStart = p, poolSize = R32(b, p + 4), count = R32(b, p + 8), styles = R32(b, p + 12), flags = R32(b, p + 16), strStart = R32(b, p + 20), styleStart = R32(b, p + 24);
	if (poolStart + poolSize > b.size() || strStart > poolSize || (styles != 0 && styleStart > poolSize)) { *err = "the string pool is damaged"; return false; }
	bool utf8 = (flags & 0x100) != 0;
	std::vector<std::string> strs(count);
	for (size_t i = 0; i < count; i++)
	{
		size_t o = poolStart + strStart + R32(b, poolStart + 28 + 4 * i);
		if (o + 2 > b.size()) { *err = "the string pool is damaged"; return false; }
		if (utf8)
		{
			size_t l = b[o++]; if (l & 0x80) { l = ((l & 0x7f) << 8) | b[o++]; }
			size_t bl = b[o++]; if (bl & 0x80) { bl = ((bl & 0x7f) << 8) | b[o++]; }
			if (o + bl > b.size()) { *err = "the string pool is damaged"; return false; }
			strs[i].assign((const char*)&b[o], bl);
		}
		else
		{
			size_t l = R16(b, o); o += 2; if (l & 0x8000) { l = ((l & 0x7fff) << 16) | R16(b, o); o += 2; }
			if (o + 2 * l > b.size()) { *err = "the string pool is damaged"; return false; }
			std::vector<uint16_t> u(l);
			for (size_t k = 0; k < l; k++) u[k] = R16(b, o + 2 * k);
			strs[i] = ToUtf8(u);
		}
	}
	int changed = 0;
	for (size_t i = 0; i < count; i++)
	{
		bool done = false;
		for (size_t r = 0; r < repl.size(); r++)
			if (strs[i] == repl[r].first) { strs[i] = repl[r].second; changed++; done = true; break; }
		if (!done && !unmatchedPrefix.empty() && strs[i].compare(0, unmatchedPrefix.size(), unmatchedPrefix) == 0) { strs[i] = unmatchedValue; changed++; }
	}
	if (!changed) { if (needChange) { *err = "none of the strings is in the file"; return false; } return true; }
	// the new pool
	Bytes offsets, data;
	for (size_t i = 0; i < count; i++)
	{
		W32(offsets, (uint32_t)data.size());
		if (utf8)
		{
			std::vector<uint16_t> u = ToUtf16(strs[i]);
			size_t cl = u.size(), bl = strs[i].size();
			if (cl > 127) { data.push_back((uint8_t)(0x80 | (cl >> 8))); data.push_back((uint8_t)cl); } else data.push_back((uint8_t)cl);
			if (bl > 127) { data.push_back((uint8_t)(0x80 | (bl >> 8))); data.push_back((uint8_t)bl); } else data.push_back((uint8_t)bl);
			data.insert(data.end(), strs[i].begin(), strs[i].end());
			data.push_back(0);
		}
		else
		{
			std::vector<uint16_t> u = ToUtf16(strs[i]);
			if (u.size() > 0x7fff) { W16(data, 0x8000 | (uint32_t)(u.size() >> 16)); }
			W16(data, (uint32_t)(u.size() & 0xffff));
			for (size_t k = 0; k < u.size(); k++) W16(data, u[k]);
			W16(data, 0);
		}
	}
	while (data.size() % 4) data.push_back(0);
	Bytes pool;
	size_t newStrStart = 28 + 4 * count + 4 * styles;
	size_t newStyleStart = styles ? newStrStart + data.size() : 0;
	size_t styleBytes = styles ? poolSize - styleStart : 0;
	flags &= ~(size_t)1;		// (no longer sorted)
	W16(pool, 0x0001); W16(pool, 28); W32(pool, (uint32_t)(newStrStart + data.size() + styleBytes)); W32(pool, (uint32_t)count); W32(pool, (uint32_t)styles); W32(pool, (uint32_t)flags);
	W32(pool, (uint32_t)newStrStart); W32(pool, (uint32_t)newStyleStart);
	pool.insert(pool.end(), offsets.begin(), offsets.end());
	pool.insert(pool.end(), b.begin() + poolStart + 28 + 4 * count, b.begin() + poolStart + 28 + 4 * count + 4 * styles);		// the offsets of the styles
	pool.insert(pool.end(), data.begin(), data.end());
	if (styles) pool.insert(pool.end(), b.begin() + poolStart + styleStart, b.begin() + poolStart + poolSize);
	Bytes out(b.begin(), b.begin() + poolStart);
	out.insert(out.end(), pool.begin(), pool.end());
	out.insert(out.end(), b.begin() + poolStart + poolSize, b.end());
	uint32_t total = (uint32_t)out.size();
	for (int i = 0; i < 4; i++) out[4 + i] = (uint8_t)(total >> (8 * i));
	b = out;
	return true;
}

bool PetAxmlReplace(Bytes* axml, const std::vector<std::pair<std::string, std::string> >& repl, std::string* err)
{
	if (axml->size() < 8 || R16(*axml, 0) != 0x0003) { *err = "not a binary manifest"; return false; }
	return PoolReplace(axml, repl, std::string(), std::string(), true, err);
}

bool PetArscReplace(Bytes* arsc, const std::vector<std::pair<std::string, std::string> >& repl, const std::string& unmatchedPrefix, const std::string& unmatchedValue, std::string* err)
{
	if (arsc->size() < 12 || R16(*arsc, 0) != 0x0002) { *err = "not a table of resources"; return false; }
	return PoolReplace(arsc, repl, unmatchedPrefix, unmatchedValue, false, err);
}

// ---------------------------------------------------------------------------------------------------------------------- PNG

Bytes PetPng(const uint32_t* px, int w, int h)
{
	Bytes raw;
	for (int y = 0; y < h; y++)
	{
		raw.push_back(0);
		for (int x = 0; x < w; x++) { uint32_t c = px[(size_t)y * w + x]; raw.push_back((uint8_t)(c >> 16)); raw.push_back((uint8_t)(c >> 8)); raw.push_back((uint8_t)c); raw.push_back((uint8_t)(c >> 24)); }
	}
	// zlib with stored blocks
	Bytes z; z.push_back(0x78); z.push_back(0x01);
	size_t pos = 0;
	do
	{
		size_t n = raw.size() - pos > 65535 ? 65535 : raw.size() - pos;
		z.push_back(pos + n >= raw.size() ? 1 : 0);
		z.push_back((uint8_t)n); z.push_back((uint8_t)(n >> 8)); z.push_back((uint8_t)~n); z.push_back((uint8_t)(~n >> 8));
		z.insert(z.end(), raw.begin() + pos, raw.begin() + pos + n);
		pos += n;
	} while (pos < raw.size());
	uint32_t a = 1, bb = 0;
	for (size_t i = 0; i < raw.size(); i++) { a = (a + raw[i]) % 65521; bb = (bb + a) % 65521; }
	uint32_t ad = (bb << 16) | a;
	for (int i = 3; i >= 0; i--) z.push_back((uint8_t)(ad >> (8 * i)));
	Bytes png;
	const uint8_t sig[8] = { 0x89, 'P', 'N', 'G', 0x0d, 0x0a, 0x1a, 0x0a };
	png.insert(png.end(), sig, sig + 8);
	auto chunk = [&](const char* type, const Bytes& d)
	{
		for (int i = 3; i >= 0; i--) png.push_back((uint8_t)(d.size() >> (8 * i)));
		Bytes t(type, type + 4); t.insert(t.end(), d.begin(), d.end());
		png.insert(png.end(), t.begin(), t.end());
		uint32_t c = PetCrc32(&t[0], t.size());
		for (int i = 3; i >= 0; i--) png.push_back((uint8_t)(c >> (8 * i)));
	};
	Bytes ihdr;
	for (int i = 3; i >= 0; i--) ihdr.push_back((uint8_t)(w >> (8 * i)));
	for (int i = 3; i >= 0; i--) ihdr.push_back((uint8_t)(h >> (8 * i)));
	ihdr.push_back(8); ihdr.push_back(6); ihdr.push_back(0); ihdr.push_back(0); ihdr.push_back(0);
	chunk("IHDR", ihdr);
	chunk("IDAT", z);
	chunk("IEND", Bytes());
	return png;
}
