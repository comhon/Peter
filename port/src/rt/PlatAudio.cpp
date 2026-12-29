// The PCM output of the platform layer, version without a sound device: the queued buffers are "played" by the clock, so the
// runtime behaves as with a real device (sound ends, positions advance).  A real backend (SDL2, Android) replaces this file;
// the environment variable PETER_AUDIO_DUMP=file makes this one write the raw PCM it was given, for tests.
#include "Main.h"
#include <deque>

namespace
{
	bool		Opened = false;
	bool		Paused = false;
	int			Rate = 22050, Channels = 2, Bits = 16;
	DWORD		LastTick = 0;
	double		BytesPlayedOfFirst = 0;			// bytes of the first queued buffer played so far
	double		SamplesPlayed = 0;
	std::deque<int> Queue;						// sizes of the queued buffers
	FILE*		Dump = NULL;

	int BytesPerSec() { return Rate * Channels * (Bits / 8); }

	void Update()
	{
		DWORD now = PlatTicks();
		double ms = (double)(DWORD)(now - LastTick);
		LastTick = now;
		if (!Opened || Paused || Queue.empty() || BytesPerSec() <= 0) return;
		double bytes = ms * BytesPerSec() / 1000.0;
		while (bytes > 0 && !Queue.empty())
		{
			double left = Queue.front() - BytesPlayedOfFirst;
			if (bytes >= left)
			{
				bytes -= left;
				SamplesPlayed += left / (Channels * (Bits / 8));
				Queue.pop_front();
				BytesPlayedOfFirst = 0;
			}
			else
			{
				BytesPlayedOfFirst += bytes;
				SamplesPlayed += bytes / (Channels * (Bits / 8));
				bytes = 0;
			}
		}
	}
}

BOOL PlatAudioOpen(int rate, int channels, int bits)
{
	PlatAudioClose();
	if (rate <= 0 || channels <= 0 || bits <= 0) return FALSE;
	Rate = rate; Channels = channels; Bits = bits;
	Opened = true;
	Paused = false;
	LastTick = PlatTicks();
	BytesPlayedOfFirst = 0;
	SamplesPlayed = 0;
	Queue.clear();
	const char* d = getenv("PETER_AUDIO_DUMP");
	if (d && *d && !Dump) Dump = fopen(d, "ab");
	return TRUE;
}

void PlatAudioClose()
{
	Opened = false;
	Queue.clear();
	BytesPlayedOfFirst = 0;
	if (Dump) { fclose(Dump); Dump = NULL; }
}

void PlatAudioReset()
{
	Update();
	Queue.clear();
	BytesPlayedOfFirst = 0;
	SamplesPlayed = 0;
}

BOOL PlatAudioWrite(const void* data, int size)
{
	if (!Opened) return FALSE;
	Update();
	if (size > 0)
	{
		Queue.push_back(size);
		if (Dump) fwrite(data, 1, size, Dump);
	}
	return TRUE;
}

int PlatAudioPending()
{
	Update();
	return (int)Queue.size();
}

void PlatAudioPause(BOOL pause)
{
	Update();
	Paused = pause != FALSE;
}

DWORD PlatAudioPosition()
{
	Update();
	return (DWORD)SamplesPlayed;
}
