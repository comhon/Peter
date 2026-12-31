// A decoder of deflate (RFC 1951), small and slow enough: it is only needed to compute the digests of the compressed files of a template.
#include "PetCrypto.h"
#include <string.h>

namespace
{
	struct In
	{
		const uint8_t* p; size_t n, pos; uint32_t bits; int cnt; bool err;
		In(const Bytes& b) : p(b.empty() ? NULL : &b[0]), n(b.size()), pos(0), bits(0), cnt(0), err(false) {}
		int Bit() { if (cnt == 0) { if (pos >= n) { err = true; return 0; } bits = p[pos++]; cnt = 8; } int b = bits & 1; bits >>= 1; cnt--; return b; }
		uint32_t Get(int k) { uint32_t v = 0; for (int i = 0; i < k; i++) v |= (uint32_t)Bit() << i; return v; }
	};
	struct Huff { uint16_t count[16]; uint16_t symbol[320]; };

	void Build(Huff* h, const uint8_t* len, int n)
	{
		memset(h->count, 0, sizeof(h->count));
		for (int i = 0; i < n; i++) h->count[len[i]]++;
		uint16_t offs[16]; offs[1] = 0;
		for (int i = 1; i < 15; i++) offs[i + 1] = offs[i] + h->count[i];
		for (int i = 0; i < n; i++) if (len[i]) h->symbol[offs[len[i]]++] = (uint16_t)i;
	}
	int Decode(In& in, const Huff* h)
	{
		int code = 0, first = 0, index = 0;
		for (int l = 1; l <= 15; l++)
		{
			code |= in.Bit();
			int c = h->count[l];
			if (code - c < first) return h->symbol[index + (code - first)];
			index += c; first += c; first <<= 1; code <<= 1;
			if (in.err) return -1;
		}
		return -1;
	}
}

bool PetInflate(const Bytes& data, size_t usize, Bytes* out)
{
	static const uint16_t lbase[] = { 3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258 };
	static const uint16_t lext[] = { 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0 };
	static const uint16_t dbase[] = { 1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193, 257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577 };
	static const uint16_t dext[] = { 0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13 };
	In in(data);
	out->clear();
	out->reserve(usize);
	int last;
	do
	{
		last = in.Bit();
		int type = (int)in.Get(2);
		if (type == 0)
		{
			in.cnt = 0;
			if (in.pos + 4 > in.n) return false;
			size_t len = in.p[in.pos] | (in.p[in.pos + 1] << 8);
			in.pos += 4;
			if (in.pos + len > in.n) return false;
			out->insert(out->end(), in.p + in.pos, in.p + in.pos + len);
			in.pos += len;
		}
		else if (type == 1 || type == 2)
		{
			Huff lit, dist;
			if (type == 1)
			{
				uint8_t l[320];
				int i = 0;
				for (; i < 144; i++) l[i] = 8;
				for (; i < 256; i++) l[i] = 9;
				for (; i < 280; i++) l[i] = 7;
				for (; i < 288; i++) l[i] = 8;
				Build(&lit, l, 288);
				for (i = 0; i < 30; i++) l[i] = 5;
				Build(&dist, l, 30);
			}
			else
			{
				int nlen = (int)in.Get(5) + 257, ndist = (int)in.Get(5) + 1, ncode = (int)in.Get(4) + 4;
				static const uint8_t order[19] = { 16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15 };
				uint8_t l[320]; memset(l, 0, sizeof(l));
				for (int i = 0; i < ncode; i++) l[order[i]] = (uint8_t)in.Get(3);
				Huff cl; Build(&cl, l, 19);
				uint8_t lens[320]; memset(lens, 0, sizeof(lens));
				int idx = 0;
				while (idx < nlen + ndist)
				{
					int sym = Decode(in, &cl);
					if (sym < 0) return false;
					if (sym < 16) lens[idx++] = (uint8_t)sym;
					else
					{
						int rep, val = 0;
						if (sym == 16) { if (idx == 0) return false; val = lens[idx - 1]; rep = 3 + (int)in.Get(2); }
						else if (sym == 17) rep = 3 + (int)in.Get(3);
						else rep = 11 + (int)in.Get(7);
						if (idx + rep > nlen + ndist) return false;
						while (rep--) lens[idx++] = (uint8_t)val;
					}
				}
				Build(&lit, lens, nlen);
				Build(&dist, lens + nlen, ndist);
			}
			for (;;)
			{
				int sym = Decode(in, &lit);
				if (sym < 0 || in.err) return false;
				if (sym < 256) out->push_back((uint8_t)sym);
				else if (sym == 256) break;
				else
				{
					sym -= 257;
					if (sym >= 29) return false;
					int len = lbase[sym] + (int)in.Get(lext[sym]);
					int ds = Decode(in, &dist);
					if (ds < 0 || ds >= 30) return false;
					size_t d = dbase[ds] + in.Get(dext[ds]);
					if (d > out->size()) return false;
					size_t from = out->size() - d;
					for (int i = 0; i < len; i++) out->push_back((*out)[from + i]);
				}
			}
		}
		else return false;
		if (in.err) return false;
	} while (!last);
	return true;
}
