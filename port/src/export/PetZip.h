// Reading and writing ZIP files (APK is a ZIP).  The entries are copied as they are (compressed or not); new ones are stored.
#ifndef PETZIP_H
#define PETZIP_H

#include "PetCrypto.h"
#include <string>
#include <vector>

struct ZipEntry
{
	std::string name;
	uint16_t method;		// 0 stored, 8 deflate
	uint16_t flags;
	uint16_t time, date;
	uint32_t crc, csize, usize;
	Bytes data;				// the data as it is in the file (compressed when method is 8)
};

struct ZipFile
{
	std::vector<ZipEntry> entries;
	int Find(const std::string& name) const;
	void Set(const std::string& name, const Bytes& content);		// a new or a replaced entry (stored)
	void Remove(const std::string& name);
};

uint32_t PetCrc32(const void* data, size_t len);
bool ZipRead(const Bytes& file, ZipFile* zip, std::string* err);
// the file; alignment: the data of a stored entry starts at a multiple of this (4 for an APK); the signing block (may be empty) goes before the
// central directory; its size is needed first for the offsets, so the writer is split in two steps
struct ZipLayout
{
	Bytes before;			// the local headers and the data
	Bytes directory;		// the central directory
	Bytes end;				// the end of central directory (the offset of the directory is not final yet: Finish fixes it)
};
void ZipWrite(const ZipFile& zip, int align, ZipLayout* out);
Bytes ZipFinish(const ZipLayout& l, const Bytes& signingBlock);

#endif
