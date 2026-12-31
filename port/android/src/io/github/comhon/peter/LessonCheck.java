package io.github.comhon.peter;

import java.io.BufferedReader;
import java.io.File;
import java.io.FileInputStream;
import java.io.IOException;
import java.io.InputStreamReader;
import java.util.ArrayList;
import java.util.List;

/**
 * The check of a step of a lesson: the state of the program that the editor writes (src/ed/ProgDump.cpp) against a condition of the lesson.
 * No dependence on Android: it is tested on a computer (android/test/LessonCheckTest.java).
 *
 * The conditions (the words are separated by spaces, a name with spaces is in quotes; FUNC is the number of the element, IDF_ in resource.h):
 *   mode                      a program is open in the editor
 *   has SCOPE FUNC [N]        the program of SCOPE contains at least N (1) elements FUNC
 *   in SCOPE OUTER INNER [N]  an element OUTER of SCOPE contains at least N (1) elements INNER (at any depth); INNER can be @NAME = a use of the object NAME
 *   uses SCOPE NAME [N]       the program of SCOPE refers at least N (1) times to the variable or function NAME
 *   obj FUNC NAME             a global element FUNC (* = any) with the name NAME exists
 *   drawn NAME                the item (icon) NAME is not the empty square any more (8 pixels or more are different)
 *   fn NAME                   a function NAME exists
 *   size SCOPE N              the program of SCOPE has at least N elements
 * SCOPE: main (the main function), fn:NAME (a function), all (everything that is edited).  A name matches without regard to the case;
 * a name that starts with ~ matches when it contains the text; alternatives are separated by | (names of the library differ in the languages).
 */
final class LessonCheck
{
  static final int IDF_FNC = 20047, IDF_GROUP = 20001;

  static final class Item
  {
    int buf, idx, depth, func, param, refB, refI, datB, datI, changed;
    String name = "";
  }

  static final class Dump
  {
    boolean mode;
    int mainIndex, editMode, editBuf, editItem;
    final List<Item> items = new ArrayList<Item>();

    /** The item of a buffer by its index, or null. */
    Item find(int buf, int idx)
    {
      if (idx < 0) return null;
      for (Item i : items) if (i.buf == buf && i.idx == idx) return i;
      return null;
    }

    /** The position of an item in the list. */
    int pos(Item it) { return items.indexOf(it); }

    /** The elements under an item (the tree is written in order, with the depth). */
    List<Item> below(Item root)
    {
      List<Item> r = new ArrayList<Item>();
      if (root == null) return r;
      for (int p = pos(root) + 1; p < items.size(); p++)
      {
        Item i = items.get(p);
        if (i.buf != root.buf || i.depth <= root.depth) break;
        r.add(i);
      }
      return r;
    }

    /** The program (the tree in the editing buffer) of a function: the function in the global buffer -> the local buffer -> the editing buffer. */
    Item codeOf(Item fn)
    {
      if (fn == null || fn.datB != 3) return null;
      Item loc = find(3, fn.datI);
      if (loc == null || loc.datB != 4) return null;
      return find(4, loc.datI);
    }

    Item mainFunction()
    {
      for (Item i : items) if (i.buf == 2 && i.func == IDF_FNC && i.depth >= 1) return i;
      return null;
    }
  }

  // ---- reading the file ----

  static Dump read(File f) throws IOException
  {
    BufferedReader r = new BufferedReader(new InputStreamReader(new FileInputStream(f), "UTF-8"));
    try { return read(r); } finally { r.close(); }
  }

  static Dump read(BufferedReader r) throws IOException
  {
    Dump d = new Dump();
    String l = r.readLine();
    if (l == null || !l.startsWith("PETERDUMP")) throw new IOException("not a dump");
    while ((l = r.readLine()) != null)
    {
      if (l.equals("end")) break;
      if (l.startsWith("mode ")) { d.mode = l.trim().endsWith("1"); continue; }
      if (l.startsWith("main ")) { d.mainIndex = num(l.substring(5)); continue; }
      if (l.startsWith("edit "))
      {
        String[] p = l.split(" ");
        if (p.length >= 4) { d.editMode = num(p[1]); d.editBuf = num(p[2]); d.editItem = num(p[3]); }
        continue;
      }
      int t = l.indexOf('\t');
      String head = t < 0 ? l : l.substring(0, t);
      String[] p = head.trim().split(" ");
      if (p.length < 10) continue;
      Item i = new Item();
      i.buf = num(p[0]); i.idx = num(p[1]); i.depth = num(p[2]); i.func = num(p[3]); i.param = num(p[4]);
      i.refB = num(p[5]); i.refI = num(p[6]); i.datB = num(p[7]); i.datI = num(p[8]); i.changed = num(p[9]);
      i.name = t < 0 ? "" : l.substring(t + 1);
      d.items.add(i);
    }
    return d;
  }

  private static int num(String s)
  {
    try { return Integer.parseInt(s.trim()); } catch (NumberFormatException e) { return -1; }
  }

  // ---- the conditions ----

  /** The words of a condition. */
  static List<String> words(String c)
  {
    List<String> w = new ArrayList<String>();
    StringBuilder b = new StringBuilder();
    boolean q = false, any = false;
    for (int i = 0; i < c.length(); i++)
    {
      char ch = c.charAt(i);
      if (ch == '"') { q = !q; any = true; }
      else if (ch == ' ' && !q) { if (any || b.length() > 0) w.add(b.toString()); b.setLength(0); any = false; }
      else b.append(ch);
    }
    if (any || b.length() > 0) w.add(b.toString());
    return w;
  }

  static boolean nameIs(String have, String want)
  {
    String h = have.trim().toLowerCase(java.util.Locale.ROOT);
    for (String alt : want.split("\\|"))
    {
      String w = alt.trim().toLowerCase(java.util.Locale.ROOT);
      if (w.startsWith("~") ? h.contains(w.substring(1)) : h.equals(w)) return true;
    }
    return false;
  }

  /** The elements of a scope (null: the scope does not exist). */
  static List<Item> scope(Dump d, String s)
  {
    if (s.equals("all"))
    {
      List<Item> r = new ArrayList<Item>();
      for (Item i : d.items) if (i.buf == 4) r.add(i);
      return r;
    }
    Item fn = null;
    if (s.equals("main")) fn = d.mainFunction();
    else if (s.startsWith("fn:"))
    {
      for (Item i : d.items) if (i.buf == 2 && i.func == IDF_FNC && i.datB == 3 && nameIs(i.name, s.substring(3))) { fn = i; break; }
    }
    Item code = d.codeOf(fn);
    return code == null ? null : d.below(code);
  }

  /** Is the condition true? why = what is missing (for the learner; the text is in English, the lessons give their own hint). */
  static boolean eval(Dump d, String cond, StringBuilder why)
  {
    List<String> w = words(cond);
    if (w.isEmpty()) return true;
    String op = w.get(0);
    if (op.equals("mode"))
    {
      if (d.mode) return true;
      why.append("no program is open");
      return false;
    }
    if (!d.mode) { why.append("no program is open"); return false; }
    try
    {
      if (op.equals("has"))
      {
        List<Item> sc = scope(d, w.get(1));
        int func = Integer.parseInt(w.get(2)), n = w.size() > 3 ? Integer.parseInt(w.get(3)) : 1, c = 0;
        if (sc == null) { why.append("the program " + w.get(1) + " is missing"); return false; }
        for (Item i : sc) if (i.func == func) c++;
        if (c >= n) return true;
        why.append("found " + c + " of " + n);
        return false;
      }
      if (op.equals("in"))
      {
        List<Item> sc = scope(d, w.get(1));
        int outer = Integer.parseInt(w.get(2)), n = w.size() > 4 ? Integer.parseInt(w.get(4)) : 1;
        // the inner element is a function number, or @NAME = a reference to the object of that name
        String in = w.get(3);
        boolean byName = in.startsWith("@");
        int inner = byName ? 0 : Integer.parseInt(in);
        if (sc == null) { why.append("the program " + w.get(1) + " is missing"); return false; }
        for (int p = 0; p < sc.size(); p++)
        {
          Item o = sc.get(p);
          if (o.func != outer) continue;
          int c = 0;
          for (int q = p + 1; q < sc.size() && sc.get(q).depth > o.depth; q++)
          {
            Item e = sc.get(q);
            if (!byName) { if (e.func == inner) c++; continue; }
            Item t = d.find(e.refB, e.refI);
            if (t != null && (e.refB == 2 || e.refB == 3) && nameIs(t.name, in.substring(1))) c++;
          }
          if (c >= n) return true;
        }
        why.append("the element is not inside");
        return false;
      }
      if (op.equals("uses"))
      {
        List<Item> sc = scope(d, w.get(1));
        String name = w.get(2);
        int n = w.size() > 3 ? Integer.parseInt(w.get(3)) : 1, c = 0;
        if (sc == null) { why.append("the program " + w.get(1) + " is missing"); return false; }
        for (Item i : sc)
        {
          Item t = d.find(i.refB, i.refI);
          if (t != null && (i.refB == 2 || i.refB == 3) && nameIs(t.name, name)) c++;
        }
        if (c >= n) return true;
        why.append(name + " is used " + c + " times of " + n);
        return false;
      }
      if (op.equals("obj"))
      {
        boolean any = w.get(1).equals("*");
        int func = any ? 0 : Integer.parseInt(w.get(1));
        for (Item i : d.items) if ((i.buf == 2 || i.buf == 3) && (any || i.func == func) && nameIs(i.name, w.get(2))) return true;
        why.append(w.get(2) + " does not exist");
        return false;
      }
      if (op.equals("drawn"))
      {
        boolean found = false;
        for (Item i : d.items)
        {
          if (i.buf != 2 || !nameIs(i.name, w.get(1))) continue;
          found = true;
          if (i.changed >= 8) return true;
        }
        why.append(found ? w.get(1) + " is still the plain square" : w.get(1) + " does not exist");
        return false;
      }
      if (op.equals("fn"))
      {
        for (Item i : d.items) if (i.buf == 2 && i.func == IDF_FNC && i.datB == 3 && nameIs(i.name, w.get(1))) return true;
        why.append("the function " + w.get(1) + " does not exist");
        return false;
      }
      if (op.equals("size"))
      {
        List<Item> sc = scope(d, w.get(1));
        int n = Integer.parseInt(w.get(2));
        if (sc == null) { why.append("the program " + w.get(1) + " is missing"); return false; }
        if (sc.size() >= n) return true;
        why.append("only " + sc.size() + " elements of " + n);
        return false;
      }
    }
    catch (RuntimeException e) { why.append("bad condition: " + cond); return false; }
    why.append("unknown condition: " + cond);
    return false;
  }

  /** All the conditions (each one of the lines); the first that fails is told in why. */
  static boolean evalAll(Dump d, List<String> conds, StringBuilder why)
  {
    for (String c : conds) if (!eval(d, c, why)) return false;
    return true;
  }
}
