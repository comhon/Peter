#!/usr/bin/env python3
"""A stand-in for the Android app around the editor: runs the editor with the remote screen (PETER_ED_REMOTE, see
src/winshim/WinUiRemote.cpp), gives it input and takes the pictures of its screen.  It is the test of the protocol and of the editor
as the app uses it.

  edremote.py EDITOR WORKDIR SCRIPT        SCRIPT = lines: wait S | click X Y | rclick X Y | dblclick X Y | drag X Y X2 Y2 | rdrag X Y X2 Y2 | dump NAME | copy SRC DSTINWORK | key VK [mods] |
                                           text STR | cmd ID | size W H | wheel X Y N | shot NAME | expect-msg PREFIX | quit
"""
import shutil, os, subprocess, sys, threading, time, struct, queue

class Remote:
    def __init__(self, editor, work, size=(1024, 700), extra_env=None):
        os.makedirs(work, exist_ok=True)
        self.work = work
        self.frame = os.path.join(work, 'frame.bin')
        env = dict(os.environ, PETER_ED_REMOTE=self.frame, PETER_ED_FRAME=self.frame, PETER_ED_DUMP=os.path.join(work, 'state.dump'))
        env.update(extra_env or {})
        self.p = subprocess.Popen(['bash', '-c', 'ulimit -v 4000000; exec "$0"', editor], cwd=work, env=env, stdin=subprocess.PIPE,
                                  stdout=subprocess.PIPE, stderr=subprocess.DEVNULL)
        self.msgs = queue.Queue()
        self.log = []
        self.seq = 0
        threading.Thread(target=self._read, daemon=True).start()
        self.send('r %d %d' % size)

    def _read(self):
        for line in self.p.stdout:
            t = line.decode('utf-8', 'replace').rstrip('\n')
            self.log.append(t)
            if t.startswith('F '): self.seq = int(t.split()[1])
            self.msgs.put(t)

    def send(self, line):
        try:
            self.p.stdin.write((line + '\n').encode()); self.p.stdin.flush()
        except BrokenPipeError:
            pass

    def click(self, x, y, b=1):
        self.send('m %d %d' % (x, y)); self.send('d %d %d %d' % (x, y, b)); time.sleep(0.05); self.send('u %d %d %d' % (x, y, b))

    def key(self, vk, mods=0):
        self.send('k %d %d 1' % (vk, mods)); self.send('k %d %d 0' % (vk, mods))

    def text(self, s):
        for ch in s: self.send('c %d' % ord(ch))

    def shot(self, name):
        """the picture of the screen as PNG"""
        from PIL import Image
        time.sleep(0.3)
        with open(self.frame, 'rb') as f: d = f.read()
        assert d[:4] == b'PETF', 'no frame'
        ver, w, h, stride, seq = struct.unpack_from('<5I', d, 4)
        im = Image.frombytes('RGBA', (w, h), d[64:64 + w * h * 4]).convert('RGB')
        path = os.path.join(self.work, name + '.png')
        im.save(path)
        return path

    def wait_frame(self, timeout=10):
        s = self.seq; t = time.time()
        while time.time() - t < timeout and self.seq == s: time.sleep(0.05)
        return self.seq != s

    def expect(self, prefix, timeout=10):
        t = time.time()
        while time.time() - t < timeout:
            for m in self.log:
                if m.startswith(prefix): return m
            time.sleep(0.05)
        return None

    def quit(self):
        self.send('q')
        try: self.p.wait(timeout=5)
        except subprocess.TimeoutExpired: self.p.kill()
        return self.p.returncode

if __name__ == '__main__':
    editor, work, script = sys.argv[1:4]
    r = Remote(editor, work)
    ok = True
    for line in open(script):
        a = line.split('#')[0].split()
        if not a: continue
        c, args = a[0], a[1:]
        if c == 'wait': time.sleep(float(args[0]))
        elif c == 'click': r.click(int(args[0]), int(args[1]))
        elif c == 'rclick': r.click(int(args[0]), int(args[1]), 2)
        elif c == 'dblclick': r.click(int(args[0]), int(args[1])); r.click(int(args[0]), int(args[1]))
        elif c == 'drag':
            x, y, x2, y2 = map(int, args)
            r.send('m %d %d' % (x, y)); r.send('d %d %d 1' % (x, y))
            for i in range(1, 11): r.send('m %d %d' % (x + (x2 - x) * i // 10, y + (y2 - y) * i // 10)); time.sleep(0.03)
            r.send('u %d %d 1' % (x2, y2))
        elif c == 'rdrag':
            x, y, x2, y2 = map(int, args)
            r.send('m %d %d' % (x, y)); r.send('d %d %d 2' % (x, y))
            for i in range(1, 11): r.send('m %d %d' % (x + (x2 - x) * i // 10, y + (y2 - y) * i // 10)); time.sleep(0.03)
            r.send('u %d %d 2' % (x2, y2))
        elif c == 'dump':
            # the state of the program (ProgDump.cpp) into WORK/NAME.dump: python3 -I ... then java LessonCheckTest NAME.dump "condition" ...
            r.log[:] = [m for m in r.log if not m.startswith('DUMP ')]
            r.send('x 22200'); m = r.expect('DUMP ', 10); ok = ok and m is not None
            if m: shutil.copy(m[5:], os.path.join(work, args[0] + '.dump')); print('dump', args[0])
        elif c == 'copy': os.makedirs(os.path.dirname(os.path.join(work, args[1])), exist_ok=True); shutil.copy(args[0], os.path.join(work, args[1]))
        elif c == 'key': r.key(int(args[0]), int(args[1]) if len(args) > 1 else 0)
        elif c == 'text': r.text(' '.join(args))
        elif c == 'cmd': r.send('x %s' % args[0])
        elif c == 'size': r.send('r %s %s' % (args[0], args[1])); time.sleep(2)
        elif c == 'wheel': r.send('w %s %s %s' % tuple(args))
        elif c == 'shot': print('shot', r.shot(args[0]))
        elif c == 'expect-msg':
            m = r.expect(args[0]); print('msg', m); ok = ok and m is not None
        elif c == 'quit': break
    print('rc', r.quit())
    print('messages:', [m for m in r.log if not m.startswith('F ')][:20])
    sys.exit(0 if ok else 1)
