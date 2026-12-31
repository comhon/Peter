// Making an Android application (APK) from the template of the player: the program is added, the manifest and the icon changed,
// the APK signed (v1 and v2).
#ifndef PETAPK_H
#define PETAPK_H

#include "PetCrypto.h"
#include "PetZip.h"

// the key of the author of the applications (a private key and its certificate), kept in a file of its own
struct PetApkKey
{
	PetRsaKey rsa;
	Bytes cert;
	bool Valid() const { return rsa.Valid() && !cert.empty(); }
};
bool PetApkKeyMake(const std::string& commonName, PetApkKey* key);
std::string PetApkKeyToText(const PetApkKey& key);
bool PetApkKeyFromText(const std::string& text, PetApkKey* key);

// signs the ZIP of an APK with the key: v1 (the files of META-INF) and v2 (the signing block); returns the new file
bool PetApkSign(ZipFile zip, const PetApkKey& key, Bytes* signedApk, std::string* err);

// changes strings of the binary manifest (the package, the label...): every string equal to one of the old ones is replaced
bool PetAxmlReplace(Bytes* axml, const std::vector<std::pair<std::string, std::string> >& replacements, std::string* err);

// the same for the strings of the values in resources.arsc (the labels of the application in the languages of the phone are there); a string that begins
// with unmatchedPrefix and is not among the old ones gets unmatchedValue (empty prefix = none); no match at all is not an error
bool PetArscReplace(Bytes* arsc, const std::vector<std::pair<std::string, std::string> >& replacements, const std::string& unmatchedPrefix, const std::string& unmatchedValue, std::string* err);

// a PNG file of RGBA pixels (0xAARRGGBB), no compression
Bytes PetPng(const uint32_t* px, int w, int h);

#endif
