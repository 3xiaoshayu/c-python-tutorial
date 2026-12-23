# 附录 B 报错对照表

<p>
<a href="01-program-structure.md#s1-3"><picture>
<source media="(prefers-color-scheme: dark)" srcset="../assets/c/b-dark.svg">
<img src="../assets/c/b.svg" width="100%" alt="红笔批改：看到报错 expected &#x27;;&#x27; before，多半是上一句末尾少了分号，补上就好。见 1.3 节">
</picture></a>
</p>

看到报错或怪现象，先在表里找到相近的一行，再去看对应的章节。报错原文以 gcc 14 为准，别的编译器用词会不一样，意思差不多。

一处写错，经常带出一大串报错。**先改第一条**，重新编译，再看还剩什么。

## 编译报错（error）

| 报错里的字样 | 多半是什么问题 | 看哪里 |
| --- | --- | --- |
| `expected ';' before …` | before 后面那个词的前面漏了分号，多半是上一句的末尾；也可能分号是中文输入法打的 | [1.3](01-program-structure.md#s1-3) 节 |
| `stray '\…' in program`、`stray '“' in program` | 代码里混进了中文标点 | [1.3](01-program-structure.md#s1-3) 节 |
| `'x' undeclared` | 变量没有声明，或者名字、大小写写得不一致；函数名后面用了中文括号也会这样 | [2.1](02-variables-and-output.md#s2-1)、[1.3](01-program-structure.md#s1-3) 节 |
| `implicit declaration of function 'x'` | 没写对应的 #include；函数名拼错；或者函数定义在后面，前面没有声明 | [5.2](05-digits-math-chars.md#s5-2)、[11.4](11-functions.md#s11-4) 节 |
| `expected ')' before …` | printf 的双引号和变量之间漏了逗号；括号不成对；#define 末尾多了分号 | [2.1](02-variables-and-output.md#s2-1)、[8.18](08-loops.md#s8-18) 节 |
| `expected declaration or statement at end of input` | 少了一个右花括号 } | [1.1](01-program-structure.md#s1-1) 节 |
| `'else' without a previous 'if'` | if 的括号后面多写了分号，或者花括号没配好 | [6.2](06-conditions.md#s6-2) 节 |
| `missing terminating " character` | 双引号没有成对，或者一个字符串被拆成了两行 | [1.2](01-program-structure.md#s1-2) 节 |
| `return type defaults to 'int'` | main 或其他函数前面漏写了返回类型 | [1.2](01-program-structure.md#s1-2) 节 |
| `fatal error: …: No such file or directory` | 头文件名写错了，比如把 stdio.h 写成 studio.h | [1.1](01-program-structure.md#s1-1) 节 |
| `redeclaration of 'x'`、`redefinition of 'x'` | 同一个变量声明了两次，或者同一个函数写了两遍 | [2.1](02-variables-and-output.md#s2-1) 节 |
| `unknown type name 'x'` | 类型名写错了：C 的类型名都是小写，也没有 string；用结构体时漏写了 struct | [2.2](02-variables-and-output.md#s2-2)、[20.1](20-structs.md#s20-1) 节 |
| `expected identifier or '(' before …` | 这一行跑到函数外面去了：前面多写了右花括号，或者漏写了左花括号 | [1.1](01-program-structure.md#s1-1) 节 |
| `invalid suffix "a" on integer constant` | 数字后面直接跟了字母：乘号不能省略，2a 要写成 `2 * a`；变量名也不能用数字开头 | [2.1](02-variables-and-output.md#s2-1) 节 |
| `called object is not a function or function pointer` | 圆括号前面的不是函数：省略了乘号，或者数组的下标用了圆括号 | [2.1](02-variables-and-output.md#s2-1)、[13.1](13-arrays.md#s13-1) 节 |
| `invalid operands to binary %` | % 两边都要是整数 | [4.1](04-arithmetic.md#s4-1) 节 |
| `undefined reference to 'main'` | 没有 main 函数，或者拼成了 mian | [1.1](01-program-structure.md#s1-1) 节 |
| `undefined reference to 'pow'` | 用了数学函数，编译时没加 `-lm` | [开始之前](00-getting-started.md) |
| `initialization of 'char' from 'char *' …` | 一个字符用了双引号，应该用单引号 | [2.2](02-variables-and-output.md#s2-2) 节 |
| `case label does not reduce to an integer constant`、`pointers are not permitted as case values` | case 后面写了变量，或者用了双引号；只能写数字或单引号字符 | [7.1](07-switch.md#s7-1) 节 |
| `duplicate case value` | 同一个 switch 里，两个 case 的值一样 | [7.1](07-switch.md#s7-1) 节 |
| `break statement not within loop or switch` | break 写到了循环和 switch 的外面，多半是花括号没配好 | [10.1](10-more-loops.md#s10-1) 节 |
| `too few arguments to function 'x'`、`too many arguments …` | 调用时给的值，和函数要的个数不一样 | [11.1](11-functions.md#s11-1) 节 |
| `void value not ignored as it ought to be` | 把 void 函数当成有结果的来用 | [11.2](11-functions.md#s11-2) 节 |
| `assignment to expression with array type` | 数组不能用 = 整体赋值；字符串要用 strcpy | [14.4](14-strings.md#s14-4) 节 |
| `array subscript is not an integer` | 下标用了小数，下标只能是整数 | [13.1](13-arrays.md#s13-1) 节 |
| `subscripted value is neither array nor pointer nor vector` | 它不是数组，后面不能写方括号 | [13.1](13-arrays.md#s13-1) 节 |
| `makes pointer from integer without a cast` | 该给地址的地方给了一个普通的数，常见的是调用函数时漏写 & | [16.4](16-pointers.md#s16-4)、[17.1](17-pointer-parameters.md#s17-1) 节 |
| `invalid type argument of unary '*'` | 对不是指针的变量用了 \* | [16.3](16-pointers.md#s16-3) 节 |
| `lvalue required as increment operand` | 对数组名用了 ++，数组名不能移动 | [18.4](18-pointers-and-arrays.md#s18-4) 节 |
| `… is a pointer; did you mean to use '->'?` | 对结构体指针用了点，应该用 -> | [20.7](20-structs.md#s20-7) 节 |
| `'struct x' has no member named 'y'` | 结构体里没有这个成员，看看名字是不是写错了 | [20.1](20-structs.md#s20-1) 节 |

## 警告（warning）

有警告，程序也能运行，但多半真有问题。编译时加上 `-Wall`，gcc 会多检查很多地方：

```bash
gcc -Wall hello.c -o hello -lm
```

| 警告里的字样 | 多半是什么问题 | 看哪里 |
| --- | --- | --- |
| `format '%d' expects argument of type 'int', but … has type 'double'` | printf 的格式符和数的类型对不上 | [2.4](02-variables-and-output.md#s2-4) 节 |
| `format '%d' expects argument of type 'int *', but … has type 'int'` | scanf 漏写了 & | [3.1](03-input.md#s3-1) 节 |
| `'x' is used uninitialized` | 变量没赋初值就拿来用 | [2.3](02-variables-and-output.md#s2-3) 节 |
| `suggest parentheses around assignment used as truth value` | if 或 while 里把 == 写成了 = | [6.2](06-conditions.md#s6-2) 节 |
| `comparisons like 'X<=Y<=Z' do not have their mathematical meaning` | 范围不能连着写，要用 && 连接两个条件 | [6.4](06-conditions.md#s6-4) 节 |
| `statement with no effect` | 这一句没有起作用：赋值写成了 ==，或者调用函数漏了圆括号 | [2.1](02-variables-and-output.md#s2-1)、[11.1](11-functions.md#s11-1) 节 |
| `comparison with string literal…` | 字符串不能用 == 比较，要用 strcmp | [14.5](14-strings.md#s14-5) 节 |
| `this 'if' clause does not guard…`、`this 'for' clause does not guard…` | if 或 for 没有管住你以为的那几句：漏写了花括号，或者括号后面多写了分号 | [6.5](06-conditions.md#s6-5)、[8.2](08-loops.md#s8-2) 节 |
| `control reaches end of non-void function` | 函数漏写了 return，或者有一种情况没有 return | [11.1](11-functions.md#s11-1) 节 |

没有警告，不代表没有问题。

## 能编译，但运行不对

| 现象 | 先查什么 | 看哪里 |
| --- | --- | --- |
| 程序停着不动 | 可能是在等你输入；也可能是死循环，按 Ctrl+C 停下来检查循环条件 | [3.1](03-input.md#s3-1)、[8.1](08-loops.md#s8-1) 节 |
| `Segmentation fault`，或者运行到一半突然退出 | scanf 漏写 &；数组下标越界；指针没有指向任何变量；递归停不下来 | [3.1](03-input.md#s3-1)、[13.1](13-arrays.md#s13-1)、[16.4](16-pointers.md#s16-4)、[12.1](12-recursion.md#s12-1) 节 |
| `Floating point exception` | 整数除以 0，或者对 0 取余。先判断除数 | [8.7](08-loops.md#s8-7) 节 |
| 输出一个很大、很怪的数 | 变量没赋初值；格式符和类型不匹配；int 存不下 | [2.3](02-variables-and-output.md#s2-3)、[2.4](02-variables-and-output.md#s2-4)、[4.5](04-arithmetic.md#s4-5) 节 |
| 结果是 0，或者小数部分没了 | 两个整数相除，小数被舍去了 | [4.2](04-arithmetic.md#s4-2)、[4.3](04-arithmetic.md#s4-3) 节 |
| 用 `%c` 读到的不是想要的字符 | 读到了前面留下的空格或回车，在 %c 前面加一个空格 | [3.4](03-input.md#s3-4) 节 |
| if 或循环的条件看着对，结果却总是执行（或总不执行） | 把 == 写成了 =；括号后面多了分号；写了 `1 <= x <= 9` 这样的连写 | [6.2](06-conditions.md#s6-2)、[6.4](06-conditions.md#s6-4) 节 |
| 多组数据里，只有第一组对 | 每组都要重新开始的变量，忘了在循环里面赋初值 | [10.5](10-more-loops.md#s10-5) 节 |
| 中文变成乱码 | 窗口的编码问题，不是代码写错 | [1.3](01-program-structure.md#s1-3) 节 |

---

[← 附录 A 速查表](appendix-cheatsheet.md) ｜ [目录](README.md)
