package io.github.comhon.peter;

import android.content.Context;
import android.os.Build;
import android.os.SystemClock;
import android.view.MotionEvent;

import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;

/**
 * The record of the touches (a diagnostic that the user turns on in the settings): every touch of the screen as the system gives it ("J" lines) and what
 * the runtime does with it ("N" lines: which control is under the finger, what the control does), with the time in milliseconds.  It is a text file that the
 * user can send, so that a touch that "does not work" can be seen: it did not come, it came to another place, or the control ignored it.
 */
final class TouchLog
{
  static final String NAME = "touch-log.txt";
  private static final long LIMIT = 400 * 1024;

  private static FileOutputStream out;
  static volatile boolean on;

  static File file(Context c) { return new File(c.getFilesDir(), NAME); }

  /** Opens the record when it is turned on in the settings (the process of the player). */
  static synchronized void open(Context c)
  {
    close();
    if (!Prefs.touchLog(c)) return;
    try
    {
      File f = file(c);
      if (f.length() > LIMIT) { File old = new File(f.getPath() + ".old"); old.delete(); f.renameTo(old); }
      out = new FileOutputStream(f, true);
      on = true;
      String ver = "";
      try { ver = c.getPackageManager().getPackageInfo(c.getPackageName(), 0).versionName; } catch (Exception e) { }
      line("J start version=" + ver + " device=" + Build.MANUFACTURER + " " + Build.MODEL + " android=" + Build.VERSION.RELEASE + " density=" + Ui.density);
      Native.touchLog(f.getPath());
    }
    catch (IOException e) { out = null; on = false; }
  }

  static synchronized void close()
  {
    on = false;
    try { Native.touchLog(null); } catch (Throwable t) { }
    if (out != null) { try { out.close(); } catch (IOException e) { } out = null; }
  }

  static synchronized void line(String s)
  {
    if (out == null) return;
    try { out.write((SystemClock.uptimeMillis() + " " + s + "\n").getBytes("UTF-8")); out.flush(); }
    catch (IOException e) { }
  }

  /** A touch event as the system gives it (all the fingers). */
  static void event(MotionEvent e, String what)
  {
    if (!on) return;
    StringBuilder b = new StringBuilder("J ").append(what).append(" n=").append(e.getPointerCount());
    for (int i = 0; i < e.getPointerCount(); i++)
    {
      b.append(" [id=").append(e.getPointerId(i)).append(' ').append((int)e.getX(i)).append(',').append((int)e.getY(i))
       .append(" size=").append(String.format("%.2f", e.getSize(i))).append(']');
    }
    line(b.toString());
  }
}
