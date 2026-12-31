#include "PetCrypto.h"
#include <string.h>
#include <stdio.h>
#include <time.h>
#ifdef _WIN32
#include <windows.h>
#endif

// ---------------------------------------------------------------------------------------------------------------------- SHA-256

static const uint32_t K256[64] = {
	0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5, 0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
	0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da, 0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
	0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85, 0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
	0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3, 0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2 };

static inline uint32_t Ror(uint32_t x, int n) { return (x >> n) | (x << (32 - n)); }

static void Block(uint32_t h[8], const uint8_t* p)
{
	uint32_t w[64];
	for (int i = 0; i < 16; i++) w[i] = ((uint32_t)p[4 * i] << 24) | ((uint32_t)p[4 * i + 1] << 16) | ((uint32_t)p[4 * i + 2] << 8) | p[4 * i + 3];
	for (int i = 16; i < 64; i++)
	{
		uint32_t s0 = Ror(w[i - 15], 7) ^ Ror(w[i - 15], 18) ^ (w[i - 15] >> 3), s1 = Ror(w[i - 2], 17) ^ Ror(w[i - 2], 19) ^ (w[i - 2] >> 10);
		w[i] = w[i - 16] + s0 + w[i - 7] + s1;
	}
	uint32_t a = h[0], b = h[1], c = h[2], d = h[3], e = h[4], f = h[5], g = h[6], hh = h[7];
	for (int i = 0; i < 64; i++)
	{
		uint32_t S1 = Ror(e, 6) ^ Ror(e, 11) ^ Ror(e, 25), ch = (e & f) ^ (~e & g), t1 = hh + S1 + ch + K256[i] + w[i];
		uint32_t S0 = Ror(a, 2) ^ Ror(a, 13) ^ Ror(a, 22), mj = (a & b) ^ (a & c) ^ (b & c), t2 = S0 + mj;
		hh = g; g = f; f = e; e = d + t1; d = c; c = b; b = a; a = t1 + t2;
	}
	h[0] += a; h[1] += b; h[2] += c; h[3] += d; h[4] += e; h[5] += f; h[6] += g; h[7] += hh;
}

Sha256::Sha256() : total(0), fill(0)
{
	static const uint32_t init[8] = { 0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a, 0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19 };
	memcpy(h, init, sizeof(h));
}
void Sha256::Update(const void* data, size_t len)
{
	const uint8_t* p = (const uint8_t*)data;
	total += len;
	if (fill)
	{
		size_t n = 64 - fill < len ? 64 - fill : len;
		memcpy(buf + fill, p, n); fill += n; p += n; len -= n;
		if (fill == 64) { Block(h, buf); fill = 0; }
	}
	while (len >= 64) { Block(h, p); p += 64; len -= 64; }
	if (len) { memcpy(buf, p, len); fill = len; }
}
void Sha256::Final(uint8_t out[32])
{
	uint64_t bits = total * 8;
	uint8_t pad = 0x80;
	Update(&pad, 1);
	uint8_t z = 0;
	while (fill != 56) Update(&z, 1);
	uint8_t l[8];
	for (int i = 0; i < 8; i++) l[i] = (uint8_t)(bits >> (56 - 8 * i));
	Update(l, 8);
	for (int i = 0; i < 8; i++) { out[4 * i] = h[i] >> 24; out[4 * i + 1] = h[i] >> 16; out[4 * i + 2] = h[i] >> 8; out[4 * i + 3] = h[i]; }
}
Bytes Sha256Of(const void* data, size_t len)
{
	Sha256 s; s.Update(data, len);
	Bytes r(32); s.Final(&r[0]);
	return r;
}

std::string Base64(const Bytes& b)
{
	static const char* t = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
	std::string s;
	for (size_t i = 0; i < b.size(); i += 3)
	{
		uint32_t v = (uint32_t)b[i] << 16 | (i + 1 < b.size() ? (uint32_t)b[i + 1] << 8 : 0) | (i + 2 < b.size() ? b[i + 2] : 0);
		s += t[v >> 18]; s += t[(v >> 12) & 63];
		s += i + 1 < b.size() ? t[(v >> 6) & 63] : '=';
		s += i + 2 < b.size() ? t[v & 63] : '=';
	}
	return s;
}

bool PetRandom(void* buf, size_t len)
{
#ifdef _WIN32
	typedef BOOLEAN(WINAPI * RtlGen)(PVOID, ULONG);
	HMODULE m = LoadLibraryA("advapi32.dll");
	RtlGen f = m ? (RtlGen)GetProcAddress(m, "SystemFunction036") : NULL;
	return f && f(buf, (ULONG)len);
#else
	FILE* f = fopen("/dev/urandom", "rb");
	if (!f) return false;
	bool ok = fread(buf, 1, len, f) == len;
	fclose(f);
	return ok;
#endif
}

// ---------------------------------------------------------------------------------------------------------------------- big numbers
// Little-endian 32-bit limbs.  Only what RSA needs: Montgomery multiplication and the exponentiation, a few small-number operations.

typedef std::vector<uint32_t> Big;

static void Trim(Big& a) { while (!a.empty() && a.back() == 0) a.pop_back(); }
static int Cmp(const Big& a, const Big& b)
{
	size_t n = a.size() > b.size() ? a.size() : b.size();
	for (size_t i = n; i-- > 0;)
	{
		uint32_t x = i < a.size() ? a[i] : 0, y = i < b.size() ? b[i] : 0;
		if (x != y) return x < y ? -1 : 1;
	}
	return 0;
}
static Big FromBytes(const Bytes& b)
{
	Big r((b.size() + 3) / 4, 0);
	for (size_t i = 0; i < b.size(); i++) r[i / 4] |= (uint32_t)b[b.size() - 1 - i] << (8 * (i % 4));
	Trim(r);
	return r;
}
static Bytes ToBytes(const Big& a, size_t minLen = 0)
{
	Bytes r;
	for (size_t i = 0; i < a.size() * 4; i++) r.push_back((uint8_t)(a[i / 4] >> (8 * (i % 4))));
	while (!r.empty() && r.back() == 0) r.pop_back();
	while (r.size() < minLen) r.push_back(0);
	Bytes o(r.rbegin(), r.rend());
	return o;
}
static Big Add(const Big& a, const Big& b)
{
	Big r; uint64_t c = 0;
	for (size_t i = 0; i < (a.size() > b.size() ? a.size() : b.size()) || c; i++)
	{
		uint64_t s = c + (i < a.size() ? a[i] : 0) + (i < b.size() ? b[i] : 0);
		r.push_back((uint32_t)s); c = s >> 32;
	}
	return r;
}
static Big Sub(const Big& a, const Big& b)		// a >= b
{
	Big r(a.size()); int64_t c = 0;
	for (size_t i = 0; i < a.size(); i++)
	{
		int64_t s = (int64_t)a[i] - (i < b.size() ? b[i] : 0) + c;
		r[i] = (uint32_t)s; c = s >> 32;
	}
	Trim(r);
	return r;
}
static Big Mul(const Big& a, const Big& b)
{
	Big r(a.size() + b.size(), 0);
	for (size_t i = 0; i < a.size(); i++)
	{
		uint64_t c = 0;
		for (size_t j = 0; j < b.size(); j++)
		{
			uint64_t t = (uint64_t)a[i] * b[j] + r[i + j] + c;
			r[i + j] = (uint32_t)t; c = t >> 32;
		}
		r[i + b.size()] += (uint32_t)c;
	}
	Trim(r);
	return r;
}
static Big MulSmall(const Big& a, uint32_t m)
{
	Big r; uint64_t c = 0;
	for (size_t i = 0; i < a.size(); i++) { uint64_t t = (uint64_t)a[i] * m + c; r.push_back((uint32_t)t); c = t >> 32; }
	if (c) r.push_back((uint32_t)c);
	return r;
}
static uint32_t ModSmall(const Big& a, uint32_t m)
{
	uint64_t r = 0;
	for (size_t i = a.size(); i-- > 0;) r = ((r << 32) | a[i]) % m;
	return (uint32_t)r;
}
static Big DivSmall(const Big& a, uint32_t m)
{
	Big q(a.size()); uint64_t r = 0;
	for (size_t i = a.size(); i-- > 0;) { r = (r << 32) | a[i]; q[i] = (uint32_t)(r / m); r %= m; }
	Trim(q);
	return q;
}
static int BitLength(const Big& a)
{
	if (a.empty()) return 0;
	int n = (int)(a.size() - 1) * 32;
	uint32_t t = a.back();
	while (t) { n++; t >>= 1; }
	return n;
}
static bool Bit(const Big& a, int i) { return (size_t)(i / 32) < a.size() && ((a[i / 32] >> (i % 32)) & 1); }

struct Mont
{
	Big n; size_t k; uint32_t n0; Big r2;
	explicit Mont(const Big& mod) : n(mod), k(mod.size())
	{
		// n0 = -n^-1 mod 2^32 (Newton)
		uint32_t x = 1;
		for (int i = 0; i < 5; i++) x *= 2 - n[0] * x;
		n0 = (uint32_t)(0 - x);
		// R^2 mod n with R = 2^(32k): doubling 1 up
		Big t(1, 1);
		for (size_t i = 0; i < 64 * k; i++)
		{
			t = Add(t, t);
			if (Cmp(t, n) >= 0) t = Sub(t, n);
		}
		r2 = t;
	}
	Big Mul(const Big& a, const Big& b) const		// a*b/R mod n, a and b < n
	{
		std::vector<uint32_t> t(k + 2, 0);
		for (size_t i = 0; i < k; i++)
		{
			uint64_t c = 0, ai = i < a.size() ? a[i] : 0;
			for (size_t j = 0; j < k; j++)
			{
				uint64_t s = (uint64_t)t[j] + ai * (j < b.size() ? b[j] : 0) + c;
				t[j] = (uint32_t)s; c = s >> 32;
			}
			uint64_t s = (uint64_t)t[k] + c; t[k] = (uint32_t)s; t[k + 1] = (uint32_t)(s >> 32);
			uint32_t m = t[0] * n0;
			c = ((uint64_t)t[0] + (uint64_t)m * n[0]) >> 32;
			for (size_t j = 1; j < k; j++)
			{
				uint64_t u = (uint64_t)t[j] + (uint64_t)m * n[j] + c;
				t[j - 1] = (uint32_t)u; c = u >> 32;
			}
			s = (uint64_t)t[k] + c; t[k - 1] = (uint32_t)s;
			t[k] = t[k + 1] + (uint32_t)(s >> 32);
			t[k + 1] = 0;
		}
		Big r(t.begin(), t.begin() + k + 1);
		Trim(r);
		if (Cmp(r, n) >= 0) r = ::Sub(r, n);
		return r;
	}
	Big Pow(const Big& base, const Big& exp) const		// base^exp mod n
	{
		Big one(1, 1);
		Big b = base;
		if (Cmp(b, n) >= 0) { /* the callers keep the base below n */ }
		Big bm = Mul(b, r2), acc = Mul(one, r2);
		for (int i = BitLength(exp) - 1; i >= 0; i--)
		{
			acc = Mul(acc, acc);
			if (Bit(exp, i)) acc = Mul(acc, bm);
		}
		return Mul(acc, one);
	}
};

static Big RandomBig(int bits)
{
	Bytes b((bits + 7) / 8);
	PetRandom(&b[0], b.size());
	return FromBytes(b);
}

static bool IsPrime(const Big& n)
{
	static const uint32_t small[] = { 3, 5, 7, 11, 13, 17, 19, 23, 29, 31, 37, 41, 43, 47, 53, 59, 61, 67, 71, 73, 79, 83, 89, 97, 101, 103, 107, 109, 113, 127, 131, 137, 139, 149, 151, 157, 163, 167, 173, 179, 181, 191, 193, 197, 199, 211, 223, 227, 229, 233, 239, 241, 251 };
	for (size_t i = 0; i < sizeof(small) / sizeof(small[0]); i++) if (ModSmall(n, small[i]) == 0) return false;
	Big n1 = Sub(n, Big(1, 1));
	int s = 0;
	while (!Bit(n1, s)) s++;
	Big d = n1;
	for (int i = 0; i < s; i++)
	{
		for (size_t j = 0; j < d.size(); j++) d[j] = (d[j] >> 1) | (j + 1 < d.size() ? d[j + 1] << 31 : 0);
		Trim(d);
	}
	Mont m(n);
	Big one(1, 1);
	for (int round = 0; round < 6; round++)
	{
		Big a = RandomBig(BitLength(n) - 8);
		if (Cmp(a, Big(1, 2)) < 0) continue;
		Big x = m.Pow(a, d);
		if (Cmp(x, one) == 0 || Cmp(x, n1) == 0) continue;
		bool comp = true;
		for (int r = 1; r < s && comp; r++)
		{
			x = m.Mul(m.Mul(x, m.r2), m.Mul(x, m.r2));		// x*x mod n via Montgomery: (xR * xR)/R = x^2 R, so one more reduction
			x = m.Mul(x, Big(1, 1));
			if (Cmp(x, n1) == 0) comp = false;
		}
		if (comp) return false;
	}
	return true;
}

static Big RandomPrime(int bits)
{
	for (;;)
	{
		Big p = RandomBig(bits);
		p.resize((bits + 31) / 32, 0);
		for (int i = bits; i < (int)p.size() * 32; i++) p[i / 32] &= ~(1u << (i % 32));
		p[0] |= 1;
		p[(bits - 1) / 32] |= 1u << ((bits - 1) % 32);
		p[(bits - 2) / 32] |= 1u << ((bits - 2) % 32);
		Trim(p);
		if (IsPrime(p)) return p;
	}
}

bool PetRsaGenerate(int bits, PetRsaKey* key)
{
	const uint32_t e = 65537;
	for (int tries = 0; tries < 20; tries++)
	{
		Big p = RandomPrime(bits / 2), q = RandomPrime(bits / 2);
		if (Cmp(p, q) == 0) continue;
		Big p1 = Sub(p, Big(1, 1)), q1 = Sub(q, Big(1, 1));
		if (ModSmall(p1, e) == 0 || ModSmall(q1, e) == 0) continue;
		Big n = Mul(p, q);
		if (BitLength(n) != bits) continue;
		Big phi = Mul(p1, q1);
		// d = (1 + k*phi)/e with k*phi = -1 (mod e)
		uint32_t r = ModSmall(phi, e);
		int64_t t = 0, nt = 1, rr = e, nr = r;
		while (nr) { int64_t qq = rr / nr, tmp = t - qq * nt; t = nt; nt = tmp; tmp = rr - qq * nr; rr = nr; nr = tmp; }
		if (rr != 1) continue;
		if (t < 0) t += e;
		uint32_t k = (uint32_t)((e - (uint32_t)t) % e);
		Big d = DivSmall(Add(MulSmall(phi, k), Big(1, 1)), e);
		key->n = ToBytes(n); key->e = ToBytes(Big(1, e)); key->d = ToBytes(d);
		// a test: sign and verify
		Bytes s = PetRsaSignSha256(*key, "test", 4);
		if (!PetRsaVerifySha256(*key, "test", 4, s)) continue;
		return true;
	}
	return false;
}

static Bytes EmsaSha256(const void* data, size_t len, size_t k)
{
	static const uint8_t prefix[] = { 0x30, 0x31, 0x30, 0x0d, 0x06, 0x09, 0x60, 0x86, 0x48, 0x01, 0x65, 0x03, 0x04, 0x02, 0x01, 0x05, 0x00, 0x04, 0x20 };
	Bytes h = Sha256Of(data, len);
	Bytes em(k, 0xff);
	em[0] = 0; em[1] = 1;
	size_t tl = sizeof(prefix) + 32;
	em[k - tl - 1] = 0;
	memcpy(&em[k - tl], prefix, sizeof(prefix));
	memcpy(&em[k - 32], &h[0], 32);
	return em;
}

Bytes PetRsaSignSha256(const PetRsaKey& key, const void* data, size_t len)
{
	Big n = FromBytes(key.n), d = FromBytes(key.d);
	size_t k = key.n.size();
	Bytes em = EmsaSha256(data, len, k);
	Mont m(n);
	Big s = m.Pow(FromBytes(em), d);
	return ToBytes(s, k);
}

bool PetRsaVerifySha256(const PetRsaKey& key, const void* data, size_t len, const Bytes& sig)
{
	Big n = FromBytes(key.n), e = FromBytes(key.e);
	size_t k = key.n.size();
	if (sig.size() != k) return false;
	Mont m(n);
	Bytes em = ToBytes(m.Pow(FromBytes(sig), e), k);
	return em == EmsaSha256(data, len, k);
}

// ---------------------------------------------------------------------------------------------------------------------- DER

static Bytes Tlv(uint8_t tag, const Bytes& v)
{
	Bytes r; r.push_back(tag);
	size_t n = v.size();
	if (n < 128) r.push_back((uint8_t)n);
	else if (n < 256) { r.push_back(0x81); r.push_back((uint8_t)n); }
	else if (n < 65536) { r.push_back(0x82); r.push_back((uint8_t)(n >> 8)); r.push_back((uint8_t)n); }
	else { r.push_back(0x83); r.push_back((uint8_t)(n >> 16)); r.push_back((uint8_t)(n >> 8)); r.push_back((uint8_t)n); }
	r.insert(r.end(), v.begin(), v.end());
	return r;
}
static Bytes Cat(const Bytes& a, const Bytes& b) { Bytes r = a; r.insert(r.end(), b.begin(), b.end()); return r; }
static Bytes Cat(const Bytes& a, const Bytes& b, const Bytes& c) { return Cat(Cat(a, b), c); }
static Bytes Int(const Bytes& be)
{
	Bytes v = be;
	while (v.size() > 1 && v[0] == 0) v.erase(v.begin());
	if (v.empty()) v.push_back(0);
	if (v[0] & 0x80) v.insert(v.begin(), 0);
	return Tlv(0x02, v);
}
static Bytes Oid(const char* hex) { Bytes v; for (const char* p = hex; *p; p += 2) { unsigned x; sscanf(p, "%2x", &x); v.push_back((uint8_t)x); } return Tlv(0x06, v); }
static Bytes Null() { Bytes e; return Tlv(0x05, e); }
static Bytes Seq(const Bytes& v) { return Tlv(0x30, v); }

static Bytes AlgSha256WithRsa() { return Seq(Cat(Oid("2a864886f70d01010b"), Null())); }

static Bytes Name(const std::string& cn)
{
	Bytes s(cn.begin(), cn.end());
	Bytes atv = Seq(Cat(Oid("550403"), Tlv(0x0c, s)));
	return Seq(Tlv(0x31, atv));
}
static Bytes TimeUtc(time_t t)
{
	struct tm g;
#ifdef _WIN32
	gmtime_s(&g, &t);
#else
	gmtime_r(&t, &g);
#endif
	char b[24];
	// RFC 5280: UTCTime has two digits of the year and means 1950..2049; the later years are GeneralizedTime
	if (g.tm_year + 1900 >= 2050)
	{
		snprintf(b, sizeof(b), "%04d%02d%02d%02d%02d%02dZ", g.tm_year + 1900, g.tm_mon + 1, g.tm_mday, g.tm_hour, g.tm_min, g.tm_sec);
		return Tlv(0x18, Bytes(b, b + 15));
	}
	snprintf(b, sizeof(b), "%02d%02d%02d%02d%02d%02dZ", g.tm_year % 100, g.tm_mon + 1, g.tm_mday, g.tm_hour, g.tm_min, g.tm_sec);
	return Tlv(0x17, Bytes(b, b + 13));
}

Bytes PetPublicKeyInfo(const PetRsaKey& key)
{
	Bytes rsaKey = Seq(Cat(Int(key.n), Int(key.e)));
	Bytes bits; bits.push_back(0); bits.insert(bits.end(), rsaKey.begin(), rsaKey.end());
	return Seq(Cat(Seq(Cat(Oid("2a864886f70d010101"), Null())), Tlv(0x03, bits)));
}

Bytes PetCertificate(const PetRsaKey& key, const std::string& commonName, int validYears)
{
	time_t now = time(NULL);
	Bytes serial(8);
	PetRandom(&serial[0], serial.size());
	serial[0] &= 0x7f; if (serial[0] == 0) serial[0] = 1;
	Bytes validity = Seq(Cat(TimeUtc(now - 86400), TimeUtc(now + (time_t)validYears * 365 * 86400)));
	Bytes version = Tlv(0xa0, Int(Bytes(1, 2)));
	Bytes name = Name(commonName);
	Bytes tbs = Seq(Cat(Cat(version, Int(serial), AlgSha256WithRsa()), Cat(name, validity, name), PetPublicKeyInfo(key)));
	Bytes sig = PetRsaSignSha256(key, &tbs[0], tbs.size());
	Bytes bits; bits.push_back(0); bits.insert(bits.end(), sig.begin(), sig.end());
	return Seq(Cat(tbs, AlgSha256WithRsa(), Tlv(0x03, bits)));
}

// the PKCS #7 SignedData of a JAR signature (META-INF/CERT.RSA): the certificate and the signature of the signature file
Bytes PetDerSignedData(const Bytes& cert, const Bytes& sig, const Bytes& /*sf*/)
{
	Bytes sha256Alg = Seq(Cat(Oid("608648016503040201"), Null()));
	// the issuer and the serial number are those of the certificate: found in it (version, serial, algorithm, issuer)
	size_t p = 0;
	auto readTlv = [&](const Bytes& b, size_t at, size_t* hdr, size_t* len)
	{
		size_t l = b[at + 1], h = 2;
		if (l & 0x80) { size_t nb = l & 0x7f; l = 0; for (size_t i = 0; i < nb; i++) l = (l << 8) | b[at + 2 + i]; h = 2 + nb; }
		*hdr = h; *len = l;
	};
	size_t h0, l0; readTlv(cert, 0, &h0, &l0);						// the certificate
	p = h0;
	size_t h1, l1; readTlv(cert, p, &h1, &l1);						// tbsCertificate
	size_t q = p + h1;
	size_t hv, lv; readTlv(cert, q, &hv, &lv);						// [0] version
	if (cert[q] == 0xa0) q += hv + lv;
	size_t hs, ls; readTlv(cert, q, &hs, &ls);						// serial number
	Bytes serial(cert.begin() + q, cert.begin() + q + hs + ls);
	q += hs + ls;
	size_t ha, la; readTlv(cert, q, &ha, &la);						// the signature algorithm
	q += ha + la;
	size_t hi, li; readTlv(cert, q, &hi, &li);						// the issuer
	Bytes issuer(cert.begin() + q, cert.begin() + q + hi + li);
	Bytes issuerAndSerial = Seq(Cat(issuer, serial));
	Bytes signerInfo = Seq(Cat(Cat(Int(Bytes(1, 1)), issuerAndSerial, sha256Alg), Cat(AlgSha256WithRsa(), Tlv(0x04, sig))));
	Bytes contentInfo = Seq(Oid("2a864886f70d010701"));
	Bytes signedData = Seq(Cat(Cat(Int(Bytes(1, 1)), Tlv(0x31, sha256Alg), contentInfo), Cat(Tlv(0xa0, cert), Tlv(0x31, signerInfo))));
	return Seq(Cat(Oid("2a864886f70d010702"), Tlv(0xa0, signedData)));
}
