package io.github.comhon.peter;

/** What the runtime (native thread) asks of the player: it is called from the thread of the program, the work is done on the UI thread. */
final class Bridge
{
  static volatile PlayerActivity player;

  static int messageBox(String text, String title, int flags)
  {
    PlayerActivity p = player;
    return p == null ? 1 : p.messageBox(text, title, flags);
  }

  static String textDialog(String title, String t1, String t2, String t3, String cancel, String initial)
  {
    PlayerActivity p = player;
    return p == null ? null : p.textDialog(title, t1, t2, t3, cancel, initial);
  }

  static void clientSize(int w, int h, boolean full)
  {
    PlayerActivity p = player;
    if (p != null) p.clientSize(w, h, full);
  }

  static void title(String title)
  {
    PlayerActivity p = player;
    if (p != null) p.title(title);
  }

  static void keyboard(boolean show)
  {
    PlayerActivity p = player;
    if (p != null) p.keyboard(show);
  }

  static void finished(int code)
  {
    PlayerActivity p = player;
    if (p != null) p.finishedByProgram(code);
    else android.os.Process.killProcess(android.os.Process.myPid());
  }

  static void vibrate(int ms)
  {
    PlayerActivity p = player;
    if (p != null) p.vibrate(ms);
  }

  /** The program shows or stops showing 3D graphics; menu = controls of the program (a menu) are over them. */
  static void mode3d(boolean on, boolean menu)
  {
    PlayerActivity p = player;
    if (p != null) p.mode3d(on, menu);
  }

  // the music (Music.java)
  static int musicOpen(String path) { return Music.open(path); }
  static int musicPlay() { return Music.play(); }
  static void musicPause() { Music.pause(); }
  static void musicSeek(int ms) { Music.seek(ms); }
  static int musicPos() { return Music.pos(); }
  static int musicEnded() { return Music.ended(); }
  static void musicClose() { Music.close(); }
}
