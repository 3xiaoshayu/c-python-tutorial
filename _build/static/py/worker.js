/* Runs one Python example at a time, away from the page. Pyodide is CPython compiled for the browser: https://pyodide.org */
importScripts('pyodide.js');
self.send = s => postMessage(JSON.parse(s));
const SETUP = `
import ast, builtins, js, json, linecache, random, sys, time, traceback, types

class TooMuch(BaseException): pass

class Paper:
    """collects what the program prints and hands it over in small batches"""
    def __init__(self): self.parts, self.size, self.at, self.said = [], 0, 0.0, False
    def put(self, kind, text):
        if not text: return
        if self.size > 20000: raise TooMuch
        self.size += len(text)
        if self.parts and self.parts[-1][0] == kind: self.parts[-1][1] += text
        else: self.parts.append([kind, text])
        if time.time() - self.at > .08: self.flush()
    def flush(self, **more):
        if self.parts or more: js.send(json.dumps(dict(parts=self.parts, **more)))
        self.parts, self.at = [], time.time()

class Pipe:
    encoding = 'utf-8'
    def __init__(self, paper, kind): self.paper, self.kind = paper, kind
    def write(self, text):
        if text: self.paper.said = True
        self.paper.put(self.kind, text); return len(text)
    def flush(self): pass
    def isatty(self): return False

def error(e):
    if isinstance(e, SyntaxError): return ''.join(traceback.format_exception_only(e))
    rows = [f for f in traceback.extract_tb(e.__traceback__) if f.filename == 'main.py']
    return 'Traceback (most recent call last):\\n' + ''.join(traceback.format_list(rows)) + ''.join(traceback.format_exception_only(e))

def place(e):
    """where the red pen goes: line, first and last column, what kind of mark"""
    if isinstance(e, SyntaxError):
        if e.filename != 'main.py' or not e.lineno: return None
        a, b = max(0, (e.offset or 1) - 1), (e.end_offset or 0) - 1
        if e.end_lineno != e.lineno or b <= a: b = a + 1
        if e.msg.startswith("expected ':'"): return [e.lineno, a - 1, a, 'wedge']
        return [e.lineno, 0, 0] if e.msg.startswith(('expected an', 'unexpected indent', 'unindent')) else [e.lineno, a, b]
    rows = [f for f in traceback.extract_tb(e.__traceback__) if f.filename == 'main.py']
    if not rows: return None
    f = rows[-1]; s = linecache.getline('main.py', f.lineno).encode(); a, b = (len(s[:n or 0].decode(errors='replace')) for n in (f.colno, f.end_colno))
    return [f.lineno, a, b, 'ring' if b - a < 24 else 'line'] if f.end_lineno == f.lineno and b > a else [f.lineno, 0, 0]

def run(code, stdin):
    paper = Paper(); lines = stdin.split('\\n')
    while lines and not lines[-1]: lines.pop()
    def read(prompt=''):
        paper.put('o', str(prompt))
        if not lines: raise EOFError('EOF when reading a line')
        paper.put('i', lines[0] + '\\n'); return lines.pop(0)
    linecache.cache['main.py'] = (len(code), None, code.splitlines(True), 'main.py')
    names = {'__name__': '__main__', '__builtins__': builtins}; real = sys.stdout, sys.stderr, builtins.input; random.seed(); more = {}
    sys.stdout, sys.stderr, builtins.input = Pipe(paper, 'o'), Pipe(paper, 'e'), read
    try:
        tree = ast.parse(code, 'main.py'); compile(tree, 'main.py', 'exec')
        for node in tree.body:   # a line that is only an expression also shows its value, the way the comments in the handbook do
            if isinstance(node, ast.Expr) and not isinstance(node.value, ast.Constant):
                value = eval(compile(ast.Expression(node.value), 'main.py', 'eval'), names)
                if value is not None: paper.said = True; more['bare'] = True; paper.put('v', repr(value) + '\\n')
            else: exec(compile(ast.Module([node], []), 'main.py', 'exec'), names)
        if not paper.said:
            more['names'] = [[k, repr(v)[:60]] for k, v in names.items() if not k.startswith('__') and not isinstance(v, (types.ModuleType, types.FunctionType, type))][:12]
    except TooMuch: more['much'] = True
    except SystemExit: pass
    except BaseException as e: more['error'] = error(e); more['at'] = place(e)
    finally: sys.stdout, sys.stderr, builtins.input = real
    paper.flush(done=True, **more)
`;
let py;
const ready = loadPyodide({ indexURL: location.href.replace(/[^/]*$/, '') }).then(p => { py = p; p.runPython(SETUP); postMessage({ ready: true }); }, e => postMessage({ fail: String(e) }));
onmessage = async ({ data }) => { await ready; if (py) py.globals.get('run')(data.code, data.stdin); };
