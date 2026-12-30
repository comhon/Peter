#!/usr/bin/env python3
# Writes src/winshim/WinStubs.cpp: a weak stand-in for every function declared in WinDecl.h.  A function that is written for
# real (in another file of the shim) replaces its stand-in at link time; the ones that are not written yet report their name once
# and return zero, so that the editor can be linked and run while the shim grows.
#   usage: genwinstubs.py WinDecl.h out.cpp
import re, sys
decl, out = sys.argv[1:3]
funcs = []
for l in open(decl, encoding='utf-8'):
	l = l.strip()
	if not l or l.startswith(('//', '#', 'typedef', 'struct', 'union', 'enum', '}')): continue
	m = re.match(r'(.*?)\b(\w+)\s*\((.*)\)\s*;$', l)
	if not m: continue
	ret, name, params = m.group(1).strip(), m.group(2), m.group(3).strip()
	# split the parameters at the commas outside the brackets
	ps, d, cur = [], 0, ''
	for c in params:
		if c == '(': d += 1
		if c == ')': d -= 1
		if c == ',' and d == 0: ps.append(cur.strip()); cur = ''
		else: cur += c
	if cur.strip(): ps.append(cur.strip())
	if ps == ['void']: ps = []
	if name.startswith('_Interlocked') or name == 'DebugBreak': continue	# written by hand in WinExtra.h
	funcs.append((ret, name, ps))
with open(out, 'w', newline='\n') as f:
	f.write('// Stand-ins of the Windows functions that the shim does not implement yet.  Made by tools/genwinstubs.py.  Do not edit.\n')
	f.write('#include "WinShim.h"\n\nvoid PetShimMissing(const char* name);\n\n')
	for ret, name, ps in funcs:
		args = []
		for k, p in enumerate(ps):
			if '(' in p: args.append(re.sub(r'\(\s*\*\s*(\w*)\s*\)', '(*p%d)' % k, p, count=1))   # function pointer parameter
			elif p == '...': args.append(p)
			else: args.append(re.sub(r'(\w+)\s*$', 'p%d' % k, p) if re.search(r'[\w\*&]\s+\**\w+$', p) and not re.fullmatch(r'(const\s+)?\w+\s*\**', p) else p + ' p%d' % k)
		body = 'PetShimMissing("%s");' % name
		if ret != 'void': body += ' return %s();' % ret if not ret.endswith('*') else ' return 0;'
		f.write('__attribute__((weak)) %s %s(%s) { %s }\n' % (ret, name, ', '.join(args), body))
print(len(funcs), 'stand-ins')
