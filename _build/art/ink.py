"""Vector artwork: printed worksheet, manuscript-paper cells and a teacher's red pen, drawn as outlines (no fonts needed to view it).
Two palettes: 'light' is the exercise book, 'dark' is the classroom blackboard."""
import glob, html, math, os, random
from fontTools.ttLib import TTFont
from fontTools.pens.basePen import BasePen
from fontTools.pens.transformPen import TransformPen

ART = os.path.dirname(os.path.abspath(__file__)) + '/'
PAL = {
    'light': dict(paper='#fdfefc', edge='#d5e3da', cell='#ffffff', line='#9cc9b1', ink='#1b2a4a', grey='#5d6878', red='#d3222a'),
    'dark':  dict(paper='#17251f', edge='#2f4a3f', cell='#1d2f28', line='#4d7565', ink='#eef3ec', grey='#a8b9af', red='#ff8a80'),
}


# ---------------------------------------------------------------- text as outlines
class RelPen(BasePen):
    """path data in relative coordinates, one decimal, without rounding drift"""
    def __init__(s, g): super().__init__(g); s.o = []; s.p = (0, 0); s.last = ''

    def num(s, P):
        o = []
        for a in P:
            t = f'{a / 10:.1f}'.rstrip('0').rstrip('.') if a % 10 else str(a // 10); t = '0' if t in ('-0', '') else t
            t = t.replace('0.', '.', 1) if t.startswith(('0.', '-0.')) else t; o.append(t if not o or t[0] == '-' else ' ' + t)
        return ''.join(o)

    def to(s, c, pts):
        q = [(round(x * 10), round(y * 10)) for x, y in pts]; r = [v for x, y in q for v in (x - s.p[0], y - s.p[1])]
        if c == 'l' and r[1] == 0: c, r = 'h', r[:1]
        elif c == 'l' and r[0] == 0: c, r = 'v', r[1:]
        t = s.num(r); s.o.append((c if c != s.last else ('' if t[0] == '-' else ' ')) + t); s.last = c; s.p = q[-1]

    def _moveTo(s, p): q = (round(p[0] * 10), round(p[1] * 10)); s.o.append('M' + s.num(q)); s.p = q; s.start = q; s.last = 'M'
    def _lineTo(s, p): s.to('l', [p]) if (round(p[0] * 10), round(p[1] * 10)) != s.p else None
    def _curveToOne(s, a, b, c): s.to('c', [a, b, c])
    def _qCurveToOne(s, a, b): s.to('q', [a, b])
    def _closePath(s): s.o.append('z'); s.p = s.start; s.last = 'z'
    def _endPath(s): pass


class Face:
    def __init__(s, fam, weight):
        s.files = sorted(glob.glob(f'{ART}../node_modules/@fontsource/{fam}/files/{fam}-*-{weight}-normal.woff2')); s.open = {}
        s.idx = {}
        for f in s.files:
            for c in TTFont(f, lazy=True).getBestCmap(): s.idx.setdefault(c, f)

    def has(s, ch): return ord(ch) in s.idx

    def glyph(s, ch):
        f = s.idx[ord(ch)]
        if f not in s.open: t = TTFont(f); s.open[f] = (t.getGlyphSet(), t.getBestCmap(), t['head'].unitsPerEm)
        g, cm, em = s.open[f]; n = cm[ord(ch)]; return g, n, em

    def adv(s, ch, size): g, n, em = s.glyph(ch); return g[n].width * size / em

    def d(s, ch, x, y, size, prec=1):
        g, n, em = s.glyph(ch); k = size / em
        p = RelPen(g); g[n].draw(TransformPen(p, (k, 0, 0, -k, x, y))); return ''.join(p.o)


SERIF9, SERIF6, MONO = Face('noto-serif-sc', 900), Face('noto-serif-sc', 600), Face('ibm-plex-mono', 500)
HAN, LATIN = Face('long-cang', 400), Face('caveat', 700)


def line(face, t, x, y, size, ls=0):
    """printed text: returns (path data, end x)"""
    o = []
    for ch in t:
        f = face if face.has(ch) else SERIF6; o.append(f.d(ch, x, y, size)); x += f.adv(ch, size) + ls
    return ''.join(o), x


def width(face, t, size, ls=0): return sum((face if face.has(c) else SERIF6).adv(c, size) + ls for c in t)


def hand(t, size):
    """handwriting: Chinese in Long Cang, digits and letters in Caveat; list of (face, char, dx, size, dy), total width"""
    o = []; x = 0
    for i, ch in enumerate(t):
        if ch == ' ': x += size * .24; continue
        if ch in '，、；。：':  # the comma sits close to the character before it
            o.append((HAN, ch, x - size * .22, size, 0)); x += size * .42; continue
        if ord(ch) < 128:
            k = size * 1.12; o.append((LATIN, ch, x + size * .03, k, -size * .02)); x += LATIN.adv(ch, k) + size * .02
        else: o.append((HAN, ch, x, size, 0)); x += HAN.adv(ch, size) * .93
    return o, x


def hand_d(t, x, y, size):
    o, w = hand(t, size); return ''.join(f.d(c, x + dx, y + dy, s) for f, c, dx, s, dy in o), w


# ---------------------------------------------------------------- red pen
def smooth(P, n=14):
    Q = [P[0]] + P + [P[-1]]; out = []
    for i in range(1, len(Q) - 2):
        p0, p1, p2, p3 = Q[i - 1:i + 3]
        for k in range(n):
            t = k / n; out.append(tuple(.5 * ((2 * b) + (-a + c) * t + (2 * a - 5 * b + 4 * c - d) * t * t + (-a + 3 * b - 3 * c + d) * t ** 3) for a, b, c, d in zip(p0, p1, p2, p3)))
    return out + [P[-1]]


def poly(P): return 'M' + 'L'.join(f'{x:.1f} {y:.1f}' for x, y in P)


def pen(P, w=4.6, seed=1, lead=.55, tail=.3):
    """one stroke with pressure: starts lighter, swells, flicks off. Returns (outline path, centre line, length)"""
    r = random.Random(seed); S = smooth(P); n = len(S); L = []; R = []; j = 0
    for i, (x, y) in enumerate(S):
        a = S[max(0, i - 1)]; b = S[min(n - 1, i + 1)]; dx, dy = b[0] - a[0], b[1] - a[1]; m = math.hypot(dx, dy) or 1; t = i / (n - 1)
        j = .7 * j + .3 * r.uniform(-1, 1); k = min(1, lead + t * 5) * min(1, tail + (1 - t) * 4) * (1 + .16 * j); h = w * k / 2
        L.append((x - dy / m * h, y + dx / m * h)); R.append((x + dy / m * h, y - dx / m * h))
    return poly(L + R[::-1]) + 'Z', poly(S[::3] + [S[-1]]), sum(math.dist(p, q) for p, q in zip(S, S[1:]))


def ring(cx, cy, rx, ry, seed=3, w=4.4, start=-125, sweep=405):
    r = random.Random(seed); P = []
    for i in range(13):
        t = i / 12; a = math.radians(start + sweep * t); g = 1 + .05 * math.sin(3 * a + seed) + r.uniform(-.018, .018) - .05 * t + .09 * max(0, t - .85) * 4
        P.append((cx + rx * g * math.cos(a), cy + ry * g * math.sin(a)))
    return pen(P, w, seed)


def tick(x, y, s=1, seed=5, w=6): return pen([(x, y + 13 * s), (x + 6 * s, y + 20 * s), (x + 13 * s, y + 31 * s), (x + 24 * s, y + 8 * s), (x + 43 * s, y - 14 * s)], w, seed, .5, .25)
def under(x, y, L, seed=9, w=3.4, amp=2.6): n = max(4, round(L / 22)); return pen([(x + L * i / n, y + (amp if i % 2 else -amp)) for i in range(n + 1)], w, seed)


# ---------------------------------------------------------------- sheet
class Sheet:
    def __init__(s, w, h, pal, r=8, edge=True):
        s.w, s.h, s.c, s.b, s.defs, s.css = w, h, PAL[pal], [], [], []; s.n = 0
        s.b.append(f'<rect x=".5" y=".5" width="{w - 1}" height="{h - 1}" rx="{r}" fill="{s.c["paper"]}"' + (f' stroke="{s.c["edge"]}"' if edge else '') + '/>')

    def p(s, d, fill, extra=''): s.b.append(f'<path fill="{s.c.get(fill, fill)}"{extra} d="{d}"/>')

    def text(s, face, t, x, y, size, fill='ink', ls=0, anchor='l'):
        if anchor != 'l': w = width(face, t, size, ls) - ls; x -= w if anchor == 'r' else w / 2
        d, e = line(face, t, x, y, size, ls); s.p(d, fill); return e

    def grid(s, n, x, y, cw, ch):
        d = f'M{x:g} {y:g}h{n * cw:g}v{ch:g}h{-n * cw:g}z' + ''.join(f'M{x + i * cw:g} {y:g}v{ch:g}' for i in range(1, n))
        s.b.append(f'<path fill="{s.c["cell"]}" stroke="{s.c["line"]}" stroke-width="1.5" d="{d}"/>')

    def cell(s, ch, i, x, y, cw, chh, fs, fill='ink', extra=''):
        if ch != ' ': s.p(MONO.d(ch, x + i * cw + (cw - MONO.adv(ch, fs)) / 2, y + chh / 2 + fs * .335, fs), fill, extra)

    def cells(s, t, x, y, cw, ch, fs, red=()):
        """one character per cell; all characters of one colour go into one path"""
        s.grid(len(t), x, y, cw, ch)
        for col in ('ink', 'red'):
            d = ''.join(MONO.d(c, x + i * cw + (cw - MONO.adv(c, fs)) / 2, y + ch / 2 + fs * .335, fs) for i, c in enumerate(t) if c != ' ' and (i in red) == (col == 'red'))
            if d: s.p(d, col)

    def hand(s, t, x, y, size, rot=-3, anchor='l', extra=''):
        d, w = hand_d(t, 0, 0, size); x -= {'l': 0, 'm': w / 2, 'r': w}[anchor]
        s.b.append(f'<g transform="translate({x:.1f} {y:.1f}) rotate({rot})"{extra}><path fill="{s.c["red"]}" stroke="{s.c["red"]}" stroke-width=".7" d="{d}"/></g>'); return w

    def mark(s, stroke, extra=''): s.p(stroke[0], 'red', extra)

    def out(s, alt):
        css = f'<style>{"".join(s.css)}</style>' if s.css else ''; defs = f'<defs>{"".join(s.defs)}</defs>' if s.defs else ''
        return f'<svg xmlns="http://www.w3.org/2000/svg" width="{s.w}" height="{s.h}" viewBox="0 0 {s.w} {s.h}" role="img"><title>{html.escape(alt)}</title>{css}{defs}{"".join(s.b)}</svg>\n'
