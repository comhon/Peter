package io.github.comhon.peter;

import android.content.Context;
import android.content.SharedPreferences;

/** The settings of the application. */
final class Prefs
{
  private static SharedPreferences p(Context c) { return c.getSharedPreferences("peter", Context.MODE_PRIVATE); }

  /** 0 = follow the system, 1 = light, 2 = dark */
  static int theme(Context c) { return p(c).getInt("theme", 0); }
  static void setTheme(Context c, int v) { p(c).edit().putInt("theme", v).apply(); }

  /** The colours of the wallpaper (Android 12 and newer) instead of the green of the rabbit. */
  static boolean dynamic(Context c) { return p(c).getBoolean("dynamic", false); }
  static void setDynamic(Context c, boolean v) { p(c).edit().putBoolean("dynamic", v).apply(); }

  /** The 3D graphics: "es" = the graphics chip (OpenGL ES), "soft" = the processor (the software renderer of the runtime). */
  static String graphics(Context c) { return p(c).getString("gl", "es"); }
  static void setGraphics(Context c, String v) { p(c).edit().putString("gl", v).apply(); }

  /** 0 = the screen turns with the phone, 1 = landscape, 2 = portrait */
  static int orientation(Context c) { return p(c).getInt("orientation", 1); }
  static void setOrientation(Context c, int v) { p(c).edit().putInt("orientation", v).apply(); }

  /** The pad (arrows and buttons) on the screen of the player. */
  static boolean pad(Context c) { return p(c).getBoolean("pad", false); }
  static void setPad(Context c, boolean v) { p(c).edit().putBoolean("pad", v).apply(); }

  /** The controls of a 3D game start by themselves when the program draws 3D graphics (until the user turns them off for the program). */
  static boolean auto3d(Context c, String program) { return p(c).getBoolean("auto3d:" + program, true); }
  static void setAuto3d(Context c, String program, boolean v) { p(c).edit().putBoolean("auto3d:" + program, v).apply(); }

  /** A maximized window of a program: -1 = not chosen, 1 = the program keeps its size and the picture is fitted into the screen, 0 = it fills the screen. */
  static int fit(Context c, String program) { return p(c).getInt("fit:" + program, -1); }
  static void setFit(Context c, String program, int v) { p(c).edit().putInt("fit:" + program, v).apply(); }

  /** The look of the windows of a program (buttons, check boxes, lists ...): 0 = automatic (Material), 1 = classic (as in Windows), 2 = Material 3. */
  static int skin(Context c) { return p(c).getInt("skin", 0); }
  static void setSkin(Context c, int v) { p(c).edit().putInt("skin", v).apply(); }

  /** The icons of the editor: 0 = Material in one colour (the default), 1 = Material in colours, 2 = the original pixel pictures of Peter. */
  static int editorIcons(Context c) { return p(c).getInt("editor_icons", 0); }
  static void setEditorIcons(Context c, int v) { p(c).edit().putInt("editor_icons", v).apply(); }

  /** Check boxes of the Material look are drawn as switches. */
  static boolean switches(Context c) { return p(c).getBoolean("switches", true); }
  static void setSwitches(Context c, boolean v) { p(c).edit().putBoolean("switches", v).apply(); }

  /** The look chosen for one program: -1 = the one of the settings of the application. */
  static int skin(Context c, String program) { return p(c).getInt("skin:" + program, -1); }
  static void setSkin(Context c, String program, int v) { p(c).edit().putInt("skin:" + program, v).apply(); }

  static boolean haptics(Context c) { return p(c).getBoolean("haptics", true); }
  static void setHaptics(Context c, boolean v) { p(c).edit().putBoolean("haptics", v).apply(); }

  /** The scaling of a small program on the screen: 0 as large as fits (the shape stays), 1 whole pixels, 2 stretched to the whole screen. */
  static int scaleDefault(Context c) { return p(c).getInt("scale", 0); }
  static void setScaleDefault(Context c, int v) { p(c).edit().putInt("scale", v).apply(); }
  /** The same for one program (-1 = as in the settings). */
  static int scale(Context c, String program) { return p(c).getInt("scale:" + program, -1); }
  static void setScale(Context c, String program, int v) { p(c).edit().putInt("scale:" + program, v).apply(); }

  /** The record of the touches for the diagnosis of a touch that does not work (TouchLog). */
  static boolean touchLog(Context c) { return p(c).getBoolean("touchlog", false); }
  static void setTouchLog(Context c, boolean v) { p(c).edit().putBoolean("touchlog", v).apply(); }

  static boolean keepOn(Context c) { return p(c).getBoolean("keepon", true); }
  static void setKeepOn(Context c, boolean v) { p(c).edit().putBoolean("keepon", v).apply(); }

  /** The size of a pixel of the editor on the screen (the editor is made for a computer): 0 = the application chooses by the density of the screen. */
  static float editorScale(Context c, float density)
  {
    float v = p(c).getFloat("editor_scale", 0f);
    if (v >= 1f) return v;
    return Math.max(1f, Math.round(density * 0.8f * 2f) / 2f);
  }
  static boolean editorScaleSet(Context c) { return p(c).getFloat("editor_scale", 0f) >= 1f; }
  static void setEditorScale(Context c, float v) { p(c).edit().putFloat("editor_scale", v).apply(); }

  /** The step of a lesson that the learner is at (0 = the first), and whether the lesson was finished. */
  static int lessonStep(Context c, String id) { return p(c).getInt("lesson:" + id, 0); }
  static void setLessonStep(Context c, String id, int v) { p(c).edit().putInt("lesson:" + id, v).apply(); }
  static boolean lessonDone(Context c, String id) { return p(c).getBoolean("lessondone:" + id, false); }
  static void setLessonDone(Context c, String id, boolean v) { p(c).edit().putBoolean("lessondone:" + id, v).apply(); }
}
