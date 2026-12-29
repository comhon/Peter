// The PCM output of the platform layer on Android (OpenSL ES, a buffer queue): the runtime mixes the sound itself and queues finished
// buffers here; the player takes them in the order they came and plays silence when the queue is empty.  The output is always 16 bits
// (mono or stereo), the other formats are converted when they are queued.
#include "Main.h"
#include <SLES/OpenSLES.h>
#include <SLES/OpenSLES_Android.h>
#include <deque>
#include <vector>
#include <mutex>
#include <string.h>

namespace
{
	struct Buf
	{
		std::vector<short>	data;
		size_t				pos;
	};

	SLObjectItf				EngineObj = NULL, MixObj = NULL, PlayerObj = NULL;
	SLEngineItf				Engine = NULL;
	SLPlayItf				Play = NULL;
	SLAndroidSimpleBufferQueueItf Queue = NULL;
	std::mutex				Mutex;
	std::deque<Buf>			Pending;
	double					SamplesPlayed = 0;
	int						Channels = 2, SrcBits = 16;
	bool					Opened = false, Paused = false;

	const int				CHUNKS = 4;
	std::vector<short>		Chunk[CHUNKS];
	int						NextChunk = 0;
	size_t					ChunkSamples = 0;				// samples (all channels) in a chunk

	// fills the chunk with the queued sound, the rest is silence
	void Fill(std::vector<short>& chunk)
	{
		std::lock_guard<std::mutex> g(Mutex);
		size_t done = 0;
		while (done < ChunkSamples && !Pending.empty())
		{
			Buf& b = Pending.front();
			size_t n = b.data.size() - b.pos;
			if (n > ChunkSamples - done) n = ChunkSamples - done;
			memcpy(&chunk[done], &b.data[b.pos], n * sizeof(short));
			b.pos += n;
			done += n;
			SamplesPlayed += (double)n / Channels;
			if (b.pos >= b.data.size()) Pending.pop_front();
		}
		if (done < ChunkSamples) memset(&chunk[done], 0, (ChunkSamples - done) * sizeof(short));
	}

	void Callback(SLAndroidSimpleBufferQueueItf bq, void*)
	{
		std::vector<short>& c = Chunk[NextChunk];
		NextChunk = (NextChunk + 1) % CHUNKS;
		Fill(c);
		(*bq)->Enqueue(bq, &c[0], (SLuint32)(c.size() * sizeof(short)));
	}

	void Destroy()
	{
		if (PlayerObj) { (*PlayerObj)->Destroy(PlayerObj); PlayerObj = NULL; }
		if (MixObj) { (*MixObj)->Destroy(MixObj); MixObj = NULL; }
		if (EngineObj) { (*EngineObj)->Destroy(EngineObj); EngineObj = NULL; }
		Play = NULL; Queue = NULL; Engine = NULL;
	}
}

BOOL PlatAudioOpen(int rate, int channels, int bits)
{
	PlatAudioClose();
	if (rate < 4000 || rate > 192000 || channels < 1 || channels > 2 || (bits != 8 && bits != 16 && bits != 32)) return FALSE;

	if (slCreateEngine(&EngineObj, 0, NULL, 0, NULL, NULL) != SL_RESULT_SUCCESS) { Destroy(); return FALSE; }
	if ((*EngineObj)->Realize(EngineObj, SL_BOOLEAN_FALSE) != SL_RESULT_SUCCESS) { Destroy(); return FALSE; }
	if ((*EngineObj)->GetInterface(EngineObj, SL_IID_ENGINE, &Engine) != SL_RESULT_SUCCESS) { Destroy(); return FALSE; }
	if ((*Engine)->CreateOutputMix(Engine, &MixObj, 0, NULL, NULL) != SL_RESULT_SUCCESS) { Destroy(); return FALSE; }
	if ((*MixObj)->Realize(MixObj, SL_BOOLEAN_FALSE) != SL_RESULT_SUCCESS) { Destroy(); return FALSE; }

	SLDataLocator_AndroidSimpleBufferQueue locIn = { SL_DATALOCATOR_ANDROIDSIMPLEBUFFERQUEUE, CHUNKS };
	SLDataFormat_PCM fmt;
	fmt.formatType = SL_DATAFORMAT_PCM;
	fmt.numChannels = (SLuint32)channels;
	fmt.samplesPerSec = (SLuint32)rate * 1000;							// milliHertz
	fmt.bitsPerSample = SL_PCMSAMPLEFORMAT_FIXED_16;
	fmt.containerSize = SL_PCMSAMPLEFORMAT_FIXED_16;
	fmt.channelMask = (channels == 1) ? SL_SPEAKER_FRONT_CENTER : (SL_SPEAKER_FRONT_LEFT | SL_SPEAKER_FRONT_RIGHT);
	fmt.endianness = SL_BYTEORDER_LITTLEENDIAN;
	SLDataSource src = { &locIn, &fmt };
	SLDataLocator_OutputMix locOut = { SL_DATALOCATOR_OUTPUTMIX, MixObj };
	SLDataSink snk = { &locOut, NULL };
	const SLInterfaceID ids[1] = { SL_IID_ANDROIDSIMPLEBUFFERQUEUE };
	const SLboolean req[1] = { SL_BOOLEAN_TRUE };
	if ((*Engine)->CreateAudioPlayer(Engine, &PlayerObj, &src, &snk, 1, ids, req) != SL_RESULT_SUCCESS) { Destroy(); return FALSE; }
	if ((*PlayerObj)->Realize(PlayerObj, SL_BOOLEAN_FALSE) != SL_RESULT_SUCCESS) { Destroy(); return FALSE; }
	if ((*PlayerObj)->GetInterface(PlayerObj, SL_IID_PLAY, &Play) != SL_RESULT_SUCCESS) { Destroy(); return FALSE; }
	if ((*PlayerObj)->GetInterface(PlayerObj, SL_IID_ANDROIDSIMPLEBUFFERQUEUE, &Queue) != SL_RESULT_SUCCESS) { Destroy(); return FALSE; }
	if ((*Queue)->RegisterCallback(Queue, Callback, NULL) != SL_RESULT_SUCCESS) { Destroy(); return FALSE; }

	Channels = channels;
	SrcBits = bits;
	SamplesPlayed = 0;
	Paused = false;
	Pending.clear();
	ChunkSamples = (size_t)rate * channels / 50;							// 20 ms
	if (ChunkSamples < (size_t)channels * 64) ChunkSamples = (size_t)channels * 64;
	for (int i = 0; i < CHUNKS; i++) Chunk[i].assign(ChunkSamples, 0);
	NextChunk = 0;
	Opened = true;

	// the queue starts with silence, the callback keeps it filled
	for (int i = 0; i < CHUNKS; i++)
	{
		(*Queue)->Enqueue(Queue, &Chunk[i][0], (SLuint32)(Chunk[i].size() * sizeof(short)));
	}
	NextChunk = 0;
	(*Play)->SetPlayState(Play, SL_PLAYSTATE_PLAYING);
	return TRUE;
}

void PlatAudioClose()
{
	if (Play) (*Play)->SetPlayState(Play, SL_PLAYSTATE_STOPPED);
	Destroy();
	Opened = false;
	std::lock_guard<std::mutex> g(Mutex);
	Pending.clear();
}

void PlatAudioReset()
{
	if (!Opened) return;
	std::lock_guard<std::mutex> g(Mutex);
	Pending.clear();
	SamplesPlayed = 0;
}

BOOL PlatAudioWrite(const void* data, int size)
{
	if (!Opened) return FALSE;
	if (size <= 0) return TRUE;
	Buf b;
	b.pos = 0;
	if (SrcBits == 16)
	{
		const short* s = (const short*)data;
		b.data.assign(s, s + size / 2);
	}
	else if (SrcBits == 8)
	{
		const unsigned char* s = (const unsigned char*)data;
		b.data.resize(size);
		for (int i = 0; i < size; i++) b.data[i] = (short)(((int)s[i] - 128) << 8);
	}
	else
	{
		const int* s = (const int*)data;
		int n = size / 4;
		b.data.resize(n);
		for (int i = 0; i < n; i++) b.data[i] = (short)(s[i] >> 16);
	}
	std::lock_guard<std::mutex> g(Mutex);
	Pending.push_back(std::move(b));
	return TRUE;
}

int PlatAudioPending()
{
	if (!Opened) return 0;
	std::lock_guard<std::mutex> g(Mutex);
	return (int)Pending.size();
}

void PlatAudioPause(BOOL pause)
{
	Paused = pause != FALSE;
	if (Play) (*Play)->SetPlayState(Play, Paused ? SL_PLAYSTATE_PAUSED : SL_PLAYSTATE_PLAYING);
}

DWORD PlatAudioPosition()
{
	if (!Opened) return 0;
	std::lock_guard<std::mutex> g(Mutex);
	return (DWORD)SamplesPlayed;
}
