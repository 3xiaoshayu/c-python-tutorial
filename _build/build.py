"""Build the website from the Markdown of the main branch:  python3 build.py <main branch folder> <output folder>"""
import glob, hashlib, html, itertools, json, os, re, shutil, subprocess, sys
from urllib.parse import quote
from bs4 import BeautifulSoup
from pypdf import PdfReader
import book as B, bugs as G, fixes as F

HERE = os.path.dirname(os.path.abspath(__file__)); REPO, OUT = (os.path.abspath(x) for x in (sys.argv[1:3] if len(sys.argv) > 2 else ('main', 'out')))
BASE = 'https://3xiaoshayu.github.io/c-python-tutorial/'; HUB = 'https://github.com/3xiaoshayu/c-python-tutorial'
e = lambda t: html.escape(t, quote=True)
DESC = dict(re.findall(r'<a href="([\w-]+)\.md">[^<]*</a></td><td>(.*?)</td>', open(REPO + '/c/README.md').read()))
C = [B.Page('c/' + os.path.basename(f), REPO, 'c') for f in sorted(glob.glob(REPO + '/c/*.md')) if not f.endswith('README.md')]; PY = B.Page('python/README.md', REPO, 'python')
for p in C: p.stem = p.path[2:-3]; p.key = {'appendix-cheatsheet': 'a', 'appendix-errors': 'b'}.get(p.stem, p.stem[:2]); p.url = f'c/{p.stem}.html'
PY.stem, PY.key, PY.url = 'index', 'py', 'python/index.html'
STEM = {str(p.num): p.stem for p in C if p.num}
label = lambda p: f'第 {p.num} 章' if p.num else ''
TESTS = json.load(open(HERE + '/tests.json'))     # inputs and right outputs of the exercises
RULES, MISS, RUN = G.rules(C, PY)

# ---------------------------------------------------------------- the questions
FIX = F.items()
for k, f in FIX.items():
    if k == 'py': f['to'], f['url'] = '#p2', 'python/index.html#p2'; continue
    ch, a = f['sec'].split('.')[0], '#s' + f['sec'].replace('.', '-'); f['url'] = f'c/{STEM[ch]}.html{a}'; f['to'] = a if k == ch.zfill(2) else f'{STEM[ch]}.html{a}'; f['sec'] += ' 节'


# ---------------------------------------------------------------- frame around every page
def links(h, p):
    """addresses of the Markdown files -> addresses of the web pages"""
    def go(m):
        u = m[1]
        if re.match(r'https?:|#|mailto:', u): return m[0]
        f, _, a = u.partition('#'); f = f.replace('README.md', 'index.html').replace('.md', '.html'); return f'href="{f}{"#" + a if a else ""}"'
    return B.tidy(re.sub(r'href="([^"]*)"', go, h))


VER = ''
RUNNER = lambda root: f'\n<script src="{root}run.js?{VER}"></script>'
THEME = "(function(){var t;try{t=JSON.parse(localStorage.getItem('cpt.theme'))}catch(e){}document.documentElement.dataset.theme=t||(matchMedia('(prefers-color-scheme: dark)').matches?'dark':'light')})()"


def shell(url, title, desc, body, cls='', root='', page='', extra=''):
    img = BASE + 'img/social.png'; can = BASE + ('' if url == 'index.html' else url.replace('python/index.html', 'python/'))
    return f'''<!doctype html>
<html lang="zh-CN" data-root="{root}"{f' class="{cls.split()[0]}"' if cls.split()[0] in ("c", "py") else ""}>
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>{e(title)}</title>
<meta name="description" content="{e(desc)}">
<link rel="canonical" href="{can}">
<meta property="og:title" content="{e(title)}"><meta property="og:description" content="{e(desc)}"><meta property="og:type" content="website"><meta property="og:url" content="{can}"><meta property="og:image" content="{img}"><meta name="twitter:card" content="summary_large_image">
<meta name="theme-color" content="#fdfefc" media="(prefers-color-scheme: light)"><meta name="theme-color" content="#17251f" media="(prefers-color-scheme: dark)">
<link rel="icon" href="{root}img/icon.svg" type="image/svg+xml"><link rel="apple-touch-icon" href="{root}img/icon.png">
<link rel="preload" href="{root}fonts/song.woff2" as="font" type="font/woff2" crossorigin>
<script>{THEME}</script>
<link rel="stylesheet" href="{root}site.css?{VER}">
</head>
<body class="{cls.split()[-1]}"{f' data-page="{page}"' if page else ''}>
<a class="skip" href="#main">跳到正文</a>
{body}
<script src="{root}data.js?{VER}"></script>
<script src="{root}site.js?{VER}"></script>{extra}
</body>
</html>
'''


def top(root, menu=False, home=False):
    left = '<nav class="first" aria-label="两本教程"><a href="c/00-getting-started.html">C 语言</a><a href="python/index.html">Python</a></nav>' if home else f'<a class="brand" href="{root}index.html">C / Python 入门教程</a>'
    return (f'<header class="top">{"<button class=menu type=button aria-expanded=false aria-controls=side>目录</button>" if menu else ""}{left}'
            f'<button class="find" type="button"><span>搜索</span><kbd>/</kbd></button><nav aria-label="工具">{tools(root)}</nav></header>')


tools = lambda root: f'<a href="{root}index.html#try">写代码</a><a href="{root}fix.html">批改练习</a><a href="{root}index.html#bug">报错查询</a><button class="theme" type="button">深色</button><a href="{HUB}">GitHub</a>'


FOOT = lambda root, where='': (f'<footer class="foot"><p>内容采用 <a href="https://creativecommons.org/licenses/by-nc-sa/4.0/deed.zh-hans">CC BY-NC-SA 4.0</a> 许可：可以转发和修改，要注明出处，不能用于商业用途，修改后的版本用同样的许可发布。例题代码随便用。</p>'
                     f'<p>写错了、看不懂，在 <a href="{HUB}/issues/new?template=error.yml{"&amp;where=" + quote(where) if where else ""}">GitHub 上告诉作者</a>，填一张小表就行。字体见<a href="{root}fonts/LICENSE.txt">授权说明</a>。</p></footer>')


def bug(level='h2', root=''):
    t = [("hello.c:4:17: error: expected ';' before 'return'", '少了分号'), ("hello.c:5:12: warning: format '%d' expects argument of type 'int *', but argument 2 has type 'int' [-Wformat=]", 'scanf 警告'), ('Traceback (most recent call last):\n  File "a.py", line 2, in <module>\n    print(age + 1)\nTypeError: can only concatenate str (not "int") to str', 'Python 报错'), ('Process exited after 1.03 seconds with return value 3221225477', '运行时闪退')]
    return (f'<div class="bug"><label for="err">把报错整段粘进来。gcc、Dev-C++、Visual Studio 和 Python 的常见报错都认得，中文的也行。</label><textarea id="err" spellcheck="false" autocapitalize="off" autocomplete="off" placeholder="hello.c:4:17: error: …"></textarea>'
            f'<p class="tries">没有现成的？试试 {"".join(f"<button type=button class=quiet data-try={chr(34)}{e(a)}{chr(34)}>{b}</button>" for a, b in t)}</p><div class="found" aria-live="polite"></div></div>')


# what stands in the two boxes at first: each has one typical mistake, so that the first click shows what happens
PADS = [('c', 'C', '#include <stdio.h>\n\nint main(void) {\n    int age;\n    scanf("%d", &age);\n    printf("明年你 %d 岁\\n", age + 1)\n    return 0;\n}', '18'),
        ('python', 'Python', 'age = input()\nprint("明年你", age + 1, "岁")', '18')]


def pads():
    tab = lambda i, k, name: f'<button type="button" role="tab" id="tab-{k}" aria-controls="pad-{k}" aria-selected="{"false" if i else "true"}"{" tabindex=-1" if i else ""}>{name}</button>'
    box = lambda i, k, code, inp: f'<div class="pad{" py" if i else ""}" id="pad-{k}" role="tabpanel" aria-labelledby="tab-{k}"{" hidden" if i else ""}><div class="code {k} mine" data-kind="{"py" if i else "full"}" data-key="pad-{k}" data-in="{inp}"><pre><code>{B.paint(code, k)}</code></pre></div></div>'
    return ('<p>不用装软件，点“运行”就能看到结果。<span class="demo">现在这段有一处错，运行一下，看红笔怎么批改；改对了再运行一次。</span></p>'
            f'<div class="tabs" role="tablist" aria-label="用哪种语言">{"".join(tab(i, k, n) for i, (k, n, _, _) in enumerate(PADS))}</div>{"".join(box(i, k, c, t) for i, (k, _, c, t) in enumerate(PADS))}')


def heading(s, tag='h2'):
    n = f'<span class="no">{s["num"]}</span> ' if s['num'] else ''; full = (s['num'] + ' ' if s['num'] else '') + s['title']
    return f'<{tag} id="{s["id"]}" data-t="{e(full)}">{n}{e(s["title"])}<a class="to" href="#{s["id"]}" aria-label="本节链接">#</a></{tag}>'


def side(p):
    root = '../'
    if p.kind == 'c':
        li = lambda q: f'<li><a href="{q.stem}.html"{" aria-current=page" if q is p else ""}{f" data-ch={q.key}" if q.num else ""}{"" if q.num else " class=plain"}>{f"<i>{q.num}</i>" if q.num else ""}<span>{e(q.name)}</span></a></li>'
        L = f'<p class="count" hidden></p><ul>{li(C[0])}</ul>'
        for a, b, r in B.PARTS: L += f'<h2>{a}　{b}</h2><ol>{"".join(li(q) for q in C if q.num in r)}</ol>'
        L += f'<h2>附录</h2><ul>{"".join(li(q) for q in C if q.key in "ab")}</ul>'; front = '<b>C 语言</b><span>入门教程</span>'; other = f'<a href="{root}python/index.html">Python 手册</a>，<a href="{root}pdf/c-tutorial.pdf">下载 PDF</a>'
    else:
        it = lambda s: f'<li><a href="#{s["id"]}"{"" if s["num"].isdigit() else " class=plain"}>{f"<i>{s[chr(110)+chr(117)+chr(109)]}</i>" if s["num"].isdigit() else ""}<span>{"" if s["num"].isdigit() else s["num"] + "　"}{e(s["title"])}</span></a></li>'
        g = [('基础', 1, 7), ('流程控制', 8, 11), ('数据和函数', 12, 17), ('工具', 18, 21)]; L = ''.join(f'<h2>{t}</h2><ol>{"".join(it(s) for s in p.sections if s["num"].isdigit() and a <= int(s["num"]) <= z)}</ol>' for t, a, z in g)
        L += f'<h2>附录</h2><ul>{"".join(it(s) for s in p.sections if not s["num"].isdigit())}</ul>'; front = '<b>Python</b><span>基础速查手册</span>'; other = f'<a href="{root}c/00-getting-started.html">C 语言教程</a>，<a href="{root}pdf/python-handbook.pdf">下载 PDF</a>'
    return f'<aside class="side" id="side"><a class="front" href="{root}index.html" aria-label="回到首页">{front}</a><nav aria-label="目录">{L}</nav><p class="books">{other}</p><div class="more">{tools(root)}</div></aside><button class="shade" type="button" aria-label="收起目录"></button>'


def opener(p):
    if p.key == 'b': return bug()
    if p.key == '09':
        alt = re.sub(r'^红笔圈题目：', '老师圈题目：', F.FIGS['09']['alt']); return f'<a class="pic" style="display:block" href="#s9-1"><img class="day" src="../img/09.svg" width="880" height="262" alt="{e(alt)}"><img class="night" src="../img/09-dark.svg" width="880" height="262" alt=""></a>'
    f = FIX[p.key]; return f'<div data-fix="{p.key}"><noscript><p>{e(f["ask"])}写成 <code>{e(f["bad"].strip())}</code> 不对。{e(f["why"])}</p></noscript></div>'


def exercises(p, body):
    """a place to write under every exercise; where the text already shows a program to repair, that one is marked"""
    L = 'c' if p.kind == 'c' else 'python'
    for x in list(body):
        m = re.match(r'练习 (\d+)：' if p.kind == 'c' else r'(\d+)\. ', x.get_text()) if getattr(x, 'name', None) == 'p' else None; key = m and f'{p.key}-{m[1]}'
        if key not in TESTS: continue
        answer = x.find_next_sibling('details'); box = next((y for y in itertools.takewhile(lambda y: y is not answer, x.next_siblings) if L in getattr(y, 'attrs', {}).get('class', [])), None)
        if not box: box = BeautifulSoup('', 'html.parser').new_tag('div'); box['class'] = 'own'; box['data-lang'] = L; body.insert(body.index(answer), box)
        box['data-key'] = key; box['data-tests'] = json.dumps(TESTS[key], ensure_ascii=False, separators=(',', ':'))
        x['class'] = ['ex', *(c for c in x.get('class') or [] if c != 'ex')]
        for c in answer.select('.code.' + L):
            if TESTS[key] and TESTS[key][0][0] and not c.get('data-in'): c['data-in'] = TESTS[key][0][0]
    return body


def page(p):
    toc = ''.join(f'<li><a href="#{s["id"]}">{(s["num"] + " ") if s["num"] else ""}{e(s["title"])}</a></li>' for s in p.sections)
    h = f'<h1>{f"<small>第 {p.num} 章</small>" if p.num else ""}{e(p.name)}</h1>'
    if p.kind == 'python': h += links(B.out(p.intro), p) + '<p class="lead"><strong class="tag">不装也能试</strong>：点代码旁边的“运行”，结果就出在下面。代码可以直接改，改坏了点“还原”。</p>' + opener(p)
    else:
        if p.key == '00': h += '<p class="lead"><strong class="tag">不装软件也能学</strong>：点代码旁边的“运行”，编译和运行都在这个网页里完成，结果就出在下面。代码可以直接改；每章的练习也能在网页里写，写完有红笔批改。</p><p>每章开头都有一道这样的题：代码里藏着一个典型错误，点中它，红笔就会批改给你看。还没学到的，直接看答案也行。</p>'
        for x in p.soup.find_all('li') if p.key == '00' else []:   # the Markdown sends people here; here they already are
            if x.get_text().startswith('不想装软件'): x.clear(); x.append(BeautifulSoup('<b><strong>不想装软件</strong>：就在这个网页里运行，点代码旁边的“运行”。想写别的，用<a href="../index.html#try">首页的代码框</a>。</b>', 'html.parser').b); x.b.unwrap()
        h += opener(p) + links(B.out(p.intro), p)
    if p.kind == 'c' and len(p.sections) > 2: h += f'<details class="toc-m"><summary>{"本章" if p.num else "本页"}内容</summary><ul>{toc}</ul></details>'
    for s in p.sections:
        h += heading(s)
        if s['id'] == 'pc': h += bug()
        h += links(B.out(exercises(p, s['body']) if s['id'] in ('exercises', 'pd') else s['body']), p)
    if p.num: h += f'<div class="finish"><button type="button" data-ch="{p.key}" aria-pressed="false"><span class="box"></span>这一章学完了</button><p></p></div>'
    if p.kind == 'c':
        i = C.index(p); a, z = (C[i - 1] if i else None), (C[i + 1] if i + 1 < len(C) else None); nm = lambda q: (label(q) + ' ' if q.num else '') + e(q.name)
        h += '<nav class="pager" aria-label="上一章和下一章">' + (f'<a rel="prev" href="{a.stem}.html"><span>{"上一章" if a.num and p.num else "上一篇"}</span>{nm(a)}</a>' if a else '') + (f'<a rel="next" href="{z.stem}.html"><span>{"下一章" if z.num and p.num else "下一篇"}</span>{nm(z)}</a>' if z else '') + '</nav>'
    right = f'<aside class="toc" aria-label="本页内容"><div><b>{"本章内容" if p.num else "本页内容"}</b><ul>{toc}</ul></div></aside>' if p.kind == 'c' else ''
    bookname = 'C 语言入门教程' if p.kind == 'c' else 'Python 基础速查手册'; t = f'{label(p)} {p.name}'.strip(); first = re.sub(r'\s+', ' ', '、'.join(s['title'] for s in p.sections if s['title'] != '本章练习'))[:110]
    desc = (f'{t}：{first}。每节配一道小例题，写错了会怎样也写清楚。' if p.kind == 'c' else 'Python 基础语法速查：21 个知识点，每个都讲写法、常见用法、易错和什么时候用，附报错对照表和 12 道自测题。')
    b = f'{side(p)}<div class="page">{top("../", menu=True)}<main id="main"><article>{h}</article>{right}</main>{FOOT("../", ("C " if p.kind == "c" else "") + p.title)}</div>'
    return shell(p.url, f'{t}｜{bookname}' if p.kind == 'c' else bookname, desc, b, ('c' if p.kind == 'c' else 'py') + ' book', '../', p.url, RUNNER('../') if p.soup.select('.code.python, .code.c') else '')


# ---------------------------------------------------------------- front page, exercise sheet, not found
def home():
    n = {k: len(PdfReader(f'{REPO}/pdf/{k}.pdf').pages) for k in ('c-tutorial', 'python-handbook')}
    row = lambda p: f'<li><a href="{p.url}"{f" data-ch={p.key}" if p.num else " class=plain"}>{f"<i>{p.num}</i>" if p.num else ""}<span>{e(p.name)}</span></a></li>'
    parts = ''.join(f'<div><h3>{a}　{b}</h3><ul>{"".join(row(p) for p in C if p.num in r)}</ul>{"" if i else ""}</div>' for i, (a, b, r) in enumerate(B.PARTS))
    parts = parts.replace('</ul></div>', '</ul></div>'); ap = ''.join(row(p) for p in C if p.key in 'ab'); parts = parts[::-1].replace('</ul></div>'[::-1], f'{ap}</ul></div>'[::-1], 1)[::-1]
    g = [('基础', 1, 7), ('流程控制、数据和函数', 8, 17), ('工具和附录', 18, 99)]; no = lambda s: int(s['num']) if s['num'].isdigit() else 50
    py = ''.join(f'<div><h3>{t}</h3><ul>' + ''.join(f'<li><a href="python/index.html#{s["id"]}"{"" if s["num"].isdigit() else " class=plain"}>{("<i>" + s["num"] + "</i>") if s["num"].isdigit() else ""}<span>{"" if s["num"].isdigit() else s["num"] + "　"}{e(s["title"])}</span></a></li>' for s in PY.sections if a <= no(s) <= z) + '</ul></div>' for t, a, z in g)
    b = f'''{top('', home=True)}
<main id="main">
<div class="hero">
<h1>C / Python 入门教程</h1>
<p class="sub">一节只讲一件事，写错了会怎样也写给你看。</p>
<div id="hero"><noscript><p>打开 JavaScript，就能在这里点出代码里的错误，看红笔批改。教程正文不需要它。</p></noscript></div>
</div>
<section class="start">
<h2>选一本开始</h2>
<p class="back" hidden></p>
<div class="vols">
<div class="vol"><a class="pic1" href="c/00-getting-started.html"><img src="img/cover-c.png" width="420" height="594" alt="C 语言入门教程的封面"></a><div><h3>没学过编程</h3><p>从第一行代码讲到指针和结构体，20 章、143 个小节。代码在网页里就能改、能运行；57 道练习都带答案，写代码的题当场批改。</p><p class="count" hidden></p><div class="go"><a class="btn main" href="c/00-getting-started.html">开始读</a><a href="pdf/c-tutorial.pdf">PDF，{n['c-tutorial']} 页</a></div></div></div>
<div class="vol"><a class="pic1" href="python/index.html"><img src="img/cover-python.png" width="420" height="594" alt="Python 基础速查手册的封面"></a><div><h3>学过一点 Python</h3><p>21 个知识点，每个都讲写法、用法和易错。代码在网页里就能改、能运行；最后有 12 道自测题，写完当场批改。</p><div class="go"><a class="btn main" href="python/index.html">翻开手册</a><a href="pdf/python-handbook.pdf">PDF，{n['python-handbook']} 页</a></div></div></div>
</div>
</section>
<section id="try"><h2>在这里写代码</h2>{pads()}</section>
<section id="bug"><h2>程序报错看不懂</h2>{bug()}</section>
<section><h2>全部目录</h2>
<h3 class="name">C 语言入门教程</h3><div class="parts">{parts}</div>
<h3 class="name">Python 基础速查手册</h3><div class="parts py">{py}</div>
</section>
</main>
{FOOT('')}'''
    return shell('index.html', 'C / Python 入门教程：一节只讲一件事，写错了会怎样也写给你看', '写给零基础的中文编程教程。C 语言 20 章 143 节，57 道练习带答案；Python 21 个知识点速查。代码直接在网页里运行，写错了有红笔批改，报错能查。', b, 'home', extra=RUNNER(''))


def fixpage():
    b = f'''{top('')}
<main id="main"><div class="sheetlist">
<h1>批改练习</h1>
<p>当一回老师。下面每行代码都有一处不对，点出来，红笔会写上为什么错、该怎么改。都是教程里讲过的典型错误，不会的点进那一节看。</p>
<div class="score"><p aria-live="polite">共 {len(FIX)} 题</p><button type="button" class="quiet" hidden>擦掉重做</button></div>
<div id="all"><noscript><p>这一页要打开 JavaScript 才能做。</p></noscript></div>
</div></main>
{FOOT('')}'''
    return shell('fix.html', '批改练习｜C / Python 入门教程', f'{len(FIX)} 行有错的代码，点出错在哪，看红笔批改。都是 C 和 Python 初学者最常犯的错误。', b, 'fixes')


def missing():
    b = f'''{top('/c-python-tutorial/')}
<main id="main"><div class="sheetlist"><h1>没有这一页</h1><p>地址可能写错了，或者这一页改了名字。</p><p><a class="btn main" href="/c-python-tutorial/">回到首页</a></p></div></main>'''
    return shell('404.html', '没有这一页｜C / Python 入门教程', '页面不存在', b, 'fixes', '/c-python-tutorial/')


# ---------------------------------------------------------------- search
def index():
    o = []
    for p in C + [PY]:
        name = 'C ' + label(p) if p.num else ('C 语言' if p.kind == 'c' else 'Python')
        o.append([p.url, name if not p.num else 'C 语言', (label(p) + ' ' + p.name).strip(), (B.text(p.intro) + '\n' + '，'.join(s['title'] for s in p.sections)).strip()])
        for s in p.sections:
            tt = (s['num'] + ' ' if s['num'] else '') + s['title'] if p.num or p.kind == 'python' else f'{p.name}：{s["title"]}'
            if s['title'] == '本章练习':   # one entry per exercise
                for i, q in enumerate(re.split(r'\n(?=练习 \d+：)', B.text(s['body']))):
                    m = re.match(r'练习 (\d+)：', q)
                    if m: o.append([p.url + '#' + s['id'], name, f'练习 {m[1]}', q[m.end():]])
            else: o.append([p.url + '#' + s['id'], name, tt, B.text(s['body'])])
    return o


# ---------------------------------------------------------------- fonts
def fonts(pages):
    song = set('C / Python 入门教程 语言基础速查手册得0123456789'); hand = set('订正补上易错')
    for h in pages:
        s = BeautifulSoup(h, 'lxml')
        for x in s.select('h1,h2,h3,.front,.brand,.finish button'): song |= set(x.get_text())
    for f in FIX.values(): hand |= set(f['note'] + f['lab'])
    d = OUT + '/fonts'; os.makedirs(d, exist_ok=True); N = HERE + '/node_modules/'
    def cut(src, chars, name): subprocess.run(['pyftsubset', src, '--text=' + ''.join(sorted(c for c in chars if c.isprintable())), f'--output-file={d}/{name}.woff2', '--flavor=woff2', '--layout-features=kern', '--no-hinting'], check=True)
    cut(N + '@expo-google-fonts/noto-serif-sc/900Black/NotoSerifSC_900Black.ttf', song | set(map(chr, range(32, 127))), 'song'); cut(N + '@expo-google-fonts/long-cang/400Regular/LongCang_400Regular.ttf', {c for c in hand if ord(c) > 126}, 'hand')
    cut(N + '@fontsource/caveat/files/caveat-latin-700-normal.woff2', set(map(chr, range(33, 127))), 'hand-latin'); shutil.copy(N + '@fontsource/ibm-plex-mono/files/ibm-plex-mono-latin-500-normal.woff2', d + '/mono.woff2')
    lic = '这个网站用到的字体，都按 SIL Open Font License 1.1 授权，这里只截取了页面用到的字。\n\nsong.woff2        Noto Serif SC Black\nhand.woff2        Long Cang（龙藏体）\nhand-latin.woff2  Caveat Bold\nmono.woff2        IBM Plex Mono Medium\n\n'
    for n, f in (('Noto Serif SC', '@expo-google-fonts/noto-serif-sc/LICENSE_FONT'), ('Long Cang', '@expo-google-fonts/long-cang/LICENSE_FONT'), ('Caveat', '@fontsource/caveat/LICENSE'), ('IBM Plex Mono', '@fontsource/ibm-plex-mono/LICENSE')): lic += f'{"=" * 70}\n{n}\n{"=" * 70}\n{open(N + f).read().strip()}\n\n'
    open(d + '/LICENSE.txt', 'w').write(lic); print('字体', {f: os.path.getsize(f'{d}/{f}') // 1024 for f in sorted(os.listdir(d))}, '宋体用字', len(song))


if __name__ == '__main__':
    for d in ('c', 'python', 'img', 'pdf', 'fonts', 'py', 'cc'): shutil.rmtree(f'{OUT}/{d}', ignore_errors=True)
    for x in [f for e in ('html', 'js', 'css', 'xml', 'txt') for f in glob.glob(f'{OUT}/*.{e}')]: os.remove(x)
    for d in ('c', 'python', 'img', 'pdf'): os.makedirs(f'{OUT}/{d}', exist_ok=True)
    data = 'window.CPT=' + json.dumps(dict(fix=FIX, bugs=RULES, run=RUN), ensure_ascii=False, separators=(',', ':')) + ';\n'; idx = 'window.CPT_INDEX=' + json.dumps(index(), ensure_ascii=False, separators=(',', ':')) + ';\n'
    VER = hashlib.sha1((data + idx + ''.join(hashlib.sha1(open(f, 'rb').read()).hexdigest() for f in sorted(glob.glob(HERE + '/static/**/*.*', recursive=True)))).encode()).hexdigest()[:8]
    P = {p.url: page(p) for p in C + [PY]}; P['index.html'] = home(); P['fix.html'] = fixpage(); P['404.html'] = missing()
    for u, h in P.items(): open(f'{OUT}/{u}', 'w').write(h)
    open(OUT + '/c/index.html', 'w').write(f'<!doctype html><html lang="zh-CN"><meta charset="utf-8"><title>C 语言入门教程</title><link rel="icon" href="../img/icon.svg" type="image/svg+xml"><link rel="canonical" href="{BASE}c/00-getting-started.html"><meta http-equiv="refresh" content="0;url=00-getting-started.html"><a href="00-getting-started.html">C 语言入门教程</a></html>\n')
    open(OUT + '/data.js', 'w').write(data); open(OUT + '/search.js', 'w').write(idx)
    for f in glob.glob(HERE + '/static/*.*'): shutil.copy(f, OUT)
    R = HERE + '/node_modules/pyodide/'; os.makedirs(OUT + '/py', exist_ok=True)   # Python for the browser, unchanged; only the list of extra packages is left out
    for f in ('pyodide.js', 'pyodide.asm.js', 'pyodide.asm.wasm', 'python_stdlib.zip'): shutil.copy(R + f, OUT + '/py')
    lock = json.load(open(R + 'pyodide-lock.json')); lock['packages'] = {}; json.dump(lock, open(OUT + '/py/pyodide-lock.json', 'w')); shutil.copy(HERE + '/static/py/worker.js', OUT + '/py')
    open(OUT + '/py/LICENSE.txt', 'w').write(f'pyodide.js, pyodide.asm.js, pyodide.asm.wasm, python_stdlib.zip\n\nPyodide {json.load(open(R + "package.json"))["version"]}，MPL 2.0 许可，源码在 https://github.com/pyodide/pyodide\n其中的 Python {lock["info"]["python"]} 按 PSF 许可发布，源码在 https://github.com/python/cpython\n这几个文件没有改动。\n')
    shutil.copytree(HERE + '/static/cc', OUT + '/cc')   # the C compiler; cc/build.sh makes it
    fonts(P.values())
    for f in ('cover-c.png', 'cover-python.png'): shutil.copy(f'{REPO}/assets/{f}', OUT + '/img')
    for f in ('09.svg', '09-dark.svg'): shutil.copy(f'{REPO}/assets/c/{f}', OUT + '/img')
    for f in glob.glob(HERE + '/img/*'): shutil.copy(f, OUT + '/img')
    for f in glob.glob(REPO + '/pdf/*.pdf'): shutil.copy(f, OUT + '/pdf')
    open(OUT + '/.nojekyll', 'w').close(); urls = [u for u in P if u != '404.html']
    open(OUT + '/sitemap.xml', 'w').write('<?xml version="1.0" encoding="UTF-8"?>\n<urlset xmlns="http://www.sitemaps.org/schemas/sitemap/0.9">\n' + ''.join(f'<url><loc>{BASE}{"" if u == "index.html" else u.replace("python/index.html", "python/")}</loc></url>\n' for u in urls) + '</urlset>\n'); open(OUT + '/robots.txt', 'w').write(f'User-agent: *\nAllow: /\nSitemap: {BASE}sitemap.xml\n')
    print(len(P), '个页面；搜索条目', idx.count('],[') + 1, f'{len(idx.encode()) // 1024} KB；网页最大', max((len(h.encode()) // 1024, u) for u, h in P.items()))
