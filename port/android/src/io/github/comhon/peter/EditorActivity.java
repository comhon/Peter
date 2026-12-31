package io.github.comhon.peter;

import android.app.Activity;
import android.app.Dialog;
import android.content.ClipData;
import android.content.ClipboardManager;
import android.content.Context;
import android.content.Intent;
import android.net.Uri;
import android.os.Bundle;
import android.view.Gravity;
import android.view.KeyEvent;
import android.view.View;
import android.view.ViewGroup;
import android.view.inputmethod.InputMethodManager;
import android.widget.FrameLayout;
import android.widget.LinearLayout;
import android.widget.TextView;
import android.widget.Toast;

import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.util.ArrayList;
import java.util.zip.ZipEntry;
import java.util.zip.ZipInputStream;

/**
 * The editor of Peter: the screen of the editor process (EditorHost) with an app bar of Material around it.  The editor works as on a computer
 * (its menu, its trees, its pictures); the app bar has what a phone needs: the keyboard, start, save, and the commands of the application
 * (making an app, importing programs, the lessons, the zoom).
 */
public class EditorActivity extends Activity implements EditorHost.Listener, LessonPanel.Owner
{
  private static final int REQ_IMPORT = 41, REQ_KEY_SAVE = 42, REQ_KEY_LOAD = 43;

  private EditorHost host;
  private EditorView view;
  private TextView titleView;
  private boolean keyboardWanted, keyboardOn;
  private LinearLayout content;
  private LessonPanel panel;
  private View lessonButton;

  @Override protected void onCreate(Bundle b)
  {
    super.onCreate(b);
    Crash.install(this);
    Ui.init(this);
    Ui.bars(this);
    host = EditorHost.get(this);
    if (host.exitCode == -1 && !host.alive())
    {
      Toast.makeText(this, R.string.editor_unavailable, Toast.LENGTH_LONG).show();
    }
    build();
    host.listener = this;
    onNewIntent(getIntent());
  }

  private void build()
  {
    LinearLayout root = new LinearLayout(this);
    root.setOrientation(LinearLayout.VERTICAL);
    root.setBackgroundColor(Ui.c.surface);

    LinearLayout bar = new LinearLayout(this);
    bar.setOrientation(LinearLayout.HORIZONTAL);
    bar.setGravity(Gravity.CENTER_VERTICAL);
    bar.setBackgroundColor(Ui.c.container);
    bar.setPadding(Ui.dp(4), 0, Ui.dp(4), 0);
    bar.addView(Ui.iconButton(this, R.drawable.ic_arrow_back, Ui.c.onSurface, new View.OnClickListener()
    {
      public void onClick(View v) { finish(); }
    }));
    titleView = Ui.text(this, host.title, Ui.TITLE_MEDIUM, Ui.c.onSurface, true);
    titleView.setSingleLine(true);
    titleView.setEllipsize(android.text.TextUtils.TruncateAt.END);
    LinearLayout.LayoutParams tp = new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1);
    tp.leftMargin = Ui.dp(8);
    bar.addView(titleView, tp);
    lessonButton = Ui.iconButton(this, R.drawable.ic_style, Ui.c.primary, new View.OnClickListener()
    {
      public void onClick(View v) { if (panel != null) panel.setVisibility(panel.getVisibility() == View.VISIBLE ? View.GONE : View.VISIBLE); }
    });
    lessonButton.setVisibility(View.GONE);
    bar.addView(lessonButton);
    bar.addView(Ui.iconButton(this, R.drawable.ic_keyboard, Ui.c.onSurfaceVariant, new View.OnClickListener()
    {
      public void onClick(View v) { toggleKeyboard(); }
    }));
    bar.addView(Ui.iconButton(this, R.drawable.ic_play, Ui.c.primary, new View.OnClickListener()
    {
      public void onClick(View v) { host.command(EditorHost.CMD_START); }
    }));
    bar.addView(Ui.iconButton(this, R.drawable.ic_menu, Ui.c.onSurfaceVariant, new View.OnClickListener()
    {
      public void onClick(View v) { showMenu(); }
    }));
    root.addView(bar, new LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, Ui.dp(56)));

    content = new LinearLayout(this);
    content.setOrientation(LinearLayout.HORIZONTAL);
    view = new EditorView(this, host);
    view.setScale(Prefs.editorScale(this, Ui.density), Prefs.editorScaleSet(this) ? 480 : 640);
    content.addView(view, new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.MATCH_PARENT, 1));
    root.addView(content, new LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, 0, 1));
    setContentView(root);
    view.requestFocus();
  }

  @Override protected void onNewIntent(Intent i)
  {
    // the program to edit (from the library or from a lesson): it is copied into the folder of the editor and chosen there
    if (i == null) return;
    String lessonId = i.getStringExtra("lesson");
    if (lessonId != null) startLesson(lessonId);
    String path = i.getStringExtra("edit");
    if (path != null)
    {
      File src = new File(path);
      File dst = new File(host.programsDir(), src.getName());
      try { copy(src, dst); host.command(EditorHost.CMD_REFRESH); }
      catch (IOException e) { Toast.makeText(this, e.toString(), Toast.LENGTH_LONG).show(); }
    }
  }

  @Override protected void onResume()
  {
    super.onResume();
    host.listener = this;
    view.frame(host.frameW > 0 ? host.frameW : 1, host.frameH > 0 ? host.frameH : 1);
    ClipboardManager cm = (ClipboardManager) getSystemService(Context.CLIPBOARD_SERVICE);
    if (cm != null && cm.hasPrimaryClip() && cm.getPrimaryClip().getItemCount() > 0)
    {
      CharSequence t = cm.getPrimaryClip().getItemAt(0).coerceToText(this);
      if (t != null) host.clipboard(t.toString());
    }
  }

  @Override protected void onStop()
  {
    super.onStop();
    // the work is saved when the application goes away (it may be stopped by the system)
    host.command(EditorHost.CMD_SAVE);
  }

  @Override protected void onDestroy()
  {
    super.onDestroy();
    if (host.listener == this) host.listener = null;
    if (isFinishing()) host.stop();
  }

  @Override public void onBackPressed()
  {
    // Esc of the editor (closes a menu or a dialog); the arrow of the app bar leaves the editor
    host.key(27, 0, true);
    host.key(27, 0, false);
  }

  // ---- the editor tells ----

  @Override public void frame(int w, int h)
  {
    if (view != null) view.frame(w, h);
    if (panel != null) panel.onEditorChanged();
  }

  @Override public void title(String t) { if (titleView != null) titleView.setText(t); }

  @Override public void keyboard(boolean wanted)
  {
    keyboardWanted = wanted;
    if (wanted != keyboardOn) toggleKeyboard();
  }

  private void toggleKeyboard()
  {
    InputMethodManager imm = (InputMethodManager) getSystemService(Context.INPUT_METHOD_SERVICE);
    if (imm == null) return;
    if (keyboardOn) imm.hideSoftInputFromWindow(view.getWindowToken(), 0);
    else { view.requestFocus(); imm.showSoftInput(view, InputMethodManager.SHOW_FORCED); }
    keyboardOn = !keyboardOn;
  }

  // ---- the lesson ----

  private void startLesson(String id)
  {
    try
    {
      Lessons.Lesson l = Lessons.find(Lessons.load(this, Lessons.language()), id);
      if (l == null) return;
      if (panel != null) content.removeView(panel);
      panel = new LessonPanel(this, l, this);
      int w = Math.min(Ui.dp(340), getResources().getDisplayMetrics().widthPixels * 38 / 100);
      content.addView(panel, new LinearLayout.LayoutParams(w, ViewGroup.LayoutParams.MATCH_PARENT));
      lessonButton.setVisibility(View.VISIBLE);
      host.command(EditorHost.CMD_REFRESH);
    }
    catch (Exception e) { Toast.makeText(this, getString(R.string.lesson_load_error) + " " + e, Toast.LENGTH_LONG).show(); }
  }

  @Override public void requestDump() { host.command(EditorHost.CMD_DUMP); }

  @Override public void showList()
  {
    if (panel != null) { content.removeView(panel); panel = null; }
    lessonButton.setVisibility(View.GONE);
    startActivity(new Intent(this, LessonsActivity.class));
  }

  @Override public void leave()
  {
    if (panel != null) { content.removeView(panel); panel = null; }
    lessonButton.setVisibility(View.GONE);
  }

  @Override public void dump(String path)
  {
    if (panel != null) panel.onDump(new File(path));
  }

  @Override public void run(String path)
  {
    if (panel != null) panel.onEvent("run");
    Intent i = new Intent(this, PlayerActivity.class);
    i.putExtra("path", path);
    i.putExtra("name", baseName(path));
    startActivity(i);
  }

  @Override public void share(String path)
  {
    if (panel != null) panel.onEvent("make");
    File f = new File(path);
    if (!f.isFile()) return;
    Intent send;
    File dll = new File(f.getParentFile(), "SDL2.dll");
    if (f.getName().toLowerCase().endsWith(".exe") && dll.isFile())
    {
      send = new Intent(Intent.ACTION_SEND_MULTIPLE);
      ArrayList<Uri> uris = new ArrayList<Uri>();
      uris.add(ShareProvider.uri(f));
      uris.add(ShareProvider.uri(dll));
      send.putParcelableArrayListExtra(Intent.EXTRA_STREAM, uris);
      send.setType("*/*");
    }
    else
    {
      send = new Intent(Intent.ACTION_SEND);
      send.putExtra(Intent.EXTRA_STREAM, ShareProvider.uri(f));
      send.setType(f.getName().toLowerCase().endsWith(".apk") ? "application/vnd.android.package-archive" : "application/octet-stream");
    }
    send.addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION);
    startActivity(Intent.createChooser(send, getString(R.string.editor_share, f.getName())));
  }

  @Override public void clipboard(String text)
  {
    ClipboardManager cm = (ClipboardManager) getSystemService(Context.CLIPBOARD_SERVICE);
    if (cm != null) cm.setPrimaryClip(ClipData.newPlainText("Peter", text));
  }

  @Override public void ended(int code)
  {
    if (isFinishing()) return;
    Dialog[] d = new Dialog[1];
    d[0] = Ui.dialog(this, getString(R.string.editor_ended_title), getString(R.string.editor_ended_text, code), null, getString(R.string.retry),
      new Runnable() { public void run() { recreate(); } }, getString(R.string.cancel), new Runnable() { public void run() { finish(); } }, null, null);
    d[0].show();
  }

  // ---- the menu of the application ----

  private void showMenu()
  {
    LinearLayout box = new LinearLayout(this);
    box.setOrientation(LinearLayout.VERTICAL);
    final Dialog[] dd = new Dialog[1];
    addItem(box, dd, R.drawable.ic_file, R.string.editor_save, new Runnable() { public void run() { host.command(EditorHost.CMD_SAVE); } });
    addItem(box, dd, R.drawable.ic_gamepad, R.string.editor_make, new Runnable() { public void run() { host.command(EditorHost.CMD_MAKE); } });
    addItem(box, dd, R.drawable.ic_style, R.string.editor_lessons, new Runnable() { public void run() { startActivity(new Intent(EditorActivity.this, LessonsActivity.class)); } });
    addItem(box, dd, R.drawable.ic_add, R.string.editor_import, new Runnable() { public void run() { importPrograms(); } });
    addItem(box, dd, R.drawable.ic_search, R.string.editor_zoom_in, new Runnable() { public void run() { zoom(0.5f); } });
    addItem(box, dd, R.drawable.ic_fit, R.string.editor_zoom_out, new Runnable() { public void run() { zoom(-0.5f); } });
    addItem(box, dd, R.drawable.ic_info, R.string.editor_key, new Runnable() { public void run() { keyMenu(); } });
    dd[0] = Ui.sheet(this, box);
    dd[0].show();
  }

  private void addItem(LinearLayout box, final Dialog[] dd, int icon, int text, final Runnable r)
  {
    box.addView(Ui.listItem(this, icon, getString(text), null, new View.OnClickListener()
    {
      public void onClick(View v) { dd[0].dismiss(); r.run(); }
    }));
  }

  private void zoom(float d)
  {
    float s = Math.max(1f, Math.min(5f, view.scale() + d));
    Prefs.setEditorScale(this, s);
    view.setScale(s, 480);
  }

  private void keyMenu()
  {
    LinearLayout box = new LinearLayout(this);
    box.setOrientation(LinearLayout.VERTICAL);
    TextView t = Ui.text(this, getString(R.string.editor_key_text), Ui.BODY_MEDIUM, Ui.c.onSurfaceVariant, false);
    t.setPadding(Ui.dp(16), Ui.dp(4), Ui.dp(16), Ui.dp(12));
    box.addView(t);
    final Dialog[] dd = new Dialog[1];
    addItem(box, dd, R.drawable.ic_down, R.string.editor_key_save, new Runnable()
    {
      public void run()
      {
        Intent i = new Intent(Intent.ACTION_CREATE_DOCUMENT).addCategory(Intent.CATEGORY_OPENABLE).setType("application/octet-stream").putExtra(Intent.EXTRA_TITLE, "peter-android.key");
        startActivityForResult(i, REQ_KEY_SAVE);
      }
    });
    addItem(box, dd, R.drawable.ic_up, R.string.editor_key_load, new Runnable()
    {
      public void run()
      {
        startActivityForResult(new Intent(Intent.ACTION_OPEN_DOCUMENT).addCategory(Intent.CATEGORY_OPENABLE).setType("*/*"), REQ_KEY_LOAD);
      }
    });
    dd[0] = Ui.sheet(this, box);
    dd[0].show();
  }

  private void importPrograms()
  {
    Intent i = new Intent(Intent.ACTION_OPEN_DOCUMENT).addCategory(Intent.CATEGORY_OPENABLE).setType("*/*").putExtra(Intent.EXTRA_ALLOW_MULTIPLE, true);
    startActivityForResult(i, REQ_IMPORT);
  }

  @Override protected void onActivityResult(int req, int res, Intent data)
  {
    super.onActivityResult(req, res, data);
    if (res != RESULT_OK || data == null) return;
    try
    {
      if (req == REQ_IMPORT)
      {
        int n = 0;
        if (data.getClipData() != null) for (int k = 0; k < data.getClipData().getItemCount(); k++) n += importOne(data.getClipData().getItemAt(k).getUri());
        else if (data.getData() != null) n = importOne(data.getData());
        Toast.makeText(this, getResources().getQuantityString(R.plurals.added, n, n), Toast.LENGTH_SHORT).show();
        host.command(EditorHost.CMD_REFRESH);
      }
      else if (req == REQ_KEY_SAVE)
      {
        OutputStream out = getContentResolver().openOutputStream(data.getData());
        copyStream(new FileInputStream(host.keyFile()), out);
        Toast.makeText(this, R.string.editor_key_saved, Toast.LENGTH_SHORT).show();
      }
      else if (req == REQ_KEY_LOAD)
      {
        InputStream in = getContentResolver().openInputStream(data.getData());
        copyStream(in, new FileOutputStream(host.keyFile()));
        Toast.makeText(this, R.string.editor_key_loaded, Toast.LENGTH_SHORT).show();
      }
    }
    catch (IOException e) { Toast.makeText(this, e.toString(), Toast.LENGTH_LONG).show(); }
  }

  /** An exe file, or the exe files of a zip archive (with the files that belong to them), into the folder of the editor's programs. */
  private int importOne(Uri u) throws IOException
  {
    String name = displayName(u);
    String lower = name.toLowerCase();
    File base = new File(host.programsDir(), "Imported");
    if (lower.endsWith(".zip"))
    {
      File dir = new File(base, name.substring(0, name.length() - 4));
      int n = 0;
      ZipInputStream z = new ZipInputStream(getContentResolver().openInputStream(u));
      for (ZipEntry e; (e = z.getNextEntry()) != null; )
      {
        if (e.isDirectory()) continue;
        File f = new File(dir, e.getName()).getCanonicalFile();
        if (!f.getPath().startsWith(dir.getCanonicalPath() + File.separator)) continue;		// no "../" out of the folder
        f.getParentFile().mkdirs();
        FileOutputStream o = new FileOutputStream(f);
        copyStream(z, o, false);
        o.close();
        if (e.getName().toLowerCase().endsWith(".exe")) n++;
      }
      z.close();
      return n;
    }
    if (!lower.endsWith(".exe")) return 0;
    base.mkdirs();
    copyStream(getContentResolver().openInputStream(u), new FileOutputStream(new File(base, name)));
    return 1;
  }

  private String displayName(Uri u)
  {
    android.database.Cursor c = getContentResolver().query(u, null, null, null, null);
    try
    {
      if (c != null && c.moveToFirst())
      {
        int i = c.getColumnIndex(android.provider.OpenableColumns.DISPLAY_NAME);
        if (i >= 0) return c.getString(i).replaceAll("[\\\\/:*?\"<>|]", "_");
      }
    }
    finally { if (c != null) c.close(); }
    return "program.exe";
  }

  static String baseName(String path)
  {
    String n = path.substring(path.lastIndexOf('/') + 1);
    int d = n.lastIndexOf('.');
    return d > 0 ? n.substring(0, d) : n;
  }

  private static void copy(File a, File b) throws IOException
  {
    b.getParentFile().mkdirs();
    copyStream(new FileInputStream(a), new FileOutputStream(b));
  }

  private static void copyStream(InputStream in, OutputStream out) throws IOException { copyStream(in, out, true); }

  private static void copyStream(InputStream in, OutputStream out, boolean close) throws IOException
  {
    byte[] b = new byte[65536];
    int n;
    while ((n = in.read(b)) > 0) out.write(b, 0, n);
    if (close) { in.close(); out.close(); }
  }
}
