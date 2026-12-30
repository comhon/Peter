package io.github.comhon.peter;

import android.app.Activity;
import android.app.Dialog;
import android.content.Intent;
import android.content.res.ColorStateList;
import android.net.Uri;
import android.os.Build;
import android.os.Bundle;
import android.view.Gravity;
import android.view.View;
import android.widget.CompoundButton;
import android.widget.FrameLayout;
import android.widget.LinearLayout;
import android.widget.RadioButton;
import android.widget.ScrollView;
import android.widget.Switch;
import android.widget.TextView;

/** The settings of the application, a list in the style of Material 3. */
public class SettingsActivity extends Activity
{
  private LinearLayout list;
  private int stamp;

  @Override protected void onCreate(Bundle b)
  {
    super.onCreate(b);
    Ui.init(this);
    stamp = Ui.c.primary ^ (Ui.c.dark ? 0x5555 : 0);
    Ui.bars(this);
    build();
  }

  private void build()
  {
    LinearLayout root = new LinearLayout(this);
    root.setOrientation(LinearLayout.VERTICAL);
    root.setBackgroundColor(Ui.c.surface);

    LinearLayout top = new LinearLayout(this);
    top.setOrientation(LinearLayout.HORIZONTAL);
    top.setGravity(Gravity.CENTER_VERTICAL);
    top.setPadding(Ui.dp(4), 0, Ui.dp(16), 0);
    top.addView(Ui.iconButton(this, R.drawable.ic_arrow_back, Ui.c.onSurface, new View.OnClickListener()
    {
      public void onClick(View v) { finish(); }
    }));
    TextView t = Ui.text(this, getString(R.string.settings), Ui.TITLE_LARGE, Ui.c.onSurface, false);
    top.addView(t, Ui.lp(-2, -2, 12, 0, 0, 0));
    root.addView(top, new LinearLayout.LayoutParams(-1, Ui.dp(64)));

    ScrollView sv = new ScrollView(this);
    list = new LinearLayout(this);
    list.setOrientation(LinearLayout.VERTICAL);
    list.setPadding(0, 0, 0, Ui.dp(24));
    sv.addView(list, new FrameLayout.LayoutParams(-1, -2));
    root.addView(sv, new LinearLayout.LayoutParams(-1, 0, 1f));
    setContentView(root);
    fill();
  }

  private void section(String title)
  {
    TextView t = Ui.text(this, title, Ui.LABEL_LARGE, Ui.c.primary, true);
    t.setPadding(Ui.dp(16), Ui.dp(20), Ui.dp(16), Ui.dp(8));
    list.addView(t);
  }

  private LinearLayout row(String headline, String support, View.OnClickListener l)
  {
    LinearLayout r = Ui.listItem(this, 0, headline, support, l);
    list.addView(r);
    return r;
  }

  private void toggle(String headline, String support, boolean on, final CompoundButton.OnCheckedChangeListener l)
  {
    final LinearLayout r = row(headline, support, null);
    final Switch sw = new Switch(this);
    sw.setChecked(on);
    int[][] states = { { android.R.attr.state_checked }, new int[0] };
    sw.setTrackTintList(new ColorStateList(states, new int[] { Ui.c.primary, Ui.c.outline }));
    sw.setThumbTintList(new ColorStateList(states, new int[] { Ui.c.onPrimary, Ui.c.surface }));
    sw.setOnCheckedChangeListener(l);
    r.addView(sw);
    r.setClickable(true);
    r.setOnClickListener(new View.OnClickListener() { public void onClick(View v) { sw.toggle(); } });
  }

  private void fill()
  {
    list.removeAllViews();
    section(getString(R.string.appearance));
    row(getString(R.string.theme), themeName(Prefs.theme(this)), new View.OnClickListener()
    {
      public void onClick(View v)
      {
        choose(getString(R.string.theme), new String[] { getString(R.string.theme_system), getString(R.string.theme_light), getString(R.string.theme_dark) },
          Prefs.theme(SettingsActivity.this), new Choice() { public void picked(int i) { Prefs.setTheme(SettingsActivity.this, i); recreate(); } });
      }
    });
    if (Build.VERSION.SDK_INT >= 31)
    {
      toggle(getString(R.string.dynamic), getString(R.string.dynamic_text), Prefs.dynamic(this), new CompoundButton.OnCheckedChangeListener()
      {
        public void onCheckedChanged(CompoundButton b, boolean on) { Prefs.setDynamic(SettingsActivity.this, on); recreate(); }
      });
    }

    section(getString(R.string.player));
    row(getString(R.string.skin), skinName(Prefs.skin(this)), new View.OnClickListener()
    {
      public void onClick(View v)
      {
        choose(getString(R.string.skin), new String[] { getString(R.string.skin_auto), getString(R.string.skin_classic), getString(R.string.skin_material) },
          Prefs.skin(SettingsActivity.this), new Choice() { public void picked(int i) { Prefs.setSkin(SettingsActivity.this, i); fill(); } });
      }
    });
    toggle(getString(R.string.skin_switches), getString(R.string.skin_switches_text), Prefs.switches(this), new CompoundButton.OnCheckedChangeListener()
    {
      public void onCheckedChanged(CompoundButton b, boolean on) { Prefs.setSwitches(SettingsActivity.this, on); }
    });
    row(getString(R.string.graphics), "es".equals(Prefs.graphics(this)) ? getString(R.string.graphics_gpu) : getString(R.string.graphics_cpu), new View.OnClickListener()
    {
      public void onClick(View v)
      {
        choose(getString(R.string.graphics), new String[] { getString(R.string.graphics_gpu), getString(R.string.graphics_cpu) },
          "es".equals(Prefs.graphics(SettingsActivity.this)) ? 0 : 1, new Choice()
          {
            public void picked(int i) { Prefs.setGraphics(SettingsActivity.this, i == 0 ? "es" : "soft"); fill(); }
          });
      }
    });
    row(getString(R.string.orientation), orientationName(Prefs.orientation(this)), new View.OnClickListener()
    {
      public void onClick(View v)
      {
        choose(getString(R.string.orientation), new String[] { getString(R.string.orientation_land), getString(R.string.orientation_auto), getString(R.string.orientation_port) },
          Prefs.orientation(SettingsActivity.this) == 1 ? 0 : Prefs.orientation(SettingsActivity.this) == 0 ? 1 : 2, new Choice()
          {
            public void picked(int i) { Prefs.setOrientation(SettingsActivity.this, i == 0 ? 1 : i == 1 ? 0 : 2); fill(); }
          });
      }
    });
    toggle(getString(R.string.pad), getString(R.string.pad_text), Prefs.pad(this), new CompoundButton.OnCheckedChangeListener()
    {
      public void onCheckedChanged(CompoundButton b, boolean on) { Prefs.setPad(SettingsActivity.this, on); }
    });
    toggle(getString(R.string.haptics), getString(R.string.haptics_text), Prefs.haptics(this), new CompoundButton.OnCheckedChangeListener()
    {
      public void onCheckedChanged(CompoundButton b, boolean on) { Prefs.setHaptics(SettingsActivity.this, on); }
    });
    toggle(getString(R.string.keepon), null, Prefs.keepOn(this), new CompoundButton.OnCheckedChangeListener()
    {
      public void onCheckedChanged(CompoundButton b, boolean on) { Prefs.setKeepOn(SettingsActivity.this, on); }
    });

    section(getString(R.string.about));
    String ver = "";
    try { ver = getPackageManager().getPackageInfo(getPackageName(), 0).versionName; } catch (Exception e) { }
    row(getString(R.string.app_name) + " " + ver, getString(R.string.about_text), null);
    row(getString(R.string.source), "github.com/comhon/peter", new View.OnClickListener()
    {
      public void onClick(View v)
      {
        try { startActivity(new Intent(Intent.ACTION_VIEW, Uri.parse("https://github.com/comhon/peter"))); } catch (Exception e) { }
      }
    });
  }

  private String themeName(int t) { return getString(t == 1 ? R.string.theme_light : t == 2 ? R.string.theme_dark : R.string.theme_system); }

  private String skinName(int s) { return getString(s == 1 ? R.string.skin_classic : s == 2 ? R.string.skin_material : R.string.skin_auto); }

  private String orientationName(int o) { return getString(o == 1 ? R.string.orientation_land : o == 2 ? R.string.orientation_port : R.string.orientation_auto); }

  private interface Choice { void picked(int index); }

  private void choose(String title, String[] names, int current, final Choice c)
  {
    LinearLayout box = new LinearLayout(this);
    box.setOrientation(LinearLayout.VERTICAL);
    final Dialog[] dd = new Dialog[1];
    for (int i = 0; i < names.length; i++)
    {
      final int idx = i;
      LinearLayout r = new LinearLayout(this);
      r.setOrientation(LinearLayout.HORIZONTAL);
      r.setGravity(Gravity.CENTER_VERTICAL);
      r.setMinimumHeight(Ui.dp(48));
      RadioButton rb = new RadioButton(this);
      rb.setChecked(i == current);
      int[][] states = { { android.R.attr.state_checked }, new int[0] };
      rb.setButtonTintList(new ColorStateList(states, new int[] { Ui.c.primary, Ui.c.onSurfaceVariant }));
      rb.setClickable(false);
      r.addView(rb);
      r.addView(Ui.text(this, names[i], Ui.BODY_LARGE, Ui.c.onSurface, false), Ui.lp(-2, -2, 12, 0, 0, 0));
      r.setClickable(true);
      r.setOnClickListener(new View.OnClickListener() { public void onClick(View v) { dd[0].dismiss(); c.picked(idx); } });
      box.addView(r);
    }
    dd[0] = Ui.dialog(this, title, null, box, null, null, getString(R.string.cancel), null, null, null);
    dd[0].show();
  }
}
