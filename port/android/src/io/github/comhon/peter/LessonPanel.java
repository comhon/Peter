package io.github.comhon.peter;

import android.content.Context;
import android.graphics.Typeface;
import android.text.SpannableStringBuilder;
import android.text.Spanned;
import android.text.style.StyleSpan;
import android.view.Gravity;
import android.view.View;
import android.view.ViewGroup;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.TextView;

import java.io.File;

/**
 * The panel of a lesson next to the editor: the text of the step, "Check" (the editor writes the state of the program and LessonCheck compares
 * it with the conditions of the step), "Hint", "Back" and "Next".  A step with an event (starting the program, making an app) is done when
 * the editor tells so.
 */
final class LessonPanel extends LinearLayout
{
  interface Owner
  {
    void requestDump();
    void showList();
    void leave();
  }

  private final Lessons.Lesson lesson;
  private final Owner owner;
  private int index;
  private boolean checkOk, eventOk, hasChecks, hasEvent;
  private final TextView head, body, status;
  private final ScrollView scroll;
  private final LinearLayout buttons;
  private LinearLayout checkButton, nextButton;
  private TextView hintButton, backButton;
  private boolean hintShown;
  private int fails;

  LessonPanel(Context ctx, Lessons.Lesson l, Owner o)
  {
    super(ctx);
    lesson = l;
    owner = o;
    setOrientation(VERTICAL);
    setBackgroundColor(Ui.c.containerLow);
    setPadding(Ui.dp(16), Ui.dp(12), Ui.dp(16), Ui.dp(8));

    TextView title = Ui.text(ctx, l.title, Ui.TITLE_MEDIUM, Ui.c.onSurface, true);
    title.setSingleLine(true);
    title.setEllipsize(android.text.TextUtils.TruncateAt.END);
    addView(title);
    head = Ui.text(ctx, "", Ui.LABEL_MEDIUM, Ui.c.primary, true);
    addView(head, Ui.lp(-1, -2, 0, 2, 0, 8));

    scroll = new ScrollView(ctx);
    body = Ui.text(ctx, "", Ui.BODY_MEDIUM, Ui.c.onSurface, false);
    body.setLineSpacing(0, 1.15f);
    body.setTextIsSelectable(false);
    scroll.addView(body);
    addView(scroll, new LayoutParams(-1, 0, 1f));

    status = Ui.text(ctx, "", Ui.BODY_MEDIUM, Ui.c.onSurface, true);
    status.setVisibility(GONE);
    addView(status, Ui.lp(-1, -2, 0, 8, 0, 4));

    buttons = new LinearLayout(ctx);
    buttons.setOrientation(HORIZONTAL);
    buttons.setGravity(Gravity.CENTER_VERTICAL);
    addView(buttons, Ui.lp(-1, -2, 0, 4, 0, 0));
    show(Math.min(Prefs.lessonStep(ctx, l.id), l.steps.size() - 1));
  }

  int index() { return index; }

  private Lessons.Step step() { return lesson.steps.get(index); }

  void show(int i)
  {
    index = Math.max(0, Math.min(i, lesson.steps.size() - 1));
    Prefs.setLessonStep(getContext(), lesson.id, index);
    Lessons.Step s = step();
    hasChecks = !s.checks.isEmpty();
    hasEvent = s.event.length() > 0;
    checkOk = !hasChecks;
    eventOk = !hasEvent;
    hintShown = false;
    fails = 0;
    head.setText(getContext().getString(R.string.lesson_step, index + 1, lesson.steps.size()));
    body.setText(rich(s.text));
    scroll.scrollTo(0, 0);
    status.setVisibility(GONE);
    if (hasEvent && !hasChecks)
    {
      status.setText("run".equals(s.event) ? R.string.lesson_run_it : R.string.lesson_make_it);
      status.setTextColor(Ui.c.onSurfaceVariant);
      status.setVisibility(VISIBLE);
    }
    buildButtons();
    refresh();
  }

  private void buildButtons()
  {
    final Context ctx = getContext();
    buttons.removeAllViews();
    backButton = Ui.textButton(ctx, ctx.getString(R.string.lesson_prev), Ui.c.primary, new OnClickListener()
    {
      public void onClick(View v) { if (index > 0) show(index - 1); }
    });
    buttons.addView(backButton);
    hintButton = Ui.textButton(ctx, ctx.getString(R.string.lesson_hint), Ui.c.primary, new OnClickListener()
    {
      public void onClick(View v) { showHint(); }
    });
    buttons.addView(hintButton);
    View filler = new View(ctx);
    buttons.addView(filler, new LayoutParams(0, 1, 1f));
    if (hasChecks)
    {
      checkButton = Ui.button(ctx, ctx.getString(R.string.lesson_check), 0, Ui.c.secondaryContainer, Ui.c.onSecondaryContainer, new OnClickListener()
      {
        public void onClick(View v) { owner.requestDump(); }
      });
      buttons.addView(checkButton, Ui.lp(-2, -2, 0, 0, 8, 0));
    }
    boolean last = index == lesson.steps.size() - 1;
    nextButton = Ui.button(ctx, ctx.getString(last ? R.string.lesson_done : R.string.lesson_next), 0, Ui.c.primary, Ui.c.onPrimary, new OnClickListener()
    {
      public void onClick(View v) { next(); }
    });
    buttons.addView(nextButton);
  }

  private void refresh()
  {
    boolean done = checkOk && eventOk;
    nextButton.setAlpha(done ? 1f : 0.38f);
    nextButton.setEnabled(done);
    backButton.setVisibility(index > 0 ? VISIBLE : INVISIBLE);
    hintButton.setVisibility(step().hint.length() > 0 ? VISIBLE : GONE);
  }

  private void next()
  {
    if (!(checkOk && eventOk)) return;
    if (index < lesson.steps.size() - 1) show(index + 1);
    else
    {
      Prefs.setLessonDone(getContext(), lesson.id, true);
      Prefs.setLessonStep(getContext(), lesson.id, 0);
      owner.showList();
    }
  }

  private void showHint()
  {
    String h = step().hint;
    if (h.length() == 0) return;
    status.setText(rich(h));
    status.setTextColor(Ui.c.onSurfaceVariant);
    status.setVisibility(VISIBLE);
    hintShown = true;
  }

  // ---- the editor tells ----

  /** The state of the program is in the file (the answer to Check). */
  void onDump(File f)
  {
    if (!hasChecks) return;
    StringBuilder why = new StringBuilder();
    boolean ok;
    try { ok = LessonCheck.evalAll(LessonCheck.read(f), step().checks, why); }
    catch (Exception e) { ok = false; why.append(e.toString()); }
    Context ctx = getContext();
    if (ok)
    {
      checkOk = true;
      status.setText(R.string.lesson_ok);
      status.setTextColor(Ui.c.primary);
      status.setVisibility(VISIBLE);
    }
    else
    {
      fails++;
      String w = why.toString();
      String msg;
      if (w.startsWith("no program")) msg = ctx.getString(R.string.lesson_open_program);
      else
      {
        msg = ctx.getString(R.string.lesson_notyet_plain);
        if (step().hint.length() > 0 && (fails >= 2 || hintShown)) msg += "\n" + step().hint;
        else if (step().hint.length() > 0) msg += " " + ctx.getString(R.string.lesson_hint_available);
        if (Lessons.language().equals("en")) msg += "\n(" + w + ")";
      }
      status.setText(msg);
      status.setTextColor(Ui.c.error);
      status.setVisibility(VISIBLE);
    }
    refresh();
  }

  /** The editor started the program ("run") or made an app ("make"). */
  void onEvent(String ev)
  {
    if (!hasEvent || !step().event.equals(ev)) return;
    eventOk = true;
    if (!hasChecks)
    {
      status.setText(R.string.lesson_ok);
      status.setTextColor(Ui.c.primary);
      status.setVisibility(VISIBLE);
    }
    refresh();
  }

  /** **bold** in the text of a lesson. */
  static CharSequence rich(String text)
  {
    SpannableStringBuilder b = new SpannableStringBuilder();
    int i = 0;
    while (i < text.length())
    {
      int s = text.indexOf("**", i);
      int e = s < 0 ? -1 : text.indexOf("**", s + 2);
      if (s < 0 || e < 0) { b.append(text.substring(i)); break; }
      b.append(text.substring(i, s));
      int from = b.length();
      b.append(text.substring(s + 2, e));
      b.setSpan(new StyleSpan(Typeface.BOLD), from, b.length(), Spanned.SPAN_EXCLUSIVE_EXCLUSIVE);
      i = e + 2;
    }
    return b;
  }
}
