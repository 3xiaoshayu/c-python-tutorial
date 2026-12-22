# 附录 A 速查表

<p>
<a href="03-input.md#s3-2"><picture>
<source media="(prefers-color-scheme: dark)" srcset="../assets/c/a-dark.svg">
<img src="../assets/c/a.svg" width="100%" alt="红笔批改：x 是 double 时，scanf 写 %f 读到的值是错的，要写 %lf。见 3.2 节">
</picture></a>
</p>

## 格式符

| 写法 | 用于 | 说明 |
| --- | --- | --- |
| `%d` | int | scanf、printf 都用 |
| `%lld` / `%ld` | long long / long | scanf、printf 都用 |
| `%f` | float（读入）；float、double（输出） | 输出默认 6 位小数 |
| `%lf` | double（读入） | double 输出用 `%f` |
| `%.2f` | 保留 2 位小数 | `%.0f` 不要小数 |
| `%c` | char | 读入写 `" %c"` 跳过空白 |
| `%s` | 字符串 | 读入不加 &，遇空白停 |
| `%p` | 地址 | 配合 `(void *)` |
| `%4d` / `%-4d` / `%04d` | 宽度 | 右对齐 / 左对齐 / 补 0 |
| `%15.6f` / `%-15.6f` | 宽度加小数位 | 宽度包括小数点 |
| `%-10s` | 字符串左对齐 | 右边补空格 |
| `%%`、`\"`、`\n`、`\t` | 特殊字符 | 百分号、双引号、换行、制表符 |

## scanf 四条规则

1. 普通变量前加 &；字符数组名、指针不加 &。
2. `%d`、`%lf`、`%f`、`%s` 会自动跳过前面的空格和换行；`%c` 不跳过，要写 `" %c"`。
3. 格式里的其他字符（- / , 等）必须在输入中原样出现。
4. scanf 的值是成功读入的个数；读到输入结束得 EOF。

## 写完后检查输出

1. 中文、全角半角标点、冒号、逗号、空格和要求的格式逐字一致。
2. 小数位数、宽度、对齐和要求一致；平均值有没有转成小数。
3. 用空格隔开的输出，行尾有没有多出空格。
4. 特殊情况：0、负数、n ≤ 0、一个都没有（None、-1）、并列取哪一个。
5. 有没有漏掉或多出提示语。

## 指针与结构体写法

| 写法 | 意思 |
| --- | --- |
| `&a` | a 的地址 |
| `int *p = &a;` | 声明指针 p，让它指向 a |
| `*p` | p 指向的那个变量 |
| `p = a;`（a 是数组） | p 指向 a[0] |
| `p + i`、`*(p + i)`、`p[i]` | 指向 a[i] 的指针、a[i]、a[i] |
| `*p++` / `(*p)++` | 先取 \*p 再让 p 后移 / p 指向的值加 1 |
| `int (*p)[M] = a;` | 行指针，`*(*(p + i) + j)` 是 a[i][j] |
| `int *p[N];` 和 `p[i] = a[i];` | 指针数组，`*(p[i] + j)` 是 a[i][j] |
| `void f(int *a, int n)` | 数组作参数，函数里改的是原数组 |
| `void f(int x, int *r)` 和 `f(x, &y);` | 通过指针把结果写回 y |
| `s.x` / `p->x` | 结构体变量的成员 / 结构体指针指向的成员 |
| `typedef struct { … } STU;` | STU 是类型名，`STU a[10];` 才是变量 |
| `t = a[i];` | 结构体整条记录一起复制 |

## 常用写法索引

| 要做什么 | 章节 |
| --- | --- |
| 拆个位、十位、百位 | [5.1](05-digits-math-chars.md#s5-1) |
| 逐位处理不知道几位的数 | [8.9](08-loops.md#s8-9) |
| 读 n 个数，累加、计数、平均 | [8.3](08-loops.md#s8-3)、[8.4](08-loops.md#s8-4)、[8.5](08-loops.md#s8-5) |
| 一个都没有时输出 None | [8.6](08-loops.md#s8-6) |
| 最大值、最小值（及其位置、整条记录） | [8.10](08-loops.md#s8-10)、[18.11](18-pointers-and-arrays.md#s18-11)、[20.10](20-structs.md#s20-10) |
| 分段计算 | [6.8](06-conditions.md#s6-8)、[6.9](06-conditions.md#s6-9) |
| 递推、倒推 | [8.12](08-loops.md#s8-12)、[8.13](08-loops.md#s8-13)、[8.14](08-loops.md#s8-14)、[8.15](08-loops.md#s8-15)、[8.16](08-loops.md#s8-16)、[8.17](08-loops.md#s8-17) |
| 素数、最大公约数 | [10.1](10-more-loops.md#s10-1)、[10.3](10-more-loops.md#s10-3)、[11.5](11-functions.md#s11-5) |
| 嵌套循环、重新初始化 | [10.4](10-more-loops.md#s10-4)、[10.5](10-more-loops.md#s10-5) |
| 枚举、找到即停、最优方案 | [8.11](08-loops.md#s8-11)、[10.7](10-more-loops.md#s10-7)、[10.8](10-more-loops.md#s10-8)、[10.9](10-more-loops.md#s10-9) |
| 多组输入 | [10.10](10-more-loops.md#s10-10)、[10.11](10-more-loops.md#s10-11) |
| 逐字符统计 | [10.12](10-more-loops.md#s10-12)、[10.13](10-more-loops.md#s10-13) |
| 多轮游戏 | [10.14](10-more-loops.md#s10-14)、[10.16](10-more-loops.md#s10-16) |
| 函数、递归 | [11.1](11-functions.md#s11-1)、[11.3](11-functions.md#s11-3)、[12.1](12-recursion.md#s12-1)、[12.2](12-recursion.md#s12-2) |
| 数组：查找、计数、先存后筛 | [13.5](13-arrays.md#s13-5)、[13.6](13-arrays.md#s13-6)、[13.7](13-arrays.md#s13-7) |
| 逆置、循环左移、合并 | [13.8](13-arrays.md#s13-8)、[18.5](18-pointers-and-arrays.md#s18-5)、[18.6](18-pointers-and-arrays.md#s18-6)、[18.7](18-pointers-and-arrays.md#s18-7) |
| 排序 | [13.9](13-arrays.md#s13-9)、[13.10](13-arrays.md#s13-10)、[13.11](13-arrays.md#s13-11)、[20.11](20-structs.md#s20-11)、[20.12](20-structs.md#s20-12) |
| 字符串长度、复制、比较 | [14.3](14-strings.md#s14-3)、[14.4](14-strings.md#s14-4)、[14.5](14-strings.md#s14-5) |
| 二维数组 | [15.2](15-2d-arrays.md#s15-2)、[15.3](15-2d-arrays.md#s15-3)、[15.4](15-2d-arrays.md#s15-4)、[15.5](15-2d-arrays.md#s15-5) |
| 指针带回多个结果 | [17.1](17-pointer-parameters.md#s17-1)、[17.2](17-pointer-parameters.md#s17-2)、[18.11](18-pointers-and-arrays.md#s18-11) |
| 二维数组的指针 | [19.3](19-sizeof-and-2d-pointers.md#s19-3)、[19.4](19-sizeof-and-2d-pointers.md#s19-4) |
| 结构体 | [20.1](20-structs.md#s20-1)、[20.4](20-structs.md#s20-4)、[20.7](20-structs.md#s20-7)、[20.9](20-structs.md#s20-9) |

---

[← 第 20 章 结构体](20-structs.md) ｜ [目录](README.md) ｜ [附录 B 报错对照表 →](appendix-errors.md)
