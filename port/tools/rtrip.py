#!/usr/bin/env python3
"""Round trip of the programs of Peter through the editor (load, save) and the check that the saved program still plays the same.

  rtrip.py --programs DIR --editor petedit --player peterrt [--work DIR] [--no-play] [NAME ...]

For every .exe of a program in DIR (subfolders too; NAME = a part of the name selects) it
  1. copies the program into WORK/<name>/Program, runs the editor headless with a script that opens it and saves it (Ctrl+O, Ctrl+S),
  2. compares the data of the program (the section .petprg) of the original and of the saved file byte for byte (the two bytes of the
     version stamp and the 4 bytes of the licence number of the author in the IMPORT block, which the editor does not write, are ignored),
  3. plays the original twice and the saved program once on the headless runtime with a fixed clock (PETER_TIME) and compares the
     pictures: SAME, NONDET (the program itself is not repeatable: the two runs of the original differ) or DIFFERENT.
The programs are test data of the user (the demo programs of the Peter distribution); nothing of them is committed, WORK is private output.
"""
import argparse, glob, hashlib, os, shutil, struct, subprocess, sys


def sections(path):
    b = open(path, 'rb').read()
    e = struct.unpack_from('<I', b, 0x3c)[0]
    n = struct.unpack_from('<H', b, e + 6)[0]
    so = struct.unpack_from('<H', b, e + 20)[0]
    out = {}
    for i in range(n):
        o = e + 24 + so + 40 * i
        name = b[o:o + 8].rstrip(b'\0').decode('latin-1')
        vs, va, rs, rp = struct.unpack_from('<IIII', b, o + 8)
        out[name] = b[rp:rp + rs]
    return out


def run(args, env, cwd, timeout):
    try:
        p = subprocess.run(args, env=env, cwd=cwd, timeout=timeout, capture_output=True)
        return p.returncode
    except subprocess.TimeoutExpired:
        return 'timeout'


def play(player, exe, d, frames=12):
    shutil.rmtree(d, ignore_errors=True)
    os.makedirs(d)
    shutil.copy(exe, d + '/prog.exe')
    env = dict(os.environ, PETER_FRAMES=str(frames), PETER_DUMP=d + '/f', PETER_DUMP_EVERY='6', PETER_TIME='1700000000')
    rc = run([player, d + '/prog.exe'], env, d, 40)
    h = hashlib.md5()
    pics = sorted(glob.glob(d + '/*.ppm'))
    for f in pics:
        h.update(open(f, 'rb').read())
    return rc, len(pics), h.hexdigest()


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--programs', required=True)
    ap.add_argument('--editor', required=True)
    ap.add_argument('--player', default='')
    ap.add_argument('--work', default='/tmp/rtrip')
    ap.add_argument('--no-play', action='store_true')
    ap.add_argument('names', nargs='*')
    a = ap.parse_args()
    src = os.path.abspath(a.programs)
    files = sorted(set(glob.glob(src + '/**/*.EXE', recursive=True) + glob.glob(src + '/**/*.exe', recursive=True)))
    bad = 0
    for f in files:
        name = os.path.relpath(f, src).replace('/', '_')
        if a.names and not any(s in name for s in a.names):
            continue
        d = os.path.join(a.work, name)
        shutil.rmtree(d, ignore_errors=True)
        os.makedirs(d + '/Program')
        os.makedirs(d + '/out')
        shutil.copy(f, d + '/Program/' + os.path.basename(f))
        open(d + '/s.txt', 'w').write('wait 1500\nclick 75 115\nwait 300\nkey o c\nwait 4000\nkey s c\nwait 2500\nquit\nwait 800\nquit\n')
        env = dict(os.environ, PETER_ED_HEADLESS='1', PETER_ED_SCRIPT=d + '/s.txt', PETER_ED_OUT=d + '/out', PETER_ED_SIZE='1024x700')
        rc = run(['bash', '-c', 'ulimit -v 4000000; exec timeout 120 "$0"', os.path.abspath(a.editor)], env, d, 150)
        saved = d + '/Program/' + os.path.basename(f)
        st = 'ed-rc=%s' % rc
        try:
            x = sections(f).get('.petprg')
            y = sections(saved).get('.petprg')
        except Exception as e:
            x = y = None
            st += ' sect-err:' + str(e)[:40]
        if x is None:
            st += ' no-.petprg-in-original'
        elif y is None:
            st += ' NOT-SAVED'
            bad += 1
        elif len(x) != len(y):
            st += ' LEN %d->%d' % (len(x), len(y))
            bad += 1
        else:
            diffs = [i for i in range(len(x)) if x[i] != y[i] and i not in (4, 5, 36, 37, 38, 39)]
            st += ' data-identical' if not diffs else ' DIFF at %d bytes first %s' % (len(diffs), diffs[:5])
            bad += 1 if diffs else 0
        if a.player and not a.no_play and y is not None:
            p1 = play(a.player, f, d + '/fa')
            p2 = play(a.player, f, d + '/fa2')
            p3 = play(a.player, saved, d + '/fb')
            st += ' play:' + ('SAME' if p1[2] == p3[2] else ('NONDET' if p1[2] != p2[2] else 'DIFFERENT'))
        print(name, st, flush=True)
    return 1 if bad else 0


if __name__ == '__main__':
    sys.exit(main())
