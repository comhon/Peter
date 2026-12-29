// The PCM output of the platform layer on SDL2: the runtime mixes the sound itself and queues finished buffers here; the audio
// thread of SDL takes them in the order they came and plays silence when the queue is empty.  SDL_AUDIODRIVER=disk writes the sound
// to a file (tests), SDL_AUDIODRIVER=dummy plays nothing.
#define SDL_MAIN_HANDLED
#include <SDL.h>
#include "Main.h"
#include <deque>
#include <vector>

namespace
{
	struct Buf
	{
		std::vector<unsigned char>	data;
		size_t						pos;
	};

	SDL_AudioDeviceID		Dev = 0;
	SDL_AudioSpec			Spec;
	std::deque<Buf>			Queue;				// protected by the lock of the audio device
	double					SamplesPlayed = 0;
	int						Channels = 2, Bytes = 2;
	bool					Paused = false;

	void SDLCALL Callback(void*, Uint8* stream, int len)
	{
		int done = 0;
		while (done < len && !Queue.empty())
		{
			Buf& b = Queue.front();
			size_t n = b.data.size() - b.pos;
			if (n > (size_t)(len - done)) n = (size_t)(len - done);
			memcpy(stream + done, &b.data[b.pos], n);
			b.pos += n;
			done += (int)n;
			SamplesPlayed += (double)n / (Channels * Bytes);
			if (b.pos >= b.data.size()) Queue.pop_front();
		}
		if (done < len) memset(stream + done, Spec.silence, len - done);
	}
}

BOOL PlatAudioOpen(int rate, int channels, int bits)
{
	PlatAudioClose();
	if (rate <= 0 || channels <= 0 || channels > 8 || (bits != 8 && bits != 16 && bits != 32)) return FALSE;
	if (!SDL_WasInit(SDL_INIT_AUDIO))
	{
		if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0)
		{
			fprintf(stderr, "SDL audio: %s\n", SDL_GetError());
			return FALSE;
		}
	}

	SDL_AudioSpec want;
	memset(&want, 0, sizeof(want));
	want.freq = rate;
	want.channels = (Uint8)channels;
	want.format = (bits == 8) ? AUDIO_U8 : (bits == 16 ? AUDIO_S16SYS : AUDIO_S32SYS);
	want.samples = 1024;
	want.callback = Callback;
	Dev = SDL_OpenAudioDevice(NULL, 0, &want, &Spec, 0);		// no change allowed: SDL converts to what the device wants
	if (!Dev)
	{
		fprintf(stderr, "SDL audio: %s\n", SDL_GetError());
		return FALSE;
	}
	Channels = channels;
	Bytes = bits / 8;
	SamplesPlayed = 0;
	Paused = false;
	Queue.clear();
	SDL_PauseAudioDevice(Dev, 0);
	return TRUE;
}

void PlatAudioClose()
{
	if (Dev)
	{
		SDL_CloseAudioDevice(Dev);
		Dev = 0;
	}
	Queue.clear();
}

void PlatAudioReset()
{
	if (!Dev) return;
	SDL_LockAudioDevice(Dev);
	Queue.clear();
	SamplesPlayed = 0;
	SDL_UnlockAudioDevice(Dev);
}

BOOL PlatAudioWrite(const void* data, int size)
{
	if (!Dev) return FALSE;
	if (size <= 0) return TRUE;
	Buf b;
	b.data.assign((const unsigned char*)data, (const unsigned char*)data + size);
	b.pos = 0;
	SDL_LockAudioDevice(Dev);
	Queue.push_back(std::move(b));
	SDL_UnlockAudioDevice(Dev);
	return TRUE;
}

int PlatAudioPending()
{
	if (!Dev) return 0;
	SDL_LockAudioDevice(Dev);
	int n = (int)Queue.size();
	SDL_UnlockAudioDevice(Dev);
	return n;
}

void PlatAudioPause(BOOL pause)
{
	Paused = pause != FALSE;
	if (Dev) SDL_PauseAudioDevice(Dev, Paused ? 1 : 0);
}

DWORD PlatAudioPosition()
{
	if (!Dev) return 0;
	SDL_LockAudioDevice(Dev);
	DWORD p = (DWORD)SamplesPlayed;
	SDL_UnlockAudioDevice(Dev);
	return p;
}
