"""The exercises are marked in the page. The inputs stand here; what has to come out is found by running the answers of the books.
    python3 tests.py <main branch folder>   -> tests.json"""
import glob, json, os, re, subprocess, sys, tempfile
HERE = os.path.dirname(os.path.abspath(__file__))
# chapter-number of the exercise, py- for the questions of the Python handbook: one string per test. A program that reads nothing has one test, ''. No tests: there is a place to write, but nothing to compare
INPUTS = {
 '01-1': [''], '01-2': [''], '01-3': [''],
 '02-1': [''], '02-2': [''], '02-3': [''],
 '03-1': ['3.5 2', '1 1', '10.25 4.5', '0.3 0.4'],
 '03-2': ['14:05', '00:00', '23:59', '07:30'],
 '03-3': ['305 B', '12\nC', '1001   A'],
 '04-1': ['3725', '59', '3600', '86399'],
 '04-2': ['37 5', '35 5', '1 6', '100 7'],
 '04-3': ['18 22', '20 20', '1 2', '0 5'],
 '05-1': ['472', '120', '999', '805'],
 '05-2': ['5 10', '1 0', '3 4', '7 20'],
 '05-3': ['c', 'y', 'a', 'w', 'z'],
 '06-1': ['12 4', '12 5', '12 0', '0 5', '7 7'],
 '06-2': ['3 4 5', '2 2 2', '1 2 3', '5 1 1', '1 5 1', '4 4 7'],
 '06-3': ['1', '4', '20', '9', '10', '24'],
 '07-1': ['1', '5', '6', '7', '0', '8'],
 '07-2': ['w', 'S', 'a', 'D', 'W', 'x'],
 '08-1': [''],
 '08-2': ['5\n7 3 9 3 8', '1\n4', '3\n-5 -2 -9', '4\n6 6 6 6'],
 '08-3': [''],
 '08-4': ['472', '120', '7', '1000', '98765'],
 '09-1': ['7\n9000 8500 3000 8000 12000 8100 500', '1\n100', '5\n8000 8000 8000 8000 8000', '6\n7999 8001 9000 100 200 8000'],
 '10-1': ['4', '1', '6'],
 '10-2': [''],
 '10-3': ['1 3 2 5 8', '5', '9 8 7', '1 2 3 4 5 6'],
 '10-4': ['I  love   C', '  hello world  ', 'C', 'a b c d'],
 '11-1': ['345 12', '12 34', '7 1000', '100000 99999'],
 '11-2': ['5 3', '2 2', '8 5'],
 '11-3': [''],
 '12-1': ['2 10', '3 0', '5 3', '7 1'],
 '12-2': ['472', '5', '90210'],
 '12-3': ['3', '5', '1', '2', '20'],
 '13-1': ['5\n10 20 30 40 50\n2', '3\n1 2 3\n1', '3\n1 2 3\n3', '4\n7 7 8 8\n2'],
 '13-2': ['6\n3 1 3 6 3 1', '1\n4', '8\n2 2 2 2 5 5 6 1'],
 '13-3': ['6\n3 1 3 2 1 5', '1\n8', '5\n4 4 4 4 4', '7\n-1 2 -1 3 2 0 3'],
 '14-1': ['level', 'hello', 'a', 'abba', 'abca'],
 '14-2': ['aBc9', 'HELLO', 'x-Y_z', '2026'],
 '14-3': ['sun flower', 'a b', 'C language'],
 '15-1': ['1 2 3\n4 5 6\n7 8 9', '0 0 0\n0 5 0\n0 0 0', '-1 2 4\n7 1 3\n5 6 -2'],
 '15-2': ['X O O\n. X .\nO . X', 'X X X\nO O .\n. . .', 'O X .\nO X .\n. X O', 'X O X\nX O O\nO X X', 'O O O\nX X .\n. X .', '. . X\nO X O\nX . .'],
 '17-1': ['3725', '0', '59', '86399'],
 '17-2': ['3 12', '3 10', '0 5', '-4 8', '7 0'],
 '18-1': ['6\n4 1 4 2 4 3\n4', '3\n1 2 3\n9', '5\n7 7 7 7 7\n7'],
 '18-2': ['6', '1', '20', '8'],
 '19-1': [], '19-2': [''],
 '20-1': ['0 0 4 7', '1 1 1 1', '-2 3 5 -8', '0.5 1.5 2.5 3.5'],
 '20-2': ['3\nLi 8801\nWang 0571\nSun 6620\nWang', '2\nAmy 100\nBob 200\nTom', '1\nZoe 0001\nZoe'],
 '20-3': ['3\nLions 5 2\nTigers 5 3\nBears 6 0', '1\nCats 0 0', '4\nB 1 0\nA 1 0\nD 0 3\nC 2 0'],
 'py-1': ['3 5', '10 4', '0 0', '-2 7'],
 'py-2': ['135', '60', '59', '0', '1439'],
 'py-3': ['5', '30', '65', '6', '59', '60'],
 'py-4': ['18', '17', '60'],
 'py-5': [''], 'py-6': [''],
 'py-7': ['hello', 'a', 'Python'],
 'py-8': [''],
 'py-9': ['9 8 10 7 8', '1 2 3', '5 5 5 5', '10 0 10 0 9 9'],
 'py-10': ['banana', 'rhythm', 'education', 'aeiou'],
 'py-11': [],
 'py-12': ['a b a c b a', 'hi', 'red blue red blue red'],
}


def exercises(folder):
    """number, statement, program of the answer"""
    for f in sorted(glob.glob(folder + '/c/[0-9]*.md')):
        s = open(f).read(); at = s.find('</a>本章练习')
        for m in re.finditer(r'\*\*练习 (\d+)\*\*(.*?)<details>(.*?)</details>', s[at:] if at > 0 else '', re.S):
            C = [t for t in re.findall(r'```c\n(.*?)\n```', m[3], re.S) if re.search(r'\bint main\b', t)]; yield f'{os.path.basename(f)[:2]}-{m[1]}', m[2], C[-1] if C else None
    s = open(folder + '/python/README.md').read(); s = s[s.index('<a id="pd"></a>'):s.index('<a id="pe"></a>')]
    for m in re.finditer(r'\*\*(\d+)\.\*\*(.*?)<details>(.*?)</details>', s, re.S): yield f'py-{m[1]}', m[2], re.findall(r'```python\n(.*?)\n```', m[3], re.S)[-1]


if __name__ == '__main__':
    out = {}; left = set(INPUTS)
    for key, text, answer in exercises(sys.argv[1]):
        if key not in INPUTS: print('没有批改：', key, re.sub(r'\s+', ' ', text)[1:40]); continue
        left.remove(key); assert answer, key
        with tempfile.TemporaryDirectory() as d:
            if key.startswith('py'): open(d + '/a.py', 'w').write(answer + '\n'); run = [sys.executable, d + '/a.py']
            else: open(d + '/a.c', 'w').write(answer + '\n'); run = [d + '/a']; subprocess.run(['gcc', '-Wall', '-Werror', '-fsanitize=address,undefined', d + '/a.c', '-o', d + '/a', '-lm'], check=True)
            out[key] = [[t, subprocess.run(run, input=t + '\n', capture_output=True, text=True, check=True, timeout=5).stdout.rstrip()] for t in INPUTS[key]]
        assert not INPUTS[key] or len(INPUTS[key]) == 1 or len({o for _, o in out[key]}) > 1, key
    assert not left, left; json.dump(out, open(HERE + '/tests.json', 'w'), ensure_ascii=False, indent=0); print(len(out), '道练习，', sum(map(len, out.values())), '组输入')
