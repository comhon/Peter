#!/usr/bin/env python3
# Makes a copy of the resource script of the editor that a Linux windres can read: the backslashes in the paths of the
# icons, cursors and bitmaps become slashes, and the case of the names is made the same as the case of the files.
# The original Resource.rc is not touched (Visual C++ and the Windows resource compiler read it as it is).
#   usage: winrc.py Resource.rc ResDirectory out.rc [loader.exe]
# The editor embeds the runtime (the 'loader') as a resource, to make a game into an exe; the optional last argument is the runtime
# that goes in place of the three loaders of the original project (Loader, Loader0 and ReleaseM).
import re, os, sys
src, resdir, out = sys.argv[1:4]
loader = sys.argv[4] if len(sys.argv) > 4 else None
files = {f.lower(): f for f in os.listdir(resdir)}
def fix(m):
    name = m.group(2).replace('\\\\', '/')
    base = os.path.basename(name)
    real = files.get(base.lower(), base)
    return '"' + os.path.abspath(os.path.join(resdir, real)).replace('\\', '/') + '"'
data = open(src, 'rb').read().decode('latin-1')
data = re.sub(r'"((?:[.]{2}\\\\)*[Rr][Ee][Ss]\\\\)([^"\\]+)"', fix, data)
srcdir = os.path.dirname(os.path.abspath(src))
srcfiles = {f.lower(): f for f in os.listdir(srcdir)}
data = re.sub(r'(LOADER\s+DISCARDABLE\s+)"([^"\\/]+)"', lambda m: m.group(1) + '"' + os.path.join(srcdir, srcfiles.get(m.group(2).lower(), m.group(2))).replace('\\', '/') + '"', data)
if loader:
    data = re.sub(r'"Loader0?\\\\Release(?:M)?\\\\Peter.exe"', lambda m: '"' + loader.replace('\\', '/') + '"', data)
    data = re.sub(r'"Loader\\\\ReleaseM\\\\Peter.exe"', lambda m: '"' + loader.replace('\\', '/') + '"', data)
open(out, 'wb').write(data.encode('latin-1'))
