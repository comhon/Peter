// The memory blocks of the programs.  A program works with the addresses of the blocks as with 32 bit numbers (it asks for a
// block, writes to and reads from it and passes the address to a DLL function).  The port gives the program addresses in a
// virtual space and turns them into pointers here; an address that does not belong to any block leads into a harmless buffer.
#include "Main.h"
#include <map>
#include <string.h>

void MemErr();

namespace
{
	struct VBlock { DWORD Base; BYTE* Ptr; int Size; };
	std::map<DWORD, VBlock> Blocks;				// by the start address
	DWORD NextBase = 0x01000000;
	const int SLACK = 4096;						// the blocks are a little bigger than the program asked for
	BYTE Sink[0x10000 + 4096];

	std::map<DWORD, VBlock>::iterator Find(DWORD addr)
	{
		std::map<DWORD, VBlock>::iterator it = Blocks.upper_bound(addr);
		if (it == Blocks.begin()) return Blocks.end();
		--it;
		if (addr < it->second.Base + (DWORD)it->second.Size + SLACK) return it;
		return Blocks.end();
	}
}

DWORD VMemNew(int size)
{
	if (size < 0) size = 0;
	VBlock b;
	b.Size = size;
	b.Ptr = (BYTE*)calloc((size_t)size + SLACK, 1);
	if (!b.Ptr) MemErr();
	b.Base = NextBase;
	NextBase += (((DWORD)size + SLACK + 16) + 4095) & ~4095u;
	Blocks[b.Base] = b;
	return b.Base;
}

void VMemFree(DWORD addr)
{
	std::map<DWORD, VBlock>::iterator it = Blocks.find(addr);
	if (it == Blocks.end()) return;
	free(it->second.Ptr);
	Blocks.erase(it);
}

DWORD VMemResize(DWORD addr, int size)
{
	if (addr == 0) return VMemNew(size);
	std::map<DWORD, VBlock>::iterator it = Blocks.find(addr);
	if (it == Blocks.end()) return VMemNew(size);
	if (size < 0) size = 0;
	BYTE* p = (BYTE*)realloc(it->second.Ptr, (size_t)size + SLACK);
	if (!p) MemErr();
	if (size > it->second.Size) memset(p + it->second.Size, 0, (size_t)(size - it->second.Size) + SLACK);
	it->second.Ptr = p;
	it->second.Size = size;
	return addr;
}

void* VMemPtr(DWORD addr)
{
	std::map<DWORD, VBlock>::iterator it = Find(addr);
	if (it == Blocks.end()) return Sink + (addr & 0xffff);
	return it->second.Ptr + (addr - it->second.Base);
}

DWORD VMemAddr(const void* p)
{
	const BYTE* q = (const BYTE*)p;
	if (q >= Sink && q < Sink + sizeof(Sink)) return (DWORD)(q - Sink);
	for (std::map<DWORD, VBlock>::iterator it = Blocks.begin(); it != Blocks.end(); ++it)
		if (q >= it->second.Ptr && q < it->second.Ptr + it->second.Size + SLACK) return it->second.Base + (DWORD)(q - it->second.Ptr);
	return 0;
}

// the range of bytes lies in one block
bool VMemRange(DWORD addr, size_t bytes)
{
	std::map<DWORD, VBlock>::iterator it = Find(addr);
	if (it == Blocks.end()) return false;
	return (size_t)(addr - it->second.Base) + bytes <= (size_t)it->second.Size;
}
