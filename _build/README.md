# 怎么重新生成网站和 PDF

教程的正文在 main 分支，改内容只改那里的 Markdown。这个文件夹里的程序把它变成网页和 PDF。

## 准备一次

需要 Python 3、Node.js、gcc、pandoc、qpdf、pdftoppm（poppler）和 Chrome。

```bash
cd _build
npm install
pip install beautifulsoup4 lxml pygments playwright pypdf numpy pillow fonttools brotli skia-pathops
```

## 改了正文以后

假设 main 分支放在 `../../main`，网站分支放在 `..`：

```bash
python3 kinds.py ../../main        # 加过或改过 C 代码时运行
python3 tests.py ../../main        # 改过练习或答案时运行
python3 print.py ../../main        # 两份 PDF，放进 main 分支的 pdf 文件夹
python3 build.py ../../main ..     # 网站
python3 check.py ../../main ..     # 核对文字、代码、链接和 PDF
```

最后把两个分支分别提交、推送。

## 文件

| 文件 | 管什么 |
| --- | --- |
| `book.py` | 把 Markdown 读成一章一章的内容，网站和 PDF 都用它 |
| `build.py` | 网页的结构 |
| `static/` | 网页的样式和交互。`run.js` 管代码框：运行、红笔记号、批改练习；`py/worker.js` 运行 Python，`cc/worker.js` 编译并运行 C |
| `c_inputs.json`、`py_inputs.json` | 例题运行时默认的键盘输入 |
| `tests.py` | 批改练习用的输入；该输出什么，用书里的答案算出来，写进 `tests.json` |
| `fixes.py`、`figs.py` | 找错题的题目，以及每章开头那张图的内容 |
| `bugs.py` | 报错查询认得哪些报错，原因大多取自教程里的报错对照表；程序在网页里出错时的说明也在这里 |
| `print.py` | PDF 的排版 |
| `art/` | 重画每章开头的图（`figures.py`）和首页头图（`banner.py`），用法写在文件开头 |
| `cc/` | 网页里的 C 编译器是怎么来的 |

## 网页里的 C 编译器

用的是开源编译器 [xcc](https://github.com/tyfkda/xcc)（MIT 许可），它能把自己编译成网页里能运行的程序。为了让初学者看到的和 Linux 上的 gcc 14 一样，改了这些地方：

- 报错和警告的说法、位置和 gcc 一致，补上了初学者最需要的警告，比如 `if (x = 0)`、没赋初值的变量、printf 和 scanf 的格式不对。
- `long`、`size_t` 和指针占 8 个字节。
- printf、scanf、数学函数、rand 的结果和 gcc 编译出来的程序一致。
- 运行时检查指针和下标，记住正在执行哪一行；数组越界、用了空指针、除以 0、停不下来的循环，都会停在出错的那一行。

重新生成，要多装 git、make 和 llvm-ar：

```bash
sh cc/build.sh        # 下载 xcc，打上补丁，编译，结果放进 static/cc
```

`cc/xcc.patch` 是对原有文件的改动，`cc/new/` 是新加的文件，其中 `diag.c` 管报错和警告，`watch.c` 管运行时的检查，`order.c` 让一个式子里先算哪一部分和 gcc 一样。有几种少见的写法还不支持，会直接说明：用 goto 跳进别的花括号里面、case 写在内层语句里、内嵌汇编。

字体、网页里的 Python 和 C 编译器都是开源的，许可说明在网站的 `fonts/LICENSE.txt`、`py/LICENSE.txt` 和 `cc/LICENSE.txt`。
