package io.github.comhon.peter;

import android.content.Context;

import java.io.File;
import java.io.FileOutputStream;
import java.io.FileReader;
import java.io.PrintWriter;
import java.io.StringWriter;

/** The report of a crash: the runtime (native code) writes files/crash.txt when it crashes, this class does it for the Java code. The library shows it at the next start. */
final class Crash
{
  static File file(Context c) { return new File(c.getFilesDir(), "crash.txt"); }

  static void install(final Context c)
  {
    final Thread.UncaughtExceptionHandler old = Thread.getDefaultUncaughtExceptionHandler();
    Thread.setDefaultUncaughtExceptionHandler(new Thread.UncaughtExceptionHandler()
    {
      public void uncaughtException(Thread t, Throwable e)
      {
        try
        {
          StringWriter sw = new StringWriter();
          e.printStackTrace(new PrintWriter(sw));
          FileOutputStream out = new FileOutputStream(file(c));
          try { out.write(("Peter app crash in thread " + t.getName() + "\n" + sw.toString()).getBytes("UTF-8")); } finally { out.close(); }
        }
        catch (Throwable x) { }
        if (old != null) old.uncaughtException(t, e);
      }
    });
  }

  /** The text of the report of the last crash, or null. */
  static String pending(Context c)
  {
    File f = file(c);
    if (!f.exists() || f.length() == 0) return null;
    try
    {
      FileReader r = new FileReader(f);
      try
      {
        char[] buf = new char[(int)Math.min(f.length(), 20000)];
        int n = r.read(buf);
        return new String(buf, 0, Math.max(n, 0));
      }
      finally { r.close(); }
    }
    catch (Throwable t) { return null; }
  }

  static void clear(Context c) { file(c).delete(); }
}
