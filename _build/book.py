"""Turn the Markdown of the repository into typeset HTML. The website and the PDF both start from here."""
import html, json, os, re, subprocess
from bs4 import BeautifulSoup, NavigableString
from pygments.lexers import CLexer, PythonLexer
from pygments.token import Token as T

HERE = os.path.dirname(os.path.abspath(__file__))
KINDS = json.load(open(HERE + '/code_kinds.json'))     # which C fragments compile once #include and main are added
INPUTS = {**json.load(open(HERE + '/py_inputs.json')), **json.load(open(HERE + '/c_inputs.json'))}     # sample input for the examples that read some
PARTS = [('第一部分', '基础', range(1, 10)), ('第二部分', '进阶', range(10, 16)), ('第三部分', '指针和结构体', range(16, 21))]


def pandoc(md): return subprocess.run(['pandoc', '-p', '-f', 'gfm', '-t', 'html', '--no-highlight', '--wrap=none'], input=md, capture_output=True, text=True, check=True).stdout


# ---------------------------------------------------------------- code
def css(tok, val):
    if tok in T.Comment.Preproc or tok in T.Comment.PreprocFile: return 'p'
    if tok in T.Comment: return 'c'
    if tok in T.Literal.String: return 's'
    if tok in T.Keyword or tok in T.Operator.Word: return 'k'
    if tok in T.Literal.Number: return 'n'
    return ''


def paint(code, lang):
    """syntax colours as short spans; the text itself is untouched"""
    lx = {'c': CLexer(stripnl=False, ensurenl=False), 'python': PythonLexer(stripnl=False, ensurenl=False)}.get(lang)
    if not lx: return html.escape(code, quote=False)
    out = []; last = None
    for tok, val in lx.get_tokens(code):
        k = css(tok, val)
        if k == 'k' and lang == 'c' and val == 'NULL': k = ''
        if out and last == k: out[-1][1] += val
        else: out.append([k, val]); last = k
    lines = [[]]   # Chinese in front of a trailing comment is set exactly two columns wide, so the comments line up
    for k, v in out:
        for i, part in enumerate(v.split('\n')):
            if i: lines.append([])
            if part: lines[-1].append((k, part))
    def put(k, v, grid):
        v = html.escape(v, quote=False)
        if grid and k != 'c': v = re.sub(WIDE, lambda m: f'<b class="z" style="--z:{len(m[0])}">{m[0]}</b>', v)
        return f'<i class="{k}">{v}</i>' if k else v
    s = '\n'.join(''.join(put(k, v, len(L) > 1 and L[-1][0] == 'c' and any(re.search(WIDE, w) for q, w in L if q != 'c')) for k, v in L) for L in lines)
    assert BeautifulSoup(f'<pre>{s}</pre>', 'html.parser').get_text() == code, code[:80]
    return s


WIDE = '[\u2014\u2026\u2103\u3000-\u303f\u4e00-\u9fff\uff00-\uffef]+'


def frag(html_text): return BeautifulSoup(html_text, 'html.parser')


# ---------------------------------------------------------------- one page
class Page:
    """title, optional chapter number, introduction and sections"""
    def __init__(s, path, root, kind):
        s.path, s.kind = path, kind; md = open(f'{root}/{path}').read()
        md = re.sub(r'\n<p>\n<a href="[^"]*"><picture>\n.*?</picture></a>\n</p>\n', '\n', md, flags=re.S)
        if kind == 'c':
            md = md.rsplit('\n---\n', 1)[0] + '\n'; md = re.sub(r'\n本章内容：\n\n(?:- .*\n)+', '\n', md); md = re.sub(r'\n每章开头都有一张这样的图：.*\n', '\n', md)
        else:
            md = re.sub(r'^<a href="#p1"><img .*?</a>\n+', '', md); md = re.sub(r'\n\*\*离线看或打印\*\*.*?\n\n<br clear="right">\n', '\n', md, flags=re.S); md = re.sub(r'\n## 目录\n.*?(?=\n## <a id="p1">)', '\n', md, flags=re.S)
        s.soup = BeautifulSoup(pandoc(md), 'lxml').body; s.shape()

    def shape(s):
        b = s.soup
        for t in b.find_all(['h1', 'h2', 'h3', 'h4']):
            a = t.find('a', id=True)
            if a: t['id'] = a['id']; a.decompose()
            elif t.get('id'): del t['id']
        for pre in b.find_all('pre'): s.code(pre)
        for t in b.find_all('table'):
            w = BeautifulSoup('', 'html.parser').new_tag('div'); w['class'] = 'table'; t.wrap(w)
            for x in t.find_all(['col', 'colgroup']): x.decompose()
        s.leads(); s.traps(); s.hot()
        h1 = b.find('h1'); s.title = h1.get_text(); h1.decompose()
        m = re.match(r'第 (\d+) 章 (.*)', s.title); s.num = int(m[1]) if m else None; s.name = m[2] if m else s.title
        s.intro = []; s.sections = []; cur = s.intro
        for e in list(b.children):
            if getattr(e, 'name', None) == 'h2':
                t = e.get_text(); m = re.match(r'(\d+\.\d+|\d+|附录 [A-E]) (.+)$', t); sec = dict(id=e.get('id') or f'h{len(s.sections) + 1}', num=m[1] if m else '', title=m[2] if m else t, body=[]); s.sections.append(sec); cur = sec['body']; continue
            cur.append(e)

    def code(s, pre):
        c = pre.find('code'); t = c.get_text().rstrip('\n'); lang = (pre.get('class') or [''])[0]; soup = BeautifulSoup('', 'html.parser')
        f = soup.new_tag('div'); f['class'] = ['code', {'text': 'out', 'bash': 'sh'}.get(lang, lang)]
        if lang == 'c':
            k = KINDS.get(t) or dict(kind='full' if re.search(r'\bint main\b', t) and '#include' in t else 'none', inc=[])
            f['data-kind'] = k['kind']
            if k['kind'] == 'frag': f['data-inc'] = ' '.join(k['inc'])
        elif lang == 'python': f['data-kind'] = 'py'
        if t in INPUTS: f['data-in'] = INPUTS[t]
        f.append(frag(f'<pre><code>{paint(t, lang)}</code></pre>').pre.extract()); pre.replace_with(f)   # parsed inside <pre> so that spaces survive
        n = t.count('\n') + 1
        if n > 16: f['class'].append('long')

    def leads(s):
        """the bold words that open a paragraph: 规则, 写法, 例题 …"""
        for p in s.soup.find_all('p'):
            st = p.contents[0] if p.contents else None
            if getattr(st, 'name', None) == 'strong' and len(p.contents) > 1 and isinstance(p.contents[1], NavigableString) and p.contents[1].startswith('：') and len(st.get_text()) <= 14:
                st['class'] = 'tag'; p['class'] = 'lead'; t = st.get_text()
                if t.startswith('练习'): p['class'] = ['lead', 'ex']
                if t == '易错': st['class'] = ['tag', 'hand']; p['class'] = ['lead', 'trap-1']

    def hot(s):
        """⚠️ in the source marks the mistakes made most often; on paper the teacher writes a red exclamation mark"""
        for li in s.soup.find_all('li'):
            t = li.contents[0] if li.contents else None
            if isinstance(t, NavigableString) and t.startswith('⚠'):
                t.replace_with(t[1:].lstrip('\ufe0f').lstrip()); m = BeautifulSoup('', 'html.parser').new_tag('b'); m['class'] = 'hot'; m['title'] = '特别容易错'; m.string = '!'; li.insert(0, m)

    def traps(s):
        """易错 and everything that belongs to it stand together beside a red margin line"""
        for p in s.soup.find_all('p', class_='trap-1'):
            w = BeautifulSoup('', 'html.parser').new_tag('div'); w['class'] = 'trap'; take = []; e = p.find_next_sibling()
            if e is not None and p.get_text().rstrip().endswith('：'):
                if e.name in ('ul', 'ol'): take = [e]
                elif 'code' in (e.get('class') or []):
                    take = [e]; n = e.find_next_sibling()
                    if n is not None and n.name == 'p' and 'lead' not in (n.get('class') or []): take.append(n)
            p['class'] = 'lead'; p.wrap(w)
            for x in take: w.append(x.extract())


def tidy(h):
    """short pieces of code stay on one line: class n always, class m where there is room"""
    w = lambda t: sum(2 if ord(x) > 0x2e7f else 1 for x in html.unescape(t))
    def go(m, cell):
        k = 'n' if w(m[1]) <= (16 if cell else 12) else 'm' if w(m[1]) <= 24 and not cell else ''; return f'<code class="{k}">{m[1]}</code>' if k else m[0]
    return ''.join(re.sub(r'(?<!<pre>)<code>([^<]*)</code>', lambda m: go(m, x.startswith('<td')), x) for x in re.split(r'(<td.*?</td>)', h, flags=re.S))


def out(nodes): return ''.join(str(n) for n in nodes)
def text(nodes): return re.sub(r'[ \t]*\n\s*', '\n', ''.join(n.get_text() if hasattr(n, 'get_text') else str(n) for n in nodes)).strip()
