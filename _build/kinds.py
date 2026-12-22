"""After C code was added or changed: find out which fragments compile once #include and main are put around them.
    python3 kinds.py <main branch folder>   -> code_kinds.json"""
import glob, json, os, re, subprocess, sys, tempfile
HERE = os.path.dirname(os.path.abspath(__file__)); NEED = {'stdlib.h': r'\b(abs|malloc|free|rand|srand|qsort|atoi|exit)\s*\(', 'string.h': r'\b(strlen|strcpy|strcmp|strcat|memset|memcpy)\s*\(', 'math.h': r'\b(pow|round|fabs|sqrt|floor|ceil)\s*\(', 'time.h': r'\btime\s*\('}


def whole(t, inc): return ''.join(f'#include <{h}>\n' for h in inc) + '\nint main(void) {\n' + ''.join('    ' + l + '\n' if l else '\n' for l in t.split('\n')) + '    return 0;\n}\n'


def compiles(src):
    with tempfile.TemporaryDirectory() as d:
        open(d + '/a.c', 'w').write(src); return subprocess.run(['gcc', '-std=c11', '-Werror=implicit-function-declaration', '-Werror=int-conversion', d + '/a.c', '-o', d + '/a', '-lm'], capture_output=True).returncode == 0


if __name__ == '__main__':
    old = json.load(open(HERE + '/code_kinds.json')); new = {}
    for f in sorted(glob.glob(sys.argv[1] + '/c/*.md')):
        for t in re.findall(r'```c\n(.*?)\n```', open(f).read(), re.S):
            inc = ['stdio.h'] + [h for h, p in NEED.items() if re.search(p, t)]
            if re.search(r'\bint main\b', t): k = dict(kind='full' if '#include' in t else 'none', inc=[])
            elif t in old: k = old[t]
            else: k = dict(kind='frag', inc=inc) if compiles(whole(t, inc)) else dict(kind='none', inc=[])
            new[t] = k
    json.dump(new, open(HERE + '/code_kinds.json', 'w'), ensure_ascii=False, indent=0); print(len(new), 'blocks,', sum(v['kind'] == 'frag' for v in new.values()), 'fragments,', len(set(new) - set(old)), 'new')
