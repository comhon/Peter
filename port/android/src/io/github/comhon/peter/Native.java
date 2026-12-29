package io.github.comhon.peter;

import android.view.Surface;

/** The functions of libpeter.so (the runtime of Peter, PlatAndroid.cpp).  Used in the process of the player only. */
final class Native
{
  static { System.loadLibrary("peter"); }

  /** The folder of the data of the runtime, the locale (for example cs_CZ.UTF-8), the 3D ("es", "core", "compat", "auto" or "soft"), the size of the display. */
  static native void init(String dataDir, String lang, String gl, int screenW, int screenH);
  /** Starts the program on a thread of its own: the exe file, the folder that is its current directory, the parameters. */
  static native void start(String program, String workDir, String cmdline);
  /** The surface of the view (null when it is gone). */
  static native void surface(Surface surface);
  /** The size of the view in pixels. */
  static native void viewSize(int w, int h);
  /** kind 0 down, 1 move, 2 up; the position in the view; button 1 = left, 2 = right. */
  static native void touch(int kind, float x, float y, int button);
  static native void androidKey(int keyCode, boolean down);
  static native void windowsKey(int vk, boolean down, boolean ext);
  static native void text(String text);
  /** The user closes the window of the program. */
  static native void close();
  static native void active(boolean active);
}
