package io.github.comhon.peter;

/** Test of EditorLine on a computer: java -cp out io.github.comhon.peter.EditorLineTest */
public class EditorLineTest
{
  static int bad;

  static void is(String got, String want)
  {
    boolean ok = got.equals(want);
    System.out.println((ok ? "ok   " : "FAIL ") + "'" + got + "'" + (ok ? "" : " (wanted '" + want + "')"));
    if (!ok) bad++;
  }

  public static void main(String[] a)
  {
    is(EditorLine.tag("DUMP /data/user/0/io.github.comhon.peter/cache/editor.dump"), "DUMP");
    is(EditorLine.arg("DUMP /data/user/0/io.github.comhon.peter/cache/editor.dump"), "/data/user/0/io.github.comhon.peter/cache/editor.dump");
    is(EditorLine.arg("SHARE /x/Export/FORTUNE.apk"), "/x/Export/FORTUNE.apk");
    is(EditorLine.arg("RUN /x/Program/Tour.exe"), "/x/Program/Tour.exe");
    is(EditorLine.arg("T Peter - Tour"), "Peter - Tour");
    is(EditorLine.arg("K 1"), "1");
    is(EditorLine.arg("B SGVsbG8="), "SGVsbG8=");
    is(EditorLine.arg("SHARE /x/a b/c.apk"), "/x/a b/c.apk");
    is(EditorLine.arg("K"), "");
    is(EditorLine.tag("F 1 2 3"), "F");
    System.exit(bad == 0 ? 0 : 1);
  }
}
