<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="assets/banner-dark.svg">
    <img src="assets/banner.svg" width="100%" alt="C / Python 入门教程。一节只讲一件事，写错了会怎样也写给你看。例如在 C 语言里，1 / 2 得 0，因为两个整数相除，小数就没了；改成 1.0 / 2 才得 0.5。">
  </picture>
</p>

<p align="center">
  <a href="https://3xiaoshayu.github.io/c-python-tutorial/"><picture>
    <source media="(prefers-color-scheme: dark)" srcset="assets/open-dark.svg">
    <img src="assets/open.svg" width="208" alt="打开网站">
  </picture></a>
</p>

给零基础同学写的中文编程入门资料。[网站](https://3xiaoshayu.github.io/c-python-tutorial/)上不用装任何软件，C 和 Python 的代码都能直接改、直接运行，练习写完当场批改；也可以就在这里读，或者下载 PDF。除了写法和例子，还会写明**写错了会看到什么**：输出变成什么样，编译器报哪一句错。真遇到的时候，你能自己认出来。

## 选一本开始

<p align="center">
  <a href="https://3xiaoshayu.github.io/c-python-tutorial/c/00-getting-started.html"><img src="assets/cover-c.png" width="41%" alt="C 语言入门教程的封面，点击在网站上读"></a>
  &nbsp;&nbsp;&nbsp;
  <a href="https://3xiaoshayu.github.io/c-python-tutorial/python/"><img src="assets/cover-python.png" width="41%" alt="Python 基础速查手册的封面，点击在网站上读"></a>
</p>

- **没学过编程**，读 C 语言入门教程，从第一行代码讲到指针和结构体。[在网站上读](https://3xiaoshayu.github.io/c-python-tutorial/c/00-getting-started.html)、[在 GitHub 上读](c/README.md)，或者下载 [PDF](pdf/c-tutorial.pdf)（166 页）。
- **学过一点 Python**，用 Python 基础速查手册理清重点，每个知识点都讲写法、用法和易错。[在网站上读](https://3xiaoshayu.github.io/c-python-tutorial/python/)、[在 GitHub 上读](python/README.md)，或者下载 [PDF](pdf/python-handbook.pdf)（25 页）。
- **想马上写几行**，用[网站上的代码框](https://3xiaoshayu.github.io/c-python-tutorial/#try)，C 和 Python 都行。
- **程序报错看不懂**，把报错整段粘进[报错查询](https://3xiaoshayu.github.io/c-python-tutorial/#bug)，马上知道多半错在哪、该看第几节。gcc、Dev-C++、Visual Studio 和 Python 的常见报错都认得。
- **想练练眼力**，做[批改练习](https://3xiaoshayu.github.io/c-python-tutorial/fix.html)：22 行有错的代码，点出错在哪，看红笔怎么改。

## 你以为的，和实际的

<table>
<tr><th width="340">代码</th><th width="280">以为</th><th width="280">实际（点开看原因）</th></tr>
<tr><td>C　<code>100 &lt;= n &lt;= 999</code></td><td>n 是三位数才成立</td><td><a href="c/06-conditions.md#s6-4"><b>永远成立</b></a></td></tr>
<tr><td>C　<code>100000 * 100000</code></td><td>一百亿</td><td><a href="c/04-arithmetic.md#s4-5"><b>1410065408</b></a></td></tr>
<tr><td>C　读完数字，再用 <code>%c</code> 读字母</td><td>读到字母</td><td><a href="c/03-input.md#s3-4"><b>读到回车</b></a></td></tr>
<tr><td>Python　<code>48 / 2</code></td><td>24</td><td><a href="python/README.md#p5"><b>24.0</b></a></td></tr>
<tr><td>Python　<code>round(2.5)</code></td><td>3</td><td><a href="python/README.md#p4"><b>2</b></a></td></tr>
<tr><td>Python　<code>lst = lst.append(10)</code></td><td>列表里多了个 10</td><td><a href="python/README.md#p12"><b>lst 变成 None</b></a></td></tr>
</table>

这样的地方，教程里都单独标成“易错”。

## 写错了，红笔标给你看

<p align="center">
  <a href="https://3xiaoshayu.github.io/c-python-tutorial/#try"><picture>
    <source media="(prefers-color-scheme: dark)" srcset="assets/run-dark.png">
    <img src="assets/run.png" width="100%" alt="网页里的 C 代码框：点了“运行”，第 6 行的末尾被红笔标出一个插入符号，下面是编译器的原文 expected ';' before 'return'，再下面写着：第 6 行：这一行的末尾漏了分号，去看 1.3 节">
  </picture></a>
</p>

网站上的代码都能运行。编译器报的英文原样显示，下面用中文说明哪一行、错在哪、去看第几节。数组越界、除以 0、死循环这类运行时才出现的问题，也会停在出错的那一行。

## 一节长什么样

<p align="center">
  <a href="c/06-conditions.md#s6-11"><picture>
    <source media="(prefers-color-scheme: dark)" srcset="assets/section-dark.png">
    <img src="assets/section.png" width="100%" alt="C 教程 6.11 节“交换两个变量”的原文，旁边用红笔标出：先给写法，配一道小例题，每一步怎么变，写错了会怎样">
  </picture></a>
</p>

这是 [6.11 节](c/06-conditions.md#s6-11)的原文，红字是批注。每章开头另有一张红笔批改图，先给你看一个典型错误，比如[第 4 章](c/04-arithmetic.md)；在网站上，这张图要你自己动手点。

例题和练习答案都实际编译运行过，和文中写的结果逐一核对（C 用 gcc 14，Python 用 3.13）。练习的答案默认折叠，先自己写，再点开对照；在网站上可以直接写，点“批改”就知道对不对。

## 全部目录

**C 语言入门教程**

<table>
<tr><th width="300">第一部分　基础</th><th width="300">第二部分　进阶</th><th width="300">第三部分　指针和结构体</th></tr>
<tr valign="top">
<td><a href="c/01-program-structure.md">1　程序的骨架</a><br><a href="c/02-variables-and-output.md">2　变量与输出</a><br><a href="c/03-input.md">3　输入</a><br><a href="c/04-arithmetic.md">4　算术运算</a><br><a href="c/05-digits-math-chars.md">5　拆数位、数学函数和字符</a><br><a href="c/06-conditions.md">6　条件判断</a><br><a href="c/07-switch.md">7　switch</a><br><a href="c/08-loops.md">8　循环</a><br><a href="c/09-solving-a-problem.md">9　怎样把一道题写成程序</a></td>
<td><a href="c/10-more-loops.md">10　循环进阶</a><br><a href="c/11-functions.md">11　函数</a><br><a href="c/12-recursion.md">12　递归</a><br><a href="c/13-arrays.md">13　一维数组</a><br><a href="c/14-strings.md">14　字符串</a><br><a href="c/15-2d-arrays.md">15　二维数组</a></td>
<td><a href="c/16-pointers.md">16　指针基础</a><br><a href="c/17-pointer-parameters.md">17　指针作函数参数</a><br><a href="c/18-pointers-and-arrays.md">18　指针与数组</a><br><a href="c/19-sizeof-and-2d-pointers.md">19　sizeof 与二维数组的指针</a><br><a href="c/20-structs.md">20　结构体</a><br><br><a href="c/appendix-cheatsheet.md">附录 A　速查表</a><br><a href="c/appendix-errors.md">附录 B　报错对照表</a></td>
</tr>
</table>

**Python 基础速查手册**

<table>
<tr><th width="300">基础</th><th width="300">流程控制、数据和函数</th><th width="300">工具和附录</th></tr>
<tr valign="top">
<td><a href="python/README.md#p1">1　输出 print()</a><br><a href="python/README.md#p2">2　输入 input()</a><br><a href="python/README.md#p3">3　变量与赋值</a><br><a href="python/README.md#p4">4　数据类型与转换</a><br><a href="python/README.md#p5">5　运算符</a><br><a href="python/README.md#p6">6　字符串</a><br><a href="python/README.md#p7">7　f-string 格式化</a></td>
<td><a href="python/README.md#p8">8　条件判断 if / elif / else</a><br><a href="python/README.md#p9">9　for 循环和 range</a><br><a href="python/README.md#p10">10　while 循环</a><br><a href="python/README.md#p11">11　嵌套循环</a><br><a href="python/README.md#p12">12　列表 list</a><br><a href="python/README.md#p13">13　元组 tuple</a><br><a href="python/README.md#p14">14　三种序列对比：列表、元组、字符串</a><br><a href="python/README.md#p15">15　字典 dict</a><br><a href="python/README.md#p16">16　函数</a><br><a href="python/README.md#p17">17　返回多个值</a></td>
<td><a href="python/README.md#p18">18　random 模块</a><br><a href="python/README.md#p19">19　math 模块</a><br><a href="python/README.md#p20">20　累加、累乘、计数</a><br><a href="python/README.md#p21">21　min / max、break、for-else</a><br><a href="python/README.md#pa">附录 A　常用写法汇总</a><br><a href="python/README.md#pb">附录 B　输出格式检查</a><br><a href="python/README.md#pc">附录 C　报错对照表</a><br><a href="python/README.md#pd">附录 D　自测 12 题</a><br><a href="python/README.md#pe">附录 E　学习顺序建议</a></td>
</tr>
</table>

## 学到什么程度

- **C**：目标是能看懂、并自己写出几十行的小程序，用到函数、数组、字符串、指针和结构体。没有讲动态内存（malloc）、链表、文件读写和位运算。
- **Python**：覆盖写小程序最常用的语法。没有讲集合、文件读写、异常处理和类。

## 发现错误

哪里写错了、看不懂，或者有更好的例子，欢迎[填一张小表](../../issues/new?template=error.yml)告诉作者，也可以直接提 Pull Request。

## 许可证

教程内容采用 [CC BY-NC-SA 4.0](LICENSE.md)：可以转发和修改，但要注明出处、不能用于商业用途，修改后的版本也要用同样的许可证发布。例题里的代码可以随意用在自己的程序里。
