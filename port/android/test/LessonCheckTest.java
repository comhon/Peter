package io.github.comhon.peter;

import java.io.File;
import java.util.ArrayList;
import java.util.List;

/** Test of LessonCheck on a computer: java -cp out io.github.comhon.peter.LessonCheckTest DUMP-FILE "condition" ... (prints the result of every condition). */
public class LessonCheckTest
{
  public static void main(String[] a) throws Exception
  {
    LessonCheck.Dump d = LessonCheck.read(new File(a[0]));
    System.out.println("items " + d.items.size() + ", mode " + d.mode + ", main " + (d.mainFunction() == null ? "none" : d.mainFunction().name));
    int bad = 0;
    for (int i = 1; i < a.length; i++)
    {
      boolean expect = !a[i].startsWith("!");
      String c = expect ? a[i] : a[i].substring(1);
      StringBuilder why = new StringBuilder();
      boolean r = LessonCheck.eval(d, c, why);
      System.out.println((r == expect ? "ok   " : "FAIL ") + c + " -> " + r + (why.length() > 0 ? " (" + why + ")" : ""));
      if (r != expect) bad++;
    }
    System.exit(bad == 0 ? 0 : 1);
  }
}
