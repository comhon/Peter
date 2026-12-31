package io.github.comhon.peter;

import android.app.Activity;
import android.content.Intent;
import android.os.Bundle;
import android.view.Gravity;
import android.view.View;
import android.view.ViewGroup;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.TextView;
import android.widget.Toast;

import java.util.List;

/** The list of the lessons: every lesson is a program that the learner builds step by step in the editor. */
public class LessonsActivity extends Activity
{
  private LinearLayout column;
  private List<Lessons.Lesson> lessons;

  @Override protected void onCreate(Bundle b)
  {
    super.onCreate(b);
    Crash.install(this);
    Ui.init(this);
    Ui.bars(this);
    try { lessons = Lessons.load(this, Lessons.language()); }
    catch (Exception e)
    {
      Toast.makeText(this, getString(R.string.lesson_load_error) + " " + e, Toast.LENGTH_LONG).show();
      finish();
      return;
    }
    LinearLayout root = new LinearLayout(this);
    root.setOrientation(LinearLayout.VERTICAL);
    root.setBackgroundColor(Ui.c.surface);
    LinearLayout bar = new LinearLayout(this);
    bar.setGravity(Gravity.CENTER_VERTICAL);
    bar.setPadding(Ui.dp(4), 0, Ui.dp(16), 0);
    bar.addView(Ui.iconButton(this, R.drawable.ic_arrow_back, Ui.c.onSurface, new View.OnClickListener()
    {
      public void onClick(View v) { finish(); }
    }));
    TextView t = Ui.text(this, getString(R.string.lessons_title), Ui.TITLE_LARGE, Ui.c.onSurface, false);
    bar.addView(t, Ui.lp(-2, -2, 8, 0, 0, 0));
    root.addView(bar, new LinearLayout.LayoutParams(-1, Ui.dp(64)));
    ScrollView sv = new ScrollView(this);
    column = new LinearLayout(this);
    column.setOrientation(LinearLayout.VERTICAL);
    column.setPadding(Ui.dp(16), 0, Ui.dp(16), Ui.dp(24));
    sv.addView(column);
    root.addView(sv, new LinearLayout.LayoutParams(-1, 0, 1f));
    setContentView(root);
  }

  @Override protected void onResume()
  {
    super.onResume();
    if (lessons == null) return;
    column.removeAllViews();
    TextView intro = Ui.text(this, getString(R.string.lessons_intro), Ui.BODY_LARGE, Ui.c.onSurfaceVariant, false);
    intro.setLineSpacing(0, 1.15f);
    column.addView(intro, Ui.lp(-1, -2, 0, 0, 0, 16));
    int n = 0;
    for (Lessons.Lesson l : lessons) column.addView(card(l, ++n), Ui.lp(-1, -2, 0, 0, 0, 12));
  }

  private View card(final Lessons.Lesson l, int number)
  {
    LinearLayout c = new LinearLayout(this);
    c.setOrientation(LinearLayout.VERTICAL);
    c.setPadding(Ui.dp(20), Ui.dp(16), Ui.dp(20), Ui.dp(12));
    Ui.background(c, Ui.c.container, 16, Ui.c.onSurface);
    boolean done = Prefs.lessonDone(this, l.id);
    int step = Prefs.lessonStep(this, l.id);
    TextView title = Ui.text(this, number + ". " + l.title + (done ? "  \u2713" : ""), Ui.TITLE_MEDIUM, Ui.c.onSurface, true);
    c.addView(title);
    TextView about = Ui.text(this, l.about.split("\n\n")[0], Ui.BODY_MEDIUM, Ui.c.onSurfaceVariant, false);
    about.setLineSpacing(0, 1.1f);
    c.addView(about, Ui.lp(-1, -2, 0, 6, 0, 8));
    TextView prog = Ui.text(this, getString(R.string.lesson_progress, done ? l.steps.size() : step, l.steps.size()), Ui.LABEL_MEDIUM, Ui.c.primary, true);
    c.addView(prog, Ui.lp(-1, -2, 0, 0, 0, 8));
    LinearLayout row = new LinearLayout(this);
    row.setGravity(Gravity.CENTER_VERTICAL | Gravity.END);
    if (step > 0 || done)
    {
      row.addView(Ui.textButton(this, getString(R.string.lesson_restart), Ui.c.primary, new View.OnClickListener()
      {
        public void onClick(View v) { Prefs.setLessonStep(LessonsActivity.this, l.id, 0); open(l); }
      }));
    }
    row.addView(Ui.button(this, getString(step > 0 && !done ? R.string.lesson_continue : R.string.lesson_start), 0, Ui.c.primary, Ui.c.onPrimary,
      new View.OnClickListener() { public void onClick(View v) { open(l); } }), Ui.lp(-2, -2, 8, 0, 0, 0));
    c.addView(row);
    return c;
  }

  private void open(Lessons.Lesson l)
  {
    Intent i = new Intent(this, EditorActivity.class);
    i.putExtra("lesson", l.id);
    i.addFlags(Intent.FLAG_ACTIVITY_SINGLE_TOP);
    startActivity(i);
    finish();
  }
}
