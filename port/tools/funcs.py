#!/usr/bin/env python3
"""Helpers for the port of the Exec*.cpp files.

  funcs.py list FILE            error lines of g++ (read from stdin) -> the functions that contain them
  funcs.py stub FILE NAME...    replace the body of the named top-level functions with an empty one that returns 0/false/empty

A "top-level function" is a definition that starts in column 0 and whose body starts with '{' in column 0.
"""
import re, sys

def find_functions(lines):
    funcs = []   # (start, bodystart, end, name, header)
    i = 0
    n = len(lines)
    while i < n:
        if lines[i].startswith('{'):
            # header = the previous non-empty, non-comment lines
            j = i - 1
            while j >= 0 and (lines[j].strip() == '' or lines[j].startswith('//')):
                j -= 1
            hdr = lines[j]
            # find end by brace matching
            depth = 0
            k = i
            instr = False
            while k < n:
                l = lines[k]
                c = 0
                while c < len(l):
                    ch = l[c]
                    if l.startswith('//', c):
                        break
                    if ch == '"':
                        c += 1
                        while c < len(l) and l[c] != '"':
                            if l[c] == '\\': c += 1
                            c += 1
                    elif ch == "'":
                        c += 1
                        while c < len(l) and l[c] != "'":
                            if l[c] == '\\': c += 1
                            c += 1
                    elif ch == '{': depth += 1
                    elif ch == '}': depth -= 1
                    c += 1
                if depth == 0:
                    break
                k += 1
            m = re.search(r'([A-Za-z_0-9:~]+)\s*\(', hdr)
            name = m.group(1) if m else '?'
            funcs.append((j, i, k, name, hdr))
            i = k + 1
        else:
            i += 1
    return funcs

def stub_body(hdr):
    h = hdr.strip()
    if 'CString& text' in h or 'CString &text' in h:
        return '{ text.Empty(); }'
    if 'CString&' in h and '_fastcall' in h:
        mm = re.search(r'CString&\s*(\w+)', h)
        return '{ %s.Empty(); }' % mm.group(1)
    if h.startswith('double') or h.startswith('int') or h.startswith('long') or h.startswith('LONG') or h.startswith('DWORD') or h.startswith('BYTE') or h.startswith('float'):
        return '{ return 0; }'
    if h.startswith('bool') or h.startswith('BOOL'):
        return '{ return false; }'
    return '{ }'

def main():
    cmd, path = sys.argv[1], sys.argv[2]
    lines = open(path, encoding='utf-8').read().split('\n')
    funcs = find_functions(lines)
    if cmd == 'list':
        seen = {}
        for e in sys.stdin:
            m = re.match(r'%s:(\d+):' % re.escape(path.split('/')[-1]), e)
            if not m: continue
            ln = int(m.group(1)) - 1
            for (s, b, en, name, hdr) in funcs:
                if b <= ln <= en:
                    seen[name] = seen.get(name, 0) + 1
                    break
            else:
                seen['<outside:%d>' % (ln + 1)] = 1
        for k, v in seen.items():
            print(v, k)
    elif cmd == 'stub':
        names = set(sys.argv[3:])
        out = []
        pos = 0
        done = set()
        for (s, b, en, name, hdr) in funcs:
            if name in names:
                out += lines[pos:b]
                out.append(stub_body(hdr))
                pos = en + 1
                done.add(name)
        out += lines[pos:]
        open(path, 'w', encoding='utf-8').write('\n'.join(out))
        for nme in names - done:
            print('not found:', nme)
        print('stubbed', len(done))

main()
