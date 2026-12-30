#!/usr/bin/env python3
# Writes src/winshim/WinConsts.h: the numeric constants of the Windows API that the sources of the editor use
# (WM_PAINT, WS_CHILD, VK_RETURN ...).  The values are facts of the Windows API; they are read from the Windows headers
# of MinGW-w64 (apt install mingw-w64 clang), only the ones that the sources use are written, plus the ones those depend on.
#   usage: genwinconsts.py out.h  source-directory...
import re, os, sys, subprocess
out = sys.argv[1]
dirs = sys.argv[2:]
T = 'i686-w64-mingw32'
gcc = sorted(d for d in os.listdir('/usr/lib/gcc/' + T) if d.endswith('posix'))[0]
inc = '/usr/lib/gcc/%s/%s/include/c++' % (T, gcc)
hdr = '\n'.join('#include <%s>' % h for h in
	'windows.h commctrl.h richedit.h mmreg.h tchar.h mmsystem.h commdlg.h shellapi.h shlobj.h'.split())
pre = subprocess.run(['clang++', '--target=' + T, '--sysroot=/usr/' + T, '-isystem', '/usr/%s/include' % T, '-isystem', inc,
	'-isystem', inc + '/' + T, '-E', '-dD', '-x', 'c++', '-'], input=hdr.encode(), capture_output=True).stdout.decode('latin-1')
# what the compiler defines by itself (_M_IX86, _WIN32 ...) is not a constant of the Windows API
predef = set(re.findall(r'^#define\s+(\w+)', subprocess.run(['clang++', '--target=' + T, '-E', '-dM', '-x', 'c++', '-'], input=b'', capture_output=True).stdout.decode('latin-1'), re.M))
mac = {}
for l in pre.split('\n'):
	m = re.match(r'#define\s+([A-Za-z_]\w*)(\([^)]*\))?\s*(.*)', l)
	if m: mac[m.group(1)] = (m.group(2), m.group(3).strip())
# the names that the Linux headers define too (O_RDONLY, PATH_MAX, S_ISDIR ...) are not taken from the Windows headers when only the sources of
# the shim use them: the shim uses the system ones
linux = set(re.findall(r'^#define\s+(\w+)', subprocess.run(['clang++', '-E', '-dM', '-x', 'c++', '-'], input='\n'.join('#include <%s>' % h for h in
	'unistd.h fcntl.h sys/stat.h sys/mman.h dirent.h limits.h errno.h string.h strings.h stdio.h stdlib.h time.h math.h ctype.h pthread.h sys/time.h signal.h sys/wait.h sys/types.h wchar.h wctype.h stdint.h'.split()).encode(), capture_output=True).stdout.decode('latin-1'), re.M))
used = set()
for d in dirs:
	isshim = os.path.basename(os.path.abspath(d)) == 'winshim'
	for f in os.listdir(d):
		if f.lower().endswith(('.cpp', '.h', '.c', '.inc', '.rc')) and not (isshim and f in ('WinConsts.h', 'WinDecl.h', 'WinTypes.h', 'WinMacros.h', 'WinStubs.cpp')):
			t = open(os.path.join(d, f), 'rb').read().decode('latin-1')
			t = re.sub(r'//[^\n]*', '', t); t = re.sub(r'/\*.*?\*/', '', t, flags=re.S)
			ids = set(re.findall(r'[A-Za-z_]\w*', t))
			if isshim: ids -= linux
			used.update(ids)
def clean(b):
	b = re.sub(r'__MSABI_LONG\(([^()]*)\)', r'\1', b)
	m = re.fullmatch(r'__MINGW_NAME_AW\((\w+)\)', b)
	return b, m
body = {}
def want(k):
	if k in body or k not in mac or mac[k][0] or k in predef or re.match(r'(_M_\w+|_MT|_X86_|_WIN32|_WIN64|WIN32|WIN64|_MSC_\w+|_DLL|_INC_\w+|_INTEGRAL_MAX_BITS|_WIN32_\w+|_MINGW\w*|WINVER|NTDDI_\w+)$', k): return
	b, aw = clean(mac[k][1])
	if aw:				# the name has an A and a W variant: the A one (the editor is not Unicode)
		a = aw.group(1) + 'A'
		if a in mac and not mac[a][0]:
			b = clean(mac[a][1])[0]
		else: return	# a function or a type: the shim declares it
	if '__' in b or '"' in b or "'" in b or 'WINAPI' in b: return
	body[k] = b
	for t in re.findall(r'[A-Za-z_]\w*', b): want(t)
for k in sorted(used): want(k)
for k in list(body):
	if re.fullmatch(r'[A-Z][a-z]\w*', k): del body[k]	# the names of functions and types that have an A and W variant (CreateFile ...)
skip = {'strcasecmp', 'strncasecmp', 'BOOL', 'CompareString', 'CreateFileMapping', 'InterlockedDecrement', 'InterlockedIncrement', '__int64', 'interface', 'CALLBACK', 'WINAPI', 'TRUE', 'FALSE', 'NULL', 'RGB', 'LOWORD', 'HIWORD', 'MAKELONG', 'MAKELPARAM', 'MAKEINTRESOURCE', 'LOBYTE', 'HIBYTE',
	'GetRValue', 'GetGValue', 'GetBValue', 'MAX_PATH', '_MAX_PATH', 'CONST', 'VOID', 'IN', 'OUT', 'OPTIONAL', 'FAR', 'NEAR', 'PASCAL'}
with open(out, 'w', newline='\n') as f:
	f.write('// Constants of the Windows API used by the editor.  Made by tools/genwinconsts.py from the Windows headers of MinGW-w64.  Do not edit.\n')
	f.write('#ifndef WINCONSTS_H\n#define WINCONSTS_H\n\n')
	n = 0
	for k in sorted(body):
		if k in skip: continue
		f.write('#ifndef %s\n#define %s %s\n#endif\n' % (k, k, body[k])); n += 1
	f.write('\n#endif\n')
print(n, 'constants')
