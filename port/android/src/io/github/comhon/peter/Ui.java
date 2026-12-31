package io.github.comhon.peter;

import android.app.Activity;
import android.app.Dialog;
import android.content.Context;
import android.content.res.ColorStateList;
import android.content.res.Configuration;
import android.graphics.Color;
import android.graphics.Typeface;
import android.graphics.drawable.ColorDrawable;
import android.graphics.drawable.Drawable;
import android.graphics.drawable.GradientDrawable;
import android.graphics.drawable.RippleDrawable;
import android.os.Build;
import android.text.TextUtils;
import android.view.Gravity;
import android.view.View;
import android.view.ViewGroup;
import android.view.Window;
import android.view.WindowManager;
import android.widget.FrameLayout;
import android.widget.ImageView;
import android.widget.LinearLayout;
import android.widget.TextView;

/** The look of the application: Material 3 made of the widgets of the platform (the libraries of Material are not available to this build). */
final class Ui
{
  /** The colours of a scheme (the names of Material 3). */
  static final class Scheme
  {
    boolean dark;
    int primary, onPrimary, primaryContainer, onPrimaryContainer;
    int secondary, onSecondary, secondaryContainer, onSecondaryContainer;
    int tertiary, tertiaryContainer, onTertiaryContainer;
    int surface, onSurface, surfaceVariant, onSurfaceVariant, outline, outlineVariant;
    int container, containerLow, containerHigh, containerHighest;
    int error, onError;

    /** The colors the runtime draws the controls of a program with (the order of the structure WidgetTheme). */
    int[] toArray()
    {
      return new int[] { dark ? 1 : 0, primary, onPrimary, primaryContainer, onPrimaryContainer, secondaryContainer, onSecondaryContainer,
        surface, onSurface, onSurfaceVariant, outline, outlineVariant, container, containerHigh, containerHighest, error };
    }
  }

  static float density = 1f;
  static Scheme c;

  static void init(Context ctx)
  {
    density = ctx.getResources().getDisplayMetrics().density;
    c = scheme(ctx);
  }

  static int dp(float v) { return Math.round(v * density); }

  static boolean isNight(Context ctx)
  {
    int mode = Prefs.theme(ctx);
    if (mode == 1) return false;
    if (mode == 2) return true;
    return (ctx.getResources().getConfiguration().uiMode & Configuration.UI_MODE_NIGHT_MASK) == Configuration.UI_MODE_NIGHT_YES;
  }

  private static int sys(Context ctx, String name, int dflt)
  {
    try
    {
      int id = ctx.getResources().getIdentifier(name, "color", "android");
      if (id == 0) return dflt;
      return ctx.getResources().getColor(id, ctx.getTheme());
    }
    catch (Throwable t) { return dflt; }
  }

  static Scheme scheme(Context ctx)
  {
    Scheme s = new Scheme();
    s.dark = isNight(ctx);
    boolean dyn = Prefs.dynamic(ctx) && Build.VERSION.SDK_INT >= 31;
    if (!s.dark)
    {
      s.primary = 0xFF386A20; s.onPrimary = 0xFFFFFFFF; s.primaryContainer = 0xFFB7F397; s.onPrimaryContainer = 0xFF042100;
      s.secondary = 0xFF55624C; s.onSecondary = 0xFFFFFFFF; s.secondaryContainer = 0xFFD9E7CB; s.onSecondaryContainer = 0xFF131F0D;
      s.tertiary = 0xFF36618E; s.tertiaryContainer = 0xFFD1E4FF; s.onTertiaryContainer = 0xFF001D36;
      s.surface = 0xFFFDFDF5; s.onSurface = 0xFF1A1C18; s.surfaceVariant = 0xFFE0E4D6; s.onSurfaceVariant = 0xFF43483E;
      s.outline = 0xFF74796D; s.outlineVariant = 0xFFC3C8BB;
      s.containerLow = 0xFFF7F8EF; s.container = 0xFFF1F2E9; s.containerHigh = 0xFFEBEDE3; s.containerHighest = 0xFFE6E9DE;
      s.error = 0xFFBA1A1A; s.onError = 0xFFFFFFFF;
      if (dyn)
      {
        s.primary = sys(ctx, "system_accent1_600", s.primary); s.onPrimary = sys(ctx, "system_accent1_0", s.onPrimary);
        s.primaryContainer = sys(ctx, "system_accent1_100", s.primaryContainer); s.onPrimaryContainer = sys(ctx, "system_accent1_900", s.onPrimaryContainer);
        s.secondary = sys(ctx, "system_accent2_600", s.secondary); s.onSecondary = sys(ctx, "system_accent2_0", s.onSecondary);
        s.secondaryContainer = sys(ctx, "system_accent2_100", s.secondaryContainer); s.onSecondaryContainer = sys(ctx, "system_accent2_900", s.onSecondaryContainer);
        s.tertiary = sys(ctx, "system_accent3_600", s.tertiary); s.tertiaryContainer = sys(ctx, "system_accent3_100", s.tertiaryContainer);
        s.onTertiaryContainer = sys(ctx, "system_accent3_900", s.onTertiaryContainer);
        s.surface = sys(ctx, "system_neutral1_10", s.surface); s.onSurface = sys(ctx, "system_neutral1_900", s.onSurface);
        s.surfaceVariant = sys(ctx, "system_neutral2_100", s.surfaceVariant); s.onSurfaceVariant = sys(ctx, "system_neutral2_700", s.onSurfaceVariant);
        s.outline = sys(ctx, "system_neutral2_500", s.outline); s.outlineVariant = sys(ctx, "system_neutral2_200", s.outlineVariant);
        s.containerLow = sys(ctx, "system_neutral1_50", s.containerLow); s.container = sys(ctx, "system_neutral2_50", s.container);
        s.containerHigh = sys(ctx, "system_neutral2_100", s.containerHigh); s.containerHighest = sys(ctx, "system_neutral2_100", s.containerHighest);
        s.containerHighest = mix(s.containerHigh, s.outlineVariant, 0.35f);
      }
    }
    else
    {
      s.primary = 0xFF9CD67D; s.onPrimary = 0xFF0B3900; s.primaryContainer = 0xFF205107; s.onPrimaryContainer = 0xFFB7F397;
      s.secondary = 0xFFBDCBB0; s.onSecondary = 0xFF283420; s.secondaryContainer = 0xFF3E4A36; s.onSecondaryContainer = 0xFFD9E7CB;
      s.tertiary = 0xFFA0CAFD; s.tertiaryContainer = 0xFF174974; s.onTertiaryContainer = 0xFFD1E4FF;
      s.surface = 0xFF1A1C18; s.onSurface = 0xFFE2E3DB; s.surfaceVariant = 0xFF43483E; s.onSurfaceVariant = 0xFFC3C8BB;
      s.outline = 0xFF8D9286; s.outlineVariant = 0xFF43483E;
      s.containerLow = 0xFF1E201B; s.container = 0xFF222520; s.containerHigh = 0xFF2C2F2A; s.containerHighest = 0xFF373A34;
      s.error = 0xFFFFB4AB; s.onError = 0xFF690005;
      if (dyn)
      {
        s.primary = sys(ctx, "system_accent1_200", s.primary); s.onPrimary = sys(ctx, "system_accent1_800", s.onPrimary);
        s.primaryContainer = sys(ctx, "system_accent1_700", s.primaryContainer); s.onPrimaryContainer = sys(ctx, "system_accent1_100", s.onPrimaryContainer);
        s.secondary = sys(ctx, "system_accent2_200", s.secondary); s.onSecondary = sys(ctx, "system_accent2_800", s.onSecondary);
        s.secondaryContainer = sys(ctx, "system_accent2_700", s.secondaryContainer); s.onSecondaryContainer = sys(ctx, "system_accent2_100", s.onSecondaryContainer);
        s.tertiary = sys(ctx, "system_accent3_200", s.tertiary); s.tertiaryContainer = sys(ctx, "system_accent3_700", s.tertiaryContainer);
        s.onTertiaryContainer = sys(ctx, "system_accent3_100", s.onTertiaryContainer);
        s.surface = sys(ctx, "system_neutral1_900", s.surface); s.onSurface = sys(ctx, "system_neutral1_100", s.onSurface);
        s.surfaceVariant = sys(ctx, "system_neutral2_700", s.surfaceVariant); s.onSurfaceVariant = sys(ctx, "system_neutral2_200", s.onSurfaceVariant);
        s.outline = sys(ctx, "system_neutral2_400", s.outline); s.outlineVariant = sys(ctx, "system_neutral2_700", s.outlineVariant);
        s.containerLow = mix(s.surface, s.onSurface, 0.04f); s.container = mix(s.surface, s.onSurface, 0.07f);
        s.containerHigh = mix(s.surface, s.onSurface, 0.11f); s.containerHighest = mix(s.surface, s.onSurface, 0.15f);
      }
    }
    return s;
  }

  static int mix(int a, int b, float t)
  {
    int r = Math.round(Color.red(a) * (1 - t) + Color.red(b) * t);
    int g = Math.round(Color.green(a) * (1 - t) + Color.green(b) * t);
    int bl = Math.round(Color.blue(a) * (1 - t) + Color.blue(b) * t);
    return Color.rgb(r, g, bl);
  }

  static int alpha(int color, float a)
  {
    return (color & 0x00ffffff) | (Math.round(255 * a) << 24);
  }

  // ---- drawables ----

  static GradientDrawable shape(int color, float radiusDp)
  {
    GradientDrawable d = new GradientDrawable();
    d.setColor(color);
    d.setCornerRadius(dp(radiusDp));
    return d;
  }

  static GradientDrawable shape(int color, float tl, float tr, float br, float bl)
  {
    GradientDrawable d = new GradientDrawable();
    d.setColor(color);
    d.setCornerRadii(new float[] { dp(tl), dp(tl), dp(tr), dp(tr), dp(br), dp(br), dp(bl), dp(bl) });
    return d;
  }

  /** The state layer of Material: a ripple over the content. */
  static Drawable ripple(int rippleColor, Drawable content, float radiusDp)
  {
    GradientDrawable mask = new GradientDrawable();
    mask.setColor(Color.WHITE);
    mask.setCornerRadius(dp(radiusDp));
    return new RippleDrawable(ColorStateList.valueOf(alpha(rippleColor, 0.16f)), content, mask);
  }

  static void background(View v, int color, float radiusDp, int rippleColor)
  {
    v.setBackground(ripple(rippleColor, shape(color, radiusDp), radiusDp));
  }

  // ---- text and icons ----

  static final int TITLE_LARGE = 22, TITLE_MEDIUM = 16, BODY_LARGE = 16, BODY_MEDIUM = 14, BODY_SMALL = 12, LABEL_LARGE = 14, LABEL_MEDIUM = 12, HEADLINE_SMALL = 24;

  private static Typeface fontRegular, fontMedium;

  /** The face of the application (Roboto, from the assets): the phone may have a decorative face as its system font. */
  static Typeface face(Context ctx, boolean medium)
  {
    if (fontRegular == null)
    {
      try
      {
        fontRegular = Typeface.createFromAsset(ctx.getAssets(), "fonts/Roboto-Regular.ttf");
        fontMedium = Typeface.createFromAsset(ctx.getAssets(), "fonts/Roboto-Medium.ttf");
      }
      catch (Throwable e)
      {
        fontRegular = Typeface.create("sans-serif", Typeface.NORMAL);
        fontMedium = Typeface.create("sans-serif-medium", Typeface.NORMAL);
      }
    }
    return medium ? fontMedium : fontRegular;
  }

  static TextView text(Context ctx, CharSequence s, int sp, int color, boolean medium)
  {
    TextView t = new TextView(ctx);
    t.setText(s);
    t.setTextSize(sp);
    t.setTextColor(color);
    t.setTypeface(face(ctx, medium));
    t.setIncludeFontPadding(false);
    return t;
  }

  static ImageView icon(Context ctx, int res, int tint, int sizeDp)
  {
    ImageView v = new ImageView(ctx);
    v.setImageResource(res);
    v.setColorFilter(tint);
    v.setScaleType(ImageView.ScaleType.FIT_CENTER);
    v.setLayoutParams(new LinearLayout.LayoutParams(dp(sizeDp), dp(sizeDp)));
    return v;
  }

  /** A round button with an icon (48 dp to touch, the icon 24 dp). */
  static FrameLayout iconButton(Context ctx, int res, int tint, View.OnClickListener l)
  {
    FrameLayout f = new FrameLayout(ctx);
    ImageView i = new ImageView(ctx);
    i.setImageResource(res);
    i.setColorFilter(tint);
    f.addView(i, new FrameLayout.LayoutParams(dp(24), dp(24), Gravity.CENTER));
    f.setBackground(ripple(tint, new ColorDrawable(Color.TRANSPARENT), 24));
    f.setClickable(true);
    f.setFocusable(true);
    f.setOnClickListener(l);
    f.setLayoutParams(new LinearLayout.LayoutParams(dp(48), dp(48)));
    return f;
  }

  /** The button with a filled container (filled = primary, tonal = secondary container) and a text, optionally with an icon before it. */
  static LinearLayout button(Context ctx, CharSequence label, int iconRes, int container, int content, View.OnClickListener l)
  {
    LinearLayout b = new LinearLayout(ctx);
    b.setOrientation(LinearLayout.HORIZONTAL);
    b.setGravity(Gravity.CENTER);
    b.setMinimumHeight(dp(40));
    int padL = iconRes != 0 ? 16 : 24;
    b.setPadding(dp(padL), 0, dp(24), 0);
    if (iconRes != 0)
    {
      ImageView i = icon(ctx, iconRes, content, 18);
      ((LinearLayout.LayoutParams)i.getLayoutParams()).rightMargin = dp(8);
      b.addView(i);
    }
    b.addView(text(ctx, label, LABEL_LARGE, content, true));
    background(b, container, 20, content);
    b.setClickable(true);
    b.setFocusable(true);
    b.setOnClickListener(l);
    return b;
  }

  static TextView textButton(Context ctx, CharSequence label, int color, View.OnClickListener l)
  {
    TextView t = text(ctx, label, LABEL_LARGE, color, true);
    t.setGravity(Gravity.CENTER);
    t.setMinimumHeight(dp(40));
    t.setPadding(dp(12), 0, dp(12), 0);
    t.setBackground(ripple(color, new ColorDrawable(Color.TRANSPARENT), 20));
    t.setClickable(true);
    t.setFocusable(true);
    t.setOnClickListener(l);
    return t;
  }

  static View space(Context ctx, int wDp, int hDp)
  {
    View v = new View(ctx);
    v.setLayoutParams(new LinearLayout.LayoutParams(dp(wDp), dp(hDp)));
    return v;
  }

  // ---- dialogs and sheets ----

  static void bars(Activity a)
  {
    Window w = a.getWindow();
    w.addFlags(WindowManager.LayoutParams.FLAG_DRAWS_SYSTEM_BAR_BACKGROUNDS);
    w.setStatusBarColor(c.surface);
    w.setNavigationBarColor(c.surface);
    if (Build.VERSION.SDK_INT >= 23)
    {
      int f = w.getDecorView().getSystemUiVisibility();
      if (!c.dark) f |= View.SYSTEM_UI_FLAG_LIGHT_STATUS_BAR; else f &= ~View.SYSTEM_UI_FLAG_LIGHT_STATUS_BAR;
      if (Build.VERSION.SDK_INT >= 26)
      {
        if (!c.dark) f |= View.SYSTEM_UI_FLAG_LIGHT_NAVIGATION_BAR; else f &= ~View.SYSTEM_UI_FLAG_LIGHT_NAVIGATION_BAR;
      }
      w.getDecorView().setSystemUiVisibility(f);
    }
  }

  /** An alert dialog of Material 3: the title, a text and/or a view, up to three text buttons. */
  static Dialog dialog(Activity a, CharSequence title, CharSequence message, View body, CharSequence positive, final Runnable onPositive,
    CharSequence negative, final Runnable onNegative, CharSequence neutral, final Runnable onNeutral)
  {
    final Dialog d = new Dialog(a);
    d.requestWindowFeature(Window.FEATURE_NO_TITLE);
    LinearLayout box = new LinearLayout(a);
    box.setOrientation(LinearLayout.VERTICAL);
    box.setPadding(dp(24), dp(24), dp(24), dp(16));
    box.setBackground(shape(c.containerHigh, 28));
    if (title != null)
    {
      TextView t = text(a, title, HEADLINE_SMALL, c.onSurface, false);
      t.setLineSpacing(0, 1.1f);
      box.addView(t, lp(-1, -2, 0, 0, 0, 16));
    }
    if (message != null)
    {
      TextView m = text(a, message, BODY_MEDIUM, c.onSurfaceVariant, false);
      m.setLineSpacing(0, 1.2f);
      android.widget.ScrollView sv = new android.widget.ScrollView(a);
      sv.addView(m);
      box.addView(sv, lp(-1, -2, 0, 0, 0, 16));
    }
    if (body != null) box.addView(body, lp(-1, -2, 0, 0, 0, 8));
    LinearLayout row = new LinearLayout(a);
    row.setGravity(Gravity.END | Gravity.CENTER_VERTICAL);
    if (neutral != null)
    {
      row.addView(textButton(a, neutral, c.primary, new View.OnClickListener() { public void onClick(View v) { if (onNeutral != null) onNeutral.run(); d.dismiss(); } }));
      View sp = new View(a);
      row.addView(sp, new LinearLayout.LayoutParams(0, 1, 1f));
    }
    if (negative != null)
      row.addView(textButton(a, negative, c.primary, new View.OnClickListener() { public void onClick(View v) { if (onNegative != null) onNegative.run(); d.dismiss(); } }));
    if (positive != null)
      row.addView(textButton(a, positive, c.primary, new View.OnClickListener() { public void onClick(View v) { if (onPositive != null) onPositive.run(); d.dismiss(); } }));
    box.addView(row, lp(-1, -2, 0, 8, 0, 0));

    FrameLayout frame = new FrameLayout(a);
    frame.setPadding(dp(24), dp(24), dp(24), dp(24));
    frame.addView(box, new FrameLayout.LayoutParams(-1, -2, Gravity.CENTER));
    d.setContentView(frame);
    Window w = d.getWindow();
    w.setBackgroundDrawable(new ColorDrawable(Color.TRANSPARENT));
    w.setLayout(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT);
    w.setDimAmount(0.32f);
    return d;
  }

  /** A modal bottom sheet. */
  static Dialog sheet(Activity a, View content)
  {
    final Dialog d = new Dialog(a);
    d.requestWindowFeature(Window.FEATURE_NO_TITLE);
    LinearLayout box = new LinearLayout(a);
    box.setOrientation(LinearLayout.VERTICAL);
    box.setPadding(dp(16), dp(12), dp(16), dp(24));
    box.setBackground(shape(c.containerLow, 28, 28, 0, 0));
    View handle = new View(a);
    handle.setBackground(shape(alpha(c.onSurfaceVariant, 0.4f), 2));
    LinearLayout.LayoutParams hp = new LinearLayout.LayoutParams(dp(32), dp(4));
    hp.gravity = Gravity.CENTER_HORIZONTAL;
    hp.bottomMargin = dp(12);
    box.addView(handle, hp);
    // a long list must scroll: on a phone in landscape it is taller than the screen (the items at the end, as Import in the menu of the editor, were cut off)
    android.widget.ScrollView scroll = new android.widget.ScrollView(a);
    scroll.addView(content, new FrameLayout.LayoutParams(-1, -2));
    box.addView(scroll, new LinearLayout.LayoutParams(-1, -2));
    d.setContentView(box);
    Window w = d.getWindow();
    w.setBackgroundDrawable(new ColorDrawable(Color.TRANSPARENT));
    w.setGravity(Gravity.BOTTOM);
    w.setLayout(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT);
    w.setDimAmount(0.32f);
    return d;
  }

  /** A row of a list: the icon, the headline and the supporting text. */
  static LinearLayout listItem(Context ctx, int iconRes, CharSequence headline, CharSequence support, View.OnClickListener l)
  {
    LinearLayout r = new LinearLayout(ctx);
    r.setOrientation(LinearLayout.HORIZONTAL);
    r.setGravity(Gravity.CENTER_VERTICAL);
    r.setMinimumHeight(dp(support != null ? 72 : 56));
    r.setPadding(dp(16), dp(8), dp(16), dp(8));
    if (iconRes != 0)
    {
      ImageView i = icon(ctx, iconRes, c.onSurfaceVariant, 24);
      ((LinearLayout.LayoutParams)i.getLayoutParams()).rightMargin = dp(16);
      r.addView(i);
    }
    LinearLayout col = new LinearLayout(ctx);
    col.setOrientation(LinearLayout.VERTICAL);
    TextView h = text(ctx, headline, BODY_LARGE, c.onSurface, false);
    h.setSingleLine(true);
    h.setEllipsize(TextUtils.TruncateAt.END);
    col.addView(h);
    if (support != null)
    {
      TextView s = text(ctx, support, BODY_MEDIUM, c.onSurfaceVariant, false);
      s.setLineSpacing(0, 1.1f);
      col.addView(s, lp(-1, -2, 0, 2, 0, 0));
    }
    r.addView(col, new LinearLayout.LayoutParams(0, -2, 1f));
    r.setBackground(ripple(c.onSurface, new ColorDrawable(Color.TRANSPARENT), 0));
    r.setClickable(l != null);
    r.setFocusable(l != null);
    r.setOnClickListener(l);
    return r;
  }

  static LinearLayout.LayoutParams lp(int w, int h, int l, int t, int r, int b)
  {
    LinearLayout.LayoutParams p = new LinearLayout.LayoutParams(w, h);
    p.setMargins(dp(l), dp(t), dp(r), dp(b));
    return p;
  }
}
