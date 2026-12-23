/* The pages read fine without this file. It adds: the find-the-mistake sheets, error look-up, search, copy buttons, progress and theme. */
(() => { 'use strict';
const D = document, H = D.documentElement, ROOT = H.dataset.root || '', { fix: FIX, bugs: BUGS } = window.CPT;
const $ = (s, r = D) => r.querySelector(s), $$ = (s, r = D) => [...r.querySelectorAll(s)];
const el = (t, a = {}, ...kids) => { const e = D.createElement(t); for (const [k, v] of Object.entries(a)) if (v != null && v !== false) k.startsWith('on') ? e.addEventListener(k.slice(2), v) : e.setAttribute(k, v === true ? '' : v); e.append(...kids.filter(x => x != null && x !== false)); return e; };
const sv = (t, a = {}, ...kids) => { const e = D.createElementNS('http://www.w3.org/2000/svg', t); for (const [k, v] of Object.entries(a)) e.setAttribute(k, v); e.append(...kids); return e; };
const calm = matchMedia('(prefers-reduced-motion: reduce)').matches;
const store = {
  get(k, d) { try { const v = localStorage.getItem('cpt.' + k); return v === null ? d : JSON.parse(v); } catch { return d; } },
  set(k, v) { try { localStorage.setItem('cpt.' + k, JSON.stringify(v)); } catch { /* private window: nothing is kept */ } } };

/* ---------------------------------------------------------------- the red pen */
const rng = s => { let a = Math.imul(s + 1, 2654435761) >>> 0; return () => { a = a + 0x6D2B79F5 | 0; let t = Math.imul(a ^ a >>> 15, 1 | a); t = t + Math.imul(t ^ t >>> 7, 61 | t) ^ t; return ((t ^ t >>> 14) >>> 0) / 4294967296; }; };
const smooth = (P, n = 14) => { const Q = [P[0], ...P, P[P.length - 1]], o = []; for (let i = 1; i < Q.length - 2; i++) for (let k = 0; k < n; k++) { const t = k / n, f = j => .5 * (2 * Q[i][j] + (Q[i + 1][j] - Q[i - 1][j]) * t + (2 * Q[i - 1][j] - 5 * Q[i][j] + 4 * Q[i + 1][j] - Q[i + 2][j]) * t * t + (3 * Q[i][j] - Q[i - 1][j] - 3 * Q[i + 1][j] + Q[i + 2][j]) * t ** 3); o.push([f(0), f(1)]); } o.push(P[P.length - 1]); return o; };
const poly = P => 'M' + P.map(p => p[0].toFixed(1) + ' ' + p[1].toFixed(1)).join('L');
/* one stroke with pressure: it starts lighter, swells and flicks off */
function pen(P, w, seed = 1, lead = .55, tail = .3) {
  const r = rng(seed), S = smooth(P), n = S.length, L = [], R = []; let j = 0, len = 0;
  S.forEach(([x, y], i) => { const a = S[Math.max(0, i - 1)], b = S[Math.min(n - 1, i + 1)], dx = b[0] - a[0], dy = b[1] - a[1], m = Math.hypot(dx, dy) || 1, t = i / (n - 1);
    j = .7 * j + .3 * (r() * 2 - 1); const h = w / 2 * Math.min(1, lead + t * 5) * Math.min(1, tail + (1 - t) * 4) * (1 + .16 * j);
    L.push([x - dy / m * h, y + dx / m * h]); R.push([x + dy / m * h, y - dx / m * h]); if (i) len += Math.hypot(x - a[0], y - a[1]); });
  return { d: poly([...L, ...R.reverse()]) + 'Z', c: poly(S.filter((_, i) => i % 3 === 0 || i === n - 1)), len };
}
function ring(cx, cy, rx, ry, seed = 3, w = 4) { const r = rng(seed), P = []; for (let i = 0; i < 13; i++) { const t = i / 12, a = (-125 + 405 * t) * Math.PI / 180, g = 1 + .05 * Math.sin(3 * a + seed) + (r() - .5) * .036 - .05 * t + .36 * Math.max(0, t - .85); P.push([cx + rx * g * Math.cos(a), cy + ry * g * Math.sin(a)]); } return pen(P, w, seed); }
const tick = (x, y, s = 1, w = 5.4, seed = 5) => pen([[x, y + 13 * s], [x + 6 * s, y + 20 * s], [x + 13 * s, y + 31 * s], [x + 24 * s, y + 8 * s], [x + 43 * s, y - 14 * s]], w, seed, .5, .25);
let uid = 0;
function draw(host, s, dur = 0, delay = 0, sw = 13) {
  const p = sv('path', { d: s.d, style: 'fill:var(--red)' }); host.append(p); if (calm || !dur) return;
  const id = 'pen' + ++uid, L = s.len + 2, c = sv('path', { d: s.c, fill: 'none', stroke: '#fff', 'stroke-width': sw, 'stroke-linecap': 'round', 'stroke-linejoin': 'round', 'stroke-dasharray': `${L} ${L + 99}`, 'stroke-dashoffset': L });
  const m = sv('mask', { id, maskUnits: 'userSpaceOnUse', x: -99, y: -99, width: 4000, height: 4000 }, c); host.append(m); p.setAttribute('mask', `url(#${id})`);
  const done = () => { p.removeAttribute('mask'); m.remove(); };
  if (!c.animate) return done();
  c.animate([{ strokeDashoffset: L }, { strokeDashoffset: 0 }], { duration: dur, delay, easing: 'cubic-bezier(.4,.05,.4,1)', fill: 'both' }).onfinish = done;
}
const okMark = () => { const s = sv('svg', { class: 'ok', viewBox: '0 0 48 48', 'aria-hidden': 'true' }); draw(s, tick(2, 14, .95, 7)); return s; };

/* ---------------------------------------------------------------- find the mistake */
function sheet(host, key, opt = {}) {
  const f = FIX[key], blank = '\u00a0', n = Math.max(f.bad.length, f.good.length) + (f.res ? Math.max(...f.res.map(r => r.length)) + 2 : 0); let miss = 0, open = true;
  const pick = i => { if (!open) return; const good = i === 'res' ? !!f.res : f.ok.includes(i); if (good) return solve(true); miss++; const b = i === 'res' ? resB[0] : cells[i]; b.classList.remove('shake'); void b.offsetWidth; b.classList.add('shake'); say.textContent = miss < 3 ? '不是这里，再看看。' : '也不是这里。想不出来就看答案，不丢人。'; };
  const btn = (c, i, name) => el('button', { type: 'button', class: 'cell', tabindex: i === 0 ? 0 : -1, 'aria-label': `${name}，${c === ' ' ? '空格' : c}`, onclick: () => pick(name[0] === '结' ? 'res' : i) }, c === ' ' ? blank : c);
  const cells = [...f.bad].map((c, i) => btn(c, i, `第 ${i + 1} 格`)), resB = f.res && [...f.res[0]].map((c, i) => btn(c, i + 1, '结果')), all = [...cells, ...(resB || [])];
  const span = (t, red = []) => [...t].map((c, i) => el('span', { class: 'cell' + (red.includes(i) ? ' red' : '') }, blank));
  const fine = span(f.good, f.red), resG = f.res && span(f.res[1]), box = (k, a = {}, t = '') => { let i = 0; const w = (t.match(/\S*\s+|\S+/g) || []).flatMap(x => x.trim().length > 11 ? x.match(/[^(]*\(|[^(]+$/g) : [x]); return el('div', { class: 'cells', ...a }, ...(w.length ? w.map(x => el('span', { class: 'w' }, ...k.slice(i, i += x.length))) : k)); }, res = k => f.res && el('div', { class: 'res' }, el('span', { class: 'eq' }, '得'), box(k));
  const lab = el('span', { class: 'lab' }, f.lab), note = el('span', { class: 'hand' }), ink = sv('svg', { class: 'ink', 'aria-hidden': 'true' }), say = el('p', { class: 'say', 'aria-live': 'polite' });
  const top = el('div', { class: 'row' }, el('span', { class: 'lab' }, '代码'), box(cells, { role: 'group', 'aria-label': '代码，一格一个字符，用左右方向键移动' }, f.bad), res(resB)), under = el('div', { class: 'row', 'aria-hidden': 'true' }, lab, box(fine, {}, f.good), res(resG));
  const paper = el('div', { class: 'sheet', style: `--n:${n}` }, top, el('p', { class: 'note' }, note), under, ink);
  const peek = el('button', { type: 'button', class: 'quiet', onclick: () => solve(false) }, '看答案');
  top.addEventListener('keydown', e => { const i = all.indexOf(e.target), to = { ArrowRight: i + 1, ArrowLeft: i - 1, Home: 0, End: all.length - 1 }[e.key]; if (i < 0 || to === undefined) return; e.preventDefault(); const t = all[Math.max(0, Math.min(all.length - 1, to))]; all.forEach(b => b.tabIndex = b === t ? 0 : -1); t.focus(); });
  host.classList.add('fix'); host.classList.remove('solved'); host.replaceChildren(el('p', { class: 'ask' }, el('b', {}, (opt.no ? opt.no + '. ' : '') + f.ask), el('span', {}, '有一处不对，点出来。')), paper, say, el('div', { class: 'do' }, peek, ...(opt.more || [])));
  D.fonts && D.fonts.load('30px Hand', f.note).catch(() => {});

  const go = () => el('a', { href: opt.here ? f.to : ROOT + f.url }, (/^\d/.test(f.sec) ? '看 ' : '看') + f.sec);
  const at = e => { const a = e.getBoundingClientRect(), b = paper.getBoundingClientRect(); return { x: a.left - b.left, y: a.top - b.top, w: a.width, h: a.height }; };
  function marks(move) {
    ink.replaceChildren(); const target = f.ring === 'res' ? resB : cells.slice(f.ring[0], f.ring[1] + 1), lines = {}; let mid = 0;
    for (const c of target) { const r = at(c); (lines[Math.round(r.y)] ||= []).push(r); }
    Object.values(lines).forEach((L, k) => { const x = L[0].x, z = L[L.length - 1], w = z.x + z.w - x, cw = L[0].w; mid ||= x + w / 2; draw(ink, ring(x + w / 2, z.y + z.h / 2, w / 2 + (w < 120 ? cw * .2 : 5), z.h / 2 + cw * .2, 3 + (key.charCodeAt(0) * 7 + f.bad.length) % 5, Math.max(3, cw * .1)), move ? 520 : 0, k * 300); });
    const W = paper.clientWidth, nw = note.offsetWidth, base = at(note.parentNode).x + parseFloat(getComputedStyle(note.parentNode).paddingLeft); note.style.marginLeft = Math.max(0, Math.min(mid - nw / 2 - base, W - nw - base - 4)) + 'px';
    const z = at((resG || fine)[(resG || fine).length - 1]), gap = Math.min(12, W * .02), s = Math.min(z.h / 52, (W + 14 - z.x - z.w - gap) / 44), l = at(lab); draw(ink, s > .5 ? tick(z.x + z.w + gap, z.y + z.h / 2 - 14 * s, s, 5.6 * s) : tick(l.x + 38, l.y + 3, .5, 3.6), move ? 300 : 0, move ? wait : 0); }
  let wait = 0;
  function solve(self) {
    open = false; host.classList.add('solved'); all.forEach(b => { b.tabIndex = -1; b.setAttribute('aria-disabled', 'true'); }); peek.hidden = true;
    note.textContent = f.note; under.setAttribute('role', 'img'); under.setAttribute('aria-label', f.lab + '：' + f.good + (f.res ? '，得 ' + f.res[1] : '')); under.removeAttribute('aria-hidden');
    const move = !calm, tNote = 640, dNote = f.note.length * 62, step = 42; let t = tNote + dNote + 260;
    const fill = (c, s) => { c.textContent = s === ' ' ? blank : s; if (move && c.animate) { c.animate([{ color: 'transparent' }, { color: 'transparent' }], { duration: t }); if (s !== ' ') t += step; } };
    [...f.good].forEach((s, i) => fill(fine[i], s)); if (resG) [...f.res[1]].forEach((s, i) => fill(resG[i], s)); wait = t + 120;
    if (move && note.animate) note.animate([{ clipPath: 'inset(-30% 100% -30% 0)' }, { clipPath: 'inset(-30% -6% -30% 0)' }], { duration: dNote, delay: tNote, fill: 'backwards' });
    marks(move); say.replaceChildren(...(self ? [el('b', {}, miss ? '找到了。' : '对，就是这里。')] : []), f.why + ' ', go());
    if (window.ResizeObserver) { let w = paper.clientWidth; new ResizeObserver(() => { if (paper.clientWidth !== w) { w = paper.clientWidth; marks(false); } }).observe(paper); }
    D.fonts && D.fonts.ready.then(() => setTimeout(() => marks(false), move ? wait + 420 : 0));
    opt.done && opt.done(self, miss);
  }
  if (opt.solved) solveQuiet();
  function solveQuiet() { open = false; host.classList.add('solved'); all.forEach(b => b.tabIndex = -1); peek.hidden = true; note.textContent = f.note; [...f.good].forEach((s, i) => fine[i].textContent = s === ' ' ? blank : s); if (resG) [...f.res[1]].forEach((s, i) => resG[i].textContent = s); say.replaceChildren(f.why + ' ', go()); const put = () => marks(false); D.fonts ? D.fonts.load('30px Hand', f.note).then(put, put) : put(); new ResizeObserver(put).observe(paper); }
}
const rank = k => +k >= 0 ? +k : k === 'py' ? 99 : 98, ORDER = Object.keys(FIX).sort((a, b) => rank(a) - rank(b));
$$('[data-fix]').forEach(h => sheet(h, h.dataset.fix, { here: true }));
{ const h = $('#hero'); if (h) { let i = 0; const L = ['06', '14', '04', 'py', '03', '08', '18', ...ORDER.filter(k => !['06', '14', '04', 'py', '03', '08', '18'].includes(k))];
  const show = () => sheet(h, L[i % L.length], { more: [el('button', { type: 'button', class: 'quiet', onclick: () => { i++; show(); h.querySelector('.cell').focus({ preventScroll: true }); } }, '换一题'), el('a', { class: 'quiet', href: 'fix.html' }, `全部 ${L.length} 题`)] }); show(); } }
{ const box = $('#all'); if (box) { const got = store.get('fix', {}), p = $('.score p'), again = $('.score button');
  const count = () => { const n = ORDER.filter(k => got[k]).length; p.textContent = n === ORDER.length ? `${n} 题全部改完了` : `改完 ${n} 题，共 ${ORDER.length} 题`; again.hidden = !n; };
  const fill = () => { box.replaceChildren(...ORDER.map((k, i) => { const h = el('div'); sheet(h, k, { no: i + 1, solved: got[k], done: () => { got[k] = 1; store.set('fix', got); count(); } }); return h; })); count(); };
  again.addEventListener('click', () => { for (const k in got) delete got[k]; store.set('fix', got); fill(); scrollTo(0, 0); }); fill(); } }

/* ---------------------------------------------------------------- copy, and copy as a whole program */
const HEADERS = { 'stdlib.h': /\b(?:abs|malloc|calloc|realloc|free|rand|srand|qsort|atoi|atof|exit|system)\s*\(/, 'string.h': /\b(?:str(?:len|n?cpy|n?cmp|n?cat|r?chr|str|tok)|mem(?:set|cpy|cmp|move))\s*\(/, 'math.h': /\b(?:pow|round|fabs|sqrt|cbrt|floor|ceil|trunc|a?sin|a?cos|a?tan|atan2|log|log2|log10|exp|fmod|hypot)\s*\(/, 'time.h': /\b(?:time|clock)\s*\(/, 'ctype.h': /\b(?:is(?:digit|alpha|alnum|upper|lower|space|punct)|to(?:upper|lower))\s*\(/, 'stdbool.h': /\b(?:bool|true|false)\b/ };
const INCLUDE = /^[ \t]*#\s*include\b.*$/gm;
/* a fragment as a whole program; with keep, every line of it stays on its own line */
function whole(t, inc, keep) {
  const own = (t.match(INCLUDE) || []).map(l => l.trim()), code = t.replace(/\/\/.*|\/\*[\s\S]*?\*\/|"(?:\\.|[^"\\\n])*"/g, ' '), need = [...new Set([...(inc || 'stdio.h').split(' '), ...Object.keys(HEADERS).filter(h => HEADERS[h].test(code))])].map(h => `#include <${h}>`);
  const body = own.length ? keep ? t.replace(INCLUDE, '') : t.split('\n').filter(l => !l.match(INCLUDE)).join('\n') : t;
  return [...new Set([...need, ...own])].join('\n') + '\n\nint main(void) {\n' + body.split('\n').map(l => l ? '    ' + l : l).join('\n') + '\n    return 0;\n}\n';
}
async function copy(t, b) {
  try { await navigator.clipboard.writeText(t); } catch { const a = el('textarea', { style: 'position:fixed;opacity:0' }); a.value = t; D.body.append(a); a.select(); try { D.execCommand('copy'); } catch { /* nothing more to try */ } a.remove(); }
  const old = b.dataset.name ||= b.textContent; b.textContent = '已复制'; clearTimeout(b.wait); b.wait = setTimeout(() => b.textContent = old, 1600);
}
function tools(c) { const code = $('code', c), t = () => code.textContent.replace(/\u00a0/g, ' '), bar = el('div', { class: 'bar' });
  if (c.dataset.kind === 'frag') bar.append(el('button', { type: 'button', title: '补上 #include 和 main，粘贴后就能编译', onclick: e => copy(whole(t(), c.dataset.inc), e.currentTarget) }, '复制成完整程序'));
  bar.append(el('button', { type: 'button', onclick: e => copy(t(), e.currentTarget) }, '复制')); c.append(bar); }
$$('.code:not(.out)').forEach(tools);
/* the buttons sit in the top right corner, or under the code when the first line reaches that far */
const wide = t => [...t.split('\n')[0]].reduce((n, c) => n + (c > '\u2e7f' ? 15 : 9), 0), place = () => $$('.code .bar').map(b => { const c = b.parentNode; return [c, c.clientWidth, wide($('code', c).textContent) + [...b.children].reduce((n, x) => n + x.offsetWidth + 10, 44)]; }).forEach(([c, w, need]) => { if (w) c.classList.toggle('low', need > w); });
place(); $$('details').forEach(d => d.addEventListener('toggle', place, { once: true })); { let w = innerWidth; addEventListener('resize', () => { if (innerWidth !== w) { w = innerWidth; place(); } }); }

/* ---------------------------------------------------------------- paste an error */
const RULES = BUGS.map(([l, p, why, links]) => ({ l, re: new RegExp(p, l === 'c' && /segment|floating|stack/.test(p) ? 'i' : ''), why, links }));
function diagnose(text) {
  const L = text.replace(/[‘’`´]/g, "'").replace(/\r/g, '').split('\n').map(s => s.trim()).filter(Boolean), py = /Traceback|File ".*", line \d+|^\w*(?:Error|Exception|KeyboardInterrupt)\b/m.test(L.join('\n')); let hits = [], line = '';
  L.forEach(s => { const p = s.match(/, line (\d+)/); if (p) line = p[1];
    if (/: note: |\[Note\]|附注[:：]/.test(s) || /^In file included|In function|在函数.*中[:：]$/.test(s)) return;
    /* gcc and clang; Visual Studio; the two list views of Dev-C++ and Visual Studio */
    const at = s.match(/(?:^|[\s\\/])[^\s:]+\.(?:c|cpp|h):(\d+)(?::\d+)?:/) || s.match(/\.(?:c|cpp|h) ?\((\d+)(?:,\d+)?\) ?:/) || s.match(/^(\d+)\s+\d+\s+\S.*\.(?:c|cpp|h)\b/) || s.match(/\.(?:c|cpp|h)\t(\d+)\b/);
    const plain = s.replace(/'[^']*' ?\{[^{}']*'([^']*)'\}/g, "'$1'");   // 'size_t' {aka 'long unsigned int'}
    for (const r of RULES) { if (py !== (r.l === 'py')) continue; const m = plain.match(r.re); if (!m) continue;
      const where = at ? `第 ${at[1]} 行` : py && line ? `第 ${line} 行` : '', hard = /\berror\b|错误/i.test(s) || !/warning|警告|\bC[46]\d{3}\b/i.test(s) || /missing terminating|缺少结尾|has empty body/.test(s), old = hits.find(h => h.r === r && h.where === where);
      if (old) old.hard ||= hard; else hits.push({ r, raw: s, where, name: m.slice(1).find(Boolean), hard }); break; } });
  if (!hits.length && !py) for (const s of L) for (const r of RULES) { const m = r.l === 'py' && s.match(r.re); if (m) { hits.push({ r, raw: s, where: '', name: m.slice(1).find(Boolean), hard: true }); break; } }
  if (hits.length > 1) hits = hits.filter(h => !/returned 1 exit|返回 1|LNK1(?:120|169)/.test(h.raw));   // says only that something above went wrong
  return py ? hits.slice(-1) : [...hits.filter(h => h.hard), ...hits.filter(h => !h.hard)];
}
const where = r => !r.links.length ? [] : [/^\d/.test(r.links[0][1]) ? '去看 ' : '去看', ...r.links.flatMap(([u, n], i) => [i ? '、' : '', el('a', { href: ROOT + u }, n)]), '。'];
$$('.bug').forEach(box => { const t = $('textarea', box), out = $('.found', box);
  const card = h => { const p = el('p'); p.append(el('b', {}, h.where ? h.where + '：' : '')); const s = el('span'); s.innerHTML = h.r.why; p.append(s, '。'); return el('div', { class: 'hit' }, el('p', { class: 'raw' }, h.raw), p, h.r.links.length ? el('p', {}, ...where(h.r)) : ''); };
  const show = () => { const v = t.value.trim(); if (!v) return out.replaceChildren(); const h = diagnose(v);
    if (!h.length) return out.replaceChildren(el('p', {}, '没有对上常见的报错。把报错的那一整行都粘进来试试；还不行，就先看报错写的那一行，再看它的上一行。'));
    out.replaceChildren(h.length > 1 ? el('p', {}, el('b', {}, '先改这一条。'), '改完重新编译，后面的往往会跟着消失。') : '', card(h[0]), h.length > 1 ? el('details', {}, el('summary', {}, `后面还有 ${h.length - 1} 条`), ...h.slice(1, 12).map(card)) : ''); };
  t.addEventListener('input', show); $$('[data-try]', box).forEach(b => b.addEventListener('click', () => { t.value = b.dataset.try; show(); })); });

/* ---------------------------------------------------------------- search */
let seek, wantIndex;
const loadIndex = () => wantIndex ||= new Promise((ok, no) => D.head.append(el('script', { src: ROOT + 'search.js', onload: ok, onerror: () => { wantIndex = null; no(); } })));
function lookFor(q) {
  const W = q.toLowerCase().split(/\s+/).filter(Boolean); if (!W.length) return [];
  return window.CPT_INDEX.map(([u, book, t, x], i) => { const a = (book + ' ' + t).toLowerCase(), b = x.toLowerCase(); let s = 0; for (const w of W) { const p = a.indexOf(w, book.length), k = b.indexOf(w); if (p < 0 && k < 0 && !a.includes(w)) return null; s += p >= 0 ? 60 - Math.min(20, p - book.length) : k >= 0 ? 12 - Math.min(8, k / 80) + Math.min(6, b.split(w).length) : 0; } return { u, book, t, x, s: s - i / 50 + (/^第 \d+ 章/.test(t) ? 8 : /^附录/.test(t) ? -30 : 0) }; }).filter(Boolean).sort((a, b) => b.s - a.s).slice(0, 40);
}
const lit = (t, W) => { const o = [], low = t.toLowerCase(); let i = 0; while (i < t.length) { let b = -1, w = ''; for (const k of W) { const p = low.indexOf(k, i); if (p >= 0 && (b < 0 || p < b)) { b = p; w = k; } } if (b < 0) { o.push(t.slice(i)); break; } o.push(t.slice(i, b), el('mark', {}, t.slice(b, b + w.length))); i = b + w.length; } return o; };
function openSeek() {
  if (!seek) { let R = [], at = 0; const input = el('input', { type: 'search', placeholder: '搜知识点、函数名、符号，比如 scanf 或 %d', 'aria-label': '搜索', role: 'combobox', 'aria-expanded': 'true', 'aria-controls': 'seek-list', autocomplete: 'off', spellcheck: 'false' }), list = el('ul', { id: 'seek-list', role: 'listbox', 'aria-label': '搜索结果' }), tip = el('p', { 'aria-live': 'polite' }, '');
    const mark = k => { at = k; $$('li', list).forEach((l, i) => { l.setAttribute('aria-selected', i === k); if (i === k) { input.setAttribute('aria-activedescendant', l.id); l.scrollIntoView({ block: 'nearest' }); } }); };
    const run = () => { const q = input.value.trim(), W = q.toLowerCase().split(/\s+/).filter(Boolean); if (!window.CPT_INDEX) { tip.textContent = '正在准备搜索…'; return; } R = lookFor(q); tip.textContent = !q ? '' : R.length ? '' : '没有找到。换个短一点的词试试。'; tip.hidden = !tip.textContent;
      list.replaceChildren(...R.map((r, i) => { const k = Math.max(0, ...[Math.min(...W.map(w => r.x.toLowerCase().indexOf(w)).filter(p => p >= 0), Infinity)].filter(isFinite)), a = Math.max(0, k - 18), cut = (a ? '…' : '') + r.x.slice(a, a + 84).replace(/\n/g, ' ') + (r.x.length > a + 84 ? '…' : ''); return el('li', { id: 'seek-' + i, role: 'option', onpointermove: () => { if (at !== i) mark(i); } }, el('a', { href: ROOT + r.u, tabindex: -1, onclick: () => seek.close() }, el('b', {}, ...lit(r.t, W)), el('small', {}, r.book + '　', ...lit(cut, W)))); })); if (R.length) mark(0); list.scrollTop = 0; };
    input.addEventListener('input', run); input.addEventListener('keydown', e => { if (e.isComposing) return; if (e.key === 'ArrowDown') { e.preventDefault(); if (R.length) mark((at + 1) % R.length); } else if (e.key === 'ArrowUp') { e.preventDefault(); if (R.length) mark((at - 1 + R.length) % R.length); } else if (e.key === 'Enter' && R[at]) { e.preventDefault(); $$('a', list)[at].click(); } });
    seek = el('dialog', { class: 'seek', 'aria-label': '搜索' }, el('div', {}, el('div', { class: 'in' }, input, el('button', { type: 'button', onclick: () => seek.close() }, '关闭')), tip, list)); seek.addEventListener('click', e => { if (e.target === seek) seek.close(); }); D.body.append(seek); seek.run = run; tip.hidden = true;
    loadIndex().then(run, () => { tip.hidden = false; tip.textContent = '搜索没有加载出来，检查一下网络再试。'; }); }
  if (!seek.open) seek.showModal(); const i = $('input', seek); i.focus(); i.select();
}
$$('.find').forEach(b => { b.addEventListener('click', openSeek); b.addEventListener('pointerenter', () => loadIndex().catch(() => {}), { once: true }); });
D.addEventListener('keydown', e => { if (e.key === '/' && !e.ctrlKey && !e.metaKey && !/^(INPUT|TEXTAREA)$/.test(e.target.tagName) && !e.target.isContentEditable) { e.preventDefault(); openSeek(); } });

/* ---------------------------------------------------------------- theme and menu */
const themes = $$('.theme'), named = () => themes.forEach(b => { const d = H.dataset.theme === 'dark'; b.textContent = d ? '浅色' : '深色'; });
themes.forEach(b => b.addEventListener('click', () => { H.dataset.theme = H.dataset.theme === 'dark' ? 'light' : 'dark'; store.set('theme', H.dataset.theme); named(); })); named();
const menu = $('.menu'); if (menu) { const set = o => { D.body.classList.toggle('open', o); menu.setAttribute('aria-expanded', o); if (o) $('.side a').focus({ preventScroll: true }); }; menu.addEventListener('click', () => set(!D.body.classList.contains('open'))); $('.shade').addEventListener('click', () => set(false)); $('.side').addEventListener('click', e => { if (e.target.closest('a')) set(false); }); D.addEventListener('keydown', e => { if (e.key === 'Escape' && D.body.classList.contains('open')) { set(false); menu.focus(); } }); }

/* ---------------------------------------------------------------- where am I, what is finished */
const done = store.get('done', {}), chapters = 20;
const ticks = () => { $$('a[data-ch]').forEach(a => { $('svg.ok', a)?.remove(); a.removeAttribute('title'); if (done[a.dataset.ch]) { a.append(okMark()); a.title = '学完了'; } }); const n = Object.keys(done).filter(k => done[k]).length; $$('.count').forEach(p => { p.hidden = !n; p.textContent = n === chapters ? '20 章全部学完了' : `学完 ${n} 章，共 ${chapters} 章`; }); }; ticks();
{ const b = $('.finish button'); if (b) { const k = b.dataset.ch, box = $('.box', b), word = $('.finish p'), show = move => { box.replaceChildren(); b.setAttribute('aria-pressed', !!done[k]); if (done[k]) { const s = sv('svg', { viewBox: '0 0 42 42', 'aria-hidden': 'true' }); box.append(s); draw(s, tick(4, 13, 1, 5.4), move ? 320 : 0); } word.textContent = done[k] ? '打上勾了，左边的目录里也有。' : '学完打个勾，下次来就知道学到哪了。只记在你自己的浏览器里。'; }; show(); b.addEventListener('click', () => { if (done[k]) delete done[k]; else done[k] = 1; store.set('done', done); show(true); ticks(); }); } }
{ const heads = $$('article h2[id]'), page = D.body.dataset.page, links = $$('.toc a, .side a[href^="#"]'); if (heads.length && page) { let now = null, busy = false;
  const look = () => { busy = false; let h = heads[0]; for (const x of heads) if (x.getBoundingClientRect().top < 140) h = x; if (h === now) return; now = h; links.forEach(a => { const on = a.hash === '#' + h.id; a.classList.toggle('now', on); if (a.closest('.side')) { on ? a.setAttribute('aria-current', 'true') : a.removeAttribute('aria-current'); if (on) { const s = a.closest('.side'), r = a.getBoundingClientRect(), b = s.getBoundingClientRect(); if (r.top < b.top + 40 || r.bottom > b.bottom - 40) s.scrollTop += r.top - b.top - b.height / 2; } } }); if (scrollY > 60) store.set('last', { u: page + '#' + h.id, t: h.dataset.t }); };
  addEventListener('scroll', () => { if (!busy) { busy = true; requestAnimationFrame(look); } }, { passive: true }); look(); } }
{ const b = $('.back'), l = store.get('last', null); if (b && l && /^[\w/.-]+#[\w-]+$/.test(l.u)) { b.hidden = false; b.append('接着上次读：', el('a', { href: l.u }, l.t)); } }
{ const c = $('.side a[aria-current=page]'); if (c) { const s = c.closest('.side'); s.scrollTop = c.offsetTop - s.clientHeight / 2; } }
Object.assign(window.CPT, { el, store, ink: { sv, pen, ring, tick, draw, okMark }, whole, tools, place, diagnose, where, lookFor });   // for run.js
})();
