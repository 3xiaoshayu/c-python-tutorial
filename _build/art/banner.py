"""The front-page picture: a worksheet that gets corrected in red while you watch (twice, then it rests).
Without animation support, or with "reduce motion" on, it simply shows the finished sheet.
    python3 art/banner.py <main branch folder>"""
import os, sys
from ink import *

ALT = 'C / Python 入门教程。一节只讲一件事，写错了会怎样也写给你看。例如在 C 语言里，1 / 2 得 0，因为两个整数相除，小数就没了；改成 1.0 / 2 才得 0.5。'
W, H = 880, 372
PASS2, HOLD, END = 11.6, 10.6, 17.6      # second pass starts, first pass starts fading, everything at rest


def key(name, prop, a, b, s, e, ease=''):
    """hidden until s, shown at e; the same again in the second pass"""
    q = lambda t: f'{100 * t / END:.3f}%'; z = f'animation-timing-function:{ease};' if ease else ''
    return (f'@keyframes {name}{{0%{{{prop}:{a}}}{q(s)}{{{prop}:{a};{z}}}{q(e)}{{{prop}:{b}}}{q(PASS2 - .3)}{{{prop}:{b}}}{q(PASS2 - .29)}{{{prop}:{a}}}'
            f'{q(PASS2 + s)}{{{prop}:{a};{z}}}{q(PASS2 + e)}{{{prop}:{b}}}100%{{{prop}:{b}}}}}')


def banner(pal, animate=True, w=W, h=H, sign=False):
    s = Sheet(w, h, pal); x = 50; cx = 150; cw, ch, fs = 43, 56, 36; y1, y2 = 178, 276; rx = cx + 7 * cw + 66; s.k = 0
    if h > H: y1 += 18; y2 += 30
    dy = 12 if h > H else 0
    s.text(SERIF9, 'C / Python 入门教程', x - 3, 96 + dy, 58, ls=.6)
    s.text(SERIF6, '一节只讲一件事，写错了会怎样也写给你看', x, 137 + dy, 22.5, 'grey')
    s.text(SERIF6, 'C 语言', x, y1 + 36, 23); s.cells('1 / 2', cx, y1, cw, ch, fs); s.text(SERIF6, '得', cx + 7 * cw + 22, y1 + 36, 23); s.cells('0', rx, y1, cw, ch, fs)
    s.grid(7, cx, y2, cw, ch); s.text(SERIF6, '得', cx + 7 * cw + 22, y2 + 36, 23); s.grid(3, rx, y2, cw, ch)
    s.b.append('<g class="on">')

    def reveal(d, t, dur, ease, body):
        """draw `body` along the path d: a wide white stroke in a mask runs ahead of the ink"""
        s.k += 1; n = f'm{s.k}'; path, L, sw = d
        if not animate: s.b.append(body); return
        s.defs.append(f'<mask id="{n}" maskUnits="userSpaceOnUse" x="-20" y="-60" width="{w + 40}" height="{h + 80}"><path class="{n}" d="{path}" fill="none" stroke="#fff" stroke-width="{sw}" stroke-linecap="round" stroke-linejoin="round" stroke-dasharray="{L:.0f} {L + 90:.0f}"/></mask>')
        s.css.append(f'.{n}{{animation:{n} {END}s linear both}}' + key(n, 'stroke-dashoffset', f'{L:.0f}', '0', t, t + dur, ease)); s.b.append(body.replace('<g ', f'<g mask="url(#{n})" ', 1))

    def stroke(k, t, dur, sw, ease='cubic-bezier(.4,.05,.4,1)'): reveal((k[1], k[2] + 2, sw), t, dur, ease, f'<g ><path fill="{s.c["red"]}" d="{k[0]}"/></g>')

    def write(t0, dur, txt, tx, ty, size, rot):
        d, wd = hand_d(txt, 0, 0, size); L = wd + size * .3
        reveal((f'M{-size * .15:.1f} {-size * .32:.1f}h{L:.1f}', L, round(size * 1.7)), t0, dur, 'linear', f'<g ><path fill="{s.c["red"]}" stroke="{s.c["red"]}" stroke-width=".7" d="{d}"/></g>'.replace('<g ', f'<g ', 1))
        # the mask lives in the rotated coordinates of the text, so rotate a wrapper
        s.b[-1] = f'<g transform="translate({tx} {ty}) rotate({rot})">{s.b[-1]}</g>'

    def typed(txt, gx, t0, red=()):
        for i, c in enumerate(txt):
            if c == ' ': continue
            if animate:
                s.k += 1; n = f't{s.k}'; t = t0 + i * .085; s.css.append(f'.{n}{{animation:{n} {END}s linear both}}' + key(n, 'opacity', '0', '1', t, t + .05)); e = f' class="{n}"'
            else: e = ''
            s.cell(c, i, gx, y2, cw, ch, fs, 'red' if i in red else 'ink', e)

    stroke(ring(rx + cw / 2, y1 + ch / 2, 35, 40, 4), .8, .62, 12)
    write(1.6, .78, '两个整数相除，', rx + 84, y1 + 24, 38, -3); write(2.4, .6, '小数就没了', rx + 100, y1 + 66, 38, -3)
    write(3.25, .34, '订正', x - 4, y2 + 43, 45, -4)
    typed('1.0 / 2', cx, 3.7, (1, 2)); typed('0.5', rx, 4.4)
    stroke(tick(rx + 3 * cw + 26, y2 + 12, 1.12, 5), 4.85, .3, 14, 'cubic-bezier(.5,0,.6,1)')
    s.b.append('</g>')
    if animate:
        q = lambda t: f'{100 * t / END:.3f}%'
        s.css.append(f'.on{{animation:on {END}s linear both}}@keyframes on{{0%,{q(HOLD)}{{opacity:1}}{q(HOLD + .5)},{q(PASS2 - .05)}{{opacity:0}}{q(PASS2)},100%{{opacity:1}}}}@media(prefers-reduced-motion:reduce){{*{{animation:none!important}}}}')
    return s.out(ALT)


def button(fill, ink, text='打开网站', w=208, h=54, size=25):
    """the link to the website, drawn with the same type as the banner"""
    x = (w - width(SERIF9, text, size, 1.2) + 1.2) / 2; d, _ = line(SERIF9, text, x, h / 2 + size * .36, size, 1.2)
    return f'<svg xmlns="http://www.w3.org/2000/svg" width="{w}" height="{h}" viewBox="0 0 {w} {h}" role="img"><title>{text}</title><path fill="{fill}" d="M0 0h{w}v{h}h-{w}z"/><path fill="{ink}" d="{d}"/></svg>\n'


if __name__ == '__main__':
    out = os.path.abspath(sys.argv[1]) + '/assets/'
    for pal, suf in (('light', ''), ('dark', '-dark')): open(f'{out}banner{suf}.svg', 'w').write(banner(pal))
    open(out + 'open.svg', 'w').write(button('#17503c', '#ffffff')); open(out + 'open-dark.svg', 'w').write(button('#bfe3cd', '#17251f'))
