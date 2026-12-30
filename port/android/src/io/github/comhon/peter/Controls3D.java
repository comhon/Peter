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

/**
 * The controls of a 3D game, like the ones of the games for phones: a stick on the left (the arrows, running when it is pushed
 * all the way), the rest of the screen looks around (the finger moves the pointer like a trackpad, nothing is clicked), and the buttons on
 * the right: Fire is the left button of the mouse, and a few keys.  The stick floats: it starts where the thumb touches the left part.
 */
final class Controls3D extends View
{
  private static final int SHAPE_CIRCLE = 0, SHAPE_PILL = 1;
  private static final int MOUSE_L = 1, MOUSE_R = 2, KEY = 3;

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
  private boolean runLatched;
  private long runSince;
  private int phase;
  private final Handler handler = new Handler(Looper.getMainLooper());
  private boolean ticking;
  private final Runnable tick = new Runnable()
  {
    public void run()
    {
      ticking = false;
      if (stickPointer < 0) return;
      applyStick();
      ticking = true;
      handler.postDelayed(this, 20);
    }
  };

  // the look
  private final float[] lastX = new float[16], lastY = new float[16];
  private final boolean[] looking = new boolean[16];

  Controls3D(Context c)
  {
    super(c);
    fill.setStyle(Paint.Style.FILL);
    stroke.setStyle(Paint.Style.STROKE);
    stroke.setStrokeWidth(Ui.dp(2));
    text.setTextAlign(Paint.Align.CENTER);
    text.setTypeface(Typeface.DEFAULT_BOLD);
    text.setTextSize(Ui.dp(14));

    btns = new Btn[]
    {
      btn("Fire", MOUSE_L, 0, SHAPE_CIRCLE, true, 100, 100, 46),
      btn("Ctrl", KEY, 0x11, SHAPE_CIRCLE, true, 214, 64, 30),
      btn("Space", KEY, 0x20, SHAPE_CIRCLE, true, 62, 214, 30),
      btn("R", MOUSE_R, 0, SHAPE_CIRCLE, true, 196, 168, 26),
      btn("Esc", KEY, 0x1b, SHAPE_PILL, false, 12, 14, 30),
      btn("Enter", KEY, 0x0d, SHAPE_PILL, false, 12 + 66, 14, 30),
      btn("Shift", KEY, 0x10, SHAPE_PILL, false, 12 + 132, 14, 30),
      btn("PgUp", KEY, 0x21, SHAPE_PILL, false, 12 + 198, 14, 30),
      btn("PgDn", KEY, 0x22, SHAPE_PILL, false, 12 + 264, 14, 30),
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
    for (Btn b : btns) if (b.down) press(b, false);
    setKeys(false, false, false, false, false);
    stickPointer = -1;
    baseX = homeX; baseY = homeY; knobX = baseX; knobY = baseY;
    for (int i = 0; i < looking.length; i++) looking[i] = false;
    for (Btn b : btns) b.pointer = -1;
    runLatched = false; stickNx = stickNy = stickLen = 0;
    handler.removeCallbacks(tick); ticking = false;
    invalidate();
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
    if (b.kind == KEY) Native.windowsKey(b.vk, down, b.vk >= 0x21 && b.vk <= 0x28);
    else Native.mouseButton(b.kind, down);
  }

  private void setKeys(boolean up, boolean down, boolean left, boolean right, boolean run)
  {
    if (up != kUp) { kUp = up; Native.windowsKey(0x26, up, true); }
    if (down != kDown) { kDown = down; Native.windowsKey(0x28, down, true); }
    if (left != kLeft) { kLeft = left; Native.windowsKey(0x25, left, true); }
    if (right != kRight) { kRight = right; Native.windowsKey(0x27, right, true); }
    if (run != kRun) { kRun = run; Native.windowsKey(0x10, run, false); }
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

    // Running needs a deliberate push to the rim, mostly forward; it stays until the knob comes well back (no flicker at the rim).
    boolean wantRun = runLatched ? (stickLen > 0.72f && stickNy < -0.3f) : (stickLen > 0.93f && stickNy < -0.55f);
    if (wantRun != runLatched) { runLatched = wantRun; if (wantRun) runSince = SystemClock.uptimeMillis(); }
    applyStick();
    if (!ticking) { ticking = true; handler.postDelayed(tick, 20); }
  }

  /**
   * The keys that the stick gives now.  The game knows only the keys, so the turning is made analog by pressing the arrow a part of the
   * time (4 steps of 20 ms): half way is half the speed.  While the ant runs the turning is slower still, and for a moment after the start
   * of the run there is none, so that the ant does not swing from side to side when it starts to run.
   */
  private void applyStick()
  {
    phase = (phase + 1) & 3;
    boolean up = stickNy < (kUp ? -0.15f : -0.25f);
    boolean down = stickNy > (kDown ? 0.15f : 0.25f);
    float ax = Math.abs(stickNx);
    float duty = (ax - 0.18f) / 0.72f;
    if (duty < 0) duty = 0;
    if (duty > 1) duty = 1;
    if (runLatched)
    {
      if (SystemClock.uptimeMillis() - runSince < 350) duty = 0;
      else if (duty > 0.5f) duty = 0.5f;
    }
    int steps = (int)Math.ceil(duty * 4 - 0.001f);			// 0 .. 4
    boolean turn = phase < steps;
    setKeys(up, down, turn && stickNx < 0, turn && stickNx > 0, runLatched);
  }

  @Override public boolean onTouchEvent(MotionEvent e)
  {
    int act = e.getActionMasked();
    int idx = e.getActionIndex();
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
        b.pointer = id;
        haptic();
        press(b, true);
      }
      else if (x < getWidth() * 0.4f && y > getHeight() * 0.25f && stickPointer < 0)
      {
        stickPointer = id;
        baseX = x; baseY = y;
        haptic();
        stickMove(x, y);
      }
      else
      {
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
      looking[id] = false;
      if (id == stickPointer)
      {
        stickPointer = -1;
        runLatched = false; stickNx = stickNy = stickLen = 0;
        handler.removeCallbacks(tick); ticking = false;
        setKeys(false, false, false, false, false);
        baseX = homeX; baseY = homeY; knobX = baseX; knobY = baseY;
      }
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
