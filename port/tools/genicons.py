#!/usr/bin/env python3
"""Makes src/winshim/WinIconData.inc: the vector icons of the Material look of the editor's tool bars.

  python3 -I tools/genicons.py                (writes ../src/winshim/WinIconData.inc, reads material-paths.json next to this file)

An icon is a list of layers; a layer is one colour and a few contours (polygons in a box of 24 x 24 units; the fill rule is non-zero, so a hole
is a contour that runs the other way).  The icons are numbered as the pictures of the strip of the editor's tool bar (ToolBar.bmp, 16 x 16 each).

* the general icons (save, copy, undo ...) are glyphs of Material Icons (Apache License 2.0, fonts/LICENSE-MaterialIcons.txt), taken from
  material-paths.json;
* the icons of Peter that exist only in his editor (the start flag, the F of the references, the name and the picture, the binoculars ...)
  are drawn here again as vectors after the pictures of the original (ToolBar.bmp), with the same motifs and colours, so that they stay
  recognisable.  Their colours are names that the program turns into the colours of the skin.
"""
import json, math, os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__))

# the names of the colours (the numbers are used by WinIcons.cpp)
COL = dict(INK=0, INK2=1, PRIMARY=2, RED=3, BLUE=4, YELLOW=5, GREEN=6, CYAN=7, PURPLE=8, DKRED=9, WHITE=10, GRAY=11, ORANGE=12, SKY=13, WOOD=14, BADGE=15, ERASE=16)


# ---------------------------------------------------------------------------------------------------------------- geometry
def area(p):
    s = 0.0
    for i in range(len(p)):
        x0, y0 = p[i]; x1, y1 = p[(i + 1) % len(p)]
        s += x0 * y1 - x1 * y0
    return s / 2

def pos(p):
    return p if area(p) >= 0 else p[::-1]

def hole(cs):
    return [pos(c)[::-1] for c in cs]

def arcpts(cx, cy, r, a0, a1, n=None):
    if n is None: n = max(4, int(abs(a1 - a0) / 15) + 1)
    return [(cx + r * math.cos(math.radians(a0 + (a1 - a0) * i / n)), cy + r * math.sin(math.radians(a0 + (a1 - a0) * i / n))) for i in range(n + 1)]

def circle(cx, cy, r):
    return [pos(arcpts(cx, cy, r, 0, 360, 28)[:-1])]

def ellipse(cx, cy, rx, ry):
    return [pos([(cx + rx * math.cos(math.radians(a)), cy + ry * math.sin(math.radians(a))) for a in range(0, 360, 12)])]

def rrect(x, y, w, h, r=0.0):
    if r <= 0: return [pos([(x, y), (x + w, y), (x + w, y + h), (x, y + h)])]
    r = min(r, w / 2, h / 2)
    p = []
    for (cx, cy, a) in ((x + w - r, y + r, -90), (x + w - r, y + h - r, 0), (x + r, y + h - r, 90), (x + r, y + r, 180)):
        p += arcpts(cx, cy, r, a, a + 90, 5)
    return [pos(p)]

def poly(*pts):
    return [pos(list(pts))]

def frame(x, y, w, h, t, r=0.0):
    return rrect(x, y, w, h, r) + hole(rrect(x + t, y + t, w - 2 * t, h - 2 * t, max(r - t, 0)))

def ring(cx, cy, r, t):
    return circle(cx, cy, r) + hole(circle(cx, cy, r - t))

def stroke(pts, w, closed=False, caps=True):
    out = []
    n = len(pts)
    segs = list(zip(pts[:-1], pts[1:])) + ([(pts[-1], pts[0])] if closed else [])
    for (p, q) in segs:
        dx, dy = q[0] - p[0], q[1] - p[1]
        l = math.hypot(dx, dy)
        if l == 0: continue
        nx, ny = -dy / l * w / 2, dx / l * w / 2
        out.append(pos([(p[0] + nx, p[1] + ny), (q[0] + nx, q[1] + ny), (q[0] - nx, q[1] - ny), (p[0] - nx, p[1] - ny)]))
    if caps:
        for k, p in enumerate(pts):
            if (k == 0 or k == n - 1) or closed or True:
                out += circle(p[0], p[1], w / 2)
    return out

def arcstroke(cx, cy, r, a0, a1, w):
    return stroke(arcpts(cx, cy, r, a0, a1), w)

def dashframe(x, y, w, h, t, dash, gap):
    out = []
    for (p, q) in (((x, y + t / 2), (x + w, y + t / 2)), ((x + w - t / 2, y), (x + w - t / 2, y + h)),
                   ((x + w, y + h - t / 2), (x, y + h - t / 2)), ((x + t / 2, y + h), (x + t / 2, y))):
        l = math.hypot(q[0] - p[0], q[1] - p[1]); ux, uy = (q[0] - p[0]) / l, (q[1] - p[1]) / l
        d = 0.0
        while d < l - 0.01:
            e = min(d + dash, l)
            out += stroke([(p[0] + ux * d, p[1] + uy * d), (p[0] + ux * e, p[1] + uy * e)], t, caps=False)
            d = e + gap
    return out

def xform(cs, sx=1.0, sy=None, tx=0.0, ty=0.0):
    if sy is None: sy = sx
    return [[(x * sx + tx, y * sy + ty) for (x, y) in c] for c in cs]

def star4(cx, cy, r, k=0.28):
    p = []
    for i in range(8):
        a = math.radians(-90 + i * 45); rr = r if i % 2 == 0 else r * k
        p.append((cx + rr * math.cos(a), cy + rr * math.sin(a)))
    return [pos(p)]

def arrowhead(tip, ang, size, wid=None):
    """a triangle with the tip at 'tip' that points to the angle (degrees, 0 = right, 90 = down)"""
    if wid is None: wid = size * 0.9
    a = math.radians(ang); ca, sa = math.cos(a), math.sin(a)
    bx, by = tip[0] - ca * size, tip[1] - sa * size
    return [pos([tip, (bx - sa * wid / 2, by + ca * wid / 2), (bx + sa * wid / 2, by - ca * wid / 2)])]


# ---------------------------------------------------------------------------------------------------------------- SVG paths (Material)
def svgpath(d):
    toks = re.findall(r'[MmLlHhVvCcSsQqTtAaZz]|[-+]?(?:\d*\.\d+|\d+\.?)(?:[eE][-+]?\d+)?', d)
    i = 0; cx = cy = sx = sy = 0.0; contours = []; cur = []; cmd = None; last_c = None; last_q = None
    def num():
        nonlocal i
        v = float(toks[i]); i += 1; return v
    def flag():
        nonlocal i
        t = toks[i]
        # flags may be glued to the next number ("0 01.5"): the tokenizer gives "01.5"; split
        if len(t) > 1 and t[0] in '01' and not t.startswith(('0.', '1.')):
            toks[i] = t[1:]; return int(t[0])
        i += 1; return int(float(t))
    def cubic(p0, p1, p2, p3, n=10):
        return [((1 - t) ** 3 * p0[0] + 3 * (1 - t) ** 2 * t * p1[0] + 3 * (1 - t) * t * t * p2[0] + t ** 3 * p3[0],
                 (1 - t) ** 3 * p0[1] + 3 * (1 - t) ** 2 * t * p1[1] + 3 * (1 - t) * t * t * p2[1] + t ** 3 * p3[1]) for t in [k / n for k in range(1, n + 1)]]
    def arc(x0, y0, rx, ry, phi, fa, fs, x1, y1):
        if rx == 0 or ry == 0: return [(x1, y1)]
        rx, ry = abs(rx), abs(ry); ph = math.radians(phi); c, s = math.cos(ph), math.sin(ph)
        dx, dy = (x0 - x1) / 2, (y0 - y1) / 2
        xp, yp = c * dx + s * dy, -s * dx + c * dy
        lam = xp * xp / (rx * rx) + yp * yp / (ry * ry)
        if lam > 1: rx *= math.sqrt(lam); ry *= math.sqrt(lam)
        num_ = rx * rx * ry * ry - rx * rx * yp * yp - ry * ry * xp * xp
        den = rx * rx * yp * yp + ry * ry * xp * xp
        co = math.sqrt(max(0, num_ / den)) * (-1 if fa == fs else 1)
        cxp, cyp = co * rx * yp / ry, -co * ry * xp / rx
        ccx, ccy = c * cxp - s * cyp + (x0 + x1) / 2, s * cxp + c * cyp + (y0 + y1) / 2
        def ang(ux, uy, vx, vy):
            a = math.atan2(ux * vy - uy * vx, ux * vx + uy * vy); return a
        th1 = ang(1, 0, (xp - cxp) / rx, (yp - cyp) / ry)
        dth = ang((xp - cxp) / rx, (yp - cyp) / ry, (-xp - cxp) / rx, (-yp - cyp) / ry)
        if not fs and dth > 0: dth -= 2 * math.pi
        if fs and dth < 0: dth += 2 * math.pi
        n = max(3, int(abs(dth) / math.radians(12)) + 1)
        out = []
        for k in range(1, n + 1):
            t = th1 + dth * k / n
            px, py = rx * math.cos(t), ry * math.sin(t)
            out.append((c * px - s * py + ccx, s * px + c * py + ccy))
        return out
    while i < len(toks):
        if re.match(r'[A-Za-z]', toks[i]): cmd = toks[i]; i += 1
        rel = cmd.islower(); C = cmd.upper()
        if C == 'Z':
            if cur: contours.append(cur); cur = []
            cx, cy = sx, sy; last_c = last_q = None; continue
        if C == 'M':
            x, y = num(), num()
            if rel: x += cx; y += cy
            if cur: contours.append(cur)
            cur = [(x, y)]; cx, cy = x, y; sx, sy = x, y; cmd = 'l' if rel else 'L'; last_c = last_q = None; continue
        if C == 'L':
            x, y = num(), num()
            if rel: x += cx; y += cy
            cur.append((x, y)); cx, cy = x, y; last_c = last_q = None
        elif C == 'H':
            x = num(); x = x + cx if rel else x
            cur.append((x, cy)); cx = x; last_c = last_q = None
        elif C == 'V':
            y = num(); y = y + cy if rel else y
            cur.append((cx, y)); cy = y; last_c = last_q = None
        elif C == 'C':
            v = [num() for _ in range(6)]
            if rel: v = [v[0] + cx, v[1] + cy, v[2] + cx, v[3] + cy, v[4] + cx, v[5] + cy]
            cur += cubic((cx, cy), (v[0], v[1]), (v[2], v[3]), (v[4], v[5])); last_c = (v[2], v[3]); last_q = None; cx, cy = v[4], v[5]
        elif C == 'S':
            v = [num() for _ in range(4)]
            if rel: v = [v[0] + cx, v[1] + cy, v[2] + cx, v[3] + cy]
            p1 = (2 * cx - last_c[0], 2 * cy - last_c[1]) if last_c else (cx, cy)
            cur += cubic((cx, cy), p1, (v[0], v[1]), (v[2], v[3])); last_c = (v[0], v[1]); last_q = None; cx, cy = v[2], v[3]
        elif C == 'Q':
            v = [num() for _ in range(4)]
            if rel: v = [v[0] + cx, v[1] + cy, v[2] + cx, v[3] + cy]
            q = (v[0], v[1]); p0 = (cx, cy); p3 = (v[2], v[3])
            cur += cubic(p0, (p0[0] + 2 / 3 * (q[0] - p0[0]), p0[1] + 2 / 3 * (q[1] - p0[1])), (p3[0] + 2 / 3 * (q[0] - p3[0]), p3[1] + 2 / 3 * (q[1] - p3[1])), p3, 8)
            last_q = q; last_c = None; cx, cy = p3
        elif C == 'T':
            v = [num(), num()]
            if rel: v = [v[0] + cx, v[1] + cy]
            q = (2 * cx - last_q[0], 2 * cy - last_q[1]) if last_q else (cx, cy); p0 = (cx, cy); p3 = tuple(v)
            cur += cubic(p0, (p0[0] + 2 / 3 * (q[0] - p0[0]), p0[1] + 2 / 3 * (q[1] - p0[1])), (p3[0] + 2 / 3 * (q[0] - p3[0]), p3[1] + 2 / 3 * (q[1] - p3[1])), p3, 8)
            last_q = q; last_c = None; cx, cy = p3
        elif C == 'A':
            rx, ry, phi = num(), num(), num(); fa = flag(); fs = flag(); x, y = num(), num()
            if rel: x += cx; y += cy
            cur += arc(cx, cy, rx, ry, phi, fa, fs, x, y); cx, cy = x, y; last_c = last_q = None
    if cur: contours.append(cur)
    return contours

def material(name, color='INK'):
    data = json.load(open(os.path.join(HERE, 'material-paths.json')))
    cs = []
    for kind, a in data[name]:
        if kind == 'path': cs += svgpath(a['d'])
        elif kind == 'circle': cs += circle(float(a['cx']), float(a['cy']), float(a['r']))
        elif kind == 'rect': cs += rrect(float(a['x']), float(a['y']), float(a['width']), float(a['height']))
    return [(color, cs)]


def glyph(name, color='INK', s=1.0, cx=12.0, cy=12.0):
    """a Material glyph scaled by s and centred at (cx, cy) of the 24 x 24 icon"""
    cs = material(name, color)[0][1]
    return (color, xform(cs, s, s, cx - 12.0 * s, cy - 12.0 * s))

def outlined(name, color, s, cx, cy, gap=1.2):
    """a glyph laid over the others: it clears a gap of its own shape around itself (the layer ERASE), so that the picture under it is cut by the glyph, not by a block"""
    cs = material(name, color)[0][1]
    cut = []
    for k in range(12):
        a = math.radians(k * 30)
        cut += xform(cs, s, s, cx - 12.0 * s + gap * math.cos(a), cy - 12.0 * s + gap * math.sin(a))
    return [('ERASE', cut), (color, xform(cs, s, s, cx - 12.0 * s, cy - 12.0 * s))]

def badge(base, cx, cy, r, top):
    """the glyph 'top' on a round cut-out of the base (the layer ERASE clears what is under it)"""
    return base + [('ERASE', circle(cx, cy, r)), top]


# ---------------------------------------------------------------------------------------------------------------- the icons of Peter
def picture(x, y, w, h):
    """the little picture of Peter's elements: a sky, a hill, a house with a red roof"""
    s = w / 14.0
    L = []
    L.append(('SKY', rrect(x, y, w, h, 1.0)))
    L.append(('GREEN', poly((x, y + h * 0.7), (x + w, y + h * 0.58), (x + w, y + h - 0.9), (x + w - 0.9, y + h), (x + 0.9, y + h), (x, y + h - 0.9))))
    hx, hy = x + w * 0.5, y + h * 0.40
    L.append(('WHITE', rrect(hx - 2.8 * s, hy + 0.8 * s, 5.6 * s, 4.2 * s, 0.3)))
    L.append(('RED', poly((hx - 3.6 * s, hy + 1.1 * s), (hx, hy - 2.2 * s), (hx + 3.6 * s, hy + 1.1 * s))))
    L.append(('BLUE', rrect(hx - 1.7 * s, hy + 2.2 * s, 1.4 * s, 1.5 * s)))
    L.append(('PURPLE', rrect(hx + 0.7 * s, hy + 2.4 * s, 1.2 * s, 2.5 * s)))
    return L

def letterF(x, y, h, color='BLUE'):
    w = h * 0.7; t = h * 0.26
    return (color, [pos([(x, y), (x + w, y), (x + w, y + t), (x + t, y + t), (x + t, y + h * 0.42), (x + w * 0.85, y + h * 0.42), (x + w * 0.85, y + h * 0.42 + t * 0.9),
                         (x + t, y + h * 0.42 + t * 0.9), (x + t, y + h), (x, y + h)])])

def word_text(x0, baseline, scale=1.0, color='INK'):
    """the word 'Text' drawn with strokes (the name of an element)"""
    S = lambda cs: xform(cs, scale, scale, x0 * (1 - scale), baseline * (1 - scale))
    cs = []
    cs += stroke([(4.2, baseline - 7.2), (9.0, baseline - 7.2)], 1.5, caps=False)
    cs += stroke([(6.6, baseline - 7.2), (6.6, baseline)], 1.5, caps=False)
    cs += ring(11.9, baseline - 2.2, 2.3, 1.2) + stroke([(9.8, baseline - 2.2), (14.0, baseline - 2.2)], 1.1, caps=False)
    cs += stroke([(14.9, baseline - 4.3), (18.1, baseline)], 1.2) + stroke([(18.1, baseline - 4.3), (14.9, baseline)], 1.2)
    cs += stroke([(19.8, baseline - 6.4), (19.8, baseline - 0.4)], 1.3, caps=False) + stroke([(18.6, baseline - 4.3), (21.4, baseline - 4.3)], 1.2, caps=False)
    return (color, S(cs))

def pencil(x0, y0, x1, y1, w=3.4):
    """a pencil from the eraser (x0, y0) to the point (x1, y1)"""
    dx, dy = x1 - x0, y1 - y0; l = math.hypot(dx, dy); ux, uy = dx / l, dy / l; nx, ny = -uy * w / 2, ux * w / 2
    P = lambda t, k: (x0 + ux * t + nx * k, y0 + uy * t + ny * k)
    cone = 3.6
    L = []
    L.append(('DKRED', [pos([P(0, 1), P(2.4, 1), P(2.4, -1), P(0, -1)])]))
    L.append(('YELLOW', [pos([P(2.4, 1), P(l - cone, 1), P(l - cone, -1), P(2.4, -1)])]))
    L.append(('WOOD', [pos([P(l - cone, 1), P(l, 0), P(l - cone, -1)])]))
    L.append(('INK', [pos([P(l - 1.2, 0.33), P(l, 0), P(l - 1.2, -0.33)])]))
    return L

def binoculars(sc=1.0, tx=0.0, ty=0.0):
    cs = []
    cs += rrect(2.6, 9.5, 7.6, 11, 2.6) + rrect(13.8, 9.5, 7.6, 11, 2.6)
    cs += rrect(4.4, 4.2, 4.0, 7, 1.4) + rrect(15.6, 4.2, 4.0, 7, 1.4)
    cs += rrect(9.4, 11.6, 5.2, 3.6, 1.0)
    cs += hole(circle(6.4, 16.2, 2.3)) + hole(circle(17.6, 16.2, 2.3))
    return xform(cs, sc, sc, tx, ty)

def back_arrow(color, left=True, cy=12.6, r=6.6):
    """an arrow that turns over the top and ends in a head that points down: at the left (left=True) or at the right"""
    a0, a1 = (315, 228) if left else (225, 312)
    cs = arcstroke(12, cy, r, a0, a1, 1.9)
    t = (a1 - 90) if left else (a1 + 90)
    e = (12 + r * math.cos(math.radians(a1)), cy + r * math.sin(math.radians(a1)))
    tip = (e[0] + math.cos(math.radians(t)) * 3.4, e[1] + math.sin(math.radians(t)) * 3.4)
    cs += arrowhead(tip, t, 5.4, 6.0)
    return (color, cs)

def small_box_F():
    """the box of a function with the letter F; the coordinates are whole pixels of the toolbar size (18 px), so that it stays sharp there"""
    k = 24.0 / 18.0
    R = lambda x, y, w, h: [pos([(x * k, y * k), ((x + w) * k, y * k), ((x + w) * k, (y + h) * k), (x * k, (y + h) * k)])]
    f = R(6, 10, 2, 5) + R(6, 10, 6, 1) + R(6, 12, 5, 1)
    return [('DKRED', R(3, 8, 12, 9)), ('YELLOW', R(4, 9, 10, 7)), ('BLUE', f)]

def icons():
    I = {}
    # ---- general: Material glyphs
    for idx, name in ((1, 'note_add'), (2, 'folder_open'), (4, 'save'), (6, 'undo'), (7, 'redo'), (8, 'content_cut'), (9, 'content_copy'),
                      (10, 'content_paste'), (11, 'delete'), (12, 'select_all'), (13, 'print'), (14, 'help_outline'), (15, 'contact_support'), (16, 'zoom_in'),
                      (17, 'zoom_out'), (18, 'edit'), (19, 'brush'), (32, 'colorize'), (33, 'format_color_fill'), (35, 'title'), (36, 'highlight_alt'),
                      (58, 'play_arrow'), (59, 'pause'), (60, 'stop'), (61, 'fast_rewind'), (62, 'fast_forward'), (63, 'repeat'), (97, 'check'), (98, 'close')):
        I[idx] = material(name)
    I[64] = material('fiber_manual_record', 'RED')
    I[97] = material('check', 'GREEN')
    # 3: close the program: the closed folder with a red X (the program is put away)
    I[3] = [glyph('folder', 'INK', 0.92, 11.2, 10.8)] + outlined('close', 'RED', 0.62, 17.6, 17.6)
    I[98] = material('close', 'RED')
    # the saved file with a changes mark
    I[5] = material('save') + [('ORANGE', circle(18.4, 5.6, 4.0))]
    # ---- the icons of Peter, redrawn
    # 0: the start of the program: the normal run triangle (green)
    I[0] = material('play_arrow', 'PRIMARY')
    # 66, 67: the history, double chevrons
    I[66] = [('BLUE', stroke([(11.6, 5.0), (4.6, 12.0), (11.6, 19.0)], 2.6) + stroke([(19.6, 5.0), (12.6, 12.0), (19.6, 19.0)], 2.6))]
    I[67] = [('BLUE', stroke([(12.4, 5.0), (19.4, 12.0), (12.4, 19.0)], 2.6) + stroke([(4.4, 5.0), (11.4, 12.0), (4.4, 19.0)], 2.6))]
    # 68..70: the magnifier (find), with a turning arrow (previous, next)
    I[68] = material('search')
    I[69] = [('INK', xform(material('search')[0][1], 0.62, 0.62, 4.4, 8.6)), back_arrow('BLUE', True, 12.0, 6.4)]
    I[70] = [('INK', xform(material('search')[0][1], 0.62, 0.62, 4.4, 8.6)), back_arrow('BLUE', False, 12.0, 6.4)]
    # 71..73: the declaration of a function (the target: the place where it is) and its previous and next use
    I[71] = [glyph('my_location')]
    tg = material('my_location')[0][1]
    I[72] = [('INK', xform(tg, 0.62, 0.62, 4.4, 8.6)), back_arrow('BLUE', True, 12.0, 6.4)]
    I[73] = [('INK', xform(tg, 0.62, 0.62, 4.4, 8.6)), back_arrow('BLUE', False, 12.0, 6.4)]
    # 74: the lock
    I[74] = material('lock', 'CYAN')
    # 75: the function is off
    I[75] = material('block', 'RED')
    # 76: the default name; 77: the default icon (a letter T or a picture and the Material sparkle)
    I[76] = [glyph('title', 'INK', 0.8, 9.6, 14.4)] + outlined('star', 'YELLOW', 0.74, 17.8, 6.2)
    I[77] = [glyph('image', 'INK', 0.84, 10.2, 13.6)] + outlined('star', 'YELLOW', 0.74, 17.8, 6.2)
    # 81: edit the name; 82: edit the icon (the letter or the picture with the Material pencil in the right corner)
    I[81] = [glyph('title', 'INK', 0.86, 10.6, 10.4)] + outlined('edit', 'ORANGE', 0.7, 17.4, 17.4)
    I[82] = [glyph('image', 'INK', 0.86, 10.4, 10.6)] + outlined('edit', 'ORANGE', 0.7, 17.4, 17.4)
    # 91: the grid
    I[91] = material('grid_on')
    # 95: a new folder: the yellow folder with a green plus
    I[95] = [('YELLOW', xform(material('folder')[0][1], 0.92, 0.92, 0.6, 0.9)), ('GREEN', circle(18.2, 18.2, 5.2)),
             ('WHITE', rrect(17.5, 15.4, 1.5, 5.6) + rrect(15.4, 17.5, 5.6, 1.5))]
    return I


def emit(I, path):
    def q(v): return int(round(v * 32))
    out = ['// Generated by tools/genicons.py - do not edit.  The vector icons of the Material look of the editor (see WinIcons.cpp).',
           '// Coordinates in 1/32 of a unit, the icon is 24 x 24 units.  A layer: colour, number of contours, then each contour: number of points, x y x y ...']
    names = []
    for idx in sorted(I):
        layers = I[idx]
        arrs = []
        for k, (col, cs) in enumerate(layers):
            cs = [c for c in cs if len(c) >= 3]
            data = [len(cs)]
            for c in cs:
                data.append(len(c))
                for (x, y) in c:
                    data.append(q(max(-4, min(28, x)))); data.append(q(max(-4, min(28, y))))
            out.append('static const short IC%d_%d[] = { %s };' % (idx, k, ', '.join(str(v) for v in data)))
            arrs.append('{ %d, IC%d_%d }' % (COL[col], idx, k))
        out.append('static const PetIconLayer ICL%d[] = { %s };' % (idx, ', '.join(arrs)))
        names.append('{ %d, %d, ICL%d }' % (idx, len(layers), idx))
    out.append('static const PetIconDef IconDefs[] = { %s };' % ', '.join(names))
    out.append('static const int IconDefCount = %d;' % len(names))
    open(path, 'w', encoding='utf-8', newline='\n').write('\n'.join(out) + '\n')


if __name__ == '__main__':
    I = icons()
    emit(I, os.path.join(HERE, '..', 'src', 'winshim', 'WinIconData.inc'))
    print('%d icons' % len(I))
