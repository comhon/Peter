package io.github.comhon.peter;

import android.app.Activity;
import android.app.Dialog;
import android.content.ClipData;
import android.content.Context;
import android.content.Intent;
import android.graphics.Bitmap;
import android.graphics.BitmapFactory;
import android.graphics.Color;
import android.graphics.drawable.ColorDrawable;
import android.net.Uri;
import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;
import android.text.Editable;
import android.text.TextUtils;
import android.text.TextWatcher;
import android.text.format.DateUtils;
import android.text.format.Formatter;
import android.util.LruCache;
import android.view.Gravity;
import android.view.View;
import android.view.ViewGroup;
import android.view.inputmethod.EditorInfo;
import android.view.inputmethod.InputMethodManager;
import android.widget.BaseAdapter;
import android.widget.EditText;
import android.widget.FrameLayout;
import android.widget.GridView;
import android.widget.ImageView;
import android.widget.LinearLayout;
import android.widget.TextView;
import android.widget.Toast;

import java.util.ArrayList;
import java.util.List;
import java.util.Locale;

/** The library of the programs: cards with the programs of the user, a search bar and a button that adds programs. */
public class MainActivity extends Activity
{
  private static final int REQ_FILES = 1, REQ_TREE = 2;

  private Library lib;
  private final ArrayList<Library.Item> all = new ArrayList<Library.Item>();
  private final ArrayList<Library.Item> shown = new ArrayList<Library.Item>();
  private GridView grid;
  private View empty;
  private TextView count;
  private EditText search;
  private Adapter adapter;
  private int columns = 2;
  private int colWidth = 0;
  private int schemeStamp;
  private final Handler ui = new Handler(Looper.getMainLooper());
  private LruCache<String, Bitmap> cache;

  private static int stamp() { return Ui.c.primary ^ (Ui.c.dark ? 0x5555 : 0); }

  @Override protected void onCreate(Bundle b)
  {
    super.onCreate(b);
    Ui.init(this);
    schemeStamp = stamp();
    Ui.bars(this);
    lib = new Library(this);
    cache = new LruCache<String, Bitmap>(24 * 1024 * 1024)
    {
      @Override protected int sizeOf(String k, Bitmap v) { return v.getByteCount(); }
    };
    Crash.install(this);
    build();
    handleIntent(getIntent());
    checkCrash();
  }

  @Override protected void onNewIntent(Intent i)
  {
    super.onNewIntent(i);
    handleIntent(i);
  }

  @Override protected void onResume()
  {
    super.onResume();
    Ui.init(this);
    if (stamp() != schemeStamp) { recreate(); return; }
    reload();
  }

  /** The last run ended with a crash: offer the report, so that it can be sent to whoever makes the app better. */
  private void checkCrash()
  {
    final String report = Crash.pending(this);
    if (report == null) return;
    Crash.clear(this);
    Ui.dialog(this, getString(R.string.crash_title), getString(R.string.crash_text), null, getString(R.string.crash_share), new Runnable()
    {
      public void run()
      {
        Intent i = new Intent(Intent.ACTION_SEND);
        i.setType("text/plain");
        i.putExtra(Intent.EXTRA_SUBJECT, "Peter crash report");
        i.putExtra(Intent.EXTRA_TEXT, report);
        startActivity(Intent.createChooser(i, getString(R.string.crash_share)));
      }
    }, getString(R.string.crash_dismiss), null, null, null).show();
  }

  // ---- the screen ----

  private void build()
  {
    FrameLayout root = new FrameLayout(this);
    root.setBackgroundColor(Ui.c.surface);

    LinearLayout col = new LinearLayout(this);
    col.setOrientation(LinearLayout.VERTICAL);
    root.addView(col, new FrameLayout.LayoutParams(-1, -1));

    // the search bar of Material 3: the rabbit, the field and the settings
    LinearLayout bar = new LinearLayout(this);
    bar.setOrientation(LinearLayout.HORIZONTAL);
    bar.setGravity(Gravity.CENTER_VERTICAL);
    bar.setPadding(Ui.dp(16), 0, Ui.dp(4), 0);
    bar.setBackground(Ui.shape(Ui.c.containerHigh, 28));
    ImageView lens = Ui.icon(this, R.drawable.ic_search, Ui.c.onSurfaceVariant, 24);
    bar.addView(lens);
    search = new EditText(this);
    search.setHint(R.string.search_hint);
    search.setHintTextColor(Ui.c.onSurfaceVariant);
    search.setTextColor(Ui.c.onSurface);
    search.setTextSize(16);
    search.setTypeface(Ui.face(this, false));
    search.setSingleLine(true);
    search.setBackground(null);
    search.setPadding(Ui.dp(16), 0, Ui.dp(8), 0);
    search.setImeOptions(EditorInfo.IME_ACTION_SEARCH);
    search.addTextChangedListener(new TextWatcher()
    {
      public void beforeTextChanged(CharSequence s, int a, int b, int c) { }
      public void onTextChanged(CharSequence s, int a, int b, int c) { }
      public void afterTextChanged(Editable e) { filter(); }
    });
    bar.addView(search, new LinearLayout.LayoutParams(0, Ui.dp(56), 1f));
    bar.addView(Ui.iconButton(this, R.drawable.ic_style, Ui.c.onSurfaceVariant, new View.OnClickListener()
    {
      public void onClick(View v) { startActivity(new Intent(MainActivity.this, EditorActivity.class)); }
    }));
    bar.addView(Ui.iconButton(this, R.drawable.ic_settings, Ui.c.onSurfaceVariant, new View.OnClickListener()
    {
      public void onClick(View v) { startActivity(new Intent(MainActivity.this, SettingsActivity.class)); }
    }));
    LinearLayout.LayoutParams bp = new LinearLayout.LayoutParams(-1, Ui.dp(56));
    bp.setMargins(Ui.dp(16), Ui.dp(8), Ui.dp(16), Ui.dp(8));
    col.addView(bar, bp);

    count = Ui.text(this, "", Ui.LABEL_MEDIUM, Ui.c.onSurfaceVariant, true);
    count.setPadding(Ui.dp(24), Ui.dp(12), Ui.dp(24), Ui.dp(8));
    col.addView(count, new LinearLayout.LayoutParams(-1, -2));

    grid = new GridView(this);
    grid.setNumColumns(columns);
    grid.setHorizontalSpacing(Ui.dp(12));
    grid.setVerticalSpacing(Ui.dp(12));
    grid.setPadding(Ui.dp(16), Ui.dp(4), Ui.dp(16), Ui.dp(104));
    grid.setClipToPadding(false);
    grid.setSelector(new ColorDrawable(Color.TRANSPARENT));
    grid.setVerticalScrollBarEnabled(false);
    grid.setStretchMode(GridView.STRETCH_COLUMN_WIDTH);
    adapter = new Adapter();
    grid.setAdapter(adapter);
    grid.addOnLayoutChangeListener(new View.OnLayoutChangeListener()
    {
      public void onLayoutChange(View v, int l, int t, int r, int b, int ol, int ot, int or, int ob)
      {
        int w = r - l - v.getPaddingLeft() - v.getPaddingRight();
        int cols = Math.max(1, Math.min(6, w / Ui.dp(172)));
        int cw = (w - (cols - 1) * Ui.dp(12)) / cols;
        if (cols != columns || cw != colWidth)
        {
          columns = cols; colWidth = cw;
          grid.setNumColumns(cols);
          adapter.notifyDataSetChanged();
        }
      }
    });
    col.addView(grid, new LinearLayout.LayoutParams(-1, 0, 1f));

    // the screen without programs
    LinearLayout em = new LinearLayout(this);
    em.setOrientation(LinearLayout.VERTICAL);
    em.setGravity(Gravity.CENTER);
    em.setPadding(Ui.dp(32), Ui.dp(32), Ui.dp(32), Ui.dp(120));
    ImageView rabbit = new ImageView(this);
    rabbit.setImageResource(R.drawable.rabbit);
    rabbit.setScaleType(ImageView.ScaleType.FIT_CENTER);
    em.addView(rabbit, new LinearLayout.LayoutParams(Ui.dp(112), Ui.dp(112)));
    TextView t = Ui.text(this, getString(R.string.empty_title), Ui.TITLE_LARGE, Ui.c.onSurface, false);
    t.setGravity(Gravity.CENTER);
    em.addView(t, Ui.lp(-2, -2, 0, 20, 0, 8));
    TextView s = Ui.text(this, getString(R.string.empty_text), Ui.BODY_MEDIUM, Ui.c.onSurfaceVariant, false);
    s.setGravity(Gravity.CENTER);
    s.setLineSpacing(0, 1.2f);
    em.addView(s, Ui.lp(-2, -2, 0, 0, 0, 24));
    LinearLayout addBtn = Ui.button(this, getString(R.string.add_programs), R.drawable.ic_add, Ui.c.primary, Ui.c.onPrimary, new View.OnClickListener()
    {
      public void onClick(View v) { showAddSheet(); }
    });
    em.addView(addBtn, new LinearLayout.LayoutParams(-2, Ui.dp(40)));
    empty = em;
    root.addView(em, new FrameLayout.LayoutParams(-1, -1));

    // the button that adds programs
    LinearLayout fab = new LinearLayout(this);
    fab.setOrientation(LinearLayout.HORIZONTAL);
    fab.setGravity(Gravity.CENTER);
    fab.setPadding(Ui.dp(16), 0, Ui.dp(20), 0);
    Ui.background(fab, Ui.c.primaryContainer, 16, Ui.c.onPrimaryContainer);
    fab.setElevation(Ui.dp(6));
    ImageView plus = Ui.icon(this, R.drawable.ic_add, Ui.c.onPrimaryContainer, 24);
    ((LinearLayout.LayoutParams)plus.getLayoutParams()).rightMargin = Ui.dp(12);
    fab.addView(plus);
    fab.addView(Ui.text(this, getString(R.string.add), Ui.LABEL_LARGE + 2, Ui.c.onPrimaryContainer, true));
    fab.setClickable(true);
    fab.setOnClickListener(new View.OnClickListener() { public void onClick(View v) { showAddSheet(); } });
    FrameLayout.LayoutParams fp = new FrameLayout.LayoutParams(-2, Ui.dp(56), Gravity.BOTTOM | Gravity.END);
    fp.rightMargin = Ui.dp(16); fp.bottomMargin = Ui.dp(16);
    root.addView(fab, fp);

    setContentView(root);
  }

  private int reloadSeq;

  /**
   * The list of the programs is read in the background (it walks the folders of all programs and measures them, which took a while on the screen thread when the
   * player had just been closed); the list that is shown stays until the new one is ready.
   */
  private void reload()
  {
    final int seq = ++reloadSeq;
    new Thread(new Runnable()
    {
      public void run()
      {
        final java.util.List<Library.Item> list = lib.list();
        runOnUiThread(new Runnable()
        {
          public void run()
          {
            if (seq != reloadSeq || isFinishing() || isDestroyed()) return;
            all.clear();
            all.addAll(list);
            filter();
          }
        });
      }
    }).start();
  }

  private void filter()
  {
    String q = search.getText().toString().trim().toLowerCase(Locale.ROOT);
    shown.clear();
    for (Library.Item it : all) if (q.length() == 0 || it.name.toLowerCase(Locale.ROOT).contains(q) || it.group.toLowerCase(Locale.ROOT).contains(q)) shown.add(it);
    adapter.notifyDataSetChanged();
    empty.setVisibility(all.isEmpty() ? View.VISIBLE : View.GONE);
    grid.setVisibility(all.isEmpty() ? View.GONE : View.VISIBLE);
    count.setVisibility(all.isEmpty() ? View.GONE : View.VISIBLE);
    count.setText(getResources().getQuantityString(R.plurals.programs, shown.size(), shown.size()).toUpperCase(Locale.getDefault()));
  }

  // ---- the cards ----

  private Bitmap thumb(Library.Item it)
  {
    if (!it.thumb.exists()) return null;
    String k = it.thumb.getPath() + it.thumb.lastModified();
    Bitmap b = cache.get(k);
    if (b == null)
    {
      b = BitmapFactory.decodeFile(it.thumb.getPath());
      if (b != null) cache.put(k, b);
    }
    return b;
  }

  private class Adapter extends BaseAdapter
  {
    public int getCount() { return shown.size(); }
    public Object getItem(int i) { return shown.get(i); }
    public long getItemId(int i) { return i; }

    public View getView(int i, View old, ViewGroup parent)
    {
      final Library.Item it = shown.get(i);
      LinearLayout card = new LinearLayout(MainActivity.this);
      card.setOrientation(LinearLayout.VERTICAL);
      Ui.background(card, Ui.c.containerHigh, 16, Ui.c.onSurface);
      card.setClipToOutline(true);

      int w = colWidth > 0 ? colWidth : Ui.dp(160);
      FrameLayout pic = new FrameLayout(MainActivity.this);
      pic.setBackgroundColor(Ui.c.primaryContainer);
      Bitmap bmp = thumb(it);
      ImageView iv = new ImageView(MainActivity.this);
      if (bmp != null)
      {
        iv.setImageBitmap(bmp);
        iv.setScaleType(ImageView.ScaleType.CENTER_CROP);
        pic.addView(iv, new FrameLayout.LayoutParams(-1, -1));
      }
      else
      {
        iv.setImageResource(R.drawable.rabbit);
        iv.setScaleType(ImageView.ScaleType.FIT_CENTER);
        pic.addView(iv, new FrameLayout.LayoutParams(Ui.dp(64), Ui.dp(64), Gravity.CENTER));
      }
      card.addView(pic, new LinearLayout.LayoutParams(-1, w * 10 / 16));

      LinearLayout txt = new LinearLayout(MainActivity.this);
      txt.setOrientation(LinearLayout.VERTICAL);
      txt.setPadding(Ui.dp(14), Ui.dp(10), Ui.dp(14), Ui.dp(12));
      TextView name = Ui.text(MainActivity.this, it.name, Ui.TITLE_MEDIUM, Ui.c.onSurface, true);
      name.setSingleLine(true);
      name.setEllipsize(TextUtils.TruncateAt.END);
      txt.addView(name);
      String sub = Formatter.formatShortFileSize(MainActivity.this, it.size);
      if (!it.group.equalsIgnoreCase(it.name)) sub = it.group + " · " + sub;
      TextView s = Ui.text(MainActivity.this, sub, Ui.BODY_SMALL, Ui.c.onSurfaceVariant, false);
      s.setSingleLine(true);
      s.setEllipsize(TextUtils.TruncateAt.END);
      txt.addView(s, Ui.lp(-1, -2, 0, 4, 0, 0));
      card.addView(txt, new LinearLayout.LayoutParams(-1, -2));

      card.setClickable(true);
      card.setOnClickListener(new View.OnClickListener() { public void onClick(View v) { play(it); } });
      card.setOnLongClickListener(new View.OnLongClickListener()
      {
        public boolean onLongClick(View v) { showItemSheet(it); return true; }
      });
      return card;
    }
  }

  private void play(Library.Item it)
  {
    Intent i = new Intent(this, PlayerActivity.class);
    i.putExtra("path", it.exe.getAbsolutePath());
    i.putExtra("name", it.name);
    i.putExtra("thumb", it.thumb.getAbsolutePath());
    startActivity(i);
  }

  private void showItemSheet(final Library.Item it)
  {
    LinearLayout box = new LinearLayout(this);
    box.setOrientation(LinearLayout.VERTICAL);
    TextView t = Ui.text(this, it.name, Ui.TITLE_LARGE, Ui.c.onSurface, false);
    t.setPadding(Ui.dp(16), Ui.dp(4), Ui.dp(16), Ui.dp(8));
    t.setSingleLine(true);
    t.setEllipsize(TextUtils.TruncateAt.END);
    box.addView(t);
    final Dialog[] dd = new Dialog[1];
    box.addView(Ui.listItem(this, R.drawable.ic_play, getString(R.string.play), null, new View.OnClickListener()
    {
      public void onClick(View v) { dd[0].dismiss(); play(it); }
    }));
    box.addView(Ui.listItem(this, R.drawable.ic_info, getString(R.string.details), null, new View.OnClickListener()
    {
      public void onClick(View v) { dd[0].dismiss(); showDetails(it); }
    }));
    box.addView(Ui.listItem(this, R.drawable.ic_delete, getString(R.string.remove), null, new View.OnClickListener()
    {
      public void onClick(View v) { dd[0].dismiss(); askRemove(it); }
    }));
    dd[0] = Ui.sheet(this, box);
    dd[0].show();
  }

  private void showDetails(Library.Item it)
  {
    String text = getString(R.string.detail_text, it.group, it.exe.getName(), Formatter.formatFileSize(this, it.size),
      DateUtils.formatDateTime(this, it.time, DateUtils.FORMAT_SHOW_DATE | DateUtils.FORMAT_SHOW_YEAR | DateUtils.FORMAT_SHOW_TIME));
    Ui.dialog(this, it.name, text, null, getString(R.string.ok), null, null, null, null, null).show();
  }

  private void askRemove(final Library.Item it)
  {
    Ui.dialog(this, getString(R.string.remove_title, it.name), getString(R.string.remove_text), null, getString(R.string.remove),
      new Runnable()
      {
        public void run() { lib.delete(it); reload(); }
      }, getString(R.string.cancel), null, null, null).show();
  }

  // ---- adding programs ----

  private void showAddSheet()
  {
    LinearLayout box = new LinearLayout(this);
    box.setOrientation(LinearLayout.VERTICAL);
    TextView t = Ui.text(this, getString(R.string.add_programs), Ui.TITLE_LARGE, Ui.c.onSurface, false);
    t.setPadding(Ui.dp(16), Ui.dp(4), Ui.dp(16), Ui.dp(8));
    box.addView(t);
    final Dialog[] dd = new Dialog[1];
    box.addView(Ui.listItem(this, R.drawable.ic_file, getString(R.string.add_files), getString(R.string.add_files_text), new View.OnClickListener()
    {
      public void onClick(View v)
      {
        dd[0].dismiss();
        Intent i = new Intent(Intent.ACTION_OPEN_DOCUMENT);
        i.addCategory(Intent.CATEGORY_OPENABLE);
        i.setType("*/*");
        i.putExtra(Intent.EXTRA_ALLOW_MULTIPLE, true);
        startActivityForResult(i, REQ_FILES);
      }
    }));
    box.addView(Ui.listItem(this, R.drawable.ic_folder, getString(R.string.add_folder), getString(R.string.add_folder_text), new View.OnClickListener()
    {
      public void onClick(View v)
      {
        dd[0].dismiss();
        startActivityForResult(new Intent(Intent.ACTION_OPEN_DOCUMENT_TREE), REQ_TREE);
      }
    }));
    dd[0] = Ui.sheet(this, box);
    dd[0].show();
  }

  @Override protected void onActivityResult(int req, int res, Intent data)
  {
    super.onActivityResult(req, res, data);
    if (res != RESULT_OK || data == null) return;
    if (req == REQ_FILES)
    {
      ArrayList<Uri> uris = new ArrayList<Uri>();
      ClipData cd = data.getClipData();
      if (cd != null) for (int i = 0; i < cd.getItemCount(); i++) uris.add(cd.getItemAt(i).getUri());
      else if (data.getData() != null) uris.add(data.getData());
      if (!uris.isEmpty()) importAsync(uris, null);
    }
    else if (req == REQ_TREE && data.getData() != null) importAsync(null, data.getData());
  }

  private void handleIntent(Intent i)
  {
    if (i == null || !Intent.ACTION_VIEW.equals(i.getAction()) || i.getData() == null) return;
    ArrayList<Uri> uris = new ArrayList<Uri>();
    uris.add(i.getData());
    importAsync(uris, null);
  }

  private void importAsync(final List<Uri> uris, final Uri tree)
  {
    LinearLayout body = new LinearLayout(this);
    body.setOrientation(LinearLayout.VERTICAL);
    final TextView what = Ui.text(this, "", Ui.BODY_MEDIUM, Ui.c.onSurfaceVariant, false);
    what.setSingleLine(true);
    what.setEllipsize(TextUtils.TruncateAt.MIDDLE);
    body.addView(what, Ui.lp(-1, -2, 0, 0, 0, 16));
    android.widget.ProgressBar pb = new android.widget.ProgressBar(this, null, android.R.attr.progressBarStyleHorizontal);
    pb.setIndeterminate(true);
    pb.getIndeterminateDrawable().setColorFilter(Ui.c.primary, android.graphics.PorterDuff.Mode.SRC_IN);
    body.addView(pb, new LinearLayout.LayoutParams(-1, -2));
    final Dialog d = Ui.dialog(this, getString(R.string.importing), null, body, null, null, null, null, null, null);
    d.setCancelable(false);
    d.show();
    new Thread(new Runnable()
    {
      public void run()
      {
        int n = 0;
        String error = null;
        try
        {
          Library.Progress p = new Library.Progress()
          {
            public void step(final String s) { ui.post(new Runnable() { public void run() { what.setText(s); } }); }
          };
          n = uris != null ? lib.importFiles(uris, p) : lib.importTree(tree, p);
        }
        catch (Throwable e) { error = e.toString(); }
        final int added = n;
        final String err = error;
        ui.post(new Runnable()
        {
          public void run()
          {
            d.dismiss();
            reload();
            if (err != null) Ui.dialog(MainActivity.this, getString(R.string.import_failed), err, null, getString(R.string.ok), null, null, null, null, null).show();
            else if (added == 0) Ui.dialog(MainActivity.this, getString(R.string.nothing_title), getString(R.string.nothing_text), null, getString(R.string.ok), null, null, null, null, null).show();
            else Toast.makeText(MainActivity.this, getResources().getQuantityString(R.plurals.added, added, added), Toast.LENGTH_SHORT).show();
          }
        });
      }
    }).start();
  }
}
