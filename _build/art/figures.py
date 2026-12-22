"""Draw the chapter pictures (light and dark) described in figs.py:  python3 art/figures.py <main branch folder> [c-06 c-07 …]"""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
from ink import *
from figs import FIGS, PYFIG
ALL = {**{"c-" + k: f for k, f in FIGS.items()}, "py-top": PYFIG}

W = 880; X0 = 132; M = 40


def fit(n, room, top=42): return min(top, math.floor(room / n * 2) / 2)


def fig(k, pal):
    f = ALL[k]
    if k == 'c-09': return marked(f, pal)
    bad, good = f['bad'], f['good']; n = max(len(bad), len(good)); res = f.get('res')
    nw = hand(f['note'], 36)[1]; m = n + (max(map(len, res)) if res else 0); gap = 60 if res else 0
    side = fit(m, W - M - X0 - gap - nw - 56)            # note to the right of the wrong line
    under = fit(m, W - M - X0 - gap - 62)                # note between the two lines
    right = side >= 34; cw = side if right else under; ch = round(cw * 1.3); fs = cw * .84
    y1 = 30; y2 = y1 + ch + (30 if right else 62); h = y2 + ch + 30
    s = Sheet(W, h, pal); base = lambda y: y + ch / 2 + 8
    s.text(SERIF6, f.get('label1') or f['sec'] + ' 节', M, base(y1), 22, 'ink' if f.get('label1') == '报错' else 'grey'); s.cells(bad, X0, y1, cw, ch, fs)
    s.hand(f.get('label2', '订正'), M - 5, y2 + ch / 2 + 15, 43, -4); s.cells(good, X0, y2, cw, ch, fs, f['red'])
    ex = X0 + len(good) * cw; rx = X0 + n * cw + 60
    if res:
        for t, y in ((res[0], y1), (res[1], y2)): s.text(SERIF6, '得', X0 + n * cw + 20, base(y), 23); s.cells(t, rx, y, cw, ch, fs)
        ex = rx + len(res[1]) * cw
    a, z = (0, len(res[0]) - 1) if f['ring'] == 'res' else f['ring']; ox = rx if f['ring'] == 'res' else X0
    cx = ox + (a + z + 1) * cw / 2; rr = (z - a + 1) * cw / 2
    s.mark(ring(cx, y1 + ch / 2, rr + (8 if rr < 60 else 5), ch / 2 + 8, 3 + len(k + bad) % 5, 4))
    if right:
        x = max(ox + len(res[0]) * cw if res else X0 + len(bad) * cw, cx + rr) + 34
        s.hand(f['note'], x, y1 + ch / 2 + 15, 36, -2.5)
    else:
        x = min(max(cx - nw * .5, X0 + 4), W - M - nw - 6); s.hand(f['note'], x, y1 + ch + 47, 36, -1.6)
    t = min(1.05, ch / 50); s.mark(tick(ex + 20, y2 + ch / 2 - 15 * t, t, 5, 5.6))
    return s.out(f['alt'])


def marked(f, pal):
    """chapter 9: the teacher marks the key words of a problem"""
    h = 262; s = Sheet(W, h, pal); fs = 33; i = 0
    s.text(SERIF6, f['sec'] + ' 节', M, 64, 22, 'grey')
    for y, parts in ((64, [('输入', 0), ('正整数 n', '读入'), ('，输出 ', 0), ('1～n', '重复'), (' 中所有', 0)]), (174, [('能同时被 3 和 5 整除', '判断'), ('的数，', 0), ('每个占一行', '输出'), ('。', 0)])):
        x = X0
        for t, note in parts:
            e = s.text(SERIF6, t, x, y, fs)
            if note: s.mark(under(x + 2, y + 15, e - x - 4, 11 + i)); nw = hand(note, 36)[1]; s.hand(note, (x + e) / 2 - nw / 2, y + 56, 36, -2.5); i += 1
            x = e
    return s.out(f['alt'])


if __name__ == '__main__':
    out = os.path.abspath(sys.argv[1]) + '/assets/'
    for k in sys.argv[2:] or list(ALL):
        for pal, suf in (('light', ''), ('dark', '-dark')):
            f = f'{out}python/top{suf}.svg' if k == 'py-top' else f'{out}c/{k[2:]}{suf}.svg'; os.makedirs(os.path.dirname(f), exist_ok=True); open(f, 'w').write(fig(k, pal))
    print('done')
