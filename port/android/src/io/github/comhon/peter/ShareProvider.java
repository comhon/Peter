package io.github.comhon.peter;

import android.content.ContentProvider;
import android.content.ContentValues;
import android.content.Context;
import android.database.Cursor;
import android.database.MatrixCursor;
import android.net.Uri;
import android.os.ParcelFileDescriptor;
import android.provider.OpenableColumns;
import android.util.Base64;

import java.io.File;
import java.io.FileNotFoundException;
import java.io.IOException;

/** Gives the files that the editor makes (the applications, the programs) to other applications (the share sheet): only files of this application. */
public final class ShareProvider extends ContentProvider
{
  static final String AUTHORITY = "io.github.comhon.peter.share";

  static Uri uri(File f)
  {
    String id = Base64.encodeToString(f.getAbsolutePath().getBytes(), Base64.URL_SAFE | Base64.NO_WRAP | Base64.NO_PADDING);
    return Uri.parse("content://" + AUTHORITY + "/" + id + "/" + Uri.encode(f.getName()));
  }

  private File file(Uri u) throws FileNotFoundException
  {
    try
    {
      String id = u.getPathSegments().get(0);
      File f = new File(new String(Base64.decode(id, Base64.URL_SAFE | Base64.NO_PADDING | Base64.NO_WRAP))).getCanonicalFile();
      Context c = getContext();
      String root = c.getFilesDir().getCanonicalPath() + File.separator;
      if (!f.getPath().startsWith(root) || !f.isFile()) throw new FileNotFoundException(u.toString());
      if (f.getName().endsWith(".key") || f.getPath().contains(File.separator + "shared_prefs" + File.separator)) throw new FileNotFoundException("private");
      return f;
    }
    catch (IOException e) { throw new FileNotFoundException(u.toString()); }
    catch (RuntimeException e) { throw new FileNotFoundException(u.toString()); }
  }

  @Override public boolean onCreate() { return true; }

  @Override public ParcelFileDescriptor openFile(Uri u, String mode) throws FileNotFoundException
  {
    return ParcelFileDescriptor.open(file(u), ParcelFileDescriptor.MODE_READ_ONLY);
  }

  @Override public Cursor query(Uri u, String[] proj, String sel, String[] args, String order)
  {
    try
    {
      File f = file(u);
      MatrixCursor c = new MatrixCursor(new String[] { OpenableColumns.DISPLAY_NAME, OpenableColumns.SIZE });
      c.addRow(new Object[] { f.getName(), f.length() });
      return c;
    }
    catch (FileNotFoundException e) { return null; }
  }

  @Override public String getType(Uri u)
  {
    try
    {
      String n = file(u).getName().toLowerCase();
      if (n.endsWith(".apk")) return "application/vnd.android.package-archive";
      if (n.endsWith(".exe")) return "application/x-msdownload";
    }
    catch (FileNotFoundException e) { }
    return "application/octet-stream";
  }

  @Override public Uri insert(Uri u, ContentValues v) { return null; }
  @Override public int delete(Uri u, String s, String[] a) { return 0; }
  @Override public int update(Uri u, ContentValues v, String s, String[] a) { return 0; }
}
