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
| `static/` | 网页的样式和交互；`run.js` 和 `py/worker.js` 负责在网页里运行 Python |
| `fixes.py`、`figs.py` | 批改练习的题目，以及每章开头那张图的内容 |
| `bugs.py` | 报错查询认得哪些报错，原因大多取自教程里的报错对照表 |
| `print.py` | PDF 的排版 |
| `art/` | 重画每章开头的图（`figures.py`）和首页头图（`banner.py`），用法写在文件开头 |

字体和网页里的 Python 都是开源的，许可说明在网站的 `fonts/LICENSE.txt` 和 `py/LICENSE.txt`。
