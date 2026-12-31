package io.github.comhon.peter;

import android.content.Context;
import android.content.res.AssetManager;
import android.graphics.Bitmap;
import android.os.Handler;
import android.os.Looper;
import android.util.Base64;
import android.util.Log;

import java.io.BufferedReader;
import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.InputStreamReader;
import java.io.OutputStream;
import java.io.RandomAccessFile;
import java.nio.ByteBuffer;
import java.nio.channels.FileChannel;
import java.util.Map;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;

/**
 * The editor of Peter: the program of the editor (libpetedit.so: the Win32 editor of Peter on the shim of the Windows API, a static executable
 * that lives in the low 4 GB of the memory), started as a process of its own.  Its screen is a file that this class maps and copies into a bitmap,
 * its input is a line of text for every event (see src/winshim/WinUiRemote.cpp for the protocol).  The process lives as long as the application,
 * so the editor does not lose its place when the activity is turned or goes to the background.
 */
final class EditorHost
{
  /** The editor tells the application (called on the UI thread). */
  interface Listener
  {
    void frame(int w, int h);
    void title(String title);
    void keyboard(boolean wanted);
    void run(String path);
    void share(String path);
    void dump(String path);
    void clipboard(String text);
    void ended(int code);
  }

  // the commands of the editor (resource.h), as the items of its menu
  static final int CMD_START = 6, CMD_NEW = 7, CMD_OPEN = 8, CMD_CLOSE = 9, CMD_SAVE = 10, CMD_CUT = 11, CMD_COPY = 12, CMD_PASTE = 13, CMD_HELP = 15,
    CMD_DELETE = 18, CMD_ABOUT = 19, CMD_UNDO = 22, CMD_REDO = 23, CMD_MAKE = 22000, CMD_DUMP = 22200, CMD_REFRESH = 22201;

  private static EditorHost instance;

  static synchronized EditorHost get(Context ctx)
  {
    if (instance == null || !instance.alive()) instance = new EditorHost(ctx.getApplicationContext());
    return instance;
  }

  static synchronized EditorHost peek() { return instance; }

  private final Context ctx;
  private final Handler ui = new Handler(Looper.getMainLooper());
  private final ExecutorService writer = Executors.newSingleThreadExecutor();
  private Process process;
  private OutputStream stdin;
  final File work, frameFile, programs, runtimes;
  private RandomAccessFile frameRaf;
  private FileChannel frameChannel;
  private ByteBuffer frameBuf;
  private long frameMapped;
  volatile Listener listener;
  volatile String title = "Peter";
  volatile int frameW, frameH;
  volatile int exitCode = Integer.MIN_VALUE;
  private int lastW, lastH;
  private String clip = "";

  private EditorHost(Context c)
  {
    ctx = c;
    work = new File(c.getFilesDir(), "editor");
    programs = new File(work, "Program");
    runtimes = new File(c.getFilesDir(), "runtimes");
    frameFile = new File(c.getCacheDir(), "editor.frame");
    programs.mkdirs();
    installRuntimes();
    start();
  }

  boolean alive()
  {
    if (process == null) return false;
    try { process.exitValue(); return false; } catch (IllegalThreadStateException e) { return true; }
  }

  // ---- the runtimes the editor makes programs from: a part of the application (assets/runtimes), copied where the editor finds them ----

  private void installRuntimes()
  {
    try
    {
      int version = ctx.getPackageManager().getPackageInfo(ctx.getPackageName(), 0).versionCode;
      File stamp = new File(runtimes, ".stamp");
      String want = String.valueOf(version);
      if (stamp.exists() && want.equals(readText(stamp))) return;
      copyAssets(ctx.getAssets(), "runtimes", runtimes);
      writeText(stamp, want);
    }
    catch (Exception e) { Log.w("PeterEditor", "runtimes: " + e); }
  }

  private static void copyAssets(AssetManager am, String from, File to) throws IOException
  {
    String[] list = am.list(from);
    if (list == null || list.length == 0)
    {
      to.getParentFile().mkdirs();
      InputStream in = am.open(from);
      FileOutputStream out = new FileOutputStream(to);
      byte[] b = new byte[65536];
      int n;
      while ((n = in.read(b)) > 0) out.write(b, 0, n);
      out.close();
      in.close();
      return;
    }
    to.mkdirs();
    for (String s : list) copyAssets(am, from + "/" + s, new File(to, s));
  }

  static String readText(File f)
  {
    try
    {
      BufferedReader r = new BufferedReader(new InputStreamReader(new java.io.FileInputStream(f), "UTF-8"));
      String s = r.readLine();
      r.close();
      return s == null ? "" : s;
    }
    catch (IOException e) { return ""; }
  }

  static void writeText(File f, String s) throws IOException
  {
    FileOutputStream o = new FileOutputStream(f);
    o.write(s.getBytes("UTF-8"));
    o.close();
  }

  // ---- the process ----

  private void start()
  {
    try
    {
      File exe = new File(ctx.getApplicationInfo().nativeLibraryDir, "libpetedit.so");
      ProcessBuilder pb = new ProcessBuilder(exe.getAbsolutePath());
      pb.directory(work);
      Map<String, String> env = pb.environment();
      env.put("PETER_ED_REMOTE", frameFile.getAbsolutePath());
      env.put("PETER_ED_FRAME", frameFile.getAbsolutePath());
      env.put("HOME", ctx.getFilesDir().getAbsolutePath());
      env.put("TMPDIR", ctx.getCacheDir().getAbsolutePath());
      env.put("PETER_RUNTIMES", runtimes.getAbsolutePath());
      env.put("PETER_KEY", keyFile().getAbsolutePath());
      env.put("PETER_ED_DUMP", new File(ctx.getCacheDir(), "editor.dump").getAbsolutePath());
      env.put("PETER_ED_SKIN", Ui.isNight(ctx) ? "material" : "material-light");  // the look of the editor follows the theme of the application
      env.put("PETER_ED_ICONS", new String[] { "mono", "material", "classic" }[Math.max(0, Math.min(2, Prefs.editorIcons(ctx)))]);
      env.put("LC_ALL", editorLocale());  // the language of the editor (its menus, the names of the elements) is chosen from it
      process = pb.start();
      stdin = process.getOutputStream();
      final InputStream out = process.getInputStream();
      final InputStream err = process.getErrorStream();
      new Thread("editor-messages") { public void run() { readMessages(out); } }.start();
      new Thread("editor-log") { public void run() { drain(err); } }.start();
    }
    catch (IOException e)
    {
      Log.e("PeterEditor", "cannot start the editor: " + e);
      exitCode = -1;
    }
  }

  /** The languages that the editor has texts for (and the fonts for); the others get English. */
  static String editorLocale()
  {
    java.util.Locale loc = java.util.Locale.getDefault();
    String l = loc.getLanguage();
    String[] ok = { "cs", "sk", "de", "fr", "it", "pl", "hu", "nl", "da", "fi", "no", "nb" };
    for (String o : ok) if (o.equals(l)) return l + "_" + (loc.getCountry().length() == 2 ? loc.getCountry() : l.toUpperCase(java.util.Locale.ROOT)) + ".UTF-8";
    return "en_US.UTF-8";
  }

  File keyFile() { return new File(ctx.getFilesDir(), "peter-android.key"); }

  private void drain(InputStream in)
  {
    try
    {
      BufferedReader r = new BufferedReader(new InputStreamReader(in, "UTF-8"));
      String l;
      while ((l = r.readLine()) != null) Log.i("PeterEditor", l);
    }
    catch (IOException e) { }
  }

  private void readMessages(InputStream in)
  {
    try
    {
      BufferedReader r = new BufferedReader(new InputStreamReader(in, "UTF-8"));
      String l;
      while ((l = r.readLine()) != null) message(l);
    }
    catch (IOException e) { }
    int code = -1;
    try { code = process.waitFor(); } catch (InterruptedException e) { }
    exitCode = code;
    ui.post(new Runnable() { public void run() { Listener l = listener; if (l != null) l.ended(exitCode); } });
  }

  private void message(final String line)
  {
    if (line.length() < 1) return;
    final String arg = EditorLine.arg(line);
    if (line.startsWith("F "))
    {
      String[] p = line.split(" ");
      if (p.length >= 4)
      {
        frameW = Integer.parseInt(p[2]);
        frameH = Integer.parseInt(p[3]);
        ui.removeCallbacks(frameNotice);
        ui.post(frameNotice);
      }
      return;
    }
    ui.post(new Runnable()
    {
      public void run()
      {
        Listener l = listener;
        if (line.startsWith("T ")) { title = arg; if (l != null) l.title(arg); }
        else if (line.startsWith("K ")) { if (l != null) l.keyboard(arg.equals("1")); }
        else if (line.startsWith("B ")) { clip = new String(Base64.decode(arg, Base64.DEFAULT)); if (l != null) l.clipboard(clip); }
        else if (line.startsWith("RUN ")) { if (l != null) l.run(arg); }
        else if (line.startsWith("SHARE ")) { if (l != null) l.share(arg); }
        else if (line.startsWith("DUMP ")) { if (l != null) l.dump(arg); }
      }
    });
  }

  private final Runnable frameNotice = new Runnable()
  {
    public void run() { Listener l = listener; if (l != null) l.frame(frameW, frameH); }
  };

  // ---- input ----

  void send(final String line)
  {
    if (stdin == null) return;
    writer.execute(new Runnable()
    {
      public void run()
      {
        try { stdin.write((line + "\n").getBytes("UTF-8")); stdin.flush(); }
        catch (IOException e) { }
      }
    });
  }

  void size(int w, int h)
  {
    if (w == lastW && h == lastH) return;
    lastW = w; lastH = h;
    send("r " + w + " " + h);
  }

  void mouseMove(int x, int y) { send("m " + x + " " + y); }
  void mouseDown(int x, int y, int b) { send("d " + x + " " + y + " " + b); }
  void mouseUp(int x, int y, int b) { send("u " + x + " " + y + " " + b); }
  void wheel(int x, int y, int n) { send("w " + x + " " + y + " " + n); }
  void key(int vk, int mods, boolean down) { send("k " + vk + " " + mods + " " + (down ? 1 : 0)); }
  void ch(int code) { send("c " + code); }
  void command(int id) { send("x " + id); }
  void clipboard(String text) { send("C " + Base64.encodeToString(text.getBytes(), Base64.NO_WRAP)); }

  /** Stops the editor: the work is saved first, the editor asks nothing then. */
  void stop()
  {
    command(CMD_SAVE);
    send("q");
    ui.postDelayed(new Runnable() { public void run() { if (alive()) process.destroy(); } }, 4000);
  }

  // ---- the screen ----

  /** Copies the last picture of the editor into the bitmap (of the size w x h); false = there is none. */
  synchronized boolean copyFrame(Bitmap bmp, int w, int h)
  {
    try
    {
      long need = 64L + (long) w * h * 4;
      if (frameBuf == null || frameMapped < need)
      {
        if (frameRaf == null) { if (!frameFile.exists()) return false; frameRaf = new RandomAccessFile(frameFile, "r"); frameChannel = frameRaf.getChannel(); }
        long len = frameChannel.size();
        if (len < need) return false;
        frameBuf = frameChannel.map(FileChannel.MapMode.READ_ONLY, 0, len);
        frameMapped = len;
      }
      ByteBuffer b = frameBuf.duplicate();
      b.position(64);
      b.limit(64 + w * h * 4);
      bmp.copyPixelsFromBuffer(b);
      return true;
    }
    catch (Exception e) { Log.w("PeterEditor", "frame: " + e); return false; }
  }

  /** The programs of the editor are in this folder (the editor lists it). */
  File programsDir() { return programs; }
}
