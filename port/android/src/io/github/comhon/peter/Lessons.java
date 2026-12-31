package io.github.comhon.peter;

import android.content.Context;
import android.content.res.AssetManager;

import org.json.JSONArray;
import org.json.JSONObject;

import java.io.ByteArrayOutputStream;
import java.io.InputStream;
import java.util.ArrayList;
import java.util.List;
import java.util.Locale;

/**
 * The lessons of the editor (assets/lessons/lessons.json, made by tools/genlessons.py from android/lessons/*.les): the texts in the language of
 * the device (Czech or English), the conditions that check the work of the learner (LessonCheck) and the progress of the learner.
 */
final class Lessons
{
  static final class Step
  {
    String text = "", hint = "", event = "";
    final List<String> checks = new ArrayList<String>();
  }

  static final class Lesson
  {
    String id = "", title = "", about = "";
    final List<Step> steps = new ArrayList<Step>();
  }

  /** The language of the lessons: Czech on a Czech device, English otherwise. */
  static String language() { return "cs".equals(Locale.getDefault().getLanguage()) ? "cs" : "en"; }

  static List<Lesson> load(Context ctx, String lang) throws Exception
  {
    AssetManager am = ctx.getAssets();
    InputStream in = am.open("lessons/lessons.json");
    ByteArrayOutputStream b = new ByteArrayOutputStream();
    byte[] buf = new byte[16384];
    int n;
    while ((n = in.read(buf)) > 0) b.write(buf, 0, n);
    in.close();
    return parse(b.toString("UTF-8"), lang);
  }

  /** The lessons of a JSON text (also used by the test on a computer). */
  static List<Lesson> parse(String json, String lang) throws Exception
  {
    JSONArray arr = new JSONObject(json).getJSONArray("lessons");
    List<Lesson> r = new ArrayList<Lesson>();
    for (int i = 0; i < arr.length(); i++)
    {
      JSONObject o = arr.getJSONObject(i);
      Lesson l = new Lesson();
      l.id = o.getString("id");
      l.title = pick(o.getJSONObject("title"), lang);
      l.about = pick(o.getJSONObject("about"), lang);
      JSONArray st = o.getJSONArray("steps");
      for (int k = 0; k < st.length(); k++)
      {
        JSONObject so = st.getJSONObject(k);
        Step s = new Step();
        s.text = pick(so.getJSONObject("text"), lang);
        JSONObject h = so.optJSONObject("hint");
        s.hint = h == null ? "" : pick(h, lang);
        s.event = so.optString("event", "");
        JSONArray c = so.optJSONArray("check");
        if (c != null) for (int j = 0; j < c.length(); j++) s.checks.add(c.getString(j));
        l.steps.add(s);
      }
      r.add(l);
    }
    return r;
  }

  private static String pick(JSONObject o, String lang)
  {
    String s = o.optString(lang, "");
    return s.length() > 0 ? s : o.optString("en", "");
  }

  static Lesson find(List<Lesson> list, String id)
  {
    for (Lesson l : list) if (l.id.equals(id)) return l;
    return null;
  }
}
