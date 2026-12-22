/* Python handbook: run the examples in the page, change them, see what a mistake looks like. */
(() => { 'use strict';
if (!window.Worker || !window.WebAssembly) return;
const D = document, $ = (s, r = D) => r.querySelector(s), HOME = D.documentElement.dataset.root || '';
const el = (t, a = {}, ...kids) => { const e = D.createElement(t); for (const [k, v] of Object.entries(a)) if (v != null && v !== false) k.startsWith('on') ? e.addEventListener(k.slice(2), v) : e.setAttribute(k, v === true ? '' : v); e.append(...kids.filter(x => x != null && x !== false)); return e; };
const WORDS = /^(?:False|None|True|and|as|assert|async|await|break|class|continue|def|del|elif|else|except|finally|for|from|global|if|import|in|is|lambda|nonlocal|not|or|pass|raise|return|try|while|with|yield)$/;
const TOKEN = /(#.*)|((?:[rbfu]{0,2})(?:"""[\s\S]*?(?:"""|$)|'''[\s\S]*?(?:'''|$)|"(?:\\.|[^"\\\n])*(?:"|(?=\n)|$)|'(?:\\.|[^'\\\n])*(?:'|(?=\n)|$)))|([A-Za-z_\u4e00-\u9fff][\w\u4e00-\u9fff]*)|(\d[\w.]*)/gi;
/* colours; with grid, Chinese in front of a trailing comment takes exactly two columns so that the comments line up */
const WIDE = /([\u2014\u2026\u2103\u3000-\u303f\u4e00-\u9fff\uff00-\uffef]+)/;
function paint(t, grid) {
  const seg = []; let i = 0; for (const m of t.matchAll(TOKEN)) { const k = m[1] ? 'c' : m[2] ? 's' : m[4] ? 'n' : WORDS.test(m[3]) ? 'k' : ''; if (!k) continue; if (m.index > i) seg.push(['', t.slice(i, m.index)]); seg.push([k, m[0]]); i = m.index + m[0].length; } seg.push(['', t.slice(i)]);
  const lines = [[]]; for (const [k, v] of seg) v.split('\n').forEach((x, n) => { if (n) lines.push([]); if (x) lines[lines.length - 1].push([k, x]); });
  return lines.flatMap((L, n) => { const g = grid && L.length > 1 && L[L.length - 1][0] === 'c', put = v => g ? v.split(WIDE).map((x, j) => j % 2 ? el('b', { class: 'z', style: `--z:${[...x].length}` }, x) : x) : [v]; return [n ? '\n' : '', ...L.map(([k, v]) => k === 'c' ? el('i', { class: k }, v) : k ? el('i', { class: k }, ...put(v)) : put(v)).flat()]; });
}
const LIMIT = 10; let worker, warm = false, job = null, told = false;
function stop(note) { if (worker) { worker.terminate(); worker = null; warm = false; } if (job) { const j = job; job = null; j.end({ note }); } }
function start() {
  if (worker) return; worker = new Worker(HOME + 'py/worker.js');
  worker.onmessage = ({ data }) => { if (data.fail) return stop('Python 没有下载成功。检查一下网络，再点一次运行。'); if (data.ready) { warm = true; if (job) job.go(); return; } if (job) { job.show(data); if (data.done) { const j = job; job = null; j.end(data); } } };
  worker.onerror = e => { e.preventDefault(); stop('Python 没有启动成功。检查一下网络，再点一次运行。'); };
}
D.querySelectorAll('.code.python').forEach(box => {
  const code = $('code', box), first = code.textContent, bar = $('.bar', box); let area, stdin, ran, out, foot, clock, undo;
  const go = el('button', { type: 'button', class: 'go', onclick: () => job && job.box === box ? stop('已停下。') : run() }, '运行'); bar.prepend(go);
  function open() {   // from now on the code can be changed
    const pre = $('pre', box), grow = () => { code.replaceChildren(...paint(area.value + (area.value.endsWith('\n') ? ' ' : ''), D.activeElement !== area)); undo.hidden = area.value === first; };
    area = el('textarea', { spellcheck: 'false', autocapitalize: 'off', autocomplete: 'off', autocorrect: 'off', 'aria-label': '代码，可以改', rows: 1 }); area.value = first;
    undo = el('button', { type: 'button', hidden: true, onclick: () => { area.value = first; grow(); area.focus(); } }, '还原'); go.after(undo);
    const hold = el('div', {}); pre.replaceWith(el('div', { class: 'ed' }, hold)); hold.append(pre, area); grow(); for (const e of ['input', 'focus', 'blur']) area.addEventListener(e, () => setTimeout(grow));
    area.addEventListener('keydown', e => { if (e.isComposing) return; if (e.key === 'Enter' && (e.ctrlKey || e.metaKey)) { e.preventDefault(); run(); }
      else if (e.key === 'Enter' && !e.shiftKey) { const t = area.value.slice(0, area.selectionStart), l = t.slice(t.lastIndexOf('\n') + 1), pad = l.match(/^ */)[0] + (/:\s*(#.*)?$/.test(l) ? '    ' : ''); if (pad) { e.preventDefault(); area.setRangeText('\n' + pad, area.selectionStart, area.selectionEnd, 'end'); area.dispatchEvent(new Event('input')); } } });
    ran = el('div', { class: 'ran', 'aria-live': 'polite' }); box.append(ran); if (box.dataset.in) feed(box.dataset.in);
  }
  function feed(t) { stdin = el('textarea', { rows: Math.max(1, t.split('\n').length), spellcheck: 'false', autocapitalize: 'off' }); stdin.value = t; ran.before(el('label', { class: 'stdin' }, '键盘输入，一行对应一个 input()', stdin)); }
  function run() {
    if (!area) open(); if (!stdin && /\binput\s*\(/.test(area.value)) feed(''); if (job) stop('已停下。'); start(); out = el('pre'); foot = el('div'); ran.replaceChildren(out, foot); let any = false; out.hidden = true;
    foot.append(el('p', { class: 'tip' }, warm ? '正在运行…' : '正在准备 Python，第一次要下载约 6 MB，之后就快了。'));
    const slow = setTimeout(() => { if (job === me && !warm) foot.replaceChildren(el('p', { class: 'tip' }, '网络有点慢，还在下载。可以先往下看，好了会自动出结果。')); }, 15000);
    const me = job = { box,
      go() { foot.replaceChildren(); worker.postMessage({ code: area.value, stdin: stdin ? stdin.value : '' }); clock = setTimeout(() => stop(`运行了 ${LIMIT} 秒还没有结束，先停下了。看看循环条件会不会一直成立。`), LIMIT * 1000); },
      show({ parts }) { if (parts.length) out.hidden = false; for (const [k, t] of parts) { any = true; out.append(el('i', { class: k }, t)); } },
      end(d) {
        clearTimeout(clock); clearTimeout(slow); go.textContent = '运行'; foot.replaceChildren(); const say = (...x) => foot.append(el('p', {}, ...x)), tip = (...x) => foot.append(el('p', { class: 'tip' }, ...x));
        if (d.note) say(d.note); if (d.much) say('输出太多，后面的省略了。看看是不是循环停不下来。');
        if (d.error) { any = true; out.append(el('i', { class: 'e' }, d.error.trimEnd())); const h = window.CPT.diagnose(d.error)[0]; if (h) { const w = el('span'); w.innerHTML = h.r.why; say(el('b', {}, h.where ? h.where + '：' : ''), w, '。', ...window.CPT.where(h.r)); } }
        if (d.names) tip(d.names.length ? '运行完了，没有输出。变量现在的值：' : '运行完了，没有输出。', ...d.names.flatMap(([k, v], i) => [i ? '，' : '', el('code', {}, `${k} = ${v}`)]), d.names.length ? '。' : '');
        if (d.bare) tip('灰色的是这一行算出来的值。写成 .py 文件运行时，要用 print 才会显示。');
        out.hidden = !any; if (!told && !d.note) { told = true; tip('代码可以直接改，改完再点运行。'); }
      } };
    go.textContent = '停止'; if (warm) me.go();
  }
});
window.CPT.place();
})();
