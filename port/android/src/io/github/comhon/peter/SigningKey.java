package io.github.comhon.peter;

import android.content.Context;
import android.net.Uri;

import java.io.ByteArrayInputStream;
import java.io.ByteArrayOutputStream;
import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.security.MessageDigest;
import java.security.cert.CertificateFactory;
import java.security.cert.X509Certificate;
import java.text.SimpleDateFormat;
import java.util.Locale;

/**
 * The key of the author: the applications that the editor makes (APK) are signed with it.  It lives in the private folder of this application
 * (peter-android.key, the format of the export library: PeterApkKey 1, n, e, d and the certificate); an update of an application has to be
 * signed with the same key, so the user can save a copy of it and load it again (here and in the settings).
 */
final class SigningKey
{
  private SigningKey() { }

  static File file(Context c) { return new File(c.getFilesDir(), "peter-android.key"); }

  static boolean exists(Context c) { return file(c).isFile() && file(c).length() > 0; }

  private static byte[] read(InputStream in) throws IOException
  {
    ByteArrayOutputStream o = new ByteArrayOutputStream();
    byte[] b = new byte[8192];
    int n;
    while ((n = in.read(b)) > 0)
    {
      o.write(b, 0, n);
      if (o.size() > 64 * 1024) throw new IOException("not a key");		// a key is about 1 kB
    }
    return o.toByteArray();
  }

  private static String field(String text, String name)
  {
    for (String line : text.split("\n"))
    {
      line = line.trim();
      if (line.startsWith(name + "=")) return line.substring(name.length() + 1);
    }
    return null;
  }

  private static byte[] unhex(String s)
  {
    byte[] b = new byte[s.length() / 2];
    for (int i = 0; i < b.length; i++) b[i] = (byte) Integer.parseInt(s.substring(2 * i, 2 * i + 2), 16);
    return b;
  }

  /** The text is a key of the editor (all four parts, a readable certificate). */
  static boolean valid(byte[] data)
  {
    try
    {
      String t = new String(data, "UTF-8");
      if (!t.startsWith("PeterApkKey ")) return false;
      if (field(t, "n") == null || field(t, "e") == null || field(t, "d") == null) return false;
      String cert = field(t, "cert");
      if (cert == null || cert.length() < 64) return false;
      return certificate(cert) != null;
    }
    catch (Throwable e) { return false; }
  }

  private static X509Certificate certificate(String hex)
  {
    try
    {
      return (X509Certificate) CertificateFactory.getInstance("X.509").generateCertificate(new ByteArrayInputStream(unhex(hex)));
    }
    catch (Throwable e) { return null; }
  }

  /** The name, the date and the fingerprint of the key for the settings; null when there is no key (or it is damaged). */
  static String describe(Context c)
  {
    try
    {
      if (!exists(c)) return null;
      String t = new String(read(new FileInputStream(file(c))), "UTF-8");
      X509Certificate x = certificate(field(t, "cert"));
      if (x == null) return null;
      byte[] h = MessageDigest.getInstance("SHA-256").digest(x.getEncoded());
      StringBuilder fp = new StringBuilder();
      for (int i = 0; i < 8; i++) { if (i > 0) fp.append(':'); fp.append(String.format(Locale.US, "%02X", h[i] & 255)); }
      String name = x.getSubjectDN().getName();
      if (name.startsWith("CN=")) name = name.substring(3);
      return name + " · " + new SimpleDateFormat("yyyy-MM-dd", Locale.US).format(x.getNotBefore()) + "\nSHA-256 " + fp + "…";
    }
    catch (Throwable e) { return null; }
  }

  /** A copy of the key into the file that the user chose. */
  static void save(Context c, Uri to) throws IOException
  {
    if (!exists(c)) throw new IOException("no key");
    OutputStream out = c.getContentResolver().openOutputStream(to);
    if (out == null) throw new IOException("cannot write");
    try { out.write(read(new FileInputStream(file(c)))); }
    finally { out.close(); }
  }

  /** The key from the file that the user chose replaces the key; a file that is not a key is refused (the key stays as it is). */
  static void load(Context c, Uri from) throws IOException
  {
    InputStream in = c.getContentResolver().openInputStream(from);
    if (in == null) throw new IOException("cannot read");
    byte[] data;
    try { data = read(in); }
    finally { in.close(); }
    if (!valid(data)) throw new IOException(c.getString(R.string.key_not_a_key));
    install(c, data);
  }

  private static void install(Context c, byte[] data) throws IOException
  {
    File tmp = new File(file(c).getPath() + ".new");
    FileOutputStream o = new FileOutputStream(tmp);
    try { o.write(data); }
    finally { o.close(); }
    if (!tmp.renameTo(file(c))) throw new IOException("cannot replace the key");
  }

  /** A new key (the editor's export library makes it: libpetedit --make-key); it takes some seconds, so not on the main thread. */
  static void make(Context c, String author) throws IOException
  {
    File exe = new File(c.getApplicationInfo().nativeLibraryDir, "libpetedit.so");
    File tmp = new File(c.getCacheDir(), "new-peter-android.key");
    tmp.delete();
    try
    {
      Process p = new ProcessBuilder(exe.getAbsolutePath(), "--make-key", tmp.getAbsolutePath(), author).redirectErrorStream(true).start();
      read(p.getInputStream());
      if (p.waitFor() != 0 || !tmp.isFile()) throw new IOException(c.getString(R.string.key_make_failed));
    }
    catch (InterruptedException e) { throw new IOException("interrupted"); }
    byte[] data = read(new FileInputStream(tmp));
    tmp.delete();
    if (!valid(data)) throw new IOException(c.getString(R.string.key_make_failed));
    install(c, data);
  }
}
