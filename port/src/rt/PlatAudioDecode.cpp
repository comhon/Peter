// Decoding of the compressed sounds of the programs into 16 bit PCM: Microsoft ADPCM, IMA ADPCM and MP3 (dr_mp3).  The original
// asked the codecs of Windows for it.
#include "Main.h"
#include <vector>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

#define PET_DR_MP3_IMPLEMENTATION
#include "../../third_party/dr_mp3.h"

namespace
{
	inline int Clamp16(int v) { return v < -32768 ? -32768 : (v > 32767 ? 32767 : v); }
	inline int S16(const BYTE* p) { return (short)(p[0] | (p[1] << 8)); }

	// --- Microsoft ADPCM ---
	bool DecodeMsAdpcm(const BYTE* head, int headSize, const BYTE* data, int size, int channels, int blockAlign, std::vector<short>& pcm)
	{
		if (headSize < 22 || channels < 1 || channels > 2 || blockAlign < 7 * channels) return false;
		int numCoef = head[20] | (head[21] << 8);
		if (numCoef < 1 || numCoef > 16 || headSize < 22 + numCoef * 4) return false;
		std::vector<int> c1(numCoef), c2(numCoef);
		for (int i = 0; i < numCoef; i++) { c1[i] = S16(head + 22 + i * 4); c2[i] = S16(head + 24 + i * 4); }
		static const int adapt[16] = { 230, 230, 230, 230, 307, 409, 512, 614, 768, 614, 512, 409, 307, 230, 230, 230 };

		for (int pos = 0; pos + 7 * channels <= size; pos += blockAlign)
		{
			const BYTE* b = data + pos;
			int avail = size - pos < blockAlign ? size - pos : blockAlign;
			int pred[2], delta[2], s1[2], s2[2];
			const BYTE* p = b;
			for (int ch = 0; ch < channels; ch++) { pred[ch] = *p++; if (pred[ch] >= numCoef) pred[ch] = numCoef - 1; }
			for (int ch = 0; ch < channels; ch++) { delta[ch] = S16(p); p += 2; }
			for (int ch = 0; ch < channels; ch++) { s1[ch] = S16(p); p += 2; }
			for (int ch = 0; ch < channels; ch++) { s2[ch] = S16(p); p += 2; }
			for (int ch = 0; ch < channels; ch++) pcm.push_back((short)s2[ch]);
			for (int ch = 0; ch < channels; ch++) pcm.push_back((short)s1[ch]);

			int nib = 0, total = (avail - (int)(p - b)) * 2;
			for (int n = 0; n < total; n++)
			{
				int ch = n % channels;
				BYTE byte = p[n / 2];
				int v = (n & 1) ? (byte & 15) : (byte >> 4);
				int sv = v >= 8 ? v - 16 : v;
				int predict = (s1[ch] * c1[pred[ch]] + s2[ch] * c2[pred[ch]]) / 256 + sv * delta[ch];
				predict = Clamp16(predict);
				pcm.push_back((short)predict);
				s2[ch] = s1[ch];
				s1[ch] = predict;
				int d = (adapt[v] * delta[ch]) / 256;
				delta[ch] = d < 16 ? 16 : d;
				(void)nib;
			}
		}
		return !pcm.empty();
	}

	// --- IMA ADPCM ---
	bool DecodeImaAdpcm(const BYTE* data, int size, int channels, int blockAlign, std::vector<short>& pcm)
	{
		static const int stepTab[89] = {
			7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97, 107, 118,
			130, 143, 157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796, 876, 963, 1060,
			1166, 1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871, 5358, 5894, 6484,
			7132, 7845, 8630, 9493, 10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767 };
		static const int idxTab[8] = { -1, -1, -1, -1, 2, 4, 6, 8 };
		if (channels < 1 || channels > 2 || blockAlign < 4 * channels) return false;

		for (int pos = 0; pos + 4 * channels <= size; pos += blockAlign)
		{
			const BYTE* b = data + pos;
			int avail = size - pos < blockAlign ? size - pos : blockAlign;
			int pred[2], index[2];
			for (int ch = 0; ch < channels; ch++)
			{
				pred[ch] = S16(b + ch * 4);
				index[ch] = b[ch * 4 + 2];
				if (index[ch] > 88) index[ch] = 88;
				pcm.push_back((short)pred[ch]);
			}
			int groups = (avail - 4 * channels) / (4 * channels);
			std::vector<short> tmp((size_t)groups * 8 * channels);
			for (int g = 0; g < groups; g++)
			{
				for (int ch = 0; ch < channels; ch++)
				{
					const BYTE* q = b + 4 * channels + (g * channels + ch) * 4;
					for (int k = 0; k < 8; k++)
					{
						int v = (k & 1) ? (q[k / 2] >> 4) : (q[k / 2] & 15);
						int step = stepTab[index[ch]];
						int diff = step >> 3;
						if (v & 1) diff += step >> 2;
						if (v & 2) diff += step >> 1;
						if (v & 4) diff += step;
						if (v & 8) diff = -diff;
						pred[ch] = Clamp16(pred[ch] + diff);
						index[ch] += idxTab[v & 7];
						if (index[ch] < 0) index[ch] = 0;
						if (index[ch] > 88) index[ch] = 88;
						tmp[((size_t)g * 8 + k) * channels + ch] = (short)pred[ch];
					}
				}
			}
			pcm.insert(pcm.end(), tmp.begin(), tmp.end());
		}
		return !pcm.empty();
	}
}

BOOL PlatAudioDecode(int format, const BYTE* data, int size, int sizeHead, BYTE** out, int* outSize, int* rate, int* channels, int* bits)
{
	if (sizeHead < 18 || size <= sizeHead) return FALSE;
	int ch = data[2] | (data[3] << 8);
	int sps = data[4] | (data[5] << 8) | (data[6] << 16) | (data[7] << 24);
	int blockAlign = data[12] | (data[13] << 8);
	const BYTE* body = data + sizeHead;
	int bodySize = size - sizeHead;

	std::vector<short> pcm;
	int outRate = sps, outCh = ch;

	switch (format)
	{
	case WAVE_FORMAT_ADPCM:
		if (!DecodeMsAdpcm(data, sizeHead, body, bodySize, ch, blockAlign, pcm)) return FALSE;
		break;

	case WAVE_FORMAT_IMA_ADPCM:
		if (!DecodeImaAdpcm(body, bodySize, ch, blockAlign, pcm)) return FALSE;
		break;

	case WAVE_FORMAT_MPEGLAYER3:
	{
		ma_dr_mp3_config cfg;
		ma_uint64 frames = 0;
		short* p = ma_dr_mp3_open_memory_and_read_pcm_frames_s16(body, (size_t)bodySize, &cfg, &frames, NULL);
		if (!p || frames == 0 || cfg.channels < 1 || cfg.channels > 2) { free(p); return FALSE; }
		pcm.assign(p, p + (size_t)frames * cfg.channels);
		free(p);
		outRate = (int)cfg.sampleRate;
		outCh = (int)cfg.channels;
		break;
	}

	default:
		return FALSE;
	}

	// debugging aid: PETER_AUDIO_DUMP=<directory> writes every decoded sound as a WAV file
	if (const char* dir = getenv("PETER_AUDIO_DUMP"))
	{
		static int count = 0;
		char name[600];
		snprintf(name, sizeof(name), "%s/dec%03d_f%d.wav", dir, ++count, format);
		if (format != WAVE_FORMAT_MPEGLAYER3)		// the original data in a WAV container for a comparison with other decoders
		{
			char raw[600];
			snprintf(raw, sizeof(raw), "%s/raw%03d_f%d.wav", dir, count, format);
			if (FILE* rf = fopen(raw, "wb"))
			{
				unsigned hdr[5] = { 0x46464952, (unsigned)(4 + 8 + sizeHead + 8 + bodySize), 0x45564157, 0x20746d66, (unsigned)sizeHead };
				fwrite(hdr, 1, sizeof(hdr), rf);
				fwrite(data, 1, sizeHead, rf);
				unsigned dh[2] = { 0x61746164, (unsigned)bodySize };
				fwrite(dh, 1, sizeof(dh), rf);
				fwrite(body, 1, bodySize, rf);
				fclose(rf);
			}
		}
		if (FILE* f = fopen(name, "wb"))
		{
			unsigned dataBytes = (unsigned)(pcm.size() * 2);
			unsigned hdr[11] = { 0x46464952, 36 + dataBytes, 0x45564157, 0x20746d66, 16, 0, 0, 0, 0, 0, 0 };
			unsigned short* h16 = (unsigned short*)&hdr[5];
			h16[0] = 1; h16[1] = (unsigned short)outCh;
			hdr[6] = (unsigned)outRate; hdr[7] = (unsigned)(outRate * outCh * 2);
			h16 = (unsigned short*)&hdr[8]; h16[0] = (unsigned short)(outCh * 2); h16[1] = 16;
			hdr[9] = 0x61746164; hdr[10] = dataBytes;
			fwrite(hdr, 1, sizeof(hdr), f);
			fwrite(pcm.data(), 1, dataBytes, f);
			fclose(f);
		}
	}

	int bytes = (int)(pcm.size() * sizeof(short));
	BYTE* buf = (BYTE*)MemGet(bytes);
	memcpy(buf, pcm.data(), bytes);
	*out = buf;
	*outSize = bytes;
	*rate = outRate;
	*channels = outCh;
	*bits = 16;
	return TRUE;
}
