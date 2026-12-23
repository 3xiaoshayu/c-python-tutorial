# 开始之前

<p>
<a href="01-program-structure.md#s1-2"><picture>
<source media="(prefers-color-scheme: dark)" srcset="../assets/c/00-dark.svg">
<img src="../assets/c/00.svg" width="100%" alt="红笔批改：Printf 的首字母不能大写，C 语言区分大小写，要写成 printf。见 1.2 节">
</picture></a>
</p>

每章开头都有一张这样的图：红圈是这一章的一个典型错误，“订正”是正确写法。点一下图，就跳到讲它的那一节。

## 怎么用这份教程

这份教程把 C 语言入门拆成 20 章、143 个小节。每个小节只讲一个小知识或一种写法，配一道很小的例题。小节按“不需要后面任何内容”的顺序排好，从头读下去，不会遇到没讲过的写法。

每个小节一般分成几块：**用途**说它解决什么问题；**写法**是可以直接套用的格式；**例题**是一道一眼就能看懂的小题和它的代码；**解释**说变量怎么变化、为什么这样写；**易错**列出常见的错误写法和后果。

建议这样读：

- 按顺序读。例题代码自己敲一遍、运行一遍，结果和教程对上了再往下读。“易错”里演示错误写法的代码看懂即可，不必敲。
- 学完一章，先合上教程，把这一章的例题自己重写一遍；再做章末的练习，做完对答案。写不出来就回去看。
- [9.1](09-solving-a-problem.md#s9-1) 节专门讲看到一道新题时怎样一步步拆开；[9.2](09-solving-a-problem.md#s9-2)、[15.6](15-2d-arrays.md#s15-6)、[20.13](20-structs.md#s20-13) 节是三道综合练习。

约定：

- 没有写出 main 的代码片段，默认放在 main 的 `{ }` 里面、`return 0;` 之前，并在开头补上要用的头文件。需要放在 main 前面的内容（函数、结构体定义等）会写出完整程序或单独说明位置。
- 运行结果和报错信息以 Linux 上的 gcc 14 为准。别的编译器报错的文字会不一样，意思差不多。看不懂报错，到[附录 B](appendix-errors.md) 按原文查。

## 怎么编译和运行

- **Windows**：装一个自带编译器的编辑器，比如 Dev-C++ 或 Code::Blocks。新建源文件，保存成 `.c` 结尾，点“编译运行”。
- **macOS**：在终端运行 `xcode-select --install` 装好编译工具，之后和 Linux 一样用命令行。
- **Linux**：用系统的包管理器装 gcc，例如 `sudo apt install gcc`。
- **不想装软件**：到[网站上](https://3xiaoshayu.github.io/c-python-tutorial/c/00-getting-started.html)读。代码旁边都有“运行”，可以改了再运行；章末的练习也能在网页里写，写完当场批改。想写别的，用[首页的代码框](https://3xiaoshayu.github.io/c-python-tutorial/#try)。

命令行这样用（把 hello.c 换成自己的文件名）：

```bash
gcc hello.c -o hello -lm
./hello
```

第一行把源文件编译成程序，第二行运行它（Windows 上写 `.\hello.exe`）。末尾的 `-lm` 表示要用数学函数库：在 Linux 上用 pow、round（[5.3](05-digits-math-chars.md#s5-3)、[5.4](05-digits-math-chars.md#s5-4) 节）时必须加，平时加上也没关系。

## 结果不对时怎么查

能编译、但结果不对，按这个顺序查：

- 先用很小的数据手算一遍，写出每一步每个变量该是多少。
- 在代码中间加一句 printf，把变量的值打印出来，和手算的对照，例如在循环里加 `printf("i=%d sum=%d\n", i, sum);`。第一个对不上的地方，问题就在它前面不远。查完把这句 printf 删掉。
- 查最常见的几处：变量有没有赋初值（[2.3](02-variables-and-output.md#s2-3) 节）、`==` 有没有写成 `=`（[6.2](06-conditions.md#s6-2) 节）、循环是不是多转或少转了一次（[8.2](08-loops.md#s8-2) 节）、scanf 有没有漏写 `&`（[3.1](03-input.md#s3-1) 节）。

---

[目录](README.md) ｜ [第 1 章 程序的骨架 →](01-program-structure.md)
