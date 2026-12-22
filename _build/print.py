"""The two PDFs, typeset from the same pages as the website:  python3 print.py <main branch folder> [c|python]   -> <main branch folder>/pdf"""
import html, json, os, re, shutil, subprocess, sys
import numpy as np
from bs4 import BeautifulSoup
from PIL import Image
from playwright.sync_api import sync_playwright
from pypdf import PdfReader, PdfWriter
from pypdf.generic import NameObject, TextStringObject
import book as B

HERE = os.path.dirname(os.path.abspath(__file__)); REPO = os.path.abspath(sys.argv[1] if len(sys.argv) > 1 else 'main'); W = HERE + '/tmp'; os.makedirs(W, exist_ok=True); N = HERE + '/node_modules/'; e = html.escape
BODY = os.environ.get('BODY', 'serif')
COLOR = {'c': dict(cover='#cfe6d6', dye='#17503c', line='#9cc9b1', hair='#d3e2d9', code='#f3f8f4', com='#5f7168'), 'python': dict(cover='#cddff2', dye='#1c3f70', line='#93b4d9', hair='#d3dfec', code='#f3f7fc', com='#5d6d80')}
LONG = {'基础': '基础：从第一行代码到循环', '进阶': '进阶：函数、数组和字符串'}
LIC = '内容采用 CC BY-NC-SA 4.0 许可：转发和修改要注明出处，不能用于商业用途，<br>修改后的版本用同样的许可发布。网站：<a href="https://3xiaoshayu.github.io/c-python-tutorial/">3xiaoshayu.github.io/c-python-tutorial</a>'


# ---------------------------------------------------------------- content
def soup(t): return BeautifulSoup(t, 'html.parser')


def anchors(h, own):
    """links between the Markdown files become links inside the book"""
    def go(m):
        u = m[1]
        if re.match(r'https?:|mailto:', u): return m[0]
        f, _, a = u.partition('#'); f = os.path.basename(f)
        if a == 'exercises': a = ''
        if a: return f'href="#{a}"'
        k = {'appendix-cheatsheet.md': 'a', 'appendix-errors.md': 'b'}.get(f, f[:2]); return f'href="#c{k}"' if f else f'href="#{own}"'
    return B.tidy(re.sub(r'href="([^"]*)"', go, h))


def pull(nodes):
    """take the answers out of the exercises; they are printed at the back"""
    o = []; ans = []; last = ''
    for n in nodes:
        if getattr(n, 'name', None) == 'details':
            s = n.find('summary')
            if s: s.extract()
            ans.append((last, ''.join(str(x) for x in n.contents))); continue
        if getattr(n, 'name', None) == 'p' and n.find('strong'): last = n.find('strong').get_text().rstrip('.')
        o.append(str(n))
    return ''.join(o), ans


def fig(path): return f'<img class="fig" src="file://{REPO}/assets/{path}">'


def c_book():
    P = [B.Page('c/' + f, REPO, 'c') for f in sorted(os.listdir(REPO + '/c')) if f.endswith('.md') and f != 'README.md']; o = []; answers = []; heads = []; pages = []
    for p in P:
        k = {'appendix-cheatsheet': 'a', 'appendix-errors': 'b'}.get(p.path[2:-3], p.path[2:4]); own = 'c' + k; part = next(((a, LONG.get(b, b)) for a, b, r in B.PARTS if p.num == r[0]), None)
        if part: heads.append((1, 'part' + k, f'{part[0]}　{part[1]}'))
        elif not p.num: heads.append((1, own, p.title))
        pages.append((own, f'第 {p.num} 章　{p.name}' if p.num else p.title))
        h = f'<h1 class="part" id="part{k}">{part[0]}　{part[1]}</h1>' if part else ''
        if p.num: h += f'<h2 id="{own}"><small>第 {p.num} 章 </small>{e(p.name)}</h2>'; heads.append((2, own, f'第 {p.num} 章　{p.name}'))
        else: h += f'<h1 class="big" id="{own}">{e(p.title)}</h1>'
        h += fig(f'c/{k}.svg') + anchors(B.out(p.intro), own); lv = 3 if p.num else 2
        for s in p.sections:
            ex = s['title'] == '本章练习'; i = f'ex{k}' if ex else (s['id'] if s['id'].startswith('s') and '-' in s['id'] else f'{own}-{s["id"]}'); body, an = pull(s['body'])
            if an: answers.append((p, k, an))
            if ex: body = body.replace('先自己写，写完再点开答案对照。', f'答案在附录 C，<a href="#an{k}">第 {{{{an{k}}}}} 页</a>。')
            h += f'<h{lv} id="{i}">{"<span>" + s["num"] + "</span> " if s["num"] else ""}{e(s["title"])}</h{lv}>' + anchors(body, own); heads.append((0 if ex else 3, i, (s['num'] + ' ' if s['num'] else '') + s['title']))
        o.append(f'<section id="box-{own}" style="page:{own}">{h}</section>')
    h = '<h1 class="big" id="cc">附录 C 练习答案</h1>'; heads.append((1, 'cc', '附录 C 练习答案')); pages.append(('cc', '附录 C 练习答案'))
    for p, k, an in answers:
        heads.append((3, f'an{k}', f'第 {p.num} 章 {p.name}')); h += f'<h2 class="mid" id="an{k}">第 {p.num} 章 {e(p.name)}</h2><p class="from">题目在<a href="#ex{k}">第 {{{{ex{k}}}}} 页</a>。</p>'
        for t, x in an: h += f'<div class="ans"><p class="lead"><strong class="tag">{e(t)}</strong></p>{anchors(x, "cc")}</div>'
    o.append(f'<section style="page:cc">{h}</section>'); return ''.join(o), heads, pages


def py_book():
    p = B.Page('python/README.md', REPO, 'python'); heads = [(1, 'start', '开始之前'), (1, 'points', '知识点')]; pages = [('py', 'Python 基础速查手册')]
    h = '<h1 class="big" id="start">开始之前</h1>' + anchors(B.out(p.intro), 'start') + fig('python/top.svg') + '<h1 class="big in" id="points">知识点</h1>'; ans = []
    for s in p.sections:
        if s['num'] == '附录 A': h += '<h1 class="big in" id="extra">附录</h1>'; heads.append((1, 'extra', '附录'))
        body, an = pull(s['body']); t = f'{s["num"]} {s["title"]}'; heads.append((2, s['id'], t))
        if an: body = body.replace('先自己写，再点开答案。答案不止一种，结果对就行。', '先自己写，再对后面的答案。答案不止一种，结果对就行。')
        h += f'<h2 class="mid" id="{s["id"]}"><span>{s["num"]}</span> {e(s["title"])}</h2>' + anchors(body, 'start')
        if an: h += '<h3>参考答案</h3>' + ''.join(f'<div class="ans"><p class="lead"><strong class="tag">{e(a)}</strong></p>{anchors(x, "start")}</div>' for a, x in an)
    return f'<section style="page:py">{h}</section>', heads, pages


# ---------------------------------------------------------------- type
def fonts(text):
    chars = ''.join(sorted({c for c in text if c.isprintable()} | {'\u3000', '\u00a0'} | set(map(chr, range(32, 127))))); open(W + '/chars.txt', 'w').write(chars); S = N + '@expo-google-fonts/noto-serif-sc/'
    jobs = [('serif', S + '400Regular/NotoSerifSC_400Regular.ttf', []), ('serif7', S + '700Bold/NotoSerifSC_700Bold.ttf', []), ('song', S + '900Black/NotoSerifSC_900Black.ttf', []), ('sans', N + '@expo-google-fonts/noto-sans-sc/400Regular/NotoSansSC_400Regular.ttf', []),
            ('hand', N + '@expo-google-fonts/long-cang/400Regular/LongCang_400Regular.ttf', []), ('handl', N + '@fontsource/caveat/files/caveat-latin-700-normal.woff2', []), ('mono', N + '@fontsource/ibm-plex-mono/files/ibm-plex-mono-latin-500-normal.woff2', [])]
    for n, f, a in jobs: subprocess.run(['pyftsubset', f, *a, f'--text-file={W}/chars.txt', f'--output-file={W}/{n}.font', '--layout-features=*'], check=True)
    bolder(W + '/hand.font', 15)


def bolder(path, w):
    """thicken the outlines themselves; a CSS stroke would put every word into the PDF twice"""
    import pathops
    from fontTools.pens.cu2quPen import Cu2QuPen
    from fontTools.pens.ttGlyphPen import TTGlyphPen
    from fontTools.ttLib import TTFont
    f = TTFont(path); g = f.getGlyphSet(); w = w * f['head'].unitsPerEm / 1000
    for n in f.getGlyphOrder():
        a = pathops.Path(); g[n].draw(a.getPen(glyphSet=g))
        if not list(a.segments): continue
        b = pathops.Path(); g[n].draw(b.getPen(glyphSet=g)); b.stroke(w, pathops.LineCap.ROUND_CAP, pathops.LineJoin.ROUND_JOIN, 4); b.convertConicsToQuads();
        m = pathops.op(a, b, pathops.PathOp.UNION); m.convertConicsToQuads(); t = TTGlyphPen(None); m.draw(Cu2QuPen(t, 1, reverse_direction=False)); f['glyf'][n] = t.glyph()
    f.save(path)


def sheet(kind, pages):
    k = COLOR[kind]; F = ''.join(f'@font-face{{font-family:{a};src:url(file://{W}/{b}.font);font-weight:{w}{x}}}' for a, b, w, x in (('Book', 'serif', 400, ''), ('Book', 'serif7', 700, ''), ('Song', 'song', 900, ''), ('Hei', 'sans', '400 700', ''), ('Hand', 'hand', 400, ''), ('HandL', 'handl', 400, ';unicode-range:U+21-7E'), ('Mono', 'mono', '400 700', '')))
    body = 'Book' if BODY == 'serif' else 'Hei'
    head = lambda t: f'@top-left{{content:"{t}";font:900 9pt Song;color:{k["dye"]};vertical-align:bottom;padding-bottom:5.5mm}}@top-right{{content:counter(page);font:900 9.5pt Song;color:{k["dye"]};vertical-align:bottom;padding-bottom:5.5mm}}'
    return F + f'''
@page{{size:A4;margin:23mm 19mm 17mm 19mm}}
@page toc{{{head("目录")}}}
{"".join(f"@page {i}{{{head(t)}}}" for i, t in pages)}
@page:first{{margin:0;@top-left{{content:none}}@top-right{{content:none}}}}
*{{box-sizing:border-box}}
html{{font-variant-ligatures:no-contextual}}
body{{margin:0;font:{"10.6pt/1.75" if BODY == "serif" else "10.3pt/1.75"} {body};color:#1b2a4a;-webkit-print-color-adjust:exact;print-color-adjust:exact}}
section{{break-before:page}}
h1,h2,h3,h4{{font-family:Song;font-weight:900;line-height:1.35;break-after:avoid;margin:0}}
h1,h2,h3,h4,.toc a{{word-break:keep-all;overflow-wrap:anywhere}}
h1.part{{font-size:12pt;color:{k["dye"]};margin-bottom:9mm;padding-bottom:2.5mm;border-bottom:.8pt solid {k["line"]}}}
h1.big{{font-size:25pt;margin-bottom:6mm}} h1.big.in{{margin-top:14mm;break-after:avoid}}
h2{{font-size:25pt;margin-bottom:6mm}} h2 small{{display:block;font-size:12.5pt;color:{k["dye"]}}}
h2.mid,h1.big~h2,h3{{font-size:14.5pt;margin:8.5mm 0 3mm}} h2.mid span,h3 span{{color:{k["dye"]};margin-right:.18em}}
h4,.in~h3{{font-size:12pt;margin:5mm 0 2mm}}
.fig{{display:block;width:calc(100% - 1.2pt);margin:0 0 6mm;break-inside:avoid}}
p{{margin:0 0 2.3mm;orphans:2;widows:2;text-align:justify}}
p:has(+ .code),p:has(+ .table),p:has(+ ul),p:has(+ ol){{break-after:avoid}}
ul,ol{{margin:0 0 2.6mm;padding-left:5.4mm}} li{{margin:0 0 1.1mm;text-align:justify}} .rag{{text-align:left}} li::marker{{color:{k["dye"]}}}
b,strong{{font-weight:700}} .tag{{color:{k["dye"]}}}
sup{{font-size:.68em;line-height:0}} a{{color:inherit;text-decoration:none}} section a{{color:{k["dye"]}}}
code{{font:500 .89em Mono,Hei;background:{k["code"]};padding:.3pt 2.6pt;white-space:break-spaces;overflow-wrap:anywhere;-webkit-box-decoration-break:clone;box-decoration-break:clone}}
.code{{background:{k["code"]};border:.6pt solid {k["hair"]};margin:.8mm 1pt 3.4mm 0;padding:2.6mm 4mm;break-inside:avoid;-webkit-box-decoration-break:clone;box-decoration-break:clone}}
.code.cut{{break-inside:auto}} .code.cut code{{orphans:3;widows:3}}
.code pre{{margin:0;white-space:pre-wrap;tab-size:8}} .code code{{display:block;font:500 9.1pt/1.56 Mono,Hei;background:none;padding:0;white-space:pre-wrap;text-align:left}}
.code.out{{background:none;border-style:dashed;border-color:{k["line"]}}}
.code i{{font-style:normal}} .code .k{{color:{k["dye"]};font-weight:700}} .code .s{{color:#8a4a12}} .code .c{{color:{k["com"]}}} .code .p{{color:#586374}} .code .z{{font:inherit;font-family:Hei;display:inline-block;width:calc(var(--z)*1.2em);letter-spacing:.2em}}
.trap{{border-left:1.7pt solid #d3222a;padding-left:4.6mm;margin:3.6mm 0 3.8mm;-webkit-box-decoration-break:clone;box-decoration-break:clone}} .trap>:last-child{{margin-bottom:0}} .trap:not(:has(.code)){{break-inside:avoid}}
.hand{{font:400 1.72em/1 HandL,Hand;color:#d3222a;vertical-align:-.13em}} .hot{{font:400 1.75em/0 HandL;color:#d3222a;margin-right:.25em;vertical-align:-.1em}}
.table{{margin:1mm 0 3.6mm}} table{{border-collapse:collapse;font-size:.945em;line-height:1.62;min-width:62mm;max-width:calc(100% - 1.2pt)}} code.n,code.m{{white-space:pre}} tr{{break-inside:avoid}} table:not(:has(tbody tr:nth-child(6))){{break-inside:avoid}}
th,td{{border:.6pt solid {k["line"]};padding:1.25mm 2.6mm;text-align:left;vertical-align:top}} th{{background:{k["code"]};white-space:nowrap}}
.ex{{margin-top:4.6mm}} .from{{font-size:.92em;color:#586374;break-after:avoid}} .ans{{margin-bottom:4.4mm}} .ans>p:first-child{{break-after:avoid;margin-bottom:1.4mm}}
section.tight{{line-height:1.69}} section.tight p{{margin-bottom:2mm}} section.tight .code code{{line-height:1.5}} section.tight .code{{padding-top:2.2mm;padding-bottom:2.2mm;margin-bottom:3mm}} section.tight h3{{margin-top:7.4mm}} section.tight .ex{{margin-top:3.6mm}} section.tight th,section.tight td{{padding-top:1mm;padding-bottom:1mm}}
.cover{{height:297mm;position:relative;break-after:page}} .cover p{{position:absolute;left:0;right:0;bottom:18.6mm;margin:0;text-align:center;white-space:nowrap;font:400 8.6pt/1.7 Book;color:{k["dye"]}}} .cover a{{color:inherit;text-decoration:none}}
.toc{{page:toc}} .toc h1{{font-size:25pt;margin-bottom:5mm}} .toc>div{{columns:2;column-gap:11mm;font-size:9.6pt;line-height:1.62}}
.toc a{{display:block;position:relative;overflow:hidden;padding-right:2.6em;break-inside:avoid}} .toc a span::after{{content:"";position:absolute;width:100%;margin-left:1.4mm;height:1em;border-bottom:.7pt dotted {k["line"]}}} .toc a b{{position:absolute;right:0;bottom:0;width:2.1em;text-align:right;background:#fff;font-weight:400}}
.toc .t1{{font:900 11.5pt/1.5 Song;color:{k["dye"]};margin-top:3.6mm;break-after:avoid}} .toc .t2{{font-weight:700;margin-top:1.7mm;break-after:avoid}} .toc .t2 b{{font-weight:700}} .toc .t3{{padding-left:1.1em}} .toc a:first-child{{margin-top:0}} .toc.flat .t2{{font-weight:400;margin-top:0;break-after:auto}} .toc.flat .t2 b{{font-weight:400}}
.probe{{break-before:page;font-size:1pt;line-height:1pt}}
'''


def whole(t):
    """a line of the contents that has punctuation breaks there, not at a space"""
    return t.replace(' ', '\u00a0').replace('*(', '*\u2060(') if re.search('[：；，、]', t) else t


def outline(w):
    """Chrome writes some bookmark titles twice"""
    def once(t): n = len(t) // 2; return t[:n] if len(t) % 2 == 0 and n and t[:n] == t[n:] else t
    def go(it):
        while it is not None:
            it = it.get_object(); it[NameObject('/Title')] = TextStringObject(once(str(it['/Title'])))
            if '/First' in it: go(it['/First'])
            it = it.get('/Next')
    go(w._root_object['/Outlines'].get_object()['/First'])


def gaps(pdf):
    """how much of the text area is empty at the foot of each page"""
    d = W + '/g'; os.makedirs(d, exist_ok=True); [os.remove(d + '/' + f) for f in os.listdir(d)]; subprocess.run(['pdftoppm', '-r', '36', '-gray', '-png', pdf, d + '/x'], check=True); o = {}
    for i, f in enumerate(sorted(os.listdir(d)), 1): a = np.asarray(Image.open(f'{d}/{f}').convert('L')); H = a.shape[0]; t, b = int(H * .075), int(H * .943); rows = np.where(a[t:b].min(axis=1) < 215)[0]; o[i] = 1 - (rows[-1] + 1 if len(rows) else 0) / (b - t)
    return o


RAG = """() => {
  document.body.style.width = '172mm'; const out = [];
  for (const x of document.querySelectorAll('[data-i]')) {
    const c = getComputedStyle(x); if (c.textAlign !== 'justify' || [...x.children].some(k => /^(P|UL|OL|DIV|PRE)$/.test(k.tagName))) continue;
    x.style.textAlign = 'left'; const right = x.getBoundingClientRect().right - parseFloat(c.paddingRight) - parseFloat(c.borderRightWidth), em = parseFloat(c.fontSize), L = [], r = document.createRange(); r.selectNodeContents(x);
    for (const q of r.getClientRects()) {
      if (!q.width) continue; const m = (q.top + q.bottom) / 2, l = L.find(l => Math.abs(l.m - m) < em * .7);
      if (l) { l.a = Math.min(l.a, q.left); l.z = Math.max(l.z, q.right); } else L.push({ m, a: q.left, z: q.right });
    }
    const k = Math.max(0, ...L.slice(0, -1).map(l => (right - l.z) / (l.z - l.a))); if (k > .04) out.push([+x.dataset.i, k, x.textContent.slice(0, 40)]); x.style.textAlign = '';
  }
  return out; }"""


def make(kind):
    body, heads, pages = (c_book if kind == 'c' else py_book)(); title = {'c': 'C 语言入门教程', 'python': 'Python 基础速查手册'}[kind]; out = f'{W}/{ {"c": "c-tutorial", "python": "python-handbook"}[kind]}.pdf'
    body = re.sub('[⁰¹²³⁴⁵⁶⁷⁸⁹]+', lambda m: '<sup>' + ''.join(str('⁰¹²³⁴⁵⁶⁷⁸⁹'.index(c)) for c in m[0]) + '</sup>', body); s = soup(body); blocks = s.select('.code')
    for i, b in enumerate(blocks): b['id'] = f'k{i}'
    para = s.select('p,li')
    for i, x in enumerate(para): x['data-i'] = i
    cut = set(); tight = set(); tried = set(); lines = [b.get_text().count('\n') + 1 for b in blocks]; fonts(s.get_text() + LIC + title + '目录0123456789第页附' + ''.join(t for _, _, t in heads) + ''.join(t for _, t in pages)); css = sheet(kind, pages)
    def doc(num, probe):
        for i, b in enumerate(blocks): b['class'] = [c for c in b['class'] if c not in ('cut', 'long')] + (['cut'] if i in cut else [])
        for x in s.select('section[id]'): x['class'] = ['tight'] if x['id'][4:] in tight else []
        t = re.sub(r'\{\{(\w+)\}\}', lambda m: str(num.get(m[1], 100)), str(s)); toc = ''.join(f'<a class="t{l}" href="#{i}"><span>{e(whole(x))}</span><b>{num.get(i, 100)}</b></a>' for l, i, x in heads if l)
        return f'<!doctype html><html lang="zh-CN"><head><meta charset="utf-8"><title>{title}</title><style>{css}</style></head><body><div class="cover"><p>{LIC}</p></div><div class="toc{" flat" if kind == "python" else ""}"><h1>目录</h1><div>{toc}</div></div>{t}' + ('<div class="probe">' + ''.join(f'<a href="#k{i}">.</a>' for i in range(len(blocks))) + '</div>' if probe else '') + '</body></html>'
    with sync_playwright() as p:
        b = p.chromium.launch(executable_path=os.environ.get('CHROME') or shutil.which('google-chrome') or shutil.which('chromium')); g = b.new_page(); num = {}; was = {}
        def go(path, probe): open(W + '/book.html', 'w').write(doc(num, probe)); g.goto(f'file://{W}/book.html', wait_until='load'); g.evaluate('document.fonts.ready.then(()=>1)'); g.pdf(path=path, prefer_css_page_size=True, print_background=True, outline=True, tagged=True); return PdfReader(path)
        go(W + '/probe.pdf', False); rag = g.evaluate(RAG); print(kind, '行尾不强行对齐的段落', len(rag), '/', len(para))   # lines that would be pulled apart to reach the margin
        for i, _, _ in rag: para[i]['class'] = para[i].get('class', []) + ['rag']
        for turn in range(24):
            r = go(W + '/probe.pdf', True); D = r.named_destinations; at = {k.lstrip('/'): (r.get_destination_page_number(v) + 1, float(v.top or 0)) for k, v in D.items()}; new = {i: at[i][0] for _, i, _ in heads}; G = gaps(W + '/probe.pdf'); last = len(r.pages) - 1; more = set()
            for pg in range(3, last):
                if G[pg] > .24:   # a code block that did not fit was moved to the next page; let that one break
                    first = [i for i in range(len(blocks)) if at[f'k{i}'][0] == pg + 1 and lines[i] >= 11 and i not in cut]; first = [i for i in first if at[f'k{i}'][1] > 842 * .62 and not any(hp == pg + 1 and hid.startswith('c') for hid, (hp, _) in at.items() if hid in {h for l, h, _ in heads if h.startswith('c') and '-' not in h})]
                    if first: more.add(first[0])
            if new == num and not more:   # a chapter whose last page holds only a few lines is set a little tighter, if that saves the page
                order = [i[4:] for i in (x['id'] for x in s.select('section[id]'))] + ['cc']; size = {a: new[z] - new[a] for a, z in zip(order, order[1:]) if a in new and z in new}
                for a in list(tight):
                    if a in was and size[a] >= was[a]: tight.discard(a); del was[a]; more.add(None); print('   收不下，还原', a)
                for a, z in zip(order, order[1:]):
                    if a in new and z in new and a not in tried and G[new[z] - 1] > .7 and size[a] > 2: tight.add(a); tried.add(a); was[a] = size[a]; more.add(None); print('   收紧', a, '末页空白', round(G[new[z] - 1], 2))
            print(kind, '第', turn + 1, '遍', last, '页，空白超过 24% 的', sum(v > .24 for q, v in G.items() if 2 < q < last), '页，新拆开', len(more)); same = new == num; num = new; cut |= more - {None}
            if same and not more: break
        go(out, False); b.close()
    w = PdfWriter(clone_from=out); w.pages[0].merge_page(PdfReader(f'{HERE}/covers/{kind}.pdf').pages[0], over=False)
    outline(w); w.add_metadata({'/Title': title, '/Author': '', '/Creator': '', '/Producer': ''}); w.write(out); subprocess.run(['qpdf', '--object-streams=generate', '--recompress-flate', '--compression-level=9', '--replace-input', out], check=True); print(out, len(w.pages), '页', os.path.getsize(out) // 1024, 'KB，拆开的代码块', len(cut), '/', len(blocks))
    os.makedirs(REPO + '/pdf', exist_ok=True); shutil.copy(out, REPO + '/pdf'); json.dump(dict(num=num, gaps={k: round(v, 2) for k, v in G.items()}), open(f'{W}/{kind}.json', 'w'))


if __name__ == '__main__':
    for k in sys.argv[2:] or ['c', 'python']: make(k)
