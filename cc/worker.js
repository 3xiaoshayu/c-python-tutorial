/* Compiles one C program and runs it, away from the page. The compiler is xcc (https://github.com/tyfkda/xcc, MIT licence),
   changed so that messages, warnings and results are those of gcc on 64-bit Linux; _build/cc shows how it is made. */
importScripts('core.js' + location.search);
const { start, TooMuch } = CRun, enc = new TextEncoder(), LIMIT = 10, MOST = 20000;
const FLAGS = '-m64 -I/usr/include -L/usr/lib -Wl,--isolate -fguard -fwatch --stack-size=8388608 -o a.wasm main.c'.split(' ');
class TooLong {}

const get = async name => { const r = await fetch(name + location.search); if (!r.ok) throw new Error(name + ' ' + r.status); return r.arrayBuffer(); };
const ready = Promise.all([get('cc.wasm').then(b => WebAssembly.compile(b)), get('files.bin')]).then(([cc, pack]) => {
  const all = new Uint8Array(pack), end = all.indexOf(10), files = new Map(); let at = end + 1;   // the first line lists names and sizes
  for (const [name, size] of JSON.parse(new TextDecoder().decode(all.subarray(0, end)))) { files.set(name, all.subarray(at, at + size)); at += size; }
  return { cc, files };
});
ready.then(() => postMessage({ ready: true }), e => postMessage({ fail: String(e), old: e instanceof WebAssembly.CompileError }));

function compile({ cc, files }, code) {
  const all = new Map(files), dec = new TextDecoder(); all.set('main.c', enc.encode(code)); let said = '', status;
  try { status = start(cc, { args: ['cc', ...FLAGS], files: all, write: (_, b) => said += dec.decode(b, { stream: true }) }); } catch { return { said: '', lost: true }; }   // only a monster of a program gets here
  const f = status === 0 && all.get('a.wasm'); return { said, wasm: f && f.data.slice(0, f.size) };
}

/* What stopped the program? The browsers use different words for it. */
const FAULTS = [[/unreachable/i, 'check'], [/zero/i, 'zero'], [/unrepresentable|overflow/i, 'range'], [/table|indirect|signature|null function/i, 'call'], [/bounds/i, 'address']];
function fault(e, note) {
  if (e instanceof TooMuch) return 'much'; if (e instanceof TooLong) return 'long';
  if (!(e instanceof WebAssembly.RuntimeError)) return 'deep';   // the stack of the browser itself: RangeError or InternalError
  const k = (FAULTS.find(([re]) => re.test(e.message)) || [])[1] || 'address';
  return k === 'check' ? ['address', 'address', 'index', 'index', 'stack', 'past', 'literal'][note.reason] || 'address' : k;
}

function run(wasm, stdin) {
  const lines = (stdin && !stdin.endsWith('\n') ? stdin + '\n' : stdin).match(/[^\n]*\n/g) || [], born = performance.now(), dec = [0, 1, 2].map(() => new TextDecoder()), more = {}; let parts = [], at = 0, size = 0, mem;
  const flush = () => { if (parts.length) postMessage({ parts }); parts = []; at = performance.now(); };
  const put = (kind, text) => { if (!text) return; size += text.length; const last = parts[parts.length - 1]; if (last && last[0] === kind) last[1] += text; else parts.push([kind, text]); if (performance.now() - at > 80) flush(); if (size > MOST) throw new TooMuch(); };
  const note = () => { if (!mem) return {}; const d = new DataView(mem.buffer), g = i => d.getInt32(i, true); return { line: g(4), reason: g(8), value: g(12), limit: g(16) }; };
  try {
    more.code = start(new WebAssembly.Module(wasm), { args: ['main'], memory: m => mem = m, write: (fd, b) => put(fd === 2 ? 'e' : 'o', dec[fd].decode(b, { stream: true })),
      readLine() { if (!lines.length) { more.starved = true; return null; } const l = lines.shift(); put('i', l); return enc.encode(l); },
      tick() { if (performance.now() - born > LIMIT * 1000) throw new TooLong(); if (performance.now() - at > 80) flush(); } });
  } catch (e) { if (e instanceof WebAssembly.CompileError || e instanceof WebAssembly.LinkError) more.lost = true; else { const n = note(); more.fault = fault(e, n); Object.assign(more, { line: n.line, value: n.value, limit: n.limit }); } }
  if (more.code === 134) more.line = note().line;   // abort, a failed assert, a wrong free
  flush(); return more;
}

onmessage = async ({ data }) => {
  let all; try { all = await ready; } catch { return; }
  const c = compile(all, data.code); if (!c.wasm) return postMessage({ parts: [], done: true, said: c.said, lost: c.lost, failed: true });
  postMessage({ parts: [], said: c.said }); postMessage({ parts: [], done: true, said: c.said, ...run(c.wasm, data.stdin) });
};
