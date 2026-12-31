package io.github.comhon.peter;

import android.content.Context;
import android.graphics.Bitmap;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.Paint;
import android.graphics.Rect;
import android.os.Handler;
import android.text.InputType;
import android.view.KeyEvent;
import android.view.MotionEvent;
import android.view.View;
import android.view.ViewConfiguration;
import android.view.inputmethod.BaseInputConnection;
import android.view.inputmethod.EditorInfo;
import android.view.inputmethod.InputConnection;

/**
 * The screen of the editor: the picture that the editor process makes, and the touch, mouse and keyboard that go to it.
 * A tap is a click, a long press is the right button, a drag is a drag with the left button, two fingers scroll (the wheel).
 */
final class EditorView extends View
{
  private final EditorHost host;
  private Bitmap bmp;
  private final Paint paint = new Paint();
  private final Rect src = new Rect(), dst = new Rect();
  private float scale = 1f;    // the scale that is used
  private float wanted = 1f;    // the scale that the user (or the density of the screen) asks for
  private int minVirtualWidth = 0;  // the editor looks wrong when it has fewer pixels across; then the picture is made smaller
  private final Handler handler = new Handler();

  // the touch
  private float downX, downY, lastY2;
  private boolean dragging, consumed, twoFingers;
  private int touchSlop;
  private float scrollAcc;
  private int buttonDown;
  private final Runnable longPress = new Runnable()
  {
    public void run()
    {
      if (dragging || consumed || twoFingers) return;
      consumed = true;
      int x = vx(downX), y = vy(downY);
      performHapticFeedback(android.view.HapticFeedbackConstants.LONG_PRESS);
      host.mouseMove(x, y);
      host.mouseDown(x, y, 2);
      host.mouseUp(x, y, 2);
    }
  };

  EditorView(Context c, EditorHost h)
  {
    super(c);
    host = h;
    setFocusable(true);
    setFocusableInTouchMode(true);
    setBackgroundColor(0xFF808080);
    touchSlop = ViewConfiguration.get(c).getScaledTouchSlop();
  }

  /** How many pixels of the screen are one pixel of the editor. */
  void setScale(float s, int minWidth)
  {
    wanted = Math.max(1f, s);
    minVirtualWidth = minWidth;
    reportSize();
    invalidate();
  }

  float scale() { return scale; }

  private int vx(float x) { return Math.max(0, Math.round(x / scale)); }
  private int vy(float y) { return Math.max(0, Math.round(y / scale)); }

  @Override protected void onSizeChanged(int w, int h, int ow, int oh)
  {
    reportSize();
  }

  private void reportSize()
  {
    int w = getWidth(), h = getHeight();
    if (w <= 0 || h <= 0) return;
    // a narrow view (the panel of a lesson takes a part of the screen) shows the editor smaller, in steps of a half, but not below 1
    float s = wanted;
    if (minVirtualWidth > 0 && w / s < minVirtualWidth) s = Math.max(1f, (float) Math.floor(w / (float) minVirtualWidth * 2f) / 2f);
    scale = Math.min(s, wanted);
    host.size(Math.max(320, (int) (w / scale)), Math.max(240, (int) (h / scale)));
  }

  /** A new picture is ready. */
  void frame(int w, int h)
  {
    if (bmp == null || bmp.getWidth() != w || bmp.getHeight() != h)
    {
      if (bmp != null) bmp.recycle();
      bmp = Bitmap.createBitmap(w, h, Bitmap.Config.ARGB_8888);
    }
    if (host.copyFrame(bmp, w, h)) invalidate();
  }

  @Override protected void onDraw(Canvas c)
  {
    if (bmp == null) { c.drawColor(Color.rgb(128, 128, 128)); return; }
    src.set(0, 0, bmp.getWidth(), bmp.getHeight());
    dst.set(0, 0, Math.round(bmp.getWidth() * scale), Math.round(bmp.getHeight() * scale));
    // whole multiples of the pixels are drawn sharp (the editor is made of pixels), others smoothed
    paint.setFilterBitmap(Math.abs(scale - Math.round(scale)) > 0.01f);
    c.drawBitmap(bmp, src, dst, paint);
  }

  // ---- touch ----

  @Override public boolean onTouchEvent(MotionEvent e)
  {
    if (e.getToolType(0) == MotionEvent.TOOL_TYPE_MOUSE) return mouse(e);
    int action = e.getActionMasked();
    switch (action)
    {
    case MotionEvent.ACTION_DOWN:
      downX = e.getX(); downY = e.getY();
      dragging = false; consumed = false; twoFingers = false; scrollAcc = 0;
      handler.postDelayed(longPress, ViewConfiguration.getLongPressTimeout());
      requestFocus();
      return true;
    case MotionEvent.ACTION_POINTER_DOWN:
      if (e.getPointerCount() == 2)
      {
        handler.removeCallbacks(longPress);
        if (dragging) { host.mouseUp(vx(e.getX(0)), vy(e.getY(0)), 1); dragging = false; }
        twoFingers = true; consumed = true;
        lastY2 = (e.getY(0) + e.getY(1)) / 2;
      }
      return true;
    case MotionEvent.ACTION_MOVE:
      if (twoFingers && e.getPointerCount() >= 2)
      {
        float y = (e.getY(0) + e.getY(1)) / 2;
        scrollAcc += (y - lastY2) / scale;
        lastY2 = y;
        int step = 24;
        while (scrollAcc >= step) { scrollAcc -= step; host.wheel(vx(e.getX(0)), vy(e.getY(0)), 1); }
        while (scrollAcc <= -step) { scrollAcc += step; host.wheel(vx(e.getX(0)), vy(e.getY(0)), -1); }
        return true;
      }
      if (consumed) return true;
      if (!dragging && Math.hypot(e.getX() - downX, e.getY() - downY) > touchSlop)
      {
        handler.removeCallbacks(longPress);
        dragging = true;
        host.mouseMove(vx(downX), vy(downY));
        host.mouseDown(vx(downX), vy(downY), 1);
      }
      if (dragging) host.mouseMove(vx(e.getX()), vy(e.getY()));
      return true;
    case MotionEvent.ACTION_UP:
      handler.removeCallbacks(longPress);
      if (dragging) host.mouseUp(vx(e.getX()), vy(e.getY()), 1);
      else if (!consumed)
      {
        int x = vx(downX), y = vy(downY);
        host.mouseMove(x, y); host.mouseDown(x, y, 1); host.mouseUp(x, y, 1);
      }
      dragging = false; consumed = false; twoFingers = false;
      return true;
    case MotionEvent.ACTION_CANCEL:
      handler.removeCallbacks(longPress);
      if (dragging) host.mouseUp(vx(e.getX()), vy(e.getY()), 1);
      dragging = false; consumed = false; twoFingers = false;
      return true;
    }
    return true;
  }

  // a mouse (a computer, a tablet with a keyboard): the buttons as they are
  private boolean mouse(MotionEvent e)
  {
    int x = vx(e.getX()), y = vy(e.getY());
    int buttons = e.getButtonState();
    int now = (buttons & MotionEvent.BUTTON_PRIMARY) != 0 ? 1 : (buttons & MotionEvent.BUTTON_SECONDARY) != 0 ? 2 : (buttons & MotionEvent.BUTTON_TERTIARY) != 0 ? 3 : 0;
    host.mouseMove(x, y);
    if (now != buttonDown)
    {
      if (buttonDown != 0) host.mouseUp(x, y, buttonDown);
      if (now != 0) host.mouseDown(x, y, now);
      buttonDown = now;
    }
    requestFocus();
    return true;
  }

  @Override public boolean onGenericMotionEvent(MotionEvent e)
  {
    if (e.getAction() == MotionEvent.ACTION_HOVER_MOVE) { host.mouseMove(vx(e.getX()), vy(e.getY())); return true; }
    if (e.getAction() == MotionEvent.ACTION_SCROLL)
    {
      float v = e.getAxisValue(MotionEvent.AXIS_VSCROLL);
      if (v != 0) host.wheel(vx(e.getX()), vy(e.getY()), v > 0 ? 1 : -1);
      return true;
    }
    return super.onGenericMotionEvent(e);
  }

  // ---- keyboard ----

  /** The virtual key of Windows of a key of Android, 0 = none. */
  static int vk(int k)
  {
    if (k >= KeyEvent.KEYCODE_A && k <= KeyEvent.KEYCODE_Z) return 'A' + (k - KeyEvent.KEYCODE_A);
    if (k >= KeyEvent.KEYCODE_0 && k <= KeyEvent.KEYCODE_9) return '0' + (k - KeyEvent.KEYCODE_0);
    if (k >= KeyEvent.KEYCODE_F1 && k <= KeyEvent.KEYCODE_F12) return 112 + (k - KeyEvent.KEYCODE_F1);
    switch (k)
    {
    case KeyEvent.KEYCODE_ENTER: case KeyEvent.KEYCODE_NUMPAD_ENTER: return 13;
    case KeyEvent.KEYCODE_DEL: return 8;
    case KeyEvent.KEYCODE_FORWARD_DEL: return 46;
    case KeyEvent.KEYCODE_TAB: return 9;
    case KeyEvent.KEYCODE_ESCAPE: return 27;
    case KeyEvent.KEYCODE_SPACE: return 32;
    case KeyEvent.KEYCODE_DPAD_LEFT: return 37;
    case KeyEvent.KEYCODE_DPAD_UP: return 38;
    case KeyEvent.KEYCODE_DPAD_RIGHT: return 39;
    case KeyEvent.KEYCODE_DPAD_DOWN: return 40;
    case KeyEvent.KEYCODE_MOVE_HOME: return 36;
    case KeyEvent.KEYCODE_MOVE_END: return 35;
    case KeyEvent.KEYCODE_PAGE_UP: return 33;
    case KeyEvent.KEYCODE_PAGE_DOWN: return 34;
    case KeyEvent.KEYCODE_INSERT: return 45;
    case KeyEvent.KEYCODE_SHIFT_LEFT: case KeyEvent.KEYCODE_SHIFT_RIGHT: return 16;
    case KeyEvent.KEYCODE_CTRL_LEFT: case KeyEvent.KEYCODE_CTRL_RIGHT: return 17;
    case KeyEvent.KEYCODE_ALT_LEFT: case KeyEvent.KEYCODE_ALT_RIGHT: return 18;
    case KeyEvent.KEYCODE_COMMA: return 188;
    case KeyEvent.KEYCODE_PERIOD: return 190;
    case KeyEvent.KEYCODE_MINUS: return 189;
    case KeyEvent.KEYCODE_EQUALS: return 187;
    case KeyEvent.KEYCODE_SLASH: return 191;
    case KeyEvent.KEYCODE_SEMICOLON: return 186;
    case KeyEvent.KEYCODE_APOSTROPHE: return 222;
    case KeyEvent.KEYCODE_LEFT_BRACKET: return 219;
    case KeyEvent.KEYCODE_RIGHT_BRACKET: return 221;
    case KeyEvent.KEYCODE_BACKSLASH: return 220;
    case KeyEvent.KEYCODE_GRAVE: return 192;
    }
    return 0;
  }

  private static int mods(KeyEvent e)
  {
    return (e.isShiftPressed() ? 1 : 0) | (e.isCtrlPressed() ? 2 : 0) | (e.isAltPressed() ? 4 : 0);
  }

  /** A key (the hardware keyboard, or the keys that the keyboard of the screen sends); true = it was used. */
  boolean handleKey(KeyEvent e)
  {
    int k = e.getKeyCode();
    int v = vk(k);
    if (v == 0) return false;
    boolean down = e.getAction() == KeyEvent.ACTION_DOWN;
    if (e.getAction() == KeyEvent.ACTION_MULTIPLE) return false;
    host.key(v, mods(e), down);
    // the characters (the text input of the platform, as SDL does it)
    if (down && !e.isCtrlPressed() && !e.isAltPressed() && k != KeyEvent.KEYCODE_ENTER && k != KeyEvent.KEYCODE_DEL && k != KeyEvent.KEYCODE_TAB
      && k != KeyEvent.KEYCODE_ESCAPE && k != KeyEvent.KEYCODE_FORWARD_DEL)
    {
      int u = e.getUnicodeChar();
      if (u >= 32) host.ch(u);
    }
    return true;
  }

  @Override public boolean onKeyDown(int k, KeyEvent e)
  {
    if (k == KeyEvent.KEYCODE_BACK) return false;
    return handleKey(e) || super.onKeyDown(k, e);
  }

  @Override public boolean onKeyUp(int k, KeyEvent e)
  {
    if (k == KeyEvent.KEYCODE_BACK) return false;
    return handleKey(e) || super.onKeyUp(k, e);
  }

  @Override public boolean onCheckIsTextEditor() { return true; }

  @Override public InputConnection onCreateInputConnection(EditorInfo out)
  {
    out.inputType = InputType.TYPE_CLASS_TEXT | InputType.TYPE_TEXT_FLAG_NO_SUGGESTIONS | InputType.TYPE_TEXT_VARIATION_VISIBLE_PASSWORD;
    out.imeOptions = EditorInfo.IME_FLAG_NO_FULLSCREEN | EditorInfo.IME_FLAG_NO_EXTRACT_UI | EditorInfo.IME_ACTION_NONE;
    return new BaseInputConnection(this, false)
    {
      private String composing = "";

      private void text(String s)
      {
        for (int i = 0; i < s.length(); )
        {
          int cp = s.codePointAt(i);
          i += Character.charCount(cp);
          if (cp == '\n') { host.key(13, 0, true); host.key(13, 0, false); }
          else host.ch(cp);
        }
      }

      @Override public boolean commitText(CharSequence t, int pos)
      {
        composing = "";
        if (t != null && t.length() > 0) text(t.toString());
        return true;
      }

      @Override public boolean setComposingText(CharSequence t, int pos) { composing = t == null ? "" : t.toString(); return true; }

      @Override public boolean finishComposingText()
      {
        if (composing.length() > 0) text(composing);
        composing = "";
        return true;
      }

      @Override public boolean deleteSurroundingText(int before, int after)
      {
        if (composing.length() > 0) { composing = ""; return true; }
        for (int i = 0; i < before; i++) { host.key(8, 0, true); host.key(8, 0, false); }
        for (int i = 0; i < after; i++) { host.key(46, 0, true); host.key(46, 0, false); }
        return true;
      }

      @Override public boolean sendKeyEvent(KeyEvent event) { handleKey(event); return true; }

      @Override public boolean performEditorAction(int code) { host.key(13, 0, true); host.key(13, 0, false); return true; }
    };
  }
}
