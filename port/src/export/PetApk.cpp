#include "PetApk.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

// ---------------------------------------------------------------------------------------------------------------------- the key file

static std::string Hex(const Bytes& b)
{
	static const char* h = "0123456789abcdef";
	std::string s;
	for (size_t i = 0; i < b.size(); i++) { s += h[b[i] >> 4]; s += h[b[i] & 15]; }
	return s;
}
static Bytes FromHex(const std::string& s)
{
	Bytes b;
	for (size_t i = 0; i + 1 < s.size(); i += 2) { unsigned x = 0; sscanf(s.substr(i, 2).c_str(), "%2x", &x); b.push_back((uint8_t)x); }
	return b;
}

bool PetApkKeyMake(const std::string& cn, PetApkKey* key)
{
	if (!PetRsaGenerate(2048, &key->rsa)) return false;
	key->cert = PetCertificate(key->rsa, cn, 30);
	return true;
}

std::string PetApkKeyToText(const PetApkKey& k)
{
	return "PeterApkKey 1\nn=" + Hex(k.rsa.n) + "\ne=" + Hex(k.rsa.e) + "\nd=" + Hex(k.rsa.d) + "\ncert=" + Hex(k.cert) + "\n";
}

bool PetApkKeyFromText(const std::string& t, PetApkKey* k)
{
	if (t.compare(0, 12, "PeterApkKey ") != 0) return false;
	size_t p = 0;
	while (p < t.size())
	{
		size_t e = t.find('\n', p);
		if (e == std::string::npos) e = t.size();
		std::string line = t.substr(p, e - p);
		p = e + 1;
		size_t q = line.find('=');
		if (q == std::string::npos) continue;
		std::string name = line.substr(0, q), val = line.substr(q + 1);
		if (name == "n") k->rsa.n = FromHex(val); else if (name == "e") k->rsa.e = FromHex(val);
		else if (name == "d") k->rsa.d = FromHex(val); else if (name == "cert") k->cert = FromHex(val);
	}
	return k->Valid();
}

// ---------------------------------------------------------------------------------------------------------------------- the signature

static void Put32(Bytes& b, uint32_t v) { for (int i = 0; i < 4; i++) b.push_back((uint8_t)(v >> (8 * i))); }
static void Put64(Bytes& b, uint64_t v) { for (int i = 0; i < 8; i++) b.push_back((uint8_t)(v >> (8 * i))); }
static void PutLen(Bytes& b, const Bytes& v) { Put32(b, (uint32_t)v.size()); b.insert(b.end(), v.begin(), v.end()); }

// a header line of the manifest: lines of 72 bytes at most, the rest goes on in lines that start with a space
static std::string Fold(const std::string& line)
{
	std::string out;
	size_t i = 0, first = 70;
	while (line.size() - i > first)
	{
		out += line.substr(i, first) + "\r\n ";
		i += first; first = 69;
	}
	out += line.substr(i) + "\r\n";
	return out;
}

static Bytes PkcsSignedData(const PetApkKey& key, const Bytes& sf)
{
	// the signature of CERT.SF in the form that Java reads (a PKCS #7 SignedData without the signed attributes)
	extern Bytes PetDerSignedData(const Bytes& cert, const Bytes& sig, const Bytes& sf);
	Bytes sig = PetRsaSignSha256(key.rsa, sf.empty() ? (const void*)"" : &sf[0], sf.size());
	return PetDerSignedData(key.cert, sig, sf);
}

bool PetApkSign(ZipFile zip, const PetApkKey& key, Bytes* result, std::string* err)
{
	if (!key.Valid()) { *err = "no key"; return false; }
	// no old signatures
	for (size_t i = zip.entries.size(); i-- > 0;)
	{
		const std::string& n = zip.entries[i].name;
		if (n.compare(0, 9, "META-INF/") == 0 && (n.size() > 3 && (n.compare(n.size() - 3, 3, ".SF") == 0 || n.compare(n.size() - 4, 4, ".RSA") == 0 || n.compare(n.size() - 3, 3, ".MF") == 0 || n.compare(n.size() - 4, 4, ".DSA") == 0 || n.compare(n.size() - 3, 3, ".EC") == 0)))
			zip.entries.erase(zip.entries.begin() + i);
	}
	// v1: the manifest, the signature file, the certificate
	std::string mf = "Manifest-Version: 1.0\r\nCreated-By: 1.0 (Peter)\r\n\r\n";
	std::vector<std::string> sections;
	for (size_t i = 0; i < zip.entries.size(); i++)
	{
		const ZipEntry& e = zip.entries[i];
		if (e.name.empty() || e.name[e.name.size() - 1] == '/') continue;
		// the digest is of the uncompressed content: the entries that are compressed have to be inflated first
		Bytes content;
		if (e.method == 0) content = e.data;
		else
		{
			extern bool PetInflate(const Bytes& in, size_t usize, Bytes* out);
			if (!PetInflate(e.data, e.usize, &content)) { *err = "cannot read the entry " + e.name; return false; }
		}
		Bytes d = Sha256Of(content.empty() ? (const void*)"" : &content[0], content.size());
		std::string sec = Fold("Name: " + e.name) + "SHA-256-Digest: " + Base64(d) + "\r\n\r\n";
		sections.push_back(sec);
		mf += sec;
	}
	Bytes mfb(mf.begin(), mf.end());
	std::string sf = "Signature-Version: 1.0\r\nSHA-256-Digest-Manifest: " + Base64(Sha256Of(&mfb[0], mfb.size())) + "\r\nCreated-By: 1.0 (Peter)\r\nX-Android-APK-Signed: 2\r\n\r\n";
	size_t k = 0;
	for (size_t i = 0; i < zip.entries.size(); i++)
	{
		const ZipEntry& e = zip.entries[i];
		if (e.name.empty() || e.name[e.name.size() - 1] == '/') continue;
		const std::string& sec = sections[k++];
		Bytes sb(sec.begin(), sec.end());
		sf += Fold("Name: " + e.name) + "SHA-256-Digest: " + Base64(Sha256Of(&sb[0], sb.size())) + "\r\n\r\n";
	}
	Bytes sfb(sf.begin(), sf.end());
	zip.Set("META-INF/MANIFEST.MF", mfb);
	zip.Set("META-INF/CERT.SF", sfb);
	zip.Set("META-INF/CERT.RSA", PkcsSignedData(key, sfb));

	// v2: the digests of the three parts of the file
	ZipLayout lay;
	ZipWrite(zip, 4, &lay);
	Bytes endForDigest = lay.end;
	uint32_t cdOff = (uint32_t)lay.before.size();
	for (int i = 0; i < 4; i++) endForDigest[16 + i] = (uint8_t)(cdOff >> (8 * i));
	const Bytes* parts[3] = { &lay.before, &lay.directory, &endForDigest };
	Bytes chunkDigests; uint32_t chunks = 0;
	for (int s = 0; s < 3; s++)
	{
		const Bytes& part = *parts[s];
		for (size_t off = 0; off < part.size() || (off == 0 && part.empty()); off += 1048576)
		{
			size_t n = part.size() - off < 1048576 ? part.size() - off : 1048576;
			Sha256 h;
			uint8_t pre[5] = { 0xa5, (uint8_t)n, (uint8_t)(n >> 8), (uint8_t)(n >> 16), (uint8_t)(n >> 24) };
			h.Update(pre, 5);
			if (n) h.Update(&part[off], n);
			uint8_t d[32]; h.Final(d);
			chunkDigests.insert(chunkDigests.end(), d, d + 32); chunks++;
			if (part.empty()) break;
		}
	}
	Sha256 top;
	uint8_t pre[5] = { 0x5a, (uint8_t)chunks, (uint8_t)(chunks >> 8), (uint8_t)(chunks >> 16), (uint8_t)(chunks >> 24) };
	top.Update(pre, 5); top.Update(&chunkDigests[0], chunkDigests.size());
	uint8_t topDigest[32]; top.Final(topDigest);

	Bytes digestRec; Put32(digestRec, 0x0103); PutLen(digestRec, Bytes(topDigest, topDigest + 32));
	Bytes digests; PutLen(digests, digestRec);
	Bytes certs; PutLen(certs, key.cert);
	Bytes attrs;
	Bytes signedData; PutLen(signedData, digests); PutLen(signedData, certs); PutLen(signedData, attrs);
	Bytes sig = PetRsaSignSha256(key.rsa, &signedData[0], signedData.size());
	Bytes sigRec; Put32(sigRec, 0x0103); PutLen(sigRec, sig);
	Bytes sigs; PutLen(sigs, sigRec);
	Bytes signer; PutLen(signer, signedData); PutLen(signer, sigs); PutLen(signer, PetPublicKeyInfo(key.rsa));
	Bytes signers; PutLen(signers, signer);
	Bytes value; PutLen(value, signers);
	Bytes pair; Put64(pair, 4 + value.size()); Put32(pair, 0x7109871a); pair.insert(pair.end(), value.begin(), value.end());
	Bytes block;
	Put64(block, pair.size() + 8 + 16);
	block.insert(block.end(), pair.begin(), pair.end());
	Put64(block, pair.size() + 8 + 16);
	const char magic[] = "APK Sig Block 42";
	block.insert(block.end(), magic, magic + 16);
	*result = ZipFinish(lay, block);
	return true;
}
