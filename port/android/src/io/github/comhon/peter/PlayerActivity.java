package io.github.comhon.peter;

import android.app.Activity;
import android.app.Dialog;
import android.content.Context;
import android.content.pm.ActivityInfo;
import android.content.res.Configuration;
import android.graphics.Bitmap;
import android.graphics.Color;
import android.graphics.Rect;
import android.graphics.SurfaceTexture;
import android.graphics.drawable.ColorDrawable;
import android.os.Build;
import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;
import android.os.Vibrator;
import android.text.InputType;
import android.util.DisplayMetrics;
import android.view.Gravity;
import android.view.KeyEvent;
import android.view.MotionEvent;
import android.view.Surface;
import android.view.TextureView;
import android.view.View;
import android.view.ViewGroup;
import android.view.ViewTreeObserver;
import android.view.WindowManager;
import android.view.inputmethod.BaseInputConnection;
import android.view.inputmethod.EditorInfo;
import android.view.inputmethod.InputConnection;
import android.view.inputmethod.InputMethodManager;
import android.widget.EditText;
import android.widget.FrameLayout;
import android.widget.ImageView;
import android.widget.LinearLayout;
import android.widget.TextView;

import java.io.File;
import java.io.FileOutputStream;
import java.util.Locale;
import java.util.concurrent.CountDownLatch;

/**
 * Runs a Peter program.  This activity lives in a process of its own (":player"): the runtime keeps its state in global variables, so every
 * program starts in a fresh process, and the process ends with the program.  The runtime is the native library (Native.java); here are the
 * surface it draws to, the touch screen, the keys and the dialogs it asks for.
 */
public class PlayerActivity extends Activity
{
  private FrameLayout content;
  private FitLayout fit;
  private PeterSurface surface;
  private FrameLayout overlay;
  private View menuButton;
  private LinearLayout menuBar;
  private LinearLayout pad;
  private LinearLayout padButtons;
  private Controls3D ctl;
  private ImageView padToggle;
  private ImageView fitToggle;
  private int scaleMode = 0;				// the scaling of a program in a window of its own shape: 0 as large as fits, 1 whole pixels, 2 stretched to the screen
  private boolean fitOn = true;				// a maximized window keeps the shape of the program (fit) instead of filling the screen
  private boolean in3d, fit3dDone, hint3dShown;	// the program shows 3D graphics now; the first 3D picture sets the size, the hint is shown once
  private int modeBefore3d = -1;					// the mode of the controls before they were turned on for 3D (-1 = the user chose it)
  private int ctlMode = 0;					// 0 = only the touch screen, 1 = the pad with the arrows, 2 = the controls of a 3D game
  private ImageView rightButton;
  private boolean rightMode = false;
  private boolean started = false;
  private boolean programDone = false;
  private int surfaceW, surfaceH;				// the size of the view (not of the buffer of the surface: that is the size of the client area of the program)
  private int areaW, areaH;					// the size of the place for the view
  private String program, name, thumbPath;
  private final Handler ui = new Handler(Looper.getMainLooper());
  private boolean thumbSaved = false;

  // ---- the layout: the surface is as big as it can be in the shape of the client area of the program ----

  private class FitLayout extends FrameLayout
  {
    int aw = 0, ah = 0;
    boolean full = true;

    FitLayout(Context c) { super(c); }

    void set(int w, int h, boolean f)
    {
      aw = w; ah = h; full = f;
      requestLayout();
    }

    @Override protected void onLayout(boolean changed, int l, int t, int r, int b)
    {
      int W = r - l, H = b - t;
      if (W != areaW || H != areaH)
      {
        areaW = W; areaH = H;
        if (started) Native.areaSize(W, H);
      }
      int w = W, h = H;
      if (!full && aw > 0 && ah > 0 && scaleMode != 2)
      {
        // the picture keeps its shape: as large as fits, or in whole pixels (2x, 3x ...) as the user chose
        double s = Math.min((double)W / aw, (double)H / ah);
        if (scaleMode == 1) { if (s >= 1) s = Math.floor(s); }
        // (the steps of a half pixel only when they lose almost nothing: a picture that stops 10 % short of the edge of the screen looks like a mistake)
        else if (s >= 2) { double snap = Math.floor(s * 2) / 2.0; if (snap >= s * 0.97) s = snap; }
        w = (int)Math.round(aw * s);
        h = (int)Math.round(ah * s);
      }
      int x = (W - w) / 2, y = (H - h) / 2;
      for (int i = 0; i < getChildCount(); i++)
      {
        View v = getChildAt(i);
        v.measure(MeasureSpec.makeMeasureSpec(w, MeasureSpec.EXACTLY), MeasureSpec.makeMeasureSpec(h, MeasureSpec.EXACTLY));
        v.layout(x, y, x + w, y + h);
      }
    }
  }

  // ---- the surface: the touch screen and the soft keyboard ----

  /**
   * The picture of the program.  A TextureView is a part of the layout of the window like any other view (a SurfaceView is a layer of its own
   * that the system places and scales, and on some phones it stayed in the old place after a rotation): when the view changes its size, the
   * picture follows it.  The runtime writes the client area of the program to its buffer, and the view stretches the buffer to its own size.
   */
  private class PeterSurface extends TextureView implements TextureView.SurfaceTextureListener
  {
    private Surface surf;
    private int button = 0, activeId = -1;
    private float downX, downY;
    private long downTime;
    private boolean moved;

    PeterSurface(Context c)
    {
      super(c);
      setFocusable(true);
      setFocusableInTouchMode(true);
      setOpaque(true);
      setSurfaceTextureListener(this);
    }

    public void onSurfaceTextureAvailable(SurfaceTexture st, int w, int h)
    {
      surf = new Surface(st);
      if (!started) startProgram(surf);
      else Native.surface(surf);
    }

    public void onSurfaceTextureSizeChanged(SurfaceTexture st, int w, int h) { }

    public boolean onSurfaceTextureDestroyed(SurfaceTexture st)
    {
      if (started) Native.surface(null);
      if (surf != null) { surf.release(); surf = null; }
      return true;
    }

    public void onSurfaceTextureUpdated(SurfaceTexture st) { }

    @Override protected void onSizeChanged(int w, int h, int ow, int oh)
    {
      super.onSizeChanged(w, h, ow, oh);
      surfaceW = w; surfaceH = h;
      if (started) Native.viewSize(w, h);
    }

    @Override public boolean onTouchEvent(MotionEvent e)
    {
      // One finger moves the pointer of the program.  A finger that only taps stays where it began (a finger moves a little when it touches and lifts, and
      // a control under the pointer would be left, so that it did not take the touch), and only a finger that went farther than the slop drags.  When
      // another finger comes while the first one rests on the screen (the hand that holds the phone), the new finger is the one that counts.
      float slop = 10 * Ui.density;
      switch (e.getActionMasked())
      {
      case MotionEvent.ACTION_DOWN:
        TouchLog.event(e, "down");
        activeId = e.getPointerId(0);
        button = rightMode ? 2 : 1;
        downX = e.getX(); downY = e.getY(); downTime = e.getEventTime(); moved = false;
        if (Prefs.haptics(getContext())) performHapticFeedback(android.view.HapticFeedbackConstants.VIRTUAL_KEY);
        Native.touch(0, downX, downY, button);
        break;
      case MotionEvent.ACTION_POINTER_DOWN:
        TouchLog.event(e, "pointer-down");
        // a second finger soon after the first, which has not moved, is the right button
        if (e.getPointerCount() == 2 && button == 1 && !moved && e.getEventTime() - downTime < 400)
        {
          Native.touch(2, downX, downY, 1);
          button = 2;
          Native.touch(0, downX, downY, 2);
        }
        else if (button != 0)
        {
          // what the resting finger did is cancelled (a release outside of everything), and the new finger begins
          int i = e.getActionIndex();
          Native.touch(2, -1, -1, button);
          activeId = e.getPointerId(i);
          button = rightMode ? 2 : 1;
          downX = e.getX(i); downY = e.getY(i); downTime = e.getEventTime(); moved = false;
          Native.touch(0, downX, downY, button);
        }
        break;
      case MotionEvent.ACTION_MOVE:
        if (button != 0)
        {
          int i = e.findPointerIndex(activeId);
          if (i < 0) break;
          float x = e.getX(i), y = e.getY(i);
          if (!moved)
          {
            if (Math.abs(x - downX) <= slop && Math.abs(y - downY) <= slop) { TouchLog.event(e, "move-in-slop"); break; }
            moved = true;
          }
          TouchLog.event(e, "move");
          Native.touch(1, x, y, button);
        }
        break;
      case MotionEvent.ACTION_POINTER_UP:
        TouchLog.event(e, "pointer-up");
        if (button != 0 && e.getPointerId(e.getActionIndex()) == activeId)
        {
          int i = e.getActionIndex();
          Native.touch(2, moved ? e.getX(i) : downX, moved ? e.getY(i) : downY, button);
          button = 0;
          activeId = -1;
        }
        break;
      case MotionEvent.ACTION_UP:
      case MotionEvent.ACTION_CANCEL:
        TouchLog.event(e, e.getActionMasked() == MotionEvent.ACTION_UP ? "up" : "cancel");
        if (button != 0)
        {
          int i = e.findPointerIndex(activeId);
          if (i < 0) i = 0;
          Native.touch(2, moved ? e.getX(i) : downX, moved ? e.getY(i) : downY, button);
        }
        button = 0;
        activeId = -1;
        break;
      }
      return true;
    }

    @Override public boolean onCheckIsTextEditor() { return true; }

    @Override public InputConnection onCreateInputConnection(EditorInfo out)
    {
      out.inputType = InputType.TYPE_CLASS_TEXT | InputType.TYPE_TEXT_FLAG_NO_SUGGESTIONS | InputType.TYPE_TEXT_VARIATION_VISIBLE_PASSWORD;
      out.imeOptions = EditorInfo.IME_FLAG_NO_FULLSCREEN | EditorInfo.IME_FLAG_NO_EXTRACT_UI | EditorInfo.IME_ACTION_NONE;
      return new BaseInputConnection(this, false)
      {
        private String composing = "";

        @Override public boolean commitText(CharSequence text, int newCursorPosition)
        {
          composing = "";
          if (text != null && text.length() > 0) Native.text(text.toString());
          return true;
        }

        @Override public boolean setComposingText(CharSequence text, int newCursorPosition)
        {
          composing = text == null ? "" : text.toString();
          return true;
        }

        @Override public boolean finishComposingText()
        {
          if (composing.length() > 0) Native.text(composing);
          composing = "";
          return true;
        }

        @Override public boolean deleteSurroundingText(int before, int after)
        {
          if (composing.length() > 0) { composing = ""; return true; }
          for (int i = 0; i < before; i++) { Native.androidKey(KeyEvent.KEYCODE_DEL, true); Native.androidKey(KeyEvent.KEYCODE_DEL, false); }
          for (int i = 0; i < after; i++) { Native.androidKey(KeyEvent.KEYCODE_FORWARD_DEL, true); Native.androidKey(KeyEvent.KEYCODE_FORWARD_DEL, false); }
          return true;
        }

        @Override public boolean sendKeyEvent(KeyEvent event)
        {
          handleKey(event);
          return true;
        }

        @Override public boolean performEditorAction(int actionCode)
        {
          Native.androidKey(KeyEvent.KEYCODE_ENTER, true);
          Native.androidKey(KeyEvent.KEYCODE_ENTER, false);
          return true;
        }
      };
    }
  }

  // ---- the life of the activity ----

  @Override protected void onCreate(Bundle b)
  {
    super.onCreate(b);
    Crash.install(this);
    Ui.init(this);
    Bridge.player = this;
    program = getIntent().getStringExtra("path");
    int sp = Prefs.scale(this, program);
    scaleMode = sp >= 0 ? sp : Prefs.scaleDefault(this);
    if (scaleMode > 1) scaleMode = 0;			// (the stretched mode was taken out: the picture of a program looks bad when its shape changes)
    name = getIntent().getStringExtra("name");
    thumbPath = getIntent().getStringExtra("thumb");
    if (program == null) { finish(); return; }

    int o = Prefs.orientation(this);
    setRequestedOrientation(o == 1 ? ActivityInfo.SCREEN_ORIENTATION_SENSOR_LANDSCAPE
      : o == 2 ? ActivityInfo.SCREEN_ORIENTATION_SENSOR_PORTRAIT : ActivityInfo.SCREEN_ORIENTATION_FULL_SENSOR);
    if (Prefs.keepOn(this)) getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
    getWindow().setSoftInputMode(WindowManager.LayoutParams.SOFT_INPUT_ADJUST_RESIZE);
    if (Build.VERSION.SDK_INT >= 28)
    {
      WindowManager.LayoutParams lp = getWindow().getAttributes();
      lp.layoutInDisplayCutoutMode = WindowManager.LayoutParams.LAYOUT_IN_DISPLAY_CUTOUT_MODE_SHORT_EDGES;
      getWindow().setAttributes(lp);
    }
    getWindow().setBackgroundDrawable(new ColorDrawable(Color.BLACK));

    content = new FrameLayout(this);
    content.setBackgroundColor(Color.BLACK);
    fit = new FitLayout(this);
    surface = new PeterSurface(this);
    fit.addView(surface, new FrameLayout.LayoutParams(-1, -1));
    content.addView(fit, new FrameLayout.LayoutParams(-1, -1));
    buildOverlay();
    content.addView(overlay, new FrameLayout.LayoutParams(-1, -1));
    setContentView(content);
    immersive();

    // the soft keyboard takes a part of the screen: the content gets only the rest
    final View decor = getWindow().getDecorView();
    decor.getViewTreeObserver().addOnGlobalLayoutListener(new ViewTreeObserver.OnGlobalLayoutListener()
    {
      public void onGlobalLayout()
      {
        Rect r = new Rect();
        decor.getWindowVisibleDisplayFrame(r);
        DisplayMetrics m = new DisplayMetrics();
        getWindowManager().getDefaultDisplay().getRealMetrics(m);
        int hidden = m.heightPixels - r.bottom;
        int want = hidden > m.heightPixels * 0.15 ? r.bottom : ViewGroup.LayoutParams.MATCH_PARENT;
        ViewGroup.LayoutParams lp = content.getLayoutParams();
        if (lp != null && lp.height != want)
        {
          lp.height = want;
          content.requestLayout();
        }
      }
    });
  }

  private void startProgram(Surface sf)
  {
    started = true;
    DisplayMetrics m = new DisplayMetrics();
    getWindowManager().getDefaultDisplay().getRealMetrics(m);
    File data = new File(getFilesDir(), "data");
    data.mkdirs();
    Locale l = Locale.getDefault();
    String lang = l.getLanguage() + "_" + (l.getCountry().length() > 0 ? l.getCountry() : l.getLanguage().toUpperCase(Locale.ROOT)) + ".UTF-8";
    Native.init(data.getAbsolutePath(), lang, Prefs.graphics(this), m.widthPixels, m.heightPixels);
    TouchLog.open(this);
    if (areaW <= 0) { areaW = fit.getWidth(); areaH = fit.getHeight(); }
    if (surfaceW <= 0) { surfaceW = surface.getWidth(); surfaceH = surface.getHeight(); }
    if (areaW <= 0) { areaW = m.widthPixels; areaH = m.heightPixels; }
    if (surfaceW <= 0) { surfaceW = areaW; surfaceH = areaH; }
    Native.surface(sf);
    int fitPref = Prefs.fit(this, program);
    setFit(fitPref != 0);
    Native.areaSize(areaW, areaH);
    Native.viewSize(surfaceW, surfaceH);
    applySkin();
    File exe = new File(program);
    Native.start(exe.getAbsolutePath(), exe.getParentFile().getAbsolutePath(), "");
    // a picture of the program for the library, when it has run a little
    ui.postDelayed(new Runnable() { public void run() { saveThumb(); } }, 6000);
  }

  private void immersive()
  {
    getWindow().getDecorView().setSystemUiVisibility(View.SYSTEM_UI_FLAG_LAYOUT_STABLE | View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION
      | View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN | View.SYSTEM_UI_FLAG_HIDE_NAVIGATION | View.SYSTEM_UI_FLAG_FULLSCREEN
      | View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY);
  }

  @Override public void onWindowFocusChanged(boolean focus)
  {
    super.onWindowFocusChanged(focus);
    if (focus) immersive();
  }

  @Override protected void onResume()
  {
    super.onResume();
    Music.foreground();
    if (started) Native.active(true);
  }

  @Override protected void onPause()
  {
    Music.background();
    if (ctl != null) ctl.release();
    if (started)
    {
      Native.active(false);
      if (isFinishing()) saveThumb();
    }
    super.onPause();
  }

  @Override protected void onDestroy()
  {
    Bridge.player = null;
    super.onDestroy();
    // the runtime has its state in global variables: the process ends with the program
    android.os.Process.killProcess(android.os.Process.myPid());
  }

  @Override public void onConfigurationChanged(Configuration c)
  {
    super.onConfigurationChanged(c);
    immersive();
  }

  // ---- the keys ----

  /** A key from a keyboard (a hardware one or the soft one). */
  void handleKey(KeyEvent e)
  {
    int k = e.getKeyCode();
    boolean down = e.getAction() == KeyEvent.ACTION_DOWN;
    if (e.getAction() == KeyEvent.ACTION_MULTIPLE)
    {
      String s = e.getCharacters();
      if (s != null) Native.text(s);
      return;
    }
    Native.androidKey(k, down);
    if (down && !e.isCtrlPressed() && !e.isAltPressed() && k != KeyEvent.KEYCODE_ENTER && k != KeyEvent.KEYCODE_DEL && k != KeyEvent.KEYCODE_TAB)
    {
      int u = e.getUnicodeChar();
      if (u >= 32 && (u & KeyCharacterMapDeadMask) == 0) Native.text(new String(Character.toChars(u)));
    }
  }

  private static final int KeyCharacterMapDeadMask = 0x80000000;

  @Override public boolean dispatchKeyEvent(KeyEvent e)
  {
    int k = e.getKeyCode();
    if (k == KeyEvent.KEYCODE_BACK)
    {
      if (e.getAction() == KeyEvent.ACTION_UP) toggleMenu();
      return true;
    }
    if (k == KeyEvent.KEYCODE_VOLUME_UP || k == KeyEvent.KEYCODE_VOLUME_DOWN || k == KeyEvent.KEYCODE_VOLUME_MUTE || k == KeyEvent.KEYCODE_POWER
      || k == KeyEvent.KEYCODE_HOME || k == KeyEvent.KEYCODE_APP_SWITCH || k == KeyEvent.KEYCODE_CAMERA)
      return super.dispatchKeyEvent(e);
    if (!started) return super.dispatchKeyEvent(e);
    handleKey(e);
    return true;
  }

  // ---- the controls on the screen ----

  private void buildOverlay()
  {
    overlay = new FrameLayout(this);
    overlay.setClipChildren(false);

    ctl = new Controls3D(this);
    ctl.setVisibility(View.GONE);
    overlay.addView(ctl, new FrameLayout.LayoutParams(-1, -1));

    // the pad: the arrows on the left, the buttons on the right
    pad = new LinearLayout(this);
    pad.setOrientation(LinearLayout.HORIZONTAL);
    pad.setVisibility(View.GONE);
    FrameLayout dpad = new FrameLayout(this);
    addPadKey(dpad, R.drawable.ic_up, 0x26, true, 1, 0);
    addPadKey(dpad, R.drawable.ic_left, 0x25, true, 0, 1);
    addPadKey(dpad, R.drawable.ic_right, 0x27, true, 2, 1);
    addPadKey(dpad, R.drawable.ic_down, 0x28, true, 1, 2);
    pad.addView(dpad, new LinearLayout.LayoutParams(Ui.dp(3 * 60), Ui.dp(3 * 60)));
    FrameLayout.LayoutParams pl = new FrameLayout.LayoutParams(-2, -2, Gravity.BOTTOM | Gravity.START);
    pl.leftMargin = Ui.dp(16); pl.bottomMargin = Ui.dp(16);
    overlay.addView(pad, pl);

    final LinearLayout buttons = new LinearLayout(this);
    buttons.setOrientation(LinearLayout.VERTICAL);
    buttons.setGravity(Gravity.END);
    buttons.setTag("padbuttons");
    buttons.setVisibility(View.GONE);
    padButtons = buttons;
    LinearLayout row1 = new LinearLayout(this);
    row1.addView(textKey("Esc", 0x1b, 0));
    row1.addView(textKey("Enter", 0x0d, 0));
    LinearLayout row2 = new LinearLayout(this);
    row2.addView(textKey("Ctrl", 0x11, 0));
    row2.addView(textKey("Space", 0x20, ' '));
    buttons.addView(row1);
    buttons.addView(row2);
    FrameLayout.LayoutParams bl = new FrameLayout.LayoutParams(-2, -2, Gravity.BOTTOM | Gravity.END);
    bl.rightMargin = Ui.dp(16); bl.bottomMargin = Ui.dp(16);
    overlay.addView(buttons, bl);

    // the button that opens the menu: small and a little transparent, at the edge
    FrameLayout mb = new FrameLayout(this);
    ImageView mi = new ImageView(this);
    mi.setImageResource(R.drawable.ic_menu);
    mi.setColorFilter(Ui.c.onSurface);
    mb.addView(mi, new FrameLayout.LayoutParams(Ui.dp(22), Ui.dp(22), Gravity.CENTER));
    mb.setBackground(Ui.shape(Ui.alpha(Ui.c.container, 0.72f), 20));
    mb.setClickable(true);
    mb.setOnClickListener(new View.OnClickListener() { public void onClick(View v) { toggleMenu(); } });
    menuButton = mb;
    FrameLayout.LayoutParams mp = new FrameLayout.LayoutParams(Ui.dp(40), Ui.dp(40), Gravity.TOP | Gravity.END);
    mp.topMargin = Ui.dp(8); mp.rightMargin = Ui.dp(8);
    overlay.addView(mb, mp);

    // the menu: icons in a row
    menuBar = new LinearLayout(this);
    menuBar.setOrientation(LinearLayout.HORIZONTAL);
    menuBar.setGravity(Gravity.CENTER_VERTICAL);
    menuBar.setPadding(Ui.dp(8), Ui.dp(4), Ui.dp(8), Ui.dp(4));
    menuBar.setBackground(Ui.shape(Ui.c.containerHigh, 28));
    menuBar.setElevation(Ui.dp(6));
    menuBar.setVisibility(View.GONE);
    menuBar.addView(menuItem(R.drawable.ic_keyboard, new View.OnClickListener() { public void onClick(View v) { toggleMenu(); showKeyboardNow(); } }));
    rightButton = menuItem(R.drawable.ic_mouse, new View.OnClickListener()
    {
      public void onClick(View v)
      {
        rightMode = !rightMode;
        updateRight();
      }
    });
    menuBar.addView(rightButton);
    padToggle = menuItem(R.drawable.ic_gamepad, new View.OnClickListener()
    {
      public void onClick(View v)
      {
        // the touch screen -> the pad -> the controls of a 3D game -> ...
        int old = ctlMode, m = (old + 1) % 3;
        modeBefore3d = -1;
        setControls(m);
        if (m == 2) Prefs.setAuto3d(PlayerActivity.this, program, true);
        if (old == 2) Prefs.setAuto3d(PlayerActivity.this, program, false);
        if (m != 2) Prefs.setPad(PlayerActivity.this, m == 1);
      }
    });
    menuBar.addView(padToggle);
    fitToggle = menuItem(R.drawable.ic_fit, new View.OnClickListener()
    {
      public void onClick(View v)
      {
        setFit(!fitOn);
        Prefs.setFit(PlayerActivity.this, program, fitOn ? 1 : 0);
        android.widget.Toast.makeText(PlayerActivity.this, fitOn ? R.string.screen_fit : R.string.screen_fill, android.widget.Toast.LENGTH_SHORT).show();
      }
    });
    menuBar.addView(fitToggle);
    menuBar.addView(menuItem(R.drawable.ic_scale, new View.OnClickListener()
    {
      public void onClick(View v)
      {
        // as large as fits -> whole pixels, for this program
        scaleMode = (scaleMode + 1) % 2;
        Prefs.setScale(PlayerActivity.this, program, scaleMode);
        if (fit != null) fit.requestLayout();
        android.widget.Toast.makeText(PlayerActivity.this, getString(R.string.scale_toast, getString(scaleName(scaleMode))), android.widget.Toast.LENGTH_SHORT).show();
      }
    }));
    menuBar.addView(menuItem(R.drawable.ic_style, new View.OnClickListener()
    {
      public void onClick(View v)
      {
        // automatic -> classic -> Material -> ... for this program; the controls change at once
        int cur = Prefs.skin(PlayerActivity.this, program);
        int next = cur < 0 ? 1 : cur == 1 ? 2 : -1;
        Prefs.setSkin(PlayerActivity.this, program, next);
        if (started) applySkin();
        android.widget.Toast.makeText(PlayerActivity.this, next < 0 ? R.string.skin_auto_set : next == 1 ? R.string.skin_classic_set : R.string.skin_material_set, android.widget.Toast.LENGTH_SHORT).show();
      }
    }));
    // stopping the program has an icon of its own (it asks first); the cross only closes the menu
    menuBar.addView(menuItem(R.drawable.ic_power, new View.OnClickListener()
    {
      public void onClick(View v)
      {
        toggleMenu();
        askStop();
      }
    }));
    menuBar.addView(menuItem(R.drawable.ic_close, new View.OnClickListener() { public void onClick(View v) { toggleMenu(); } }));
    FrameLayout.LayoutParams bp = new FrameLayout.LayoutParams(-2, Ui.dp(56), Gravity.TOP | Gravity.END);
    bp.topMargin = Ui.dp(8); bp.rightMargin = Ui.dp(8);
    overlay.addView(menuBar, bp);
    updateRight();
    setControls(Prefs.pad(this) ? 1 : 0);
  }

  /** The look of the windows of the program: its own choice, or the one of the settings (automatic = Material 3). */
  private int effectiveSkin()
  {
    int s = Prefs.skin(this, program);
    if (s < 0) s = Prefs.skin(this);
    return s == 1 ? 0 : (Prefs.switches(this) ? 3 : 1);
  }

  private void applySkin() { Native.skin(effectiveSkin(), Ui.c.toArray()); }

  static int scaleName(int mode) { return mode == 1 ? R.string.scale_integer : mode == 2 ? R.string.scale_stretch : R.string.scale_exact; }

  /** A window that a program has maximized: fitted into the screen in the shape of the program, or filling the whole screen. */
  private void setFit(boolean on)
  {
    fitOn = on;
    if (started) Native.fitMode(on);
    if (fitToggle != null) fitToggle.setImageResource(on ? R.drawable.ic_fit : R.drawable.ic_fill);
  }

  /** 0 = the touch screen only, 1 = the pad, 2 = the controls of a 3D game. */
  private void setControls(int m)
  {
    ctlMode = m;
    pad.setVisibility(m == 1 ? View.VISIBLE : View.GONE);
    padButtons.setVisibility(m == 1 ? View.VISIBLE : View.GONE);
    ctl.setVisibility(m == 2 && in3d ? View.VISIBLE : View.GONE);		// the controls of a 3D game are only over a 3D picture
    if (padToggle != null)
    {
      padToggle.setColorFilter(m != 0 ? Ui.c.onPrimary : Ui.c.onSurfaceVariant);
      padToggle.setBackground(m != 0 ? Ui.shape(Ui.c.primary, 24) : Ui.ripple(Ui.c.onSurface, new ColorDrawable(Color.TRANSPARENT), 24));
    }
  }

  /**
   * The program shows (or stopped showing) 3D graphics; menu = it has controls (a menu) over the picture.  The controls of a 3D game are over a
   * 3D picture only (not over the windows of the program that come before and after the game), unless the user has turned them off for this program.
   */
  void mode3d(final boolean on, final boolean menu)
  {
    ui.post(new Runnable()
    {
      public void run()
      {
        in3d = on;
        if (on)
        {
          // a 3D game uses the whole screen (unless the user has chosen otherwise)
          if (!fit3dDone) { fit3dDone = true; if (Prefs.fit(PlayerActivity.this, program) < 0 && fitOn) setFit(false); }
          if (ctlMode != 2 && Prefs.auto3d(PlayerActivity.this, program))
          {
            modeBefore3d = ctlMode;
            setControls(2);
            if (!hint3dShown) { hint3dShown = true; android.widget.Toast.makeText(PlayerActivity.this, R.string.hint_controls3d, android.widget.Toast.LENGTH_LONG).show(); }
          }
          else setControls(ctlMode);
        }
        else
        {
          // the picture is gone: the controls go back to what they were
          setControls(modeBefore3d >= 0 && ctlMode == 2 ? modeBefore3d : ctlMode);
          modeBefore3d = -1;
        }
        ctl.setMenu(on && menu);
      }
    });
  }

  private ImageView menuItem(int res, View.OnClickListener l)
  {
    ImageView i = new ImageView(this);
    i.setImageResource(res);
    i.setColorFilter(Ui.c.onSurfaceVariant);
    i.setPadding(Ui.dp(12), Ui.dp(12), Ui.dp(12), Ui.dp(12));
    i.setBackground(Ui.ripple(Ui.c.onSurface, new ColorDrawable(Color.TRANSPARENT), 24));
    i.setClickable(true);
    i.setOnClickListener(l);
    i.setLayoutParams(new LinearLayout.LayoutParams(Ui.dp(48), Ui.dp(48)));
    return i;
  }

  private void updateRight()
  {
    rightButton.setColorFilter(rightMode ? Ui.c.onPrimary : Ui.c.onSurfaceVariant);
    rightButton.setBackground(rightMode ? Ui.shape(Ui.c.primary, 24) : Ui.ripple(Ui.c.onSurface, new ColorDrawable(Color.TRANSPARENT), 24));
  }

  private void toggleMenu()
  {
    boolean show = menuBar.getVisibility() != View.VISIBLE;
    menuBar.setVisibility(show ? View.VISIBLE : View.GONE);
    menuButton.setVisibility(show ? View.GONE : View.VISIBLE);
  }

  private class KeyTouch implements View.OnTouchListener
  {
    final int vk;
    final boolean ext;
    final int ch;
    KeyTouch(int vk, boolean ext, int ch) { this.vk = vk; this.ext = ext; this.ch = ch; }

    public boolean onTouch(View v, MotionEvent e)
    {
      switch (e.getActionMasked())
      {
      case MotionEvent.ACTION_DOWN:
        v.setPressed(true);
        if (Prefs.haptics(PlayerActivity.this)) v.performHapticFeedback(android.view.HapticFeedbackConstants.VIRTUAL_KEY);
        Native.windowsKey(vk, true, ext);
        if (ch != 0) Native.text(String.valueOf((char)ch));
        break;
      case MotionEvent.ACTION_UP:
      case MotionEvent.ACTION_CANCEL:
        v.setPressed(false);
        Native.windowsKey(vk, false, ext);
        break;
      }
      return true;
    }
  }

  private void addPadKey(FrameLayout parent, int icon, int vk, boolean ext, int col, int row)
  {
    ImageView i = new ImageView(this);
    i.setImageResource(icon);
    i.setColorFilter(Ui.c.onSecondaryContainer);
    i.setPadding(Ui.dp(14), Ui.dp(14), Ui.dp(14), Ui.dp(14));
    i.setBackground(padBack());
    i.setOnTouchListener(new KeyTouch(vk, ext, 0));
    FrameLayout.LayoutParams p = new FrameLayout.LayoutParams(Ui.dp(56), Ui.dp(56));
    p.leftMargin = Ui.dp(col * 60 + 2); p.topMargin = Ui.dp(row * 60 + 2);
    parent.addView(i, p);
  }

  private TextView textKey(String label, int vk, int ch)
  {
    TextView t = Ui.text(this, label, Ui.LABEL_LARGE, Ui.c.onSecondaryContainer, true);
    t.setGravity(Gravity.CENTER);
    t.setBackground(padBack());
    t.setOnTouchListener(new KeyTouch(vk, false, ch));
    LinearLayout.LayoutParams p = new LinearLayout.LayoutParams(Ui.dp(76), Ui.dp(56));
    p.setMargins(Ui.dp(2), Ui.dp(2), Ui.dp(2), Ui.dp(2));
    t.setLayoutParams(p);
    return t;
  }

  private android.graphics.drawable.Drawable padBack()
  {
    android.graphics.drawable.StateListDrawable s = new android.graphics.drawable.StateListDrawable();
    s.addState(new int[] { android.R.attr.state_pressed }, Ui.shape(Ui.alpha(Ui.c.primary, 0.75f), 16));
    s.addState(new int[0], Ui.shape(Ui.alpha(Ui.c.secondaryContainer, 0.55f), 16));
    return s;
  }

  // ---- what the runtime asks for (called on the thread of the program) ----

  void clientSize(final int w, final int h, final boolean full)
  {
    ui.post(new Runnable() { public void run() { fit.set(w, h, full); } });
  }

  void title(final String t)
  {
    ui.post(new Runnable() { public void run() { setTitle(t); } });
  }

  void keyboard(final boolean show)
  {
    ui.post(new Runnable()
    {
      public void run()
      {
        InputMethodManager imm = (InputMethodManager)getSystemService(Context.INPUT_METHOD_SERVICE);
        if (imm == null) return;
        if (show) { surface.requestFocus(); imm.showSoftInput(surface, InputMethodManager.SHOW_IMPLICIT); }
        else imm.hideSoftInputFromWindow(surface.getWindowToken(), 0);
      }
    });
  }

  private void showKeyboardNow()
  {
    InputMethodManager imm = (InputMethodManager)getSystemService(Context.INPUT_METHOD_SERVICE);
    if (imm == null) return;
    surface.requestFocus();
    imm.showSoftInput(surface, InputMethodManager.SHOW_FORCED);
  }

  void vibrate(int ms)
  {
    try
    {
      Vibrator v = (Vibrator)getSystemService(Context.VIBRATOR_SERVICE);
      if (v != null) v.vibrate(ms);
    }
    catch (Throwable t) { }
  }

  void finishedByProgram(int code)
  {
    ui.post(new Runnable()
    {
      public void run()
      {
        programDone = true;
        saveThumb();
        finish();
      }
    });
    // when Java does not finish the process within a moment, it is ended here
    new Thread(new Runnable()
    {
      public void run()
      {
        try { Thread.sleep(3000); } catch (InterruptedException e) { }
        android.os.Process.killProcess(android.os.Process.myPid());
      }
    }).start();
  }

  private static String label(Context c, int id) { return c.getString(id); }

  int messageBox(final String text, final String title, final int flags)
  {
    final int[] result = { 0 };
    final CountDownLatch latch = new CountDownLatch(1);
    ui.post(new Runnable()
    {
      public void run()
      {
        final int kind = flags & 0xf;
        int pos, neg = 0, neu = 0, cancelId;
        int posId, negId = 0, neuId = 0;
        switch (kind)
        {
        case 1: pos = R.string.ok; posId = 1; neg = R.string.cancel; negId = 2; cancelId = 2; break;
        case 2: pos = R.string.retry; posId = 4; neg = R.string.ignore; negId = 5; neu = R.string.abort; neuId = 3; cancelId = 3; break;
        case 3: pos = R.string.yes; posId = 6; neg = R.string.no; negId = 7; neu = R.string.cancel; neuId = 2; cancelId = 2; break;
        case 4: pos = R.string.yes; posId = 6; neg = R.string.no; negId = 7; cancelId = 7; break;
        case 5: pos = R.string.retry; posId = 4; neg = R.string.cancel; negId = 2; cancelId = 2; break;
        default: pos = R.string.ok; posId = 1; cancelId = 1; break;
        }
        final int fPosId = posId, fNegId = negId, fNeuId = neuId, fCancel = cancelId;
        Dialog d = Ui.dialog(PlayerActivity.this, title == null || title.length() == 0 ? null : title, text, null,
          getString(pos), new Runnable() { public void run() { result[0] = fPosId; } },
          neg == 0 ? null : getString(neg), new Runnable() { public void run() { result[0] = fNegId; } },
          neu == 0 ? null : getString(neu), new Runnable() { public void run() { result[0] = fNeuId; } });
        d.setOnDismissListener(new android.content.DialogInterface.OnDismissListener()
        {
          public void onDismiss(android.content.DialogInterface di)
          {
            if (result[0] == 0) result[0] = fCancel;
            latch.countDown();
          }
        });
        d.show();
      }
    });
    try { latch.await(); } catch (InterruptedException e) { }
    return result[0];
  }

  String textDialog(final String title, final String t1, final String t2, final String t3, final String cancel, final String initial)
  {
    final String[] result = { null };
    final CountDownLatch latch = new CountDownLatch(1);
    ui.post(new Runnable()
    {
      public void run()
      {
        LinearLayout body = new LinearLayout(PlayerActivity.this);
        body.setOrientation(LinearLayout.VERTICAL);
        StringBuilder sb = new StringBuilder();
        if (t1 != null && t1.length() > 0) sb.append(t1);
        if (t2 != null && t2.length() > 0) { if (sb.length() > 0) sb.append('\n'); sb.append(t2); }
        if (t3 != null && t3.length() > 0) { if (sb.length() > 0) sb.append('\n'); sb.append(t3); }
        if (sb.length() > 0) body.addView(Ui.text(PlayerActivity.this, sb.toString(), Ui.BODY_MEDIUM, Ui.c.onSurfaceVariant, false), Ui.lp(-1, -2, 0, 0, 0, 12));
        final EditText et = new EditText(PlayerActivity.this);
        et.setText(initial == null ? "" : initial);
        et.setTextColor(Ui.c.onSurface);
        et.setTextSize(16);
        et.setTypeface(Ui.face(PlayerActivity.this, false));
        et.setSingleLine(true);
        et.setPadding(Ui.dp(16), Ui.dp(12), Ui.dp(16), Ui.dp(12));
        android.graphics.drawable.GradientDrawable bg = Ui.shape(Color.TRANSPARENT, 4);
        bg.setStroke(Ui.dp(1), Ui.c.outline);
        et.setBackground(bg);
        body.addView(et, new LinearLayout.LayoutParams(-1, -2));
        Dialog d = Ui.dialog(PlayerActivity.this, title == null || title.length() == 0 ? null : title, null, body, getString(R.string.ok),
          new Runnable() { public void run() { result[0] = et.getText().toString(); } },
          cancel == null || cancel.length() == 0 ? getString(R.string.cancel) : cancel, null, null, null);
        d.setOnDismissListener(new android.content.DialogInterface.OnDismissListener()
        {
          public void onDismiss(android.content.DialogInterface di) { latch.countDown(); }
        });
        d.getWindow().setSoftInputMode(WindowManager.LayoutParams.SOFT_INPUT_STATE_VISIBLE);
        d.show();
      }
    });
    try { latch.await(); } catch (InterruptedException e) { }
    return result[0];
  }

  private void askStop()
  {
    Dialog d = Ui.dialog(this, getString(R.string.stop_title), getString(R.string.stop_text), null, getString(R.string.stop),
      new Runnable() { public void run() { saveThumb(); finish(); } }, getString(R.string.cancel), null, getString(R.string.close_window),
      new Runnable() { public void run() { Native.close(); } });
    d.show();
  }

  // ---- the picture for the library ----

  private void saveThumb()
  {
    if (thumbSaved || thumbPath == null || !started || surfaceW < 16 || surfaceH < 16) return;
    if (!surface.isAvailable()) return;
    thumbSaved = true;
    try
    {
      int w = 480, h = Math.max(16, 480 * surfaceH / surfaceW);
      Bitmap bmp = surface.getBitmap(Bitmap.createBitmap(w, h, Bitmap.Config.ARGB_8888));
      if (bmp == null) { thumbSaved = false; return; }
      File f = new File(thumbPath);
      f.getParentFile().mkdirs();
      FileOutputStream out = new FileOutputStream(f);
      try { bmp.compress(Bitmap.CompressFormat.JPEG, 82, out); } finally { out.close(); }
    }
    catch (Throwable t) { thumbSaved = false; }
  }
}
