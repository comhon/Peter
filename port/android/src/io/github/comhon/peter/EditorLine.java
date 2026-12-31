package io.github.comhon.peter;

/** A line that the editor writes to its standard output: a tag, a space and the rest ("T Peter", "DUMP /path/editor.dump", "SHARE /path/GAME.apk"). */
final class EditorLine
{
  private EditorLine() { }

  static String tag(String line)
  {
    int sp = line.indexOf(' ');
    return sp < 0 ? line : line.substring(0, sp);
  }

  static String arg(String line)
  {
    int sp = line.indexOf(' ');
    return sp < 0 ? "" : line.substring(sp + 1);
  }
}
