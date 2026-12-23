"""Put what the page needs side by side: the compiler, and one file with all headers and the library.
    python3 pack.py <xcc folder> <folder to write to>"""
import json, os, shutil, sys

src, out = sys.argv[1:]
names = json.load(open(src + '/src/wcc/www/lib_list.json')); files = []


def walk(node, path):
    for name, x in node.items():
        if isinstance(x, dict): walk(x, path + name + '/')
        elif name != 'cc': files.append((path + name, open(os.path.join(src, x.replace('./lib/', './lib64/')), 'rb').read()))


walk(names, '')
# first line: names and sizes; then the files themselves, one after the other
head = json.dumps([[n, len(b)] for n, b in files], separators=(',', ':')) + '\n'
open(out + '/files.bin', 'wb').write(head.encode() + b''.join(b for _, b in files))
shutil.copyfile(src + '/cc.wasm', out + '/cc.wasm')
open(out + '/LICENSE.txt', 'w').write('cc.wasm、files.bin\n\nC 编译器 xcc，MIT 许可，源码在 https://github.com/tyfkda/xcc\n改过的地方：报错和警告的说法和 gcc 一致，long 和指针占 8 个字节，运行时检查下标和指针，printf、scanf 等函数的结果和 Linux 上的 gcc 一致。\n改动的内容和生成办法在网站分支的 _build/cc 文件夹里。\n\n' + open(src + '/LICENSE').read())
print(len(files), 'files,', os.path.getsize(out + '/files.bin'), 'bytes; compiler', os.path.getsize(out + '/cc.wasm'), 'bytes')
