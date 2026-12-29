#!/usr/bin/env python3
"""One-shot import of the original Peter 2.50 runtime ("Loader") sources into port/src/rt.

The originals are Windows-1250 text with CRLF line ends and some upper case extensions.  The port copies are UTF-8 with LF
line ends and .cpp/.h extensions; #include lines are rewritten to the new names (the originals mix the cases).
After the import the files are edited by hand (the port is not generated), so do not run this again over edited files.
"""
import os, re, sys

SRC = sys.argv[1]        # .../Peter250src/Loader
DST = sys.argv[2]        # .../port/src/rt
os.makedirs(DST, exist_ok=True)

names = {}
for f in os.listdir(SRC):
    p = os.path.join(SRC, f)
    if not os.path.isfile(p):
        continue
    base, ext = os.path.splitext(f)
    if ext.lower() not in ('.cpp', '.h', '.c'):
        continue
    names[f.lower()] = base + ext.lower()

inc = re.compile(r'^(\s*#\s*include\s*")([^"]+)(")', re.M)

def fix_include(m):
    path = m.group(2).replace('\\', '/')
    leaf = path.split('/')[-1]
    new = names.get(leaf.lower())
    if new is None:
        return m.group(0)           # DirectX headers etc. are handled by hand
    return m.group(1) + new + m.group(3)

for low, new in sorted(names.items()):
    orig = [f for f in os.listdir(SRC) if f.lower() == low][0]
    data = open(os.path.join(SRC, orig), 'rb').read().decode('cp1250', 'replace')
    data = data.replace('\r\n', '\n').replace('\r', '\n')
    data = inc.sub(fix_include, data)
    open(os.path.join(DST, new), 'w', encoding='utf-8', newline='\n').write(data)
    print(new)
