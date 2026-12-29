package io.github.comhon.peter;

import android.content.ContentResolver;
import android.content.Context;
import android.database.Cursor;
import android.net.Uri;
import android.provider.DocumentsContract;
import android.provider.OpenableColumns;

import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.Collections;
import java.util.Comparator;
import java.util.List;
import java.util.Locale;
import java.util.zip.ZipEntry;
import java.util.zip.ZipInputStream;

/**
 * The programs of the user.  Every import makes a folder in files/programs (a program is an exe file, with the files that belong to it next
 * to it); every exe file there is a program of the library.  The programs are the user's own files, the application brings none.
 */
final class Library
{
  static final class Item
  {
    String name;			// the name shown (the exe file without the extension)
    String group;			// the folder it was imported into
    File exe;
    File dir;
    long size;				// of the folder
    long time;				// the last change of the exe
    File thumb;
    String key() { return group + "/" + exe.getName(); }
  }

  interface Progress { void step(String what); }

  private final Context ctx;
  final File root;
  final File thumbs;

  Library(Context c)
  {
    ctx = c.getApplicationContext();
    root = new File(ctx.getFilesDir(), "programs");
    thumbs = new File(ctx.getFilesDir(), "thumbs");
    root.mkdirs();
    thumbs.mkdirs();
  }

  static String clean(String s)
  {
    StringBuilder b = new StringBuilder();
    for (int i = 0; i < s.length(); i++)
    {
      char ch = s.charAt(i);
      if (ch < 32 || ch == '/' || ch == '\\' || ch == ':' || ch == '*' || ch == '?' || ch == '"' || ch == '<' || ch == '>' || ch == '|') ch = '_';
      b.append(ch);
    }
    String r = b.toString().trim();
    while (r.startsWith(".")) r = r.substring(1);
    return r.length() == 0 ? "program" : r;
  }

  static boolean isExe(String name) { return name.toLowerCase(Locale.ROOT).endsWith(".exe"); }

  static long folderSize(File f)
  {
    if (f.isFile()) return f.length();
    long n = 0;
    File[] l = f.listFiles();
    if (l != null) for (File x : l) n += folderSize(x);
    return n;
  }

  /** All the programs, sorted by name. */
  List<Item> list()
  {
    ArrayList<Item> res = new ArrayList<Item>();
    File[] groups = root.listFiles();
    if (groups == null) return res;
    for (File g : groups)
    {
      if (!g.isDirectory()) continue;
      ArrayList<File> exes = new ArrayList<File>();
      collect(g, exes, 0);
      long size = -1;
      for (File e : exes)
      {
        Item it = new Item();
        it.exe = e;
        it.dir = e.getParentFile();
        it.group = g.getName();
        String n = e.getName();
        it.name = n.substring(0, n.length() - 4);
        it.time = e.lastModified();
        if (size < 0) size = folderSize(g);
        it.size = size;
        it.thumb = new File(thumbs, clean(it.group + "_" + e.getName()) + ".jpg");
        res.add(it);
      }
    }
    Collections.sort(res, new Comparator<Item>()
    {
      public int compare(Item a, Item b) { return a.name.compareToIgnoreCase(b.name); }
    });
    return res;
  }

  private static void collect(File dir, List<File> out, int depth)
  {
    File[] l = dir.listFiles();
    if (l == null) return;
    Arrays.sort(l);
    for (File f : l)
    {
      if (f.isFile() && isExe(f.getName())) out.add(f);
      else if (f.isDirectory() && depth < 2) collect(f, out, depth + 1);
    }
  }

  void delete(Item it)
  {
    deleteTree(new File(root, it.group));
    File[] l = thumbs.listFiles();
    if (l != null) for (File f : l) if (f.getName().startsWith(clean(it.group + "_"))) f.delete();
  }

  static void deleteTree(File f)
  {
    File[] l = f.listFiles();
    if (l != null) for (File x : l) deleteTree(x);
    f.delete();
  }

  // ---- import ----

  private File newGroup(String name)
  {
    name = clean(name);
    File d = new File(root, name);
    int n = 2;
    while (d.exists()) d = new File(root, name + " (" + (n++) + ")");
    d.mkdirs();
    return d;
  }

  static String displayName(ContentResolver r, Uri uri)
  {
    String name = null;
    Cursor c = null;
    try
    {
      c = r.query(uri, new String[] { OpenableColumns.DISPLAY_NAME }, null, null, null);
      if (c != null && c.moveToFirst()) name = c.getString(0);
    }
    catch (Exception e) { }
    finally { if (c != null) c.close(); }
    if (name == null)
    {
      String p = uri.getLastPathSegment();
      name = p == null ? "file" : p.substring(p.lastIndexOf('/') + 1);
    }
    return name;
  }

  private static void copy(InputStream in, File to) throws IOException
  {
    OutputStream out = new FileOutputStream(to);
    try
    {
      byte[] buf = new byte[65536];
      int n;
      while ((n = in.read(buf)) > 0) out.write(buf, 0, n);
    }
    finally { out.close(); }
  }

  /** Files chosen by the user: the exe files (each in a folder of its own) and the zip archives (unpacked). Gives the number of the programs added. */
  int importFiles(List<Uri> uris, Progress p) throws IOException
  {
    ContentResolver r = ctx.getContentResolver();
    int added = 0;
    File shared = null;			// the folder of the loose files of one import
    for (Uri u : uris)
    {
      String name = displayName(r, u);
      if (p != null) p.step(name);
      if (name.toLowerCase(Locale.ROOT).endsWith(".zip"))
      {
        File g = newGroup(name.substring(0, name.length() - 4));
        InputStream in = r.openInputStream(u);
        try { added += unzip(in, g); } finally { in.close(); }
        if (added == 0) { deleteTree(g); }
      }
      else
      {
        if (shared == null) shared = newGroup(uris.size() > 1 || !isExe(name) ? "Imported" : name.substring(0, name.length() - 4));
        InputStream in = r.openInputStream(u);
        try { copy(in, new File(shared, clean(name))); } finally { in.close(); }
        if (isExe(name)) added++;
      }
    }
    if (shared != null && added == 0) deleteTree(shared);
    return added;
  }

  /** Unpacks a zip archive into a folder (the names are checked, an entry cannot leave the folder). Gives the number of the exe files. */
  private static int unzip(InputStream in, File dir) throws IOException
  {
    int exes = 0;
    String base = dir.getCanonicalPath() + File.separator;
    ZipInputStream z = new ZipInputStream(in);
    ZipEntry e;
    byte[] buf = new byte[65536];
    while ((e = z.getNextEntry()) != null)
    {
      String n = e.getName().replace('\\', '/');
      File f = new File(dir, n);
      if (!f.getCanonicalPath().startsWith(base)) continue;
      if (e.isDirectory()) { f.mkdirs(); continue; }
      f.getParentFile().mkdirs();
      OutputStream out = new FileOutputStream(f);
      try
      {
        int k;
        while ((k = z.read(buf)) > 0) out.write(buf, 0, k);
      }
      finally { out.close(); }
      if (isExe(f.getName())) exes++;
    }
    return exes;
  }

  /** A folder (the tree of the document provider) with all it contains. Gives the number of the exe files. */
  int importTree(Uri tree, Progress p) throws IOException
  {
    ContentResolver r = ctx.getContentResolver();
    String docId = DocumentsContract.getTreeDocumentId(tree);
    Uri rootDoc = DocumentsContract.buildDocumentUriUsingTree(tree, docId);
    String name = displayName(r, rootDoc);
    File g = newGroup(name);
    int n = copyTree(r, tree, docId, g, p, 0);
    if (n == 0) deleteTree(g);
    return n;
  }

  private int copyTree(ContentResolver r, Uri tree, String docId, File dir, Progress p, int depth) throws IOException
  {
    int exes = 0;
    Uri children = DocumentsContract.buildChildDocumentsUriUsingTree(tree, docId);
    ArrayList<String[]> entries = new ArrayList<String[]>();
    Cursor c = r.query(children, new String[] { DocumentsContract.Document.COLUMN_DOCUMENT_ID, DocumentsContract.Document.COLUMN_DISPLAY_NAME,
      DocumentsContract.Document.COLUMN_MIME_TYPE }, null, null, null);
    try
    {
      while (c != null && c.moveToNext()) entries.add(new String[] { c.getString(0), c.getString(1), c.getString(2) });
    }
    finally { if (c != null) c.close(); }
    for (String[] e : entries)
    {
      String nm = clean(e[1]);
      if (DocumentsContract.Document.MIME_TYPE_DIR.equals(e[2]))
      {
        if (depth >= 6) continue;
        File sub = new File(dir, nm);
        sub.mkdirs();
        exes += copyTree(r, tree, e[0], sub, p, depth + 1);
      }
      else
      {
        if (p != null) p.step(e[1]);
        Uri doc = DocumentsContract.buildDocumentUriUsingTree(tree, e[0]);
        InputStream in = r.openInputStream(doc);
        if (in == null) continue;
        try { copy(in, new File(dir, nm)); } finally { in.close(); }
        if (isExe(nm)) exes++;
      }
    }
    return exes;
  }
}
