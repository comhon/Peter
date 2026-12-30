package io.github.comhon.peter;

import android.media.AudioManager;
import android.media.MediaPlayer;

/**
 * The music of a program (Peter plays MIDI, MP3, WAV ... files with the player of the system): the runtime writes the file and asks for
 * it here.  It is called from the thread of the program; the player is used from there only, the callbacks come on the main thread.
 */
final class Music
{
  private static final Object lock = new Object();
  private static MediaPlayer mp;
  private static boolean prepared, playing, ended, resumeOnForeground;

  static int open(String path)
  {
    synchronized (lock)
    {
      close();
      try
      {
        MediaPlayer m = new MediaPlayer();
        m.setAudioStreamType(AudioManager.STREAM_MUSIC);
        m.setDataSource(path);
        m.setOnCompletionListener(new MediaPlayer.OnCompletionListener()
        {
          public void onCompletion(MediaPlayer p) { synchronized (lock) { if (p == mp) { ended = true; playing = false; } } }
        });
        m.setOnErrorListener(new MediaPlayer.OnErrorListener()
        {
          public boolean onError(MediaPlayer p, int what, int extra) { synchronized (lock) { if (p == mp) { ended = true; playing = false; } } return true; }
        });
        m.prepare();
        mp = m;
        prepared = true; playing = false; ended = false;
        int d = m.getDuration();
        return d > 0 ? d : 1000;
      }
      catch (Throwable t)
      {
        mp = null; prepared = false;
        return -1;
      }
    }
  }

  static int play()
  {
    synchronized (lock)
    {
      if (mp == null || !prepared) return 0;
      try
      {
        if (ended) { mp.seekTo(0); ended = false; }
        mp.start();
        playing = true;
        return 1;
      }
      catch (Throwable t) { return 0; }
    }
  }

  static void pause()
  {
    synchronized (lock)
    {
      if (mp == null) return;
      try { if (mp.isPlaying()) mp.pause(); } catch (Throwable t) { }
      playing = false;
    }
  }

  static void seek(int ms)
  {
    synchronized (lock)
    {
      if (mp == null || !prepared) return;
      try { mp.seekTo(ms < 0 ? 0 : ms); ended = false; } catch (Throwable t) { }
    }
  }

  static int pos()
  {
    synchronized (lock)
    {
      if (mp == null || !prepared) return 0;
      try { return mp.getCurrentPosition(); } catch (Throwable t) { return 0; }
    }
  }

  /** The music has played to its end (reported once). */
  static int ended()
  {
    synchronized (lock)
    {
      if (!ended) return 0;
      ended = false;
      return 1;
    }
  }

  static void close()
  {
    synchronized (lock)
    {
      if (mp != null)
      {
        try { mp.stop(); } catch (Throwable t) { }
        try { mp.release(); } catch (Throwable t) { }
      }
      mp = null; prepared = false; playing = false; ended = false;
    }
  }

  /** The activity goes to the background: the music stops until it comes back. */
  static void background()
  {
    synchronized (lock)
    {
      resumeOnForeground = false;
      if (mp == null) return;
      try { if (mp.isPlaying()) { mp.pause(); resumeOnForeground = true; } } catch (Throwable t) { }
    }
  }

  static void foreground()
  {
    synchronized (lock)
    {
      if (mp == null || !resumeOnForeground) return;
      resumeOnForeground = false;
      try { mp.start(); } catch (Throwable t) { }
    }
  }
}
