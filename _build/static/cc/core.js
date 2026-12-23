/* The small part of an operating system (WASI) that the C compiler and the compiled programs ask for:
   files that live in memory, a keyboard that hands over one line at a time, a screen, a clock. */
(root => { 'use strict';
const enc = new TextEncoder(), OK = 0, BADF = 8, EXIST = 20, INVAL = 28, NOENT = 44;
class Exit { constructor(code) { this.code = code; } }
class TooMuch {}
const clean = p => p.replace(/^(?:\.?\/)+/, '');
/* A double as exact decimal digits, rounded to even like glibc does. */
const expand = v => { const b = new DataView(new ArrayBuffer(8)); b.setFloat64(0, v); const q = b.getBigUint64(0), e = Number(q >> 52n & 2047n); return [(q & 0xfffffffffffffn) | (e ? 0x10000000000000n : 0n), (e || 1) - 1075]; };
function fixed(v, p) { const [m, e] = expand(v); let n = m, d = 1n; if (e > 0) n <<= BigInt(e); else d <<= BigInt(-e); if (p > 0) n *= 10n ** BigInt(p); else d *= 10n ** BigInt(-p); let q = n / d; const r = 2n * (n % d); if (r > d || (r === d && q & 1n)) q++; return q.toString(); }
function science(v, p) { if (!v) return ['0'.repeat(p + 1), 0]; let x = Math.floor(Math.log10(v)) - 1; for (;;) { const q = fixed(v, p - x); if (q.length <= p + 1) return [q, x]; x++; } }   // from below: 9.9999999999999996e+87 is not yet 1e+88
function digits(v, c, p, alt) {
  if (!Number.isFinite(v)) return Number.isNaN(v) ? 'nan' : 'inf'; if (c === 'a') return hex(v, alt); if (p < 0) p = 6;
  const put = (q, n) => n ? q.slice(0, -n) + '.' + q.slice(-n) : q + (alt ? '.' : ''), exp = (q, x, n) => put(q, n) + 'e' + (x < 0 ? '-' : '+') + String(Math.abs(x)).padStart(2, '0');
  if (c === 'f') return put(fixed(v, p).padStart(p + 1, '0'), p); if (c === 'e') return exp(...science(v, p), p);
  p = p || 1; let [q, x] = science(v, p - 1); const f = x >= -4 && x < p; if (!alt) q = f && x >= 0 ? q.slice(0, x + 1) + q.slice(x + 1).replace(/0+$/, '') : q[0] + q.slice(1).replace(/0+$/, '');
  return f ? x < 0 ? '0.' + '0'.repeat(-x - 1) + q : put(q, q.length - x - 1) : exp(q, x, q.length - 1);
}
const hex = (v, alt) => { if (!v) return '0x0' + (alt ? '.' : '') + 'p+0'; const [m, e] = expand(v), k = m >> 52n, f = (m & 0xfffffffffffffn).toString(16).padStart(13, '0').replace(/0+$/, ''); return `0x${k}${f || alt ? '.' : ''}${f}p${k ? e + 52 < 0 ? '' : '+' : ''}${e + 52}`; };
const near = (r, back, x) => { const n = Math.round(r); return back(n) === x ? n : r; };   // log10(1000) is 3 in every browser
/* x to the power of a whole number, worked out with twice the digits: the same in every browser, and the same as glibc */
const two = (a, b) => { const p = a * b, c = a * 134217729, d = b * 134217729, ah = c - (c - a), al = a - ah, bh = d - (d - b), bl = b - bh; return [p, ((ah * bh - p) + ah * bl + al * bh) + al * bl]; };
const times = ([a, b], [c, d]) => { const [p, q] = two(a, c), e = q + a * d + b * c, s = p + e; return [s, e - (s - p)]; };
function pow(x, y) {
  if (!Number.isInteger(y) || Math.abs(y) > 1024 || !x || !Number.isFinite(x)) return x ** y; let n = Math.abs(y), r = [1, 0], b = [x, 0];
  for (;;) { if (n & 1) r = times(r, b); n >>= 1; if (!n) break; b = times(b, b); }
  let v = r[0] + r[1]; if (y < 0) { const q = 1 / r[0], [p, e] = two(q, r[0]); v = q + q * ((1 - p) - e - q * r[1]); }
  return Math.abs(v) > 1e-290 && Math.abs(v) < 1e290 ? v : x ** y;
}
const KINDS = { a: /[\p{L}\p{N}\p{M}]/u, u: /\p{Lu}/u, l: /\p{Ll}/u, p: /[\p{P}\p{S}]/u, s: /\s/, v: /[^\p{C}]/u, g: /[^\p{C}\s]/u, c: /[\p{Cc}\u2028\u2029]/u };
const maths = { pow, log10: x => near(Math.log10(x), n => 10 ** n, x), log2: x => near(Math.log2(x), n => 2 ** n, x), cbrt: x => near(Math.cbrt(x), n => n ** 3, x), fmod: (x, y) => x % y, exp2: x => pow(2, x) };
function wasi({ args, files = new Map(), readLine = () => null, write = () => {}, tick = () => {} }) {
  let mem; const fds = new Map([[0, { in: true }], [1, { out: 1 }], [2, { out: 2 }], [3, { dir: '/' }], [4, { dir: '.' }]]), D = () => new DataView(mem.buffer), U = () => new Uint8Array(mem.buffer), argv = args.map(a => enc.encode(a + '\0')); let next = 5, line = new Uint8Array(0);
  const str = (p, n) => new TextDecoder().decode(U().slice(p, p + n)), iov = (p, n) => { const d = D(); return Array.from({ length: n }, (_, i) => [d.getUint32(p + i * 8, true), d.getUint32(p + i * 8 + 4, true)]); };
  const stat = (p, type, size) => { const d = D(); for (let i = 0; i < 64; i += 8) d.setBigUint64(p + i, 0n, true); d.setUint8(p + 16, type); d.setBigUint64(p + 24, 1n, true); d.setBigUint64(p + 32, BigInt(size), true); return OK; };
  const grow = (f, n) => { if (n > f.data.length) { const b = new Uint8Array(Math.max(n, f.data.length * 2, 4096)); b.set(f.data.subarray(0, f.size)); f.data = b; } if (n > f.size) f.size = n; };
  const api = {
    args_sizes_get(n, s) { D().setUint32(n, argv.length, true); D().setUint32(s, argv.reduce((a, b) => a + b.length, 0), true); return OK; },
    args_get(v, b) { for (const a of argv) { D().setUint32(v, b, true); U().set(a, b); v += 4; b += a.length; } return OK; },
    environ_sizes_get(n, s) { D().setUint32(n, 0, true); D().setUint32(s, 0, true); return OK; }, environ_get: () => OK,
    fd_prestat_get(fd, p) { if (!fds.get(fd)?.dir) return BADF; D().setUint32(p, 0, true); D().setUint32(p + 4, 1, true); return OK; },
    fd_prestat_dir_name(fd, p) { U()[p] = fds.get(fd).dir.charCodeAt(0); return OK; },
    fd_fdstat_get(fd, p) { const f = fds.get(fd); if (!f) return BADF; const d = D(); for (let i = 0; i < 24; i += 8) d.setBigUint64(p + i, 0n, true); d.setUint8(p, f.file ? 4 : f.dir ? 3 : 2); d.setBigUint64(p + 8, 0xffffffffn, true); d.setBigUint64(p + 16, 0xffffffffn, true); return OK; },
    path_open(dir, look, p, n, flags, r1, r2, fdflags, out) {
      const name = clean(str(p, n)); let f = files.get(name); if (!f && !(flags & 1)) return NOENT; if (f && flags & 4 && flags & 1) return EXIST;
      if (f instanceof Uint8Array) f = { data: f, size: f.length, shared: true }; if (!f || flags & 8) { f = { data: new Uint8Array(0), size: 0 }; files.set(name, f); } const fd = next++; fds.set(fd, { file: f, at: fdflags & 1 ? f.size : 0 }); D().setUint32(out, fd, true); return OK;
    },
    path_filestat_get(dir, look, p, n, out) { const name = clean(str(p, n)), f = files.get(name); if (f) return stat(out, 4, f.size ?? f.length); for (const k of files.keys()) if (!name || k.startsWith(name + '/')) return stat(out, 3, 0); return NOENT; },
    path_unlink_file(dir, p, n) { return files.delete(clean(str(p, n))) ? OK : NOENT; },
    path_rename(d, p, n, d2, q, m) { const a = clean(str(p, n)); if (!files.has(a)) return NOENT; files.set(clean(str(q, m)), files.get(a)); files.delete(a); return OK; },
    fd_filestat_get(fd, p) { const f = fds.get(fd); return f ? stat(p, f.file ? 4 : f.dir ? 3 : 2, f.file ? f.file.size : 0) : BADF; },
    fd_close: fd => fds.delete(fd) ? OK : BADF,
    fd_seek(fd, off, whence, out) { const f = fds.get(fd); if (!f) return BADF; if (!f.file) return 70; const to = Number(off) + [0, f.at, f.file.size][whence]; if (to < 0) return INVAL; f.at = to; D().setBigUint64(out, BigInt(to), true); return OK; },
    fd_read(fd, p, n, out) {
      const f = fds.get(fd); if (!f) return BADF; let got = 0;
      for (const [a, len] of iov(p, n)) {
        if (f.in) { if (!line.length && !got) line = readLine() ?? new Uint8Array(0); const k = Math.min(len, line.length); U().set(line.subarray(0, k), a); line = line.subarray(k); got += k; if (k < len) break; }
        else if (f.file) { const k = Math.max(0, Math.min(len, f.file.size - f.at)); U().set(f.file.data.subarray(f.at, f.at + k), a); f.at += k; got += k; } else return BADF;
      }
      D().setUint32(out, got, true); return OK;
    },
    fd_write(fd, p, n, out) {
      const f = fds.get(fd); if (!f) return BADF; let put = 0;
      for (const [a, len] of iov(p, n)) { if (!len) continue; if (f.out) write(f.out, U().slice(a, a + len)); else if (f.file) { grow(f.file, f.at + len); f.file.data.set(U().subarray(a, a + len), f.at); f.at += len; } else return BADF; put += len; }
      D().setUint32(out, put, true); return OK;
    },
    random_get(p, n) { crypto.getRandomValues(U().subarray(p, p + n)); return OK; },
    clock_time_get(id, prec, out) { D().setBigUint64(out, BigInt(Math.round((id === 1 ? performance.now() : Date.now()) * 1e6)), true); return OK; },
    proc_exit(code) { throw new Exit(code); }
  };
  const TM = d => [d.getSeconds(), d.getMinutes(), d.getHours(), d.getDate(), d.getMonth(), d.getFullYear() - 1900, d.getDay(), Math.round((new Date(d.getFullYear(), d.getMonth(), d.getDate()) - new Date(d.getFullYear(), 0, 1)) / 864e5), 0], born = performance.now();
  const js = {
    digits(v, conv, p, alt, buf) { const c = String.fromCharCode(conv), low = c.toLowerCase(); let t = digits(v, low, p, alt); if (c !== low) t = t.toUpperCase(); U().set(enc.encode(t), buf); return Number.isFinite(v) ? t.length : -t.length; },
    number(p, n) { const t = str(p, n).toLowerCase(); return /inf/.test(t) ? t[0] === '-' ? -Infinity : Infinity : Number(t); },
    calendar(t, utc, p) { const d = new Date(t * 1000); TM(utc ? new Date(d.getTime() + d.getTimezoneOffset() * 6e4) : d).forEach((v, i) => D().setInt32(p + i * 4, v, true)); },
    seconds(p) { const g = i => D().getInt32(p + i * 4, true); return Math.floor(new Date(g(5) + 1900, g(4), g(3), g(2), g(1), g(0)).getTime() / 1000); },
    ran: () => Math.round((performance.now() - born) * 1000), tick,
    sleep(ms) { const end = performance.now() + ms; do tick(); while (performance.now() < end); },
    letter(c, what) { const s = String.fromCodePoint(c), k = String.fromCharCode(what), one = t => [...t].length === 1 ? t.codePointAt(0) : c; return k === 'U' ? one(s.toUpperCase()) : k === 'L' ? one(s.toLowerCase()) : +KINDS[k].test(s); }
  };
  return { env: { wasi_snapshot_preview1: api, js, math: new Proxy(maths, { get: (o, k) => o[k] ?? Math[k] }) }, attach: m => mem = m };
}
function start(module, opt) {   // runs _start, gives back the exit code; what the program did wrong comes out as an exception
  const w = wasi(opt), imp = {}; for (const { module: m, name } of WebAssembly.Module.imports(module)) (imp[m] ??= {})[name] = w.env[m]?.[name.replace('@', '')] ?? (() => 52);
  const { exports: x } = new WebAssembly.Instance(module, imp); w.attach(x.memory); opt.memory?.(x.memory);
  try { x._start(); return 0; } catch (e) { if (e instanceof Exit) return e.code; throw e; }
}
root.CRun = { start, Exit, TooMuch };
})(typeof self === 'undefined' ? globalThis : self);
