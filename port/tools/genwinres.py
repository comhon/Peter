#!/usr/bin/env python3
# Turns the resource script of the editor (src/ed/Resource.rc) into C++ data for the shim (src/winshim/WinResData.inc):
# the dialogs (controls with their classes, styles and positions), the accelerators, and the table of the files that the script
# names (icons, bitmaps, cursors and the data of the type LOADER), which the shim embeds with .incbin.
# The constants in the script (styles, identifiers) are written as they are; the C++ compiler takes their values from the headers.
#   usage: genwinres.py Resource.rc out.inc
import re, os, sys
src, out = sys.argv[1:3]
resdir = os.path.join(os.path.dirname(os.path.abspath(src)), 'Res')
rcdir = os.path.dirname(os.path.abspath(src))
text = open(src, 'rb').read().decode('latin-1')
text = re.sub(r'/\*.*?\*/', '', text, flags=re.S)
lines = [re.sub(r'//.*$', '', l).rstrip('\r') for l in text.split('\n')]
lines = [l for l in lines if not l.lstrip().startswith('#')]

def cstr(s):
	return '"' + ''.join(c if 32 <= ord(c) < 127 and c not in '"\\' else '\\%03o' % ord(c) for c in s) + '"'

def split_args(s):
	args, cur, depth, q = [], '', 0, False
	i = 0
	while i < len(s):
		c = s[i]
		if q:
			cur += c
			if c == '"':
				if i + 1 < len(s) and s[i + 1] == '"': cur += '"'; i += 1
				else: q = False
		elif c == '"': q = True; cur += c
		elif c == '(': depth += 1; cur += c
		elif c == ')': depth -= 1; cur += c
		elif c == ',' and depth == 0: args.append(cur.strip()); cur = ''
		else: cur += c
		i += 1
	if cur.strip(): args.append(cur.strip())
	return args

def unquote(a):
	if len(a) >= 2 and a[0] == '"' and a[-1] == '"':
		s = a[1:-1].replace('""', '"')
		s = s.replace('\\r', '\r').replace('\\n', '\n').replace('\\t', '\t').replace('\\\\', '\\').replace('\\0', '')
		return s
	return None

files = []		# (type, id expr, path)
def findfile(rel):
	rel = rel.replace('\\\\', '/').replace('\\', '/')
	base = os.path.basename(rel)
	for d in (resdir, rcdir):
		if os.path.isdir(d):
			for f in os.listdir(d):
				if f.lower() == base.lower(): return os.path.join(d, f)
	return None

dialogs, accels = [], []
i = 0
n = len(lines)
KEYWORDS = {'LTEXT': ('STATIC', 'SS_LEFT | WS_GROUP'), 'RTEXT': ('STATIC', 'SS_RIGHT | WS_GROUP'), 'CTEXT': ('STATIC', 'SS_CENTER | WS_GROUP'),
	'EDITTEXT': ('EDIT', 'ES_LEFT | WS_BORDER | WS_TABSTOP'), 'PUSHBUTTON': ('BUTTON', 'BS_PUSHBUTTON | WS_TABSTOP'),
	'DEFPUSHBUTTON': ('BUTTON', 'BS_DEFPUSHBUTTON | WS_TABSTOP'), 'CHECKBOX': ('BUTTON', 'BS_CHECKBOX | WS_TABSTOP'),
	'AUTOCHECKBOX': ('BUTTON', 'BS_AUTOCHECKBOX | WS_TABSTOP'), 'RADIOBUTTON': ('BUTTON', 'BS_RADIOBUTTON | WS_TABSTOP'),
	'AUTORADIOBUTTON': ('BUTTON', 'BS_AUTORADIOBUTTON | WS_TABSTOP'), 'GROUPBOX': ('BUTTON', 'BS_GROUPBOX'),
	'LISTBOX': ('LISTBOX', 'LBS_NOTIFY | WS_BORDER'), 'COMBOBOX': ('COMBOBOX', 'CBS_SIMPLE | WS_TABSTOP'),
	'SCROLLBAR': ('SCROLLBAR', 'SBS_HORZ'), 'ICON': ('STATIC', 'SS_ICON')}
def style_expr(base, s):
	# the style of the .rc: names joined with |, "NOT name" takes the name away
	pos, neg = [], []
	for part in re.split(r'\|', base + ' | ' + s if base else s):
		part = part.strip()
		while part.startswith('(') and part.endswith(')') and part.count('(') == 1: part = part[1:-1].strip()
		part = part.strip('() ')
		if not part: continue
		for q in re.split(r'\|', part):
			q = q.strip()
			m = re.match(r'NOT\s+(\w+)$', q)
			if m: neg.append(m.group(1))
			elif q: pos.append(q)
	e = ' | '.join(pos) if pos else '0'
	if neg: e = '((%s) & ~(%s))' % (e, ' | '.join(neg))
	return e
NOTEXT = ('EDITTEXT', 'LISTBOX', 'COMBOBOX', 'SCROLLBAR')
while i < n:
	l = lines[i].strip()
	m = re.match(r'(\w+)\s+(ICON|BITMAP|CURSOR|LOADER)\s+(?:DISCARDABLE\s+)?"([^"]*)"', l)
	if m:
		p = findfile(m.group(3))
		if p is None and m.group(2) != 'LOADER': print('missing file', m.group(3))
		files.append((m.group(2), m.group(1), os.path.relpath(p, rcdir).replace('\\', '/') if p else None))	# the loaders (runtimes) are found next to the editor
		i += 1; continue
	m = re.match(r'(\w+)\s+(DIALOGEX?|DIALOG)\s+(?:DISCARDABLE\s+)?(.*)$', l)
	if m:
		dlg = {'id': m.group(1), 'geom': split_args(m.group(3))[:4], 'style': 'WS_POPUP', 'ex': '0', 'caption': '', 'font': '', 'size': 8, 'ctl': []}
		i += 1
		while i < n and lines[i].strip() != 'BEGIN':
			h = lines[i].strip()
			mh = re.match(r'(STYLE|EXSTYLE|CAPTION|FONT|MENU|CLASS|LANGUAGE|CHARACTERISTICS|VERSION)\s*(.*)$', h)
			if mh:
				k, v = mh.group(1), mh.group(2)
				# a statement can go over lines when it ends with | or ,
				while v.endswith('|') or v.endswith(','):
					i += 1; v += ' ' + lines[i].strip()
				if k == 'STYLE': dlg['style'] = v
				elif k == 'EXSTYLE': dlg['ex'] = v
				elif k == 'CAPTION': dlg['caption'] = unquote(v) or ''
				elif k == 'FONT':
					a = split_args(v); dlg['size'] = a[0]; dlg['font'] = unquote(a[1]) if len(a) > 1 else ''
			i += 1
		i += 1		# BEGIN
		# controls: a statement starts with a keyword and goes on over the lines that do not start with one
		stm = []
		while i < n and lines[i].strip() != 'END':
			t = lines[i].strip()
			if t:
				if re.match(r'(CONTROL|' + '|'.join(KEYWORDS) + r')\b', t): stm.append(t)
				elif stm: stm[-1] += ' ' + t
			i += 1
		for s in stm:
			kw = s.split()[0]
			rest = s[len(kw):].strip()
			a = split_args(rest)
			if kw == 'CONTROL':
				text_a, cid, cls, style = a[0], a[1], a[2], a[3]
				x, y, w, h = a[4:8]; ex = a[8] if len(a) > 8 else '0'
				cls = unquote(cls) or cls
			else:
				cls, defstyle = KEYWORDS[kw]
				if kw in NOTEXT: text_a = '""'
				else: text_a = a.pop(0)
				cid = a[0]; x, y, w, h = a[1:5]
				style = defstyle + (' | ' + a[5] if len(a) > 5 else '')
				ex = a[6] if len(a) > 6 else '0'
			txt = unquote(text_a)
			dlg['ctl'].append((cls, txt, (text_a if txt is None else '-1'), cid, style, ex, x, y, w, h))
		dialogs.append(dlg)
		i += 1; continue
	m = re.match(r'(\w+)\s+ACCELERATORS\b', l)
	if m:
		i += 1
		while i < n and lines[i].strip() != 'BEGIN': i += 1
		i += 1
		while i < n and lines[i].strip() != 'END':
			t = lines[i].strip()
			if t:
				a = split_args(t)
				if len(a) >= 3:
					k = unquote(a[0])
					key = ("'%s'" % k) if k and len(k) == 1 else (a[0] if k is None else '0')
					flags = ' | '.join({'VIRTKEY': 'FVIRTKEY', 'NOINVERT': 'FNOINVERT', 'SHIFT': 'FSHIFT', 'CONTROL': 'FCONTROL', 'ALT': 'FALT'}[f] for f in a[2:] if f in
						('VIRTKEY', 'NOINVERT', 'SHIFT', 'CONTROL', 'ALT')) or '0'
					accels.append((m.group(1), key, a[1], flags))
			i += 1
		i += 1; continue
	i += 1

with open(out, 'w', newline='\n') as f:
	f.write('// Resources of the editor.  Made by tools/genwinres.py from src/ed/Resource.rc.  Do not edit.\n')
	f.write('// The constants are the ones of resource.h and of the Windows headers (the shim), the files are embedded with .incbin.\n\n')
	# the loaders (programs of Windows built from the sources of the loader) are not in the sources: the stub of tools/genloader.py is used
	files = [(typ, rid, ('@loader' if (path is None and typ == 'LOADER') else path)) for (typ, rid, path) in files]
	f.write('#ifndef PET_STUB_DIR\n#define PET_STUB_DIR "src/winshim/loader"\n#endif\n')
	for k, (typ, rid, path) in enumerate(files):
		if path is None: continue
		if path == '@loader':
			f.write('asm(".section .rodata\\n.balign 4\\n.global petres_%d\\npetres_%d:\\n.incbin \\"" PET_STUB_DIR "/PeterLoaderStub.exe\\"\\npetres_%d_end:\\n");\n' % (k, k, k))
			f.write('extern "C" const unsigned char petres_%d[], petres_%d_end[];\n' % (k, k))
			continue
		f.write('asm(".section .rodata\\n.balign 4\\n.global petres_%d\\npetres_%d:\\n.incbin \\"" PET_ED_DIR "/%s\\"\\npetres_%d_end:\\n");\n' % (k, k, path, k))
		f.write('extern "C" const unsigned char petres_%d[], petres_%d_end[];\n' % (k, k))
	f.write('\nstatic const PetResFile PetResFiles[] =\n{\n')
	for k, (typ, rid, path) in enumerate(files):
		if path is None: f.write('\t{ "%s", %s, NULL, NULL },\n' % (typ, rid))
		else: f.write('\t{ "%s", %s, petres_%d, petres_%d_end },\n' % (typ, rid, k, k))
	f.write('\t{ NULL, 0, NULL, NULL }\n};\n\n')
	for d, dlg in enumerate(dialogs):
		f.write('static const PetDlgControl PetDlgCtl%d[] =\n{\n' % d)
		for (cls, txt, tid, cid, style, ex, x, y, w, h) in dlg['ctl']:
			f.write('\t{ %s, %s, %s, %s, %s, %s, %s, %s, %s, %s },\n' % (cstr(cls), cstr(txt) if txt is not None else 'NULL', tid, cid, style_expr('WS_CHILD | WS_VISIBLE', style), ex, x, y, w, h))
		f.write('\t{ NULL, NULL, -1, 0, 0, 0, 0, 0, 0, 0 }\n};\n')
	f.write('\nstatic const PetDlgTemplate PetDialogs[] =\n{\n')
	for d, dlg in enumerate(dialogs):
		g = dlg['geom']
		f.write('\t{ %s, %s, %s, %s, %s, %s, %s, %s, %s, %s, PetDlgCtl%d },\n' % (dlg['id'], style_expr('', dlg['style']), dlg['ex'], g[0], g[1], g[2], g[3], cstr(dlg['caption']), cstr(dlg['font']), dlg['size'], d))
	f.write('\t{ 0, 0, 0, 0, 0, 0, 0, NULL, NULL, 0, NULL }\n};\n\nstatic const PetAccel PetAccels[] =\n{\n')
	for (aid, key, cmd, flags) in accels:
		f.write('\t{ %s, %s, %s, %s },\n' % (aid, key, cmd, flags))
	f.write('\t{ 0, 0, 0, 0 }\n};\n')
print(len(files), 'files,', len(dialogs), 'dialogs,', len(accels), 'accelerators')
