#include "PetExport.h"
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#ifndef _WIN32
#include <sys/stat.h>
#endif

bool PetReadFile(const std::string& file, Bytes* data)
{
	FILE* f = fopen(file.c_str(), "rb");
	if (!f) return false;
	fseek(f, 0, SEEK_END);
	long n = ftell(f);
	fseek(f, 0, SEEK_SET);
	data->resize(n > 0 ? (size_t)n : 0);
	bool ok = n <= 0 || fread(&(*data)[0], 1, (size_t)n, f) == (size_t)n;
	fclose(f);
	return ok;
}

bool PetWriteFile(const std::string& file, const Bytes& data, bool executable)
{
	FILE* f = fopen(file.c_str(), "wb");
	if (!f) return false;
	bool ok = data.empty() || fwrite(&data[0], 1, data.size(), f) == data.size();
	ok = (fclose(f) == 0) && ok;
#ifndef _WIN32
	if (ok && executable) chmod(file.c_str(), 0755);
#endif
	return ok;
}

static uint32_t R32(const Bytes& b, size_t o) { return (uint32_t)b[o] | ((uint32_t)b[o + 1] << 8) | ((uint32_t)b[o + 2] << 16) | ((uint32_t)b[o + 3] << 24); }
static const uint8_t Magic[8] = { 'P', 'e', 't', 'P', 'r', 'g', 1, 2 };

bool PetReadProgram(const std::string& file, Bytes* data, std::string* err)
{
	Bytes f;
	if (!PetReadFile(file, &f)) { *err = "cannot read " + file; return false; }
	if (f.size() > 16 + 64 && memcmp(&f[f.size() - 8], Magic, 8) == 0)
	{
		uint64_t len = 0;
		for (int i = 7; i >= 0; i--) len = (len << 8) | f[f.size() - 16 + i];
		if (len >= 64 && len <= f.size() - 16) { data->assign(f.end() - 16 - len, f.end() - 16); return true; }
	}
	if (f.size() > 64 && f[0] == 'M' && f[1] == 'Z')
	{
		size_t e = R32(f, 0x3c);
		if (e + 24 > f.size() || memcmp(&f[e], "PE\0\0", 4) != 0) { *err = "damaged exe"; return false; }
		size_t n = f[e + 6] | (f[e + 7] << 8), so = f[e + 20] | (f[e + 21] << 8);
		for (size_t i = 0; i < n; i++)
		{
			size_t o = e + 24 + so + 40 * i;
			if (o + 40 > f.size()) break;
			char name[9]; memcpy(name, &f[o], 8); name[8] = 0;
			if (strcmp(name, ".petprg") == 0 || strcmp(name, ".rtexts") == 0)
			{
				size_t raw = R32(f, o + 16), ptr = R32(f, o + 20);
				if (ptr + raw > f.size()) { *err = "damaged exe"; return false; }
				data->assign(f.begin() + ptr, f.begin() + ptr + raw);
				return true;
			}
		}
		*err = "the exe has no program of Peter";
		return false;
	}
	if (f.size() > 64 && f[0] == 'P' && f[1] == 'E' && f[2] == 'T') { *data = f; return true; }
	*err = "it is not a program of Peter";
	return false;
}

bool PetAttachProgram(const std::string& playerFile, const Bytes& program, const std::string& outFile, std::string* err)
{
	Bytes p;
	if (!PetReadFile(playerFile, &p)) { *err = "cannot read the runtime " + playerFile + " (it is not there)"; return false; }
	if (p.size() > 16 && memcmp(&p[p.size() - 8], Magic, 8) == 0)		// a player that has a program already: it is replaced
	{
		uint64_t len = 0;
		for (int i = 7; i >= 0; i--) len = (len << 8) | p[p.size() - 16 + i];
		if (len + 16 <= p.size()) p.resize(p.size() - 16 - len);
	}
	p.insert(p.end(), program.begin(), program.end());
	uint64_t len = program.size();
	for (int i = 0; i < 8; i++) p.push_back((uint8_t)(len >> (8 * i)));
	p.insert(p.end(), Magic, Magic + 8);
	if (!PetWriteFile(outFile, p, true)) { *err = "cannot write " + outFile; return false; }
	return true;
}

std::string PetPackageName(const std::string& name)
{
	std::string s;
	for (size_t i = 0; i < name.size(); i++)
	{
		unsigned char c = (unsigned char)name[i];
		if (isalnum(c) && c < 128) s += (char)tolower(c);
		else if (!s.empty() && s[s.size() - 1] != '_') s += '_';
	}
	while (!s.empty() && s[s.size() - 1] == '_') s.resize(s.size() - 1);
	if (s.empty() || !isalpha((unsigned char)s[0])) s = "game_" + s;
	return "io.github.peter.games." + s;
}

static Bytes ScaleIcon(const uint32_t* px, int w, int h, int size)
{
	std::vector<uint32_t> o((size_t)size * size);
	for (int y = 0; y < size; y++)
		for (int x = 0; x < size; x++) o[(size_t)y * size + x] = px[(size_t)(y * h / size) * w + (x * w / size)];
	return PetPng(&o[0], size, size);
}

bool PetMakeApk(const std::string& templ, const Bytes& program, const std::string& name, const std::string& package,
				const uint32_t* icon, int iw, int ih, const PetApkKey& key, const std::string& outFile, std::string* err)
{
	Bytes t;
	if (!PetReadFile(templ, &t)) { *err = "cannot read the template of the application " + templ + " (it is not there)"; return false; }
	ZipFile zip;
	if (!ZipRead(t, &zip, err)) return false;
	int m = zip.Find("AndroidManifest.xml");
	if (m < 0) { *err = "the template has no manifest"; return false; }
	// the package: letters, digits, underscores in parts divided by dots
	for (size_t i = 0; i < package.size(); i++)
		if (!(isalnum((unsigned char)package[i]) || package[i] == '_' || package[i] == '.')) { *err = "the package name \"" + package + "\" has a character that it must not"; return false; }
	if (package.find('.') == std::string::npos || package[0] == '.' || package[package.size() - 1] == '.') { *err = "the package name needs two parts at least (io.example.game)"; return false; }
	Bytes axml = zip.entries[m].data;
	if (zip.entries[m].method != 0)
	{
		extern bool PetInflate(const Bytes& in, size_t usize, Bytes* out);
		Bytes plain;
		if (zip.entries[m].method != 8 || !PetInflate(axml, zip.entries[m].usize, &plain)) { *err = "cannot read the manifest of the template"; return false; }
		axml = plain;
	}
	std::vector<std::pair<std::string, std::string> > repl;
	repl.push_back(std::make_pair(std::string("io.github.comhon.peter.game"), package));
	repl.push_back(std::make_pair(std::string("Peter game"), name));
	if (!PetAxmlReplace(&axml, repl, err)) return false;
	zip.Set("AndroidManifest.xml", axml);
	zip.Set("assets/program.petprg", program);
	if (icon)
	{
		for (size_t i = 0; i < zip.entries.size(); i++)
		{
			const std::string& n = zip.entries[i].name;
			if (n.compare(0, 11, "res/mipmap-") != 0 || n.size() < 15 || n.compare(n.size() - 15, 15, "/ic_launcher.png") != 0) continue;
			int size = n.find("xxxhdpi") != std::string::npos ? 192 : n.find("xxhdpi") != std::string::npos ? 144 : n.find("xhdpi") != std::string::npos ? 96 :
					   n.find("hdpi") != std::string::npos ? 72 : 48;
			Bytes png = ScaleIcon(icon, iw, ih, size);
			std::string nn = n;
			zip.Set(nn, png);
		}
	}
	Bytes out;
	if (!PetApkSign(zip, key, &out, err)) return false;
	if (!PetWriteFile(outFile, out)) { *err = "cannot write " + outFile; return false; }
	return true;
}
