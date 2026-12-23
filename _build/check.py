"""Compare the website and the PDFs with the Markdown, and look for dead links:  python3 check.py <main branch folder> <website folder>"""
import glob, json, os, re, subprocess, sys, unicodedata
from bs4 import BeautifulSoup
import book as B
REPO, OUT = (os.path.abspath(x) for x in sys.argv[1:3]); bad = 0
squeeze = lambda t: re.sub(r'\s', '', t).replace('\ufe0f', '').replace('⚠', '!')


def say(ok, t):
    global bad
    print('ok  ' if ok else 'BAD ', t); bad += not ok


H = {os.path.relpath(f, OUT): BeautifulSoup(open(f).read(), 'lxml') for f in glob.glob(OUT + '/*.html') + glob.glob(OUT + '/c/*.html') + glob.glob(OUT + '/python/*.html') if not f.endswith('/c/index.html')}
# the words and the code of every page
miss = []; lines = codes = 0
for f in sorted(glob.glob(REPO + '/c/*.md')) + [REPO + '/python/README.md']:
    if f.endswith('c/README.md'): continue
    md = re.sub(r'\n## 目录\n.*?(?=\n## <a id="p1">)', '\n', open(f).read(), flags=re.S); u = 'python/index.html' if 'python' in os.path.relpath(f, REPO) else 'c/' + os.path.basename(f)[:-3] + '.html'
    a = H[u].select_one('article'); want = re.findall(r'```(?:c|python|text|bash)\n(.*?)\n```', md, re.S); codes += len(want)
    if want != [c.get_text() for c in a.select('pre code')]: miss.append((u, 'code differs'))
    page = squeeze(a.get_text())
    for p in B.pandoc(re.sub(r'```.*?```', '', md, flags=re.S)).split('\n'):
        t = BeautifulSoup(p, 'lxml').get_text().strip()
        if not t or 'picture' in p or t.startswith(('本章内容：', '每章开头都有一张这样的图', '←', '离线看或打印', '想边看边运行', '不想装软件')): continue
        lines += 1
        if squeeze(t) not in page and not re.match(r'(?:目录|C 语言|上一|下一|回到)', t): miss.append((u, t[:60]))
say(not miss, f'{lines} lines and {codes} code blocks are the same as in the Markdown {miss[:8]}')
# links
ids = {u: {x['id'] for x in d.select('[id]')} for u, d in H.items()}; dead = []; n = 0
data = json.loads(open(OUT + '/data.js').read()[len('window.CPT='):-2]); index = json.loads(open(OUT + '/search.js').read()[len('window.CPT_INDEX='):-2])
L = [(u, x.get('href') or x.get('src')) for u, d in H.items() for x in d.select('a[href],link[href],script[src],img[src]')]
L += [('index.html', x) for x in [f['url'] for f in data['fix'].values()] + [l[0] for b in data['bugs'] for l in b[3]] + [l[0] for r in data['run'].values() for l in r[1]] + [i[0] for i in index]]
for u, h in L:
    if re.match(r'https?:|mailto:|data:', h): continue
    n += 1; p, _, a = h.split('?')[0].partition('#')
    t = (p.replace('/c-python-tutorial/', '', 1) or 'index.html') if p.startswith('/') else os.path.normpath(os.path.join(os.path.dirname(u), p)) if p else u
    if not os.path.exists(f'{OUT}/{t}') or (a and t in ids and a not in ids[t]): dead.append((u, h))
say(not dead, f'{n} links {dead[:8]}')
# PDFs, in the order they are drawn
import print as P
norm = lambda t: re.sub(r'\s|\u200b', '', unicodedata.normalize('NFKC', t)).replace('\ufe0f', '')
for k, f, book in (('c', 'c-tutorial', P.c_book), ('python', 'python-handbook', P.py_book)):
    j = f'{P.W}/{k}.json'
    if not os.path.exists(j): print('     ', f, 'was not made on this machine, skipped'); continue
    num = json.load(open(j))['num']; W = norm(subprocess.run(['pdftotext', '-raw', '-enc', 'UTF-8', '-f', '2', '-x', '0', '-y', '62', '-W', '596', '-H', '780', f'{REPO}/pdf/{f}.pdf', '-'], capture_output=True, text=True).stdout); at = 0; lost = []; n = 0
    for e in P.soup(book()[0]).find_all(['h1', 'h2', 'h3', 'h4', 'p', 'li', 'td', 'th', 'pre']):
        if e.name == 'li' and e.find(['p', 'ul', 'ol', 'pre']): continue
        t = re.sub(r'\{\{(\w+)\}\}', lambda m: str(num[m[1]]), e.get_text())
        for x in t.split('\n') if e.name == 'pre' else [t]:
            if not x.strip(): continue
            n += 1; i = W.find(norm(x), at)
            if i < 0: lost.append(x[:60])
            else: at = i + len(norm(x))
    say(not lost, f'{f}.pdf holds all {n} blocks in order {lost[:5]}')
sys.exit(bool(bad))
