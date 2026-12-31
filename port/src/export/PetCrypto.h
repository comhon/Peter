// The little cryptography that the signing of an APK needs: SHA-256, base64, and RSA (the keys are made here, the signature is
// PKCS#1 v1.5 with SHA-256).  No library is used, so the editor can sign on every system it runs on (Windows, Linux, Android).
#ifndef PETCRYPTO_H
#define PETCRYPTO_H

#include <stdint.h>
#include <string>
#include <vector>

typedef std::vector<uint8_t> Bytes;

struct Sha256
{
	uint32_t h[8];
	uint64_t total;
	uint8_t buf[64];
	size_t fill;
	Sha256();
	void Update(const void* data, size_t len);
	void Final(uint8_t out[32]);
};
Bytes Sha256Of(const void* data, size_t len);
std::string Base64(const Bytes& b);

// random bytes of the system (the urandom of Unix, the generator of Windows)
bool PetRandom(void* buf, size_t len);

// An RSA key: the modulus n, the public exponent e and the private exponent d (big-endian bytes without leading zeros).
struct PetRsaKey
{
	Bytes n, e, d;
	bool Valid() const { return !n.empty() && !e.empty() && !d.empty(); }
};
bool PetRsaGenerate(int bits, PetRsaKey* key);							// bits = 2048 is usual; takes a moment
Bytes PetRsaSignSha256(const PetRsaKey& key, const void* data, size_t len);	// PKCS#1 v1.5 signature of the SHA-256 of the data
bool PetRsaVerifySha256(const PetRsaKey& key, const void* data, size_t len, const Bytes& sig);

// DER: the self-signed certificate of a key, and the public key (SubjectPublicKeyInfo)
Bytes PetCertificate(const PetRsaKey& key, const std::string& commonName, int validYears);
Bytes PetPublicKeyInfo(const PetRsaKey& key);

#endif
