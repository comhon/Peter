#!/usr/bin/env python3
# Writes src/winshim/WinDecl.h: the declarations of the Windows API (structures, handle types, function types, prototypes)
# that the sources of the editor use.  The declarations are read from the Windows headers of MinGW-w64 and written with the
# names without the A/W suffix.  The sizes of the base types are the ones of 32 bit Windows (src/winshim/WinTypes.h).
#   usage: genwinapi.py out.h skip-header source-directory...        (skip-header: names it defines are not written again)
import re, os, sys, subprocess
out, skiph = sys.argv[1], sys.argv[2]
dirs = sys.argv[3:]
T = 'i686-w64-mingw32'
gcc = sorted(d for d in os.listdir('/usr/lib/gcc/' + T) if d.endswith('posix'))[0]
inc = '/usr/lib/gcc/%s/%s/include/c++' % (T, gcc)
hdr = '\n'.join('#include <%s>' % h for h in
	'windows.h commctrl.h richedit.h mmreg.h tchar.h mmsystem.h commdlg.h shellapi.h shlobj.h'.split())
pre = subprocess.run(['clang++', '--target=' + T, '--sysroot=/usr/' + T, '-isystem', '/usr/%s/include' % T, '-isystem', inc,
	'-isystem', inc + '/' + T, '-E', '-P', '-x', 'c++', '-'], input=hdr.encode(), capture_output=True).stdout.decode('latin-1')
pre = re.sub(r'__attribute__\s*\(\(([^()]|\([^()]*\))*\)\)', ' ', pre)
pre = re.sub(r'__declspec\s*\([^()]*\)', ' ', pre)
pre = re.sub(r'\b(__stdcall|__cdecl|__fastcall|__extension__|__inline__|__inline|__restrict|__forceinline)\b', ' ', pre)
pre = re.sub(r'#\s*pragma[^\n]*', ' ', pre)
pre = re.sub(r'extern\s+"C(\+\+)?"\s*\{', '@OPEN@', pre)
# --- split into statements ---
stm = []
depth = 0; cur = []; opens = []
i = 0; n = len(pre)
stack = []      # for @OPEN@ blocks
while i < n:
	c = pre[i]
	if pre.startswith('@OPEN@', i):
		stack.append(depth); i += 6; continue
	if c == '{':
		depth += 1
		if depth == 1:
			head = ''.join(cur).rstrip()
			isfn = head.endswith(')') or head.endswith('const') or head.endswith('noexcept')
			if isfn and not re.match(r'\s*(typedef|struct|union|enum)\b', head): fnbody = True
			else: fnbody = False
		cur.append(c)
	elif c == '}':
		if depth == 0:
			if stack: stack.pop()
			i += 1; continue
		depth -= 1
		cur.append(c)
		if depth == 0 and fnbody:
			cur = []; fnbody = False
	elif c == ';' and depth == 0:
		stm.append(''.join(cur).strip()); cur = []
	else:
		cur.append(c)
	i += 1
stm = [re.sub(r'\s+', ' ', s).lstrip('} ') for s in stm if s]
stm = [s for s in stm if s]
# --- which names does each statement declare ---
def declared(s):
	names = []
	if s.startswith('typedef'):
		body = s
		# strip the braces content
		flat = body
		while True:
			f2 = re.sub(r'\{[^{}]+\}', '{}', flat)
			if f2 == flat: break
			flat = f2
		if re.match(r'typedef\s+(struct|union|enum)\s*\{\}', flat) or re.match(r'typedef\s+(struct|union|enum)\s+\w+\s*\{\}', flat):
			mt = re.match(r'typedef\s+(struct|union|enum)\s+(\w+)\s*\{\}', flat)
			if mt: names.append(mt.group(2))
			rest = flat[flat.index('{}') + 2:]
			names += re.findall(r'(?<![\w])(\w+)(?=\s*(?:,|$|\[))', rest)
			return names
		# function pointer typedef: typedef R (*NAME)(...)
		mf = re.search(r'\(\s*\**\s*(\w+)\s*\)\s*\(', flat)
		if mf: return [mf.group(1)]
		# ordinary typedefs: names after the first type, separated by comma
		decl = re.sub(r'\[[^\]]*\]', '', flat[len('typedef'):])
		for part in decl.split(','):
			mm = re.findall(r'(\w+)\s*$', part.strip())
			if mm: names.append(mm[0])
		return names
	m = re.match(r'(struct|union|enum)\s+(\w+)\s*\{', s)
	if m: return [m.group(2)]
	# function prototype: the name is the identifier before the first bracket
	if s.startswith(('struct', 'union', 'enum', 'static', 'using', 'namespace', 'template', 'class')) or '(' not in s: return []
	head = s[:s.index('(')].rstrip()
	mf = re.search(r'(\w+)$', head)
	if mf and ' ' in head.strip() and '=' not in head: return [mf.group(1)]
	return []
decl = {}
for k, s in enumerate(stm):
	for nm in declared(s):
		decl.setdefault(nm, k)
# --- what is needed ---
used = set()
for d in dirs:
	for f in os.listdir(d):
		if f.lower().endswith(('.cpp', '.h', '.c', '.inc', '.rc')) and not (os.path.basename(os.path.abspath(d)) == 'winshim' and f in ('WinConsts.h', 'WinDecl.h', 'WinTypes.h', 'WinMacros.h', 'WinStubs.cpp')):
			t = open(os.path.join(d, f), 'rb').read().decode('latin-1')
			t = re.sub(r'//[^\n]*', '', t); t = re.sub(r'/\*.*?\*/', '', t, flags=re.S)
			used.update(re.findall(r'[A-Za-z_]\w*', t))
dd = subprocess.run(['clang++', '--target=' + T, '--sysroot=/usr/' + T, '-isystem', '/usr/%s/include' % T, '-isystem', inc,
	'-isystem', inc + '/' + T, '-E', '-dD', '-x', 'c++', '-'], input=hdr.encode(), capture_output=True).stdout.decode('latin-1')
for m in re.finditer(r'^#define\s+(\w+)\s+(\w+)\s*$', dd, re.M):
	if m.group(1) in used: used.add(m.group(2))
skipnames = set(re.findall(r'[A-Za-z_]\w*', open(skiph, encoding='utf-8', errors='replace').read()))
skipnames |= set(re.findall(r'[A-Za-z_]\w*', open(os.path.join(os.path.dirname(os.path.abspath(out)), 'WinTypes.h'), encoding='utf-8', errors='replace').read())) if os.path.exists(os.path.join(os.path.dirname(os.path.abspath(out)), 'WinTypes.h')) else set()
# the names of the C library are not declared again
skipnames |= {'_InterlockedIncrement', '_InterlockedDecrement', 'DebugBreak'}	# written by hand in WinExtra.h
crt = subprocess.run(['clang++', '-E', '-P', '-x', 'c++', '-'], input='#include <string.h>\n#include <stdlib.h>\n#include <stdio.h>\n#include <math.h>\n#include <stdint.h>\n#include <new>\n#include <ctype.h>\n#include <strings.h>\n#include <wchar.h>\n#include <wctype.h>\n'.encode(), capture_output=True).stdout.decode('latin-1')
skipnames |= set(re.findall(r'[A-Za-z_]\w*', crt))
skipnames |= {'POINTS', 'GetWindow', '_stricmp', '_strnicmp'}	# written by hand in WinExtra.h, or the system ones are used
extra = {}
renames = {}      # name with the A suffix -> name without it
need = {}       # statement index -> rename map
def want(nm, why):
	real = nm
	if nm not in decl:
		if nm + 'A' in decl: real = nm + 'A'
		else: return
	if real != nm: renames[real] = nm
	k = decl[real]
	if k in need: return
	dn = declared(stm[k])
	hit = [x for x in dn if x in skipnames]
	if hit:
		# a type that is already defined elsewhere; only its other names (pointer types) are written
		m = re.search(r'\}\s*([^;{}]*)$', stm[k])
		if m and nm not in hit:
			for part in m.group(1).split(','):
				part = part.strip()
				if part.startswith('*') and part.lstrip('* ') == nm and nm not in extra:
					extra[nm] = 'typedef %s *%s' % (hit[0], nm)
		return
	need[k] = (nm, real)
	for t in set(re.findall(r'[A-Za-z_]\w*', stm[k])):
		if t != real and t in decl: want(t, nm)
for u in sorted(used): want(u, '')
lines = ['// Declarations of the Windows API used by the editor.  Made by tools/genwinapi.py from the Windows headers of MinGW-w64.  Do not edit.',
	'#ifndef WINDECL_H', '#define WINDECL_H', '']
for k in sorted(need):
	nm, real = need[k]
	s = stm[k]
	for r, n2 in renames.items():
		s = re.sub(r'\b' + r + r'\b', n2, s)
	s = re.sub(r'\b(WINAPI|CALLBACK|APIENTRY|WINBASEAPI|WINUSERAPI|WINGDIAPI|WINMMAPI|WINCOMMCTRLAPI|WINADVAPI|WINSHELLAPI|COMDLGAPI|NTAPI)\b', '', s)
	s = re.sub(r'\bextern\b', '', s)
	s = re.sub(r'\bWINBOOL\b', 'BOOL', s)
	if s.startswith('typedef') and 'EDITSTREAMCALLBACK' in s: s = s.replace('(DWORD_PTR', '(DWORD', 1)	# the editor passes no pointer in the cookie
	if s.startswith('typedef') or re.match(r'(struct|union|enum)\b', s): lines.append(s.strip() + ';')
	else: lines.append(re.sub(r'\s+', ' ', s).strip() + ';')
lines[3:3] = [''] + sorted(set(v + ';' for v in extra.values()))
lines += ['', '#endif', '']
open(out, 'w', newline='\n').write('\n'.join(lines))
print(len(need), 'declarations')
