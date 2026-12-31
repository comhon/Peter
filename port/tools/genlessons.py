#!/usr/bin/env python3
"""Makes lessons.json (the lessons of the app) from the lesson files (android/lessons/*.les).

  genlessons.py OUT.json [LESSON-DIR]

A lesson file (UTF-8):

    lesson first-steps                 the id of the lesson (the order of the lessons is the order of the files, then of the lessons)
    title.en: First steps
    title.cs: První kroky
    about.en: what the lesson builds and teaches (a few sentences)
    about.cs: ...
    step                                a step: what the learner does
    en: The text of the step. A line that starts "en:" again is a new paragraph.
    cs: ...
    hint.en: a help when the check says "not yet" (optional)
    hint.cs: ...
    check: has main IDF_KROK 4          a condition on the program (LessonCheck.java); every line must be true; IDF_ names -> numbers
    event: run                          the step is done when the program is started (run) or made as an app (make)
    (a step with neither check nor event is read, then "Next")

In a text {IDF_KROK} or {IDN_START} is the name of the element or of the button in the language of the text, as the editor shows it
(the names are taken from src/ed/TextEng.inc and TextCz.inc, so the lessons cannot drift away from the editor); `**word**` is bold.
"""
import json, os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ED = os.path.join(HERE, '..', 'src', 'ed')
LANGS = ('en', 'cs')
QUOTES = {'en': ('\u201c', '\u201d'), 'cs': ('\u201e', '\u201c')}
OPS = {'mode': 0, 'has': 3, 'in': 4, 'uses': 3, 'obj': 2, 'drawn': 1, 'fn': 1, 'size': 2}      # the number of the words after the name (the last ones are optional)


def idf_numbers():
    nums = {}
    for l in open(os.path.join(ED, 'resource.h'), encoding='cp1250', errors='replace'):
        m = re.match(r'#define\s+(ID[FN]_\w+)\s+(\d+)', l)
        if m: nums[m.group(1)] = int(m.group(2))
    return nums


def labels(inc):
    out = {}
    for l in open(os.path.join(ED, inc), encoding='cp1250', errors='replace'):
        m = re.match(r'\s*(ID[FN]_\w+),\s*"((?:[^"\\]|\\.)*)"', l)
        if m:
            t = m.group(2).replace("\\'", "'").replace('\\"', '"')
            out[m.group(1)] = t.split('\\n')[-1]
    return out


def split_words(c):
    w, b, q, any_ = [], '', False, False
    for ch in c:
        if ch == '"': q = not q; any_ = True
        elif ch == ' ' and not q:
            if any_ or b: w.append(b)
            b, any_ = '', False
        else: b += ch
    if any_ or b: w.append(b)
    return w


def main():
    out = sys.argv[1]
    d = sys.argv[2] if len(sys.argv) > 2 else os.path.join(HERE, '..', 'android', 'lessons')
    nums = idf_numbers()
    lab = {'en': labels('TextEng.inc'), 'cs': labels('TextCz.inc')}
    errors = []
    lessons = []
    cur = step = None
    last = None

    def err(f, n, m): errors.append('%s:%d: %s' % (f, n, m))

    for fn in sorted(os.listdir(d)):
        if not fn.endswith('.les'): continue
        for n, line in enumerate(open(os.path.join(d, fn), encoding='utf-8'), 1):
            line = line.rstrip('\n')
            if not line.strip() or line.lstrip().startswith('#'): continue
            if line.startswith('lesson '):
                cur = {'id': line[7:].strip(), 'title': {}, 'about': {}, 'steps': []}
                lessons.append(cur); step = None; continue
            if cur is None: err(fn, n, 'text before "lesson"'); continue
            if line.strip() == 'step':
                step = {'text': {}, 'hint': {}, 'check': [], 'event': ''}
                cur['steps'].append(step); continue
            m = re.match(r'(title|about|hint)\.(\w+):\s*(.*)$', line) or re.match(r'()(en|cs):\s*(.*)$', line)
            if m:
                kind, lang, txt = m.groups()
                if lang not in LANGS: err(fn, n, 'language ' + lang); continue
                if kind == 'title': cur['title'][lang] = txt
                elif kind == 'about': cur['about'][lang] = (cur['about'].get(lang, '') + '\n\n' if lang in cur['about'] else '') + txt
                elif step is None: err(fn, n, 'text outside a step')
                else:
                    tgt = step['hint'] if kind == 'hint' else step['text']
                    tgt[lang] = (tgt[lang] + '\n\n' if lang in tgt else '') + txt
                continue
            m = re.match(r'check:\s*(.*)$', line)
            if m and step is not None:
                w = split_words(m.group(1))
                if not w or w[0] not in OPS: err(fn, n, 'unknown condition ' + m.group(1)); continue
                for i, x in enumerate(w):
                    if x.startswith('IDF_'):
                        if x not in nums: err(fn, n, 'unknown element ' + x)
                        else: w[i] = str(nums[x])
                step['check'].append(' '.join('"%s"' % x if (' ' in x or x == '') else x for x in w)); continue
            m = re.match(r'event:\s*(run|make)\s*$', line)
            if m and step is not None: step['event'] = m.group(1); continue
            err(fn, n, 'cannot read: ' + line)

    def expand(text, lang, where):
        def r(m):
            k = m.group(1)
            if k not in lab[lang]:
                errors.append('%s: no name for {%s} in %s' % (where, k, lang)); return m.group(0)
            return QUOTES[lang][0] + lab[lang][k] + QUOTES[lang][1]
        return re.sub(r'\{(ID[FN]_\w+)\}', r, text)

    for l in lessons:
        for lang in LANGS:
            if lang not in l['title']: errors.append('%s: no title.%s' % (l['id'], lang))
            if lang not in l['about']: errors.append('%s: no about.%s' % (l['id'], lang))
            else: l['about'][lang] = expand(l['about'][lang], lang, l['id'] + ' about')
        if not l['steps']: errors.append('%s: no steps' % l['id'])
        for i, s in enumerate(l['steps'], 1):
            for lang in LANGS:
                w = '%s step %d' % (l['id'], i)
                if lang not in s['text']: errors.append('%s: no text in %s' % (w, lang)); continue
                s['text'][lang] = expand(s['text'][lang], lang, w)
                if lang in s['hint']: s['hint'][lang] = expand(s['hint'][lang], lang, w)
            s['hint'] = {k: v for k, v in s['hint'].items()}
    if errors:
        print('\n'.join(errors), file=sys.stderr); sys.exit(1)
    os.makedirs(os.path.dirname(os.path.abspath(out)), exist_ok=True)
    with open(out, 'w', encoding='utf-8') as f:
        json.dump({'version': 1, 'lessons': lessons}, f, ensure_ascii=False, indent=1)
    print('%d lessons, %d steps' % (len(lessons), sum(len(l['steps']) for l in lessons)))


if __name__ == '__main__': main()
