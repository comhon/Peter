#include "PetZip.h"
#include <string.h>

uint32_t PetCrc32(const void* data, size_t len)
{
	static uint32_t table[256];
	static bool init = false;
	if (!init)
	{
		for (uint32_t i = 0; i < 256; i++) { uint32_t c = i; for (int k = 0; k < 8; k++) c = (c & 1) ? 0xedb88320u ^ (c >> 1) : c >> 1; table[i] = c; }
		init = true;
	}
	uint32_t c = 0xffffffffu;
	const uint8_t* p = (const uint8_t*)data;
	for (size_t i = 0; i < len; i++) c = table[(c ^ p[i]) & 255] ^ (c >> 8);
	return c ^ 0xffffffffu;
}

int ZipFile::Find(const std::string& name) const
{
	for (size_t i = 0; i < entries.size(); i++) if (entries[i].name == name) return (int)i;
	return -1;
}
void ZipFile::Remove(const std::string& name)
{
	int i = Find(name);
	if (i >= 0) entries.erase(entries.begin() + i);
}
void ZipFile::Set(const std::string& name, const Bytes& content)
{
	int i = Find(name);
	ZipEntry e;
	e.name = name; e.method = 0; e.flags = 0; e.time = 0; e.date = 0x21; e.crc = PetCrc32(content.empty() ? (const void*)"" : &content[0], content.size());
	e.csize = e.usize = (uint32_t)content.size(); e.data = content;
	if (i >= 0) entries[i] = e; else entries.push_back(e);
}

static uint16_t R16(const Bytes& b, size_t o) { return (uint16_t)(b[o] | (b[o + 1] << 8)); }
static uint32_t R32(const Bytes& b, size_t o) { return (uint32_t)b[o] | ((uint32_t)b[o + 1] << 8) | ((uint32_t)b[o + 2] << 16) | ((uint32_t)b[o + 3] << 24); }
static void W16(Bytes& b, uint32_t v) { b.push_back((uint8_t)v); b.push_back((uint8_t)(v >> 8)); }
static void W32(Bytes& b, uint32_t v) { for (int i = 0; i < 4; i++) b.push_back((uint8_t)(v >> (8 * i))); }

bool ZipRead(const Bytes& f, ZipFile* zip, std::string* err)
{
	zip->entries.clear();
	if (f.size() < 22) { *err = "not a ZIP file"; return false; }
	size_t eocd = std::string::npos;
	for (size_t i = f.size() - 22; ; i--)
	{
		if (R32(f, i) == 0x06054b50) { eocd = i; break; }
		if (i == 0 || f.size() - i > 65557) break;
	}
	if (eocd == std::string::npos) { *err = "not a ZIP file (no end of directory)"; return false; }
	uint32_t count = R16(f, eocd + 10), dirOff = R32(f, eocd + 16);
	size_t p = dirOff;
	for (uint32_t i = 0; i < count; i++)
	{
		if (p + 46 > f.size() || R32(f, p) != 0x02014b50) { *err = "damaged ZIP directory"; return false; }
		ZipEntry e;
		e.flags = R16(f, p + 8); e.method = R16(f, p + 10); e.time = R16(f, p + 12); e.date = R16(f, p + 14);
		e.crc = R32(f, p + 16); e.csize = R32(f, p + 20); e.usize = R32(f, p + 24);
		size_t nl = R16(f, p + 28), el = R16(f, p + 30), cl = R16(f, p + 32), lo = R32(f, p + 42);
		e.name.assign((const char*)&f[p + 46], nl);
		if (lo + 30 > f.size() || R32(f, lo) != 0x04034b50) { *err = "damaged ZIP entry " + e.name; return false; }
		size_t dstart = lo + 30 + R16(f, lo + 26) + R16(f, lo + 28);
		if (dstart + e.csize > f.size()) { *err = "damaged ZIP entry " + e.name; return false; }
		e.flags &= ~8;		// the sizes are in the directory; the data descriptor is not copied
		e.data.assign(f.begin() + dstart, f.begin() + dstart + e.csize);
		zip->entries.push_back(e);
		p += 46 + nl + el + cl;
	}
	return true;
}

void ZipWrite(const ZipFile& zip, int align, ZipLayout* out)
{
	out->before.clear(); out->directory.clear(); out->end.clear();
	std::vector<uint32_t> offsets;
	for (size_t i = 0; i < zip.entries.size(); i++)
	{
		const ZipEntry& e = zip.entries[i];
		offsets.push_back((uint32_t)out->before.size());
		Bytes& b = out->before;
		W32(b, 0x04034b50); W16(b, 20); W16(b, e.flags); W16(b, e.method); W16(b, e.time); W16(b, e.date);
		W32(b, e.crc); W32(b, e.csize); W32(b, e.usize); W16(b, (uint32_t)e.name.size());
		size_t extra = 0;
		if (e.method == 0 && align > 1) extra = (align - (b.size() + 2 + e.name.size()) % align) % align;
		if (e.method == 0 && align > 1 && extra == 0) extra = 0;
		W16(b, (uint32_t)extra);
		b.insert(b.end(), e.name.begin(), e.name.end());
		b.insert(b.end(), extra, 0);
		b.insert(b.end(), e.data.begin(), e.data.end());
	}
	for (size_t i = 0; i < zip.entries.size(); i++)
	{
		const ZipEntry& e = zip.entries[i];
		Bytes& b = out->directory;
		W32(b, 0x02014b50); W16(b, 20); W16(b, 20); W16(b, e.flags); W16(b, e.method); W16(b, e.time); W16(b, e.date);
		W32(b, e.crc); W32(b, e.csize); W32(b, e.usize); W16(b, (uint32_t)e.name.size());
		W16(b, 0); W16(b, 0); W16(b, 0); W16(b, 0); W32(b, 0); W32(b, offsets[i]);
		b.insert(b.end(), e.name.begin(), e.name.end());
	}
	Bytes& b = out->end;
	W32(b, 0x06054b50); W16(b, 0); W16(b, 0); W16(b, (uint32_t)zip.entries.size()); W16(b, (uint32_t)zip.entries.size());
	W32(b, (uint32_t)out->directory.size()); W32(b, 0); W16(b, 0);
}

Bytes ZipFinish(const ZipLayout& l, const Bytes& sig)
{
	Bytes r = l.before;
	r.insert(r.end(), sig.begin(), sig.end());
	r.insert(r.end(), l.directory.begin(), l.directory.end());
	Bytes e = l.end;
	uint32_t off = (uint32_t)(l.before.size() + sig.size());
	for (int i = 0; i < 4; i++) e[16 + i] = (uint8_t)(off >> (8 * i));
	r.insert(r.end(), e.begin(), e.end());
	return r;
}
