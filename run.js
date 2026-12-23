/* Run the code in the page, change it, see what a mistake looks like, do the exercises and have them marked.
   Python runs in Pyodide (py/), C in a compiler of its own (cc/); both work in a worker, so the page stays usable. */
(() => { 'use strict';
if (!window.Worker || !window.WebAssembly) return;
const D = document, { el, store, ink, whole, tools, place, diagnose, where } = window.CPT, FAULTS = window.CPT.run, $ = (s, r = D) => r.querySelector(s), $$ = (s, r = D) => [...r.querySelectorAll(s)];
const HOME = D.documentElement.dataset.root || '', VER = D.currentScript.src.split('?')[1] || '', LIMIT = 10;

const LANG = {
  python: { worker: 'py/worker.js', name: 'Python', size: '约 6 MB', reads: /\binput\s*\(/, keys: '键盘输入，一行对应一个 input()', opens: /:\s*(#.*)?$/, signs: [...`()[]:,"'=+-*/%<>!{}#_`],
    words: /^(?:False|None|True|and|as|assert|async|await|break|class|continue|def|del|elif|else|except|finally|for|from|global|if|import|in|is|lambda|nonlocal|not|or|pass|raise|return|try|while|with|yield)$/,
    token: /(#.*)|((?:[rbfu]{0,2})(?:"""[\s\S]*?(?:"""|$)|'''[\s\S]*?(?:'''|$)|"(?:\\.|[^"\\\n])*(?:"|(?=\n)|$)|'(?:\\.|[^'\\\n])*(?:'|(?=\n)|$)))|([A-Za-z_\u4e00-\u9fff][\w\u4e00-\u9fff]*)|(\d[\w.]*)/gi },
  c: { worker: 'cc/worker.js', name: 'C 编译器', size: '约 0.2 MB', reads: /\b(?:scanf|getchar|gets|fgets|f?getc|getline)\s*\(/, keys: '键盘输入，运行前先写好', opens: /\{\s*(?:\/\*.*|\/\/.*)?$/, signs: [...`{}();,"'&*%=<>[]+-/!|\\#_`], eof: /\bEOF\b|\bfeof\b|scanf\s*\([^;]*\)\s*(?:[=!><]=?|\))/,
    words: /^(?:auto|break|case|char|const|continue|default|do|double|else|enum|extern|float|for|goto|if|inline|int|long|register|restrict|return|short|signed|sizeof|static|struct|switch|typedef|union|unsigned|void|volatile|while|bool|_Bool|size_t|u?int(?:8|16|32|64|ptr|max)_t|ptrdiff_t|wchar_t)$/,
    token: /(\/\/.*|\/\*[\s\S]*?(?:\*\/|$))|("(?:\\.|[^"\\\n])*"?|'(?:\\.|[^'\\\n])*'?)|([A-Za-z_]\w*)|(\d[\w.]*)|(^[ \t]*#(?:[^\n/]|\/(?![/*]))*)/gm } };

/* colours; with grid, Chinese in front of a trailing comment takes exactly two columns so that the comments line up */
const WIDE = /([\u2014\u2026\u2103\u3000-\u303f\u4e00-\u9fff\uff00-\uffef]+)/;
function paint(L, t, grid) {
  const seg = []; let i = 0; for (const m of t.matchAll(L.token)) { const k = m[1] ? 'c' : m[2] ? 's' : m[4] ? 'n' : m[5] ? 'p' : L.words.test(m[3]) ? 'k' : ''; if (!k) continue; if (m.index > i) seg.push(['', t.slice(i, m.index)]); seg.push([k, m[0]]); i = m.index + m[0].length; } seg.push(['', t.slice(i)]);
  const lines = [[]]; for (const [k, v] of seg) v.split('\n').forEach((x, n) => { if (n) lines.push([]); if (x) lines[lines.length - 1].push([k, x]); });
  return lines.flatMap((R, n) => { const g = grid && R.length > 1 && R[R.length - 1][0] === 'c', put = v => g ? v.split(WIDE).map((x, j) => j % 2 ? el('b', { class: 'z', style: `--z:${[...x].length}` }, x) : x) : [v]; return [n ? '\n' : '', ...R.map(([k, v]) => k === 'c' ? el('i', { class: k }, v) : k ? el('i', { class: k }, ...put(v)) : put(v)).flat()]; });
}

/* ---------------------------------------------------------------- one program at a time */
let job = null;
function boot(L) {
  const w = L.at = new Worker(HOME + L.worker + (VER && '?' + VER)), lost = old => stop(old === true ? `这个浏览器太旧，运行不了 ${L.name}。换一个新一点的浏览器试试。` : `${L.name}${/\w$/.test(L.name) ? ' ' : ''}没有下载成功。检查一下网络，再点一次。`, L); L.warm = false;
  w.onmessage = ({ data }) => { if (data.fail) return lost(data.old); if (data.ready) { L.warm = true; if (job && job.L === L) job.go(); return; } if (!job || job.L !== L) return; job.show(data); if (data.done) finish(data); };
  w.onerror = e => { e.preventDefault(); lost(); };
}
function finish(data) { const j = job; job = null; clearTimeout(j.clock); j.done(data); }
function stop(note, L = job && job.L) { if (L && L.at) { L.at.terminate(); L.at = null; L.warm = false; } if (job) finish({ note }); }
/* runs the code; show gets the output piece by piece, the promise the rest */
const exec = (L, code, stdin, show = () => {}, go = () => {}) => new Promise(done => {
  if (job) stop('已停下。'); job = { L, show, done, go() { go(); L.at.postMessage({ code, stdin }); job.clock = setTimeout(() => stop(`运行了 ${LIMIT} 秒还没有结束，先停下了。看看循环条件会不会一直成立。`), (LIMIT + (L.eof ? 2 : 0)) * 1000); } };
  if (!L.at) boot(L); else if (L.warm) job.go();
});

/* ---------------------------------------------------------------- what the compiler says about a C program */
const MAIN = /\bmain\s*\(/, bare = t => t.replace(/\/\/.*|\/\*[\s\S]*?\*\/|"(?:\\.|[^"\\\n])*"|'(?:\\.|[^'\\\n])*'/g, m => m.replace(/[^\n]/g, ' '));
const program = (t, inc) => { if (!inc || MAIN.test(bare(t))) return { code: t, up: 0, left: 0 }; const code = whole(t, inc, true); return { code, up: code.split('\n').indexOf('int main(void) {') + 1, left: 4 }; };
/* gcc counts what is seen on the screen: a tab goes to the next multiple of eight, a Chinese character takes two columns */
const column = (s, col) => { let n = 0; for (const c of [...s].slice(0, col - 1)) n += c === '\t' ? 8 - n % 8 : WIDE.test(c) ? 2 : 1; return n + 1; };
/* messages with the line numbers the reader sees: { line, col, kind, text } and the text to show */
function read(said, t, { up, left }) {
  const rows = t.split('\n'), list = []; const shown = said.trimEnd().split('\n').filter(Boolean).map(r => { const m = r.match(/^main\.c:(\d+):(?:(\d+):)? (error|warning|note|fatal error): (.*)$/); if (!m) return r;
    const line = Math.min(rows.length, Math.max(1, m[1] - up)), s = rows[line - 1], col = m[1] - up > rows.length ? [...s].length + 1 : Math.max(1, m[2] - left); const x = { line, col, kind: m[3], text: m[4] }; if (m[3] !== 'note') list.push(x); else if (list.length) (list[list.length - 1].notes ||= []).push(x); return `main.c:${line}:${m[2] ? column(s, col) + ':' : ''} ${m[3]}: ${m[4]}`; });
  return { list, shown };
}
/* where the pen goes: a ring around what is wrong, a wedge where something is missing, a line under what is doubtful */
const PIECE = /^(?:\w+|"(?:\\.|[^"\\])*"?|'(?:\\.|[^'\\])*'?|%[-+ #0-9.*]*[hlLz]*[a-zA-Z]|\/\*.*|[-+*\/%=<>&|!]+|[^\s])/;
function aim(s, x) {
  const c = [...s]; let i = x.col - 1; if (/^\s*#/.test(s)) { const m = /^\s*#\s*include/.test(s) ? x.kind === 'fatal error' ? s.match(/^([^<"]*)([<"].*?[>"])/) : s.match(/^(.*[>"]\s*)(\S+)\s*$/) : s.match(/^([^=]*)(=)/) || s.match(/^(.*)(;)\s*$/); if (m) return ['ring', m[1].length, m[1].length + m[2].length]; }
  /* gcc points at the end of %5.2f, at the dot of s.age, at the word case: what matters stands next to it */
  const there = re => { const m = re.exec(c.slice(i).join('')); if (m) i += [...m[0]].length; };
  if (/^(?:format '%|field |unknown conversion|conversion lacks|spurious trailing|no closing)/.test(x.text)) { const n = (x.notes || []).find(n => /^format string is defined/.test(n.text) && n.line === x.line), at = n ? n.col - 1 : i, from = c.slice(0, at + 1).lastIndexOf('%'); if (from >= 0 && (n || c[i] !== '"')) return ['line', from, at + 1]; }
  if (/has no member named '/.test(x.text)) there(/^(?:->|\.)\s*/); else if (/^(?:case label does not|pointers are not permitted as case)/.test(x.text)) there(/^case\s*/); else if (/ used but not defined$/.test(x.text)) there(/^goto\s*/);
  else if (/assignment used as truth value/.test(x.text)) { const m = /^(?:[^=!<>"']|[=!<>]=|<(?!=)|>(?!=))*(?==(?!=))/.exec(c.slice(i).join('')); if (m) i += [...m[0]].length; }
  if (/^expected declaration or statement at end/.test(x.text)) i = [...s.trimEnd()].length;
  if (x.kind !== 'warning' && /^expected (?:'|declaration or statement at end)/.test(x.text)) { while (i > 0 && !(c[i - 1] || ' ').trim()) i--; if (i > 0) return ['wedge', i - 1, i]; i = x.col - 1; }
  const m = c.slice(i).join('').match(PIECE); return [x.kind === 'warning' ? 'line' : 'ring', i, i + (m ? [...m[0]].length : 1)];
}
/* which brace has no partner? The indentation tells: { and } that belong together start in the same column */
function brace(t) {
  const open = [], B = bare(t).split('\n'), indent = l => l.search(/\S/); let left = null, right = null;
  B.forEach((l, n) => { [...l].forEach((c, i) => { if (c === '{') open.push({ line: n + 1, col: i + 1, in: indent(l) }); if (c !== '}') return; const o = open.pop(), me = { line: n + 1, col: i + 1, in: indent(l) }; if (!o) right ||= me; else if (indent(l) === i && o.in !== me.in) { if (o.in > me.in) left ||= o; else right ||= me; } }); });
  return { left: left || open.pop(), right };
}
/* gcc on a computer has them */
const ELSEWHERE = /^(?:(?:complex|pthread|semaphore|threads|stdatomic|fenv|tgmath|uchar|dirent|regex|getopt|poll|dlfcn|sched|spawn|pwd|grp|syslog|termios?|curses|ncurses|utime|glob|fnmatch|search|iconv|langinfo|ucontext|sqlite3|zlib|math\/\w+)\.h|(?:sys|net|netinet|arpa|linux|asm|bits(?!\/stdc)|openssl|curl)\/\S+\.h): No such/;
/* often more can be said here than for a message that somebody pasted: the program is at hand */
const fill = (s, o) => s.replace(/\{(\w+)\}/g, (_, k) => typeof o[k] === 'number' ? o[k] : `<code>${String(o[k]).replace(/&/g, '&amp;').replace(/</g, '&lt;')}</code>`);
function say(x, t) {
  const s = t.split('\n')[x.line - 1] || '', semi = /^expected ';'/.test(x.text), file = ((x.notes || []).map(n => n.text).join('\n').match(/include '<(.+?)>'/) || [])[1], like = (x.text.match(/did you mean '([^']+)'/) || [])[1], name = (x.text.match(/(?:function|type name) '([^']+)'/) || x.text.match(/'([^']+)'/) || [])[1]; let k;
  if (x.kind === 'fatal error' && ELSEWHERE.test(x.text)) return { why: FAULTS.nohere[0], links: [], where: `第 ${x.line} 行` };
  const before = [...s].slice(0, x.col - 1).join('').trimEnd(), glued = /'([^']+)' undeclared/.test(x.text) && name.match(/^(return|case|else|int|char|double|float)(?=\w)/); let at, spot;
  if (/^\s*#\s*define\b/.test(s) && /^expected/.test(x.text)) k = /=/.test(s) ? 'defeq' : 'defsemi'; else if (semi && !bare(s).slice(x.col - 1).trim()) k = 'semi'; else if (semi && /；/.test(s)) k = 'wide';
  else if (/^expected ';' before '\)'/.test(x.text)) { const m = bare(s).match(/^.*?\bfor\s*\([^;,]*,?/); k = m ? 'forsemi' : 'parens'; if (m && m[0].endsWith(',')) at = { line: x.line, col: m[0].length }; } 
  else if (/^expected (?:';'|'=', ',', ';', 'asm' or '__attribute__') before (?:'\w|numeric|string)/.test(x.text)) k = /\belse\b(?!\s*(?:if\b|\{|$))/.test(bare(s)) ? 'elseif' : 'gap';
  else if (/^expected '\)' before (?!'(?:and|or|not|AND|OR|NOT|[^\x00-\x7f]+)')/.test(x.text) && !/#\s*define/.test(t)) k = /before '[;{}]'/.test(x.text) ? 'paren' : /"$/.test(before) ? 'comma' : /before '\w+'$/.test(x.text) ? 'paren' : '';
  else if (/^expected declaration or statement at end/.test(x.text) && (spot = brace(t).left)) k = 'open'; else if (/^expected (?:identifier or '\('|declaration) before '?(?:return|if|for|while|\})|^data definition has no type/.test(x.text) && (spot = brace(t).right) && spot.line <= x.line) k = 'close';
  else if (glued) k = 'glued'; else if (file && !/^incompatible/.test(x.text)) k = FAULTS[file] ? file : 'header'; else if (like && name !== 'gets' && /undeclared|implicit declaration|has no member|unknown type name/.test(x.text)) k = 'like';
  const h = k ? null : diagnose(x.raw || `main.c:${x.line}:${x.col}: ${x.kind}: ${x.text}`)[0], [why, links] = k ? FAULTS[k] : h ? [h.r.why, h.r.links] : ['', []]; return { why: k ? fill(why, { name, like: glued ? glued[1] : like, file: `#include <${file}>`, at: spot && spot.line }) : why, links, where: x.line && !spot ? `第 ${x.line} 行` : '', spot: spot || at };
}
/* the linker only knows names; the program shows where they are used */
function unlinked(r, t) { const m = r.match(/undefined reference to [`'](\w+)'/); if (!m) return null; const i = bare(t).split('\n').findIndex(l => new RegExp(`\\b${m[1]}\\s*\\(`).test(l) && !/^\s*(?:\w+[\s*]+)+\w+\s*\(.*\)\s*;/.test(l)); return { line: i + 1, col: i < 0 ? 1 : bare(t).split('\n')[i].search(new RegExp(`\\b${m[1]}\\b`)) + 1, kind: 'error', text: r, raw: r, name: m[1] }; }

/* what stopped the program */
const ODD = { [0xcccccccc | 0]: 'wild', [0xcdcdcdcd | 0]: 'wild', [0xdddddddd | 0]: 'freed' }, REAL = { null: 'Segmentation fault', wild: 'Segmentation fault', amp: 'Segmentation fault', freed: 'Segmentation fault', address: 'Segmentation fault', literal: 'Segmentation fault', stack: 'Segmentation fault', deep: 'Segmentation fault', big: 'Segmentation fault', zero: 'Floating point exception', range: 'Floating point exception', past: '*** stack smashing detected ***: terminated' };
function fault(d, line, s) {
  let k = d.fault; if (k === 'address') { k = d.value >= 0 && d.value < 1024 ? 'null' : ODD[d.value] || 'address'; if (/\bscanf\s*\(/.test(s) && /,\s*[A-Za-z_]/.test(s.slice(s.indexOf('scanf')))) k = 'amp'; } if (k === 'index' && d.value < 0) k = 'minus'; if (k === 'stack' && line <= 0) k = 'big'; if (d.starved && /^(?:long|much)$/.test(k)) k = 'hungry';
  const [why, links] = FAULTS[k] || FAULTS.address; return { address: REAL[k] === REAL.null && !/^(?:stack|big|deep|literal)$/.test(k), real: REAL[k], why: fill(why, { i: d.value, n: d.limit, last: d.limit - 1, at: d.at }), links, where: line > 0 && k !== 'past' ? `第 ${line} 行` : '', k };
}

/* ---------------------------------------------------------------- the box with the code */
const saved = store.get('code', {}), solved = store.get('ok', {}), EMPTY = { c: '#include <stdio.h>\n\nint main(void) {\n    \n    return 0;\n}', python: '' }; let told = false;
function attach(box, L) {
  const code = $('code', box), first = code.textContent, bar = $('.bar', box), { key, tests, kind } = box.dataset, mine = box.classList.contains('mine'); let area, stdin, ran, undo, pen;
  const go = el('button', { type: 'button', class: 'go', onclick: () => job && job.box === box ? stop('已停下。') : run() }, '运行'); bar.prepend(go); if (tests && tests !== '[]') go.after(el('button', { type: 'button', class: 'go', onclick: grade }, '批改')); if (mine) $$('.go', bar).pop().classList.add('main');
  const lines = () => area.value.split('\n'), offset = n => lines().slice(0, n - 1).reduce((k, l) => k + l.length + 1, 0);
  function open(t = first) {   // from now on the code can be changed
    const pre = $('pre', box), grow = () => { code.replaceChildren(...paint(L, area.value + (area.value.endsWith('\n') ? ' ' : ''), D.activeElement !== area)); undo.hidden = mine || area.value === first; };
    area = el('textarea', { spellcheck: 'false', autocapitalize: 'off', autocomplete: 'off', autocorrect: 'off', 'aria-label': '代码，可以改。按 Esc 再按 Tab 可以离开', rows: 1 }); area.value = t;
    undo = el('button', { type: 'button', hidden: true, onclick: () => { area.value = first; change(); area.focus(); } }, '还原'); $$('.go', bar).pop().after(undo); pen = ink.sv('svg', { class: 'pen', 'aria-hidden': 'true' });
    const change = () => { grow(); pen.replaceChildren(); if (mine) { if (area.value === first) delete saved[key]; else saved[key] = area.value; store.set('code', saved); } }, { press, put } = keys(L, area, run);
    const hold = el('div', {}), ed = el('div', { class: 'ed' }, hold); pre.replaceWith(ed); hold.append(pre, area, pen); grow(); for (const e of ['focus', 'blur']) area.addEventListener(e, () => setTimeout(grow)); area.addEventListener('input', change); area.addEventListener('keydown', press);
    ed.after(el('div', { class: 'keys', role: 'toolbar', 'aria-label': '常用符号' }, ...['缩进', ...L.signs].map(c => el('button', { type: 'button', tabindex: -1, onpointerdown: e => e.preventDefault(), onclick: () => { area.focus({ preventScroll: true }); put(c === '缩进' ? '    ' : c); } }, c))));
    ran = el('div', { class: 'ran', 'aria-live': 'polite' }); box.append(ran); if (box.dataset.in) feed(box.dataset.in);
  }
  function feed(t) { if (!stdin) { stdin = el('textarea', { spellcheck: 'false', autocapitalize: 'off' }); ran.before(el('label', { class: 'stdin' }, L.keys, stdin)); } stdin.value = t; stdin.rows = Math.max(1, t.split('\n').length); }

  /* the teacher's marks in the code */
  function mark([sort, a, b], n, wait = 0) {
    const s = [...lines()[n - 1] || ''], x = offset(n) + s.slice(0, a).join('').length, y = Math.max(x, offset(n) + s.slice(0, b).join('').length), r = D.createRange(), walk = D.createTreeWalker(code, NodeFilter.SHOW_TEXT); let t, at = 0, begun = false, ended = false;
    while (!ended && (t = walk.nextNode())) { const end = at + t.data.length; if (!begun && x < end) { r.setStart(t, x - at); begun = true; } if (begun && y <= end) { r.setEnd(t, y - at); ended = true; } at = end; } if (!ended) return;
    const R = [...r.getClientRects()], o = pen.getBoundingClientRect(); if (!R.length) return; const l = Math.min(...R.map(q => q.left)) - o.left, e = Math.max(...R.map(q => q.right)) - o.left, u = R[0].top - o.top, h = R[0].height, w = Math.max(6, e - l), d = u + h, seed = n % 7 + 2;
    const g = sort === 'ring' ? ink.ring(l + w / 2, u + h / 2, w / 2 + Math.min(9, 4 + w * .1), h / 2 + 4, seed, 2.6) : sort === 'wedge' ? ink.pen([[e - 6, d + 7], [e - 1, d + 1], [e + 1, d - 5], [e + 3, d + 1], [e + 8, d + 7]], 2.8, seed, .7, .6) : ink.pen([[l - 2, d + 1.5], [l + w * .3, d + .4], [l + w * .7, d + 1.8], [l + w + 3, d + .6]], 2.4, seed, .6, .4);
    ink.draw(pen, g, sort === 'ring' ? 420 : 260, wait, 9);
  }
  const line = n => { const s = lines()[n - 1] || '', a = [...s].findIndex(c => c.trim()), z = [...bare(s).trimEnd()].length; return ['line', Math.max(0, a), Math.max(a + 1, z)]; };
  /* 第 3 行, and a way to get there */
  const spot = (where, n) => where && n ? el('button', { type: 'button', class: 'at', title: '到这一行去', onclick: () => { const s = lines()[n - 1] || '', k = offset(n); area.focus({ preventScroll: true }); area.setSelectionRange(k + s.search(/\S|$/), k + s.trimEnd().length); (pen.firstElementChild || area).scrollIntoView({ block: 'center', behavior: 'smooth' }); } }, where) : where;
  const tell = (foot, e, n) => { const s = el('span'); s.innerHTML = e.why; foot.append(el('p', {}, e.where && el('b', {}, spot(e.where, n), '：'), s, '。', ...where({ links: e.links }))); };

  /* one run; what comes out is shown at once, or kept back while an exercise is marked */
  async function perform(input, show) {
    const t = area.value, p = L.eof ? program(t, kind === 'frag' && box.dataset.inc) : { code: t, up: 0, left: 0 }, out = el('pre', { hidden: true }), foot = el('div'), tip = (...x) => foot.append(el('p', { class: 'tip' }, ...x)); let heard = '', erred = '', any = false; pen.replaceChildren();
    if (show || !L.warm) ran.replaceChildren(out, foot); if (!L.warm) tip(`正在准备 ${L.name}，第一次要下载${L.size}，之后就快了。`);
    const slow = setTimeout(() => { if (!L.warm) { foot.replaceChildren(); tip('网络有点慢，还在下载。可以先往下看，好了会自动出结果。'); } }, 15000);
    const done = exec(L, p.code, input, ({ parts }) => { if (parts.length) out.hidden = !show; for (const [k, s] of parts) { any = true; if (k === 'o') heard += s; if (k === 'e') erred += s; print(out, k, s); } }, () => foot.replaceChildren()); job.box = box; go.textContent = '停止';
    const d = await done; clearTimeout(slow); if (!job || job.box !== box) go.textContent = '运行'; return { d, out, foot, tip, t, p, heard, erred, any };
  }
  function report(r) {   // under the output: what went wrong and where to read about it
    const { d, out, foot, tip } = r; foot.replaceChildren(); if (d.note) foot.append(el('p', {}, d.note)); else if (L.eof) reportC(r); else reportPython(r); out.hidden = !(r.any || out.textContent);
  }
  function reportC(r) {
    const { d, out, foot, tip, t, p, any } = r;
    const { list, shown } = read(d.said || '', t, p), rows = t.split('\n'), warned = x => x.kind === 'warning'; let bad = d.failed ? list.filter(x => !warned(x)) : [];
    if (shown.length) { const w = el('pre', { class: 'said' }, el('i', { class: d.failed ? 'e' : 'v' }, shown.join('\n'))); foot.append(w); }
    if (d.lost) return tell(foot, { why: FAULTS.lost[0], links: [], where: '' }); if (d.failed && !bad.length) bad = shown.map(m => unlinked(m, t)).filter(Boolean);
    if (bad.length) { const x = bad[0], e = say(x, t); if (!e.why) e.why = '这一行有问题。先看报错写的这一行，再看它的上一行'; tell(foot, e, x.line); if (e.spot) mark(['ring', e.spot.col - 1, e.spot.col], e.spot.line); else if (x.line) mark(x.name ? ['ring', x.col - 1, x.col - 1 + x.name.length] : aim(rows[x.line - 1], x), x.line); if (bad.length > 1) tip(`后面还有 ${bad.length - 1} 条报错。先改这一条再运行，后面的往往会跟着消失。`); }
    if (d.failed) return;
    /* one explanation for each line: a warning says why an address is wrong, but the check knows more about an index */
    let said = list.filter(warned).filter((x, i, L) => L.findIndex(y => y.line === x.line) === i);
    if (d.code === 134) { const h = diagnose(r.erred)[0], n = d.line - p.up; if (h) { tell(foot, { why: h.r.why, links: h.r.links, where: n > 0 ? `第 ${n} 行` : '' }, n); if (n > 0) mark(line(n), n); } }
    if (d.fault) { let n = d.line - p.up; const e = fault({ ...d, at: d.value - p.up }, n, rows[n - 1] || ''); if (e.k === 'past') n = d.value - p.up; if (e.k === 'big') { n = rows.findIndex(s => /\[\s*\d{6,}\s*\]/.test(s)) + 1; if (n) e.where = `第 ${n} 行`; } const here = n > 0 && n <= rows.length; if (e.real) { if (out.textContent && !out.textContent.endsWith('\n')) out.append('\n'); out.append(el('i', { class: 'e' }, e.real)); } if (here) mark(line(n), n); if (e.address && said.some(x => x.line === n && /-Wformat/.test(x.text))) said.sort((a, b) => (b.line === n) - (a.line === n)); else { tell(foot, e, here ? n : 0); said = said.filter(x => x.line !== n); } if (/^(?:index|past)$/.test(d.fault)) tip('换成自己电脑上的编译器，这种错误不一定会停下来，可是结果靠不住。'); }
    said.slice(0, 3).forEach((x, i) => { const e = say(x, t); if (e.why) tell(foot, e, x.line); if (!d.fault || x.line !== d.line - p.up) mark(aim(rows[x.line - 1], x), x.line, i * 160); });
    if (d.starved && !d.fault && !L.eof.test(bare(t))) tip(stdin && stdin.value.trim() ? '程序还想继续读，可是输入框里的内容已经读完了。补上再运行。' : '程序在等输入。把要输入的内容写在上面的框里，再点运行。');
    if (!any && !d.fault) tip('运行完了，没有输出。想看变量的值，加一句 printf。'); if (d.code && d.code !== 134) tip(`main 返回了 ${d.code}。返回 0 才表示正常结束。`);
  }
  function reportPython({ d, out, foot, tip }) {
    if (d.much) foot.append(el('p', {}, '输出太多，后面的省略了。看看是不是循环停不下来。'));
    if (d.error) { out.append(el('i', { class: 'e' }, d.error.trimEnd())); const h = diagnose(d.error)[0], at = d.at; if (h) tell(foot, { why: h.r.why, links: h.r.links, where: h.where }, at && at[0]); if (at) mark(at[2] > at[1] ? [at[3] || 'ring', at[1], at[2]] : line(at[0]), at[0]); }
    if (d.names) tip(d.names.length ? '运行完了，没有输出。变量现在的值：' : '运行完了，没有输出。', ...d.names.flatMap(([k, v], i) => [i ? '，' : '', el('code', {}, `${k} = ${v}`)]), d.names.length ? '。' : '');
    if (d.bare) tip('灰色的是这一行算出来的值。写成 .py 文件运行时，要用 print 才会显示。');
  }
  async function run() {
    if (!area) open(); const reads = L.reads.test(L.eof ? bare(area.value) : area.value); if (!stdin && reads) feed(''); if (stdin) stdin.parentNode.hidden = !reads; const r = await perform(stdin ? stdin.value : '', true); report(r); if (!told && !r.d.note && !r.d.failed && !mine) { told = true; r.tip('代码可以直接改，改完再点运行。'); }
  }
  /* the exercise: every input goes through the program, and the output is compared with that of the answer */
  async function grade() {
    if (!area) open(); let last; const T = JSON.parse(tests), trim = s => s.replace(/[ \t]+$/gm, '').trimEnd(), loose = s => s.replace(/\s+/g, ''), many = T.length > 1; ran.replaceChildren();
    for (const [i, [input, want]] of T.entries()) {
      const r = last = await perform(input, false), { d } = r, got = trim(r.heard), wrong = d.fault || d.error || d.much; if (/(?:Syntax|Indentation|Tab)Error: /.test(d.error)) d.failed = true; if (!d.note && !d.failed && !wrong && got === want) continue;
      ran.replaceChildren(r.out, r.foot); if (d.note || d.failed) return report(r); if (input) feed(input);
      if (wrong) { report(r); if (many) ran.prepend(el('p', {}, el('b', {}, `第 ${i + 1} 组输入出错了。`), '这组输入已经放进上面的框里。')); return; }
      const near = loose(got) === loose(want), seen = s => near ? s.replace(/ /g, '·').replace(/\t/g, '⇥') : s, G = got.split('\n'), W = want.split('\n'), k = G.findIndex((l, n) => l !== W[n]);
      const col = (name, ...x) => el('div', {}, el('b', {}, name), el('pre', {}, ...x)); r.out.remove(); report({ ...r, any: true, d: { ...d, said: '' } });
      ran.prepend(el('p', {}, el('b', {}, many ? `第 ${i + 1} 组输入没有通过。` : '和答案不一样。'), near ? '字都对，空格或者换行不一样。下面用 · 表示空格。' : input ? '这组输入已经放进上面的框里，改完可以先运行看看。' : ''),
        el('div', { class: 'cmp' }, input && col('输入', input), col('应该输出', seen(want)), got ? col('你的输出', ...G.map((l, n) => [n ? '\n' : '', n === k ? el('i', { class: 'e' }, seen(l) || '（空行）') : seen(l)]).flat()) : col('你的输出', el('i', { class: 'v' }, '（没有输出）')))); return;
    }
    const s = ink.sv('svg', { viewBox: '0 0 52 46', 'aria-hidden': 'true' }); ran.replaceChildren(el('div', { class: 'right' }, s, el('p', {}, el('b', {}, '对了。'), many ? `换了 ${T.length} 组输入，输出都和答案一样。` : '输出和答案一样。'))); ink.draw(s, ink.tick(3, 15, 1, 5.6), 380); solved[key] = 1; store.set('ok', solved); ticked(key);
    if (last.d.said) { ran.append(last.foot); reportC({ ...last, any: true, d: { said: last.d.said } }); }
  }
  return { open, focus: n => { area.focus({ preventScroll: true }); area.setSelectionRange(n, n); } };
}
/* a red tick beside the exercises that are done */
const label = {}; $$('.own, .code[data-key]').forEach(h => { let p = h; while (p && !p.classList.contains('ex')) p = p.previousElementSibling; if (p) label[h.dataset.key] = $('strong', p); });
const ticked = key => { const t = label[key]; if (t && solved[key] && !$('svg', t)) { t.append(ink.okMark()); t.title = '做对了'; } }; Object.keys(label).forEach(ticked);
$$('.own').forEach(h => { const { key, tests, lang } = h.dataset, T = JSON.parse(tests), first = EMPTY[lang];
  h.append(el('button', { type: 'button', class: 'quiet', onclick() {
    const box = el('div', { class: `code ${lang} mine`, 'data-kind': lang === 'c' ? 'full' : 'py', 'data-key': key, 'data-tests': tests, 'data-in': T[0] && T[0][0] || null }, el('pre', {}, el('code', {}, first))); h.replaceWith(box); tools(box); const a = attach(box, LANG[lang]); a.open(saved[key]); a.focus(saved[key] || !first ? 0 : first.indexOf('    \n') + 4); place(); } }, saved[key] ? '接着写' : '在这里写')); });
/* the front page: a box for C and one for Python, ready to write in */
$$('.pad .code').forEach(box => { const key = box.dataset.key; attach(box, LANG[box.classList.contains('c') ? 'c' : 'python']).open(saved[key]); if (saved[key]) $('.demo').hidden = true; });
{ const tabs = $$('.tabs button'), pick = t => { tabs.forEach(b => { const on = b === t; b.setAttribute('aria-selected', on); b.tabIndex = on ? 0 : -1; D.getElementById(b.getAttribute('aria-controls')).hidden = !on; }); store.set('lang', t.id); place(); }; const last = tabs.find(b => b.id === store.get('lang')); if (last) pick(last);
  tabs.forEach((b, i) => { b.addEventListener('click', () => pick(b)); b.addEventListener('keydown', e => { if (!/^Arrow(?:Left|Right)$/.test(e.key)) return; e.preventDefault(); const t = tabs[(i + 1) % tabs.length]; pick(t); t.focus(); }); }); }
$$('.code.python, .code.c:not([data-kind=none])').filter(b => !b.classList.contains('mine')).forEach(box => attach(box, LANG[box.classList.contains('c') ? 'c' : 'python']));
/* like a terminal: \b steps back and \r goes to the start of the line, and what follows is written over */
function print(out, k, s) {
  s = s.replace(/[\0\x07]/g, ''); if (!/[\b\r]/.test(s)) return out.append(el('i', { class: k }, s));
  const last = out.lastElementChild, old = last && last.className === k ? last.textContent : ''; if (old) last.remove(); const all = old + s, cut = all.lastIndexOf('\n', all.search(/[\b\r]/)) + 1, row = []; let at = 0, done = all.slice(0, cut);
  for (const c of all.slice(cut)) { if (c === '\b') at = Math.max(0, at - 1); else if (c === '\r') at = 0; else if (c === '\n') { done += row.join('') + '\n'; row.length = at = 0; } else row[at++] = c; } out.append(el('i', { class: k }, done + row.join('')));
}
/* Enter keeps the indentation, Tab makes some, } goes back one step */
function keys(L, area, run) { let leave = false; const put = (t, a = area.selectionStart, b = area.selectionEnd) => { area.setSelectionRange(a, b); if (!(t ? D.execCommand('insertText', false, t) : a === b || D.execCommand('delete'))) { area.setRangeText(t, a, b, 'end'); area.dispatchEvent(new Event('input')); } };
  const press = e => { if (e.isComposing) return; const v = area.value, a = area.selectionStart, b = area.selectionEnd, line = v.lastIndexOf('\n', a - 1) + 1, l = v.slice(line, a);
    if (e.key === 'Enter' && (e.ctrlKey || e.metaKey)) { e.preventDefault(); run(); }
    else if (e.key === 'Enter' && !e.shiftKey) { const pad = l.match(/^[ \t]*/)[0] + (L.opens.test(l) ? '    ' : ''); if (pad) { e.preventDefault(); put('\n' + pad); } }
    else if (e.key === 'Tab' && !leave && !e.ctrlKey && !e.altKey && !e.metaKey) { e.preventDefault(); if (a !== b && v.slice(a, b).includes('\n')) { const end = b > line && v[b - 1] === '\n' ? b - 1 : b, block = v.slice(line, end), to = block.replace(/^/gm, e.shiftKey ? '' : '    ').replace(e.shiftKey ? /^ {1,4}|^\t/gm : /$^/, ''); put(to, line, end); area.setSelectionRange(line, line + to.length); } else if (e.shiftKey) { const m = v.slice(line).match(/^ {1,4}|^\t/); if (m) { put('', line, line + m[0].length); area.setSelectionRange(Math.max(line, a - m[0].length), Math.max(line, b - m[0].length)); } } else put(' '.repeat(4 - [...l].length % 4)); }
    else if (e.key === '}' && L === LANG.c && a === b && /^[ \t]*(?: {4}|\t)$/.test(l)) { e.preventDefault(); put('}', a - (l.endsWith('\t') ? 1 : 4), b); }
    if (e.key === 'Escape') leave = true; else if (e.key !== 'Tab' && e.key !== 'Shift') leave = false; };
  return { press, put };
}
place();
})();
