package io.github.comhon.peter;

import android.content.Context;
import android.graphics.Canvas;
import android.graphics.Paint;
import android.graphics.RectF;
import android.graphics.Typeface;
import android.os.Handler;
import android.os.Looper;
import android.os.SystemClock;
import android.view.HapticFeedbackConstants;
import android.view.MotionEvent;
import android.view.View;

import java.util.Locale;

/**
 * The controls of a 3D game, like the ones of the games for phones: a stick on the left (the arrows), the rest of the screen looks around
 * (the finger moves the pointer like a trackpad, nothing is clicked), and the buttons on the right: Fire is the left button of the mouse,
 * Run is held like Shift (it works while the stick is pushed), and a few keys.  The stick floats: it starts where the thumb touches the left part.
 */
final class Controls3D extends View
{
  private static final int SHAPE_CIRCLE = 0, SHAPE_PILL = 1;
  private static final int MOUSE_L = 1, MOUSE_R = 2, KEY = 3, RUN = 4;

  private static final class Btn
  {
    String label; int kind, vk, shape;
    boolean down;
    boolean right;						// the place is measured from the right edge, otherwise from the left
    float ax, ay, r;					// dp from the bottom (circles) or the top (pills) and the edge; the radius, or the half of the width
    float cx, cy, rx, ry;				// pixels
    int pointer = -1;
  }

  private final Btn[] btns;
  private final Paint fill = new Paint(Paint.ANTI_ALIAS_FLAG), stroke = new Paint(Paint.ANTI_ALIAS_FLAG), text = new Paint(Paint.ANTI_ALIAS_FLAG);
  private final RectF rect = new RectF();

  // the stick
  private final float stickR = Ui.dp(62);
  private float baseX, baseY, knobX, knobY, homeX, homeY;
  private int stickPointer = -1;
  private boolean kUp, kDown, kLeft, kRight, kRun;
  private float stickNx, stickNy, stickLen;			// the position of the knob: -1 .. 1 of the radius
  private boolean runOn;						// the Run button is held
  private boolean menuMode;						// the menu of the game is open (the Esc button): the touches in its area go to the game like clicks of the mouse
  private float turnAcc;						// the part of a pixel of the turning that is not sent yet
  private long lastTickLog, lastMoveLog;		// the record of the touches (see TouchLog): the stick every 100 ms, the moves of the fingers every 50 ms
  /** The turning of the stick at the full push: pixels of the view of the mouse every 20 ms (about 1000 px a second). */
  private static final float TURN_FULL = 22f;
  private final Handler handler = new Handler(Looper.getMainLooper());
  private boolean ticking;
  private final Runnable tick = new Runnable()
  {
    public void run()
    {
      ticking = false;
      if (stickPointer < 0) return;
      applyStick();
      turnStick();
      logStick();
      ticking = true;
      handler.postDelayed(this, 20);
    }
  };

  // the look
  private final float[] lastX = new float[16], lastY = new float[16];
  private final boolean[] looking = new boolean[16];
  // the finger on Fire: a tap is a shot, and a finger that moves away from the place of the touch aims (the button stays pressed), so that shooting does not block the look
  private final float[] fireX0 = new float[16], fireY0 = new float[16];
  private final boolean[] fireDrag = new boolean[16];
  private final float fireSlop = Ui.dp(8);

  Controls3D(Context c)
  {
    super(c);
    fill.setStyle(Paint.Style.FILL);
    stroke.setStyle(Paint.Style.STROKE);
    stroke.setStrokeWidth(Ui.dp(2));
    text.setTextAlign(Paint.Align.CENTER);
    text.setTypeface(Ui.face(c, true));
    text.setTextSize(Ui.dp(14));

    btns = new Btn[]
    {
      btn("Fire", MOUSE_L, 0, SHAPE_CIRCLE, true, 100, 100, 46),
      btn("Ctrl", KEY, 0x11, SHAPE_CIRCLE, true, 214, 64, 30),
      btn("Space", KEY, 0x20, SHAPE_CIRCLE, true, 62, 214, 30),
      btn("Run", RUN, 0, SHAPE_CIRCLE, true, 200, 132, 34),
      btn("R", MOUSE_R, 0, SHAPE_CIRCLE, true, 130, 236, 26),
      btn("Esc", KEY, 0x1b, SHAPE_PILL, false, 12, 14, 30),
      btn("Enter", KEY, 0x0d, SHAPE_PILL, false, 12 + 66, 14, 30),
      btn("Shift", KEY, 0x10, SHAPE_PILL, false, 12 + 132, 14, 30),
      btn("PgUp", KEY, 0x21, SHAPE_PILL, false, 12 + 198, 14, 30),
      btn("PgDn", KEY, 0x22, SHAPE_PILL, false, 12 + 264, 14, 30),
      btn("H", KEY, 0x48, SHAPE_PILL, false, 12 + 330, 14, 30),
    };
  }

  private static Btn btn(String label, int kind, int vk, int shape, boolean right, float ax, float ay, float r)
  {
    Btn b = new Btn();
    b.label = label; b.kind = kind; b.vk = vk; b.shape = shape; b.right = right; b.ax = ax; b.ay = ay; b.r = r;
    return b;
  }

  @Override protected void onSizeChanged(int w, int h, int ow, int oh)
  {
    super.onSizeChanged(w, h, ow, oh);
    for (Btn b : btns)
    {
      if (b.shape == SHAPE_CIRCLE)
      {
        b.rx = b.ry = Ui.dp(b.r);
        b.cx = b.right ? w - Ui.dp(b.ax) : Ui.dp(b.ax);
        b.cy = h - Ui.dp(b.ay);
      }
      else
      {
        b.rx = Ui.dp(30); b.ry = Ui.dp(17);			// the pill: 60 x 34 dp
        b.cx = Ui.dp(b.ax) + b.rx;
        b.cy = Ui.dp(b.ay) + b.ry;
      }
    }
    homeX = Ui.dp(120); homeY = h - Ui.dp(112);
    if (stickPointer < 0) { baseX = homeX; baseY = homeY; knobX = baseX; knobY = baseY; }
  }

  /** Lets all keys and buttons go (the controls are hidden, the activity stops ...). */
  void release()
  {
    log("release");
    for (Btn b : btns) if (b.down) press(b, false);
    setKeys(false, false, false, false, false);
    stickPointer = -1;
    baseX = homeX; baseY = homeY; knobX = baseX; knobY = baseY;
    for (int i = 0; i < looking.length; i++) { looking[i] = false; fireDrag[i] = false; }
    for (Btn b : btns) b.pointer = -1;
    runOn = false; stickNx = stickNy = stickLen = 0; turnAcc = 0;
    handler.removeCallbacks(tick); ticking = false;
    setMenuMode(false);
    invalidate();
  }

  /**
   * The menu of a game (Esc) is drawn by the game and works with the mouse, so while it is open the touches in its area must reach the game as clicks, not
   * be taken by the controls.  The controls fade; a touch outside of the area of the menu (or the Esc button again) gives them back.
   */
  private void setMenuMode(boolean on)
  {
    if (menuMode == on) return;
    menuMode = on;
    log("menu " + (on ? "on" : "off"));
    setAlpha(on ? 0.35f : 1f);
  }

  /** The area of the menu of a game: the 4:3 picture in the middle of the screen. */
  private boolean inMenuArea(float x, float y)
  {
    float boxW = getHeight() * 4f / 3f;
    if (boxW >= getWidth()) return true;
    float left = (getWidth() - boxW) / 2;
    return x >= left && x <= getWidth() - left;
  }

  @Override protected void onVisibilityChanged(View changed, int visibility)
  {
    super.onVisibilityChanged(changed, visibility);
    if (visibility != VISIBLE) release();
  }

  private void press(Btn b, boolean down)
  {
    if (b.down == down) return;
    b.down = down;
    log("btn " + b.label + (down ? " down" : " up"));
    if (b.kind == RUN)
    {
      // not a key of its own: Shift is held while the stick is pushed (a Shift alone would change the camera keys)
      runOn = down;
      if (stickPointer >= 0) applyStick(); else setKeys(false, false, false, false, false);
      return;
    }
    if (b.kind == KEY && b.vk == 0x1b && down) setMenuMode(!menuMode);
    if (b.kind == KEY) Native.windowsKey(b.vk, down, b.vk >= 0x21 && b.vk <= 0x28);
    else Native.mouseButton(b.kind, down);
  }

  private void setKeys(boolean up, boolean down, boolean left, boolean right, boolean run)
  {
    if (up != kUp) { kUp = up; Native.windowsKey(0x26, up, true); log("key Up " + (up ? "down" : "up")); }
    if (down != kDown) { kDown = down; Native.windowsKey(0x28, down, true); log("key Down " + (down ? "down" : "up")); }
    if (left != kLeft) { kLeft = left; Native.windowsKey(0x25, left, true); log("key Left " + (left ? "down" : "up")); }
    if (right != kRight) { kRight = right; Native.windowsKey(0x27, right, true); log("key Right " + (right ? "down" : "up")); }
    if (run != kRun) { kRun = run; Native.windowsKey(0x10, run, false); log("key Shift " + (run ? "down" : "up")); }
  }

  /** A line of the record of the touches (when it is on): what the controls do with the fingers (the keys, the buttons, the stick, the look). */
  private static void log(String s)
  {
    if (TouchLog.on) TouchLog.line("K " + s);
  }

  private void logStick()
  {
    if (!TouchLog.on) return;
    long now = SystemClock.uptimeMillis();
    if (now - lastTickLog < 100) return;
    lastTickLog = now;
    log(String.format(Locale.US, "stick nx=%.2f ny=%.2f look=%d up=%d down=%d shift=%d", stickNx, stickNy, lookActive() ? 1 : 0,
      kUp ? 1 : 0, kDown ? 1 : 0, kRun ? 1 : 0));
  }

  private boolean lookActive()
  {
    for (boolean b : looking) if (b) return true;
    for (boolean b : fireDrag) if (b) return true;
    return false;
  }

  /** The finger that holds Fire moved: after the slop it turns the view like the look does (from the place where it left the slop). */
  private void dragFire(int id, float x, float y)
  {
    if (!fireDrag[id])
    {
      if (Math.hypot(x - fireX0[id], y - fireY0[id]) < fireSlop) return;
      fireDrag[id] = true;
      lastX[id] = x; lastY[id] = y;
      log("finger " + id + " fire drags");
      return;
    }
    float dx = x - lastX[id], dy = y - lastY[id];
    lastX[id] = x; lastY[id] = y;
    if (dx != 0 || dy != 0) Native.aim(dx, dy);
  }

  private boolean holdsFire(int id)
  {
    for (Btn b : btns) if (b.pointer == id && b.kind == MOUSE_L) return true;
    return false;
  }

  private Btn hit(float x, float y)
  {
    for (Btn b : btns)
    {
      if (b.shape == SHAPE_CIRCLE)
      {
        float dx = x - b.cx, dy = y - b.cy, rr = b.rx * 1.25f;
        if (dx * dx + dy * dy <= rr * rr) return b;
      }
      else if (Math.abs(x - b.cx) <= b.rx + Ui.dp(4) && Math.abs(y - b.cy) <= b.ry + Ui.dp(6)) return b;
    }
    return null;
  }

  private void haptic()
  {
    if (Prefs.haptics(getContext())) performHapticFeedback(HapticFeedbackConstants.VIRTUAL_KEY);
  }

  private void stickMove(float x, float y)
  {
    float dx = x - baseX, dy = y - baseY;
    float len = (float)Math.sqrt(dx * dx + dy * dy);
    if (len > stickR) { dx = dx * stickR / len; dy = dy * stickR / len; len = stickR; }
    knobX = baseX + dx; knobY = baseY + dy;
    stickNx = dx / stickR; stickNy = dy / stickR; stickLen = len / stickR;

    applyStick();
    if (!ticking) { ticking = true; handler.postDelayed(tick, 20); }
  }

  /**
   * The keys that the stick gives now: up and down walk, Run is Shift while the ant walks.  The turning is not made of keys: see turnStick.
   */
  private void applyStick()
  {
    boolean up = stickNy < (kUp ? -0.15f : -0.25f);
    boolean down = stickNy > (kDown ? 0.15f : 0.25f);
    setKeys(up, down, false, false, runOn && (up || down));
  }

  /**
   * The turning of the stick, every 20 ms: a movement of the mouse sideways, the same way as the finger that looks around, so that there is only one
   * kind of turning (the arrows made it in pulses and added to the turning of the look).  While a finger looks around the stick does not turn,
   * the look has the turning.  A push less than a fifth of the radius does nothing; the turning grows faster than the push; while running it is slower.
   */
  private void turnStick()
  {
    if (lookActive()) { turnAcc = 0; return; }
    float t = (Math.abs(stickNx) - 0.18f) / 0.72f;
    if (t <= 0) { turnAcc = 0; return; }
    if (t > 1) t = 1;
    float dx = (float)Math.pow(t, 1.5) * TURN_FULL * (stickNx < 0 ? -1 : 1);
    if (runOn) dx *= 0.6f;
    turnAcc += dx;
    int whole = (int)turnAcc;
    if (whole != 0) { turnAcc -= whole; Native.aim(whole, 0); }
  }

  private static String actionName(int act)
  {
    switch (act)
    {
    case MotionEvent.ACTION_DOWN: return "down";
    case MotionEvent.ACTION_UP: return "up";
    case MotionEvent.ACTION_POINTER_DOWN: return "pointer-down";
    case MotionEvent.ACTION_POINTER_UP: return "pointer-up";
    case MotionEvent.ACTION_CANCEL: return "cancel";
    default: return "action" + act;
    }
  }

  @Override public boolean onTouchEvent(MotionEvent e)
  {
    int act = e.getActionMasked();
    int idx = e.getActionIndex();
    if (TouchLog.on)
    {
      if (act != MotionEvent.ACTION_MOVE) TouchLog.event(e, "3d-" + actionName(act));
      else if (SystemClock.uptimeMillis() - lastMoveLog >= 50) { lastMoveLog = SystemClock.uptimeMillis(); TouchLog.event(e, "3d-move"); }
    }
    if (menuMode && act == MotionEvent.ACTION_DOWN)
    {
      Btn eb = hit(e.getX(), e.getY());
      boolean esc = eb != null && eb.kind == KEY && eb.vk == 0x1b;
      if (!esc && inMenuArea(e.getX(), e.getY())) return false;		// a click in the menu of the game: the surface under the controls takes it
      if (!esc) setMenuMode(false);								// a touch of the controls outside of the menu: the game goes on
    }
    switch (act)
    {
    case MotionEvent.ACTION_DOWN:
    case MotionEvent.ACTION_POINTER_DOWN:
    {
      int id = e.getPointerId(idx);
      float x = e.getX(idx), y = e.getY(idx);
      if (id >= looking.length) break;
      Btn b = hit(x, y);
      if (b != null && b.pointer < 0)
      {
        log("finger " + id + " button " + b.label);
        b.pointer = id;
        fireX0[id] = x; fireY0[id] = y; fireDrag[id] = false;
        haptic();
        press(b, true);
      }
      else if (x < getWidth() * 0.4f && y > getHeight() * 0.25f && stickPointer < 0)
      {
        log("finger " + id + " stick");
        stickPointer = id;
        baseX = x; baseY = y;
        haptic();
        stickMove(x, y);
      }
      else
      {
        log("finger " + id + " look");
        looking[id] = true;
        lastX[id] = x; lastY[id] = y;
      }
      invalidate();
      break;
    }
    case MotionEvent.ACTION_MOVE:
      for (int i = 0; i < e.getPointerCount(); i++)
      {
        int id = e.getPointerId(i);
        if (id >= looking.length) continue;
        float x = e.getX(i), y = e.getY(i);
        if (id == stickPointer) stickMove(x, y);
        else if (holdsFire(id)) dragFire(id, x, y);
        else if (looking[id])
        {
          float dx = x - lastX[id], dy = y - lastY[id];
          lastX[id] = x; lastY[id] = y;
          if (dx != 0 || dy != 0) Native.aim(dx, dy);
        }
      }
      invalidate();
      break;
    case MotionEvent.ACTION_UP:
    case MotionEvent.ACTION_POINTER_UP:
    case MotionEvent.ACTION_CANCEL:
    {
      if (act == MotionEvent.ACTION_CANCEL) { release(); break; }
      int id = e.getPointerId(idx);
      if (id >= looking.length) break;
      if (looking[id]) log("finger " + id + " look ends");
      looking[id] = false;
      if (id == stickPointer)
      {
        log("finger " + id + " stick ends");
        stickPointer = -1;
        stickNx = stickNy = stickLen = 0;
        handler.removeCallbacks(tick); ticking = false;
        setKeys(false, false, false, false, false);
        baseX = homeX; baseY = homeY; knobX = baseX; knobY = baseY;
      }
      if (fireDrag[id]) log("finger " + id + " fire drag ends");
      fireDrag[id] = false;
      for (Btn b : btns) if (b.pointer == id) { b.pointer = -1; press(b, false); }
      invalidate();
      break;
    }
    }
    return true;
  }

  @Override protected void onDraw(Canvas c)
  {
    // the stick: the base and the knob (faint when it is not touched)
    boolean on = stickPointer >= 0;
    fill.setColor(Ui.alpha(Ui.c.secondaryContainer, on ? 0.45f : 0.28f));
    c.drawCircle(baseX, baseY, stickR, fill);
    stroke.setColor(Ui.alpha(Ui.c.onSecondaryContainer, on ? 0.55f : 0.30f));
    c.drawCircle(baseX, baseY, stickR, stroke);
    fill.setColor(Ui.alpha(on ? Ui.c.primary : Ui.c.secondary, on ? 0.85f : 0.45f));
    c.drawCircle(knobX, knobY, stickR * 0.42f, fill);

    for (Btn b : btns)
    {
      int base = b.down ? Ui.alpha(Ui.c.primary, 0.85f) : Ui.alpha(Ui.c.secondaryContainer, b.label.equals("Fire") ? 0.70f : 0.50f);
      fill.setColor(base);
      stroke.setColor(Ui.alpha(Ui.c.onSecondaryContainer, 0.35f));
      if (b.shape == SHAPE_CIRCLE)
      {
        c.drawCircle(b.cx, b.cy, b.rx, fill);
        c.drawCircle(b.cx, b.cy, b.rx, stroke);
      }
      else
      {
        rect.set(b.cx - b.rx, b.cy - b.ry, b.cx + b.rx, b.cy + b.ry);
        c.drawRoundRect(rect, b.ry, b.ry, fill);
        c.drawRoundRect(rect, b.ry, b.ry, stroke);
      }
      text.setColor(b.down ? Ui.c.onPrimary : Ui.c.onSecondaryContainer);
      text.setTextSize(Ui.dp(b.shape == SHAPE_PILL ? 12 : (b.r > 40 ? 17 : 13)));
      c.drawText(b.label, b.cx, b.cy + text.getTextSize() * 0.35f, text);
    }
  }
}
