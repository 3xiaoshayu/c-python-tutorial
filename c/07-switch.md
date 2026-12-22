# 第 7 章 switch

<p>
<a href="#s7-2"><picture>
<source media="(prefers-color-scheme: dark)" srcset="../assets/c/07-dark.svg">
<img src="../assets/c/07.svg" width="100%" alt="红笔批改：case 4 的语句后面少了 break，会接着执行下一个 case；要补上 break。见 7.2 节">
</picture></a>
</p>

本章内容：

- [7.1 switch：按值多选一](#s7-1)
- [7.2 穿透：几个 case 共用一段](#s7-2)
- [本章练习](#exercises)

## <a id="s7-1"></a>7.1 switch：按值多选一

**用途**：按一个整数或字符的几个固定取值分别处理时用，比如运算符是 + 还是 -、月份是几月。条件是一个范围（比如成绩 ≥ 90）时，用 else if（[6.3](06-conditions.md#s6-3) 节）。

**写法**：

```c
switch (整数或字符表达式) {
    case 常量1:
        语句;
        break;
    case 常量2:
        语句;
        break;
    default:
        语句;    /* 都不匹配时 */
}
```

**规则**：先算出括号里的值，跳到值相等的那个 case，从那里往下执行，遇到 break 就跳出 switch。没有匹配的 case 时执行 default；default 可以不写。case 后面只能是常量，比如 3、'+'，不能是 x > 5 这样的条件。

**例题**：输入运算符，+ 输出 add，- 输出 sub，其余输出 other。

```c
char op;
scanf(" %c", &op);
switch (op) {
    case '+':
        printf("add\n");
        break;
    case '-':
        printf("sub\n");
        break;
    default:
        printf("other\n");
}
```

输入 +、-、\* 分别输出 add、sub、other。这里 default 写在最后，后面没有别的分支，所以它的 break 写不写都行；如果 default 写在别的 case 前面，break 就不能省。

**易错**：case 后面的字符要用单引号：`case '+':`。写成 `case +:` 或 `case "+":`（双引号是字符串）都会编译报错。

## <a id="s7-2"></a>7.2 穿透：几个 case 共用一段

**规则**：执行完一个 case 的语句后，如果没有 break，会接着执行下一个 case 的语句，这叫穿透。利用穿透，可以让几个 case 共用一段代码：把它们连着写，只在最后写一次语句和 break。

**例题**：输入月份，输出这个月的天数（2 月按 28 天）。

```c
int m, d = 0;
scanf("%d", &m);
switch (m) {
    case 1: case 3: case 5: case 7: case 8: case 10: case 12:
        d = 31;
        break;
    case 4: case 6: case 9: case 11:
        d = 30;
        break;
    case 2:
        d = 28;
        break;
}
printf("%d\n", d);
```

输入 1、4、2，分别输出 31、30、28。

**易错**：如果 `d = 30;` 后面漏写 break，输入 4 时执行完 `d = 30;` 会穿透到 case 2，执行 `d = 28;`，结果输出 28。

## <a id="exercises"></a>本章练习

先自己写，写完再点开答案对照。

**练习 1**：输入 1～7 表示星期几：1～5 输出 Weekday，6 和 7 输出 Weekend，其他数输出 Error。

<details>
<summary>参考答案</summary>

```c
#include <stdio.h>

int main(void) {
    int d;
    scanf("%d", &d);
    switch (d) {
        case 1:
        case 2:
        case 3:
        case 4:
        case 5:
            printf("Weekday\n");
            break;
        case 6:
        case 7:
            printf("Weekend\n");
            break;
        default:
            printf("Error\n");
    }
    return 0;
}
```

几个取值做同一件事，就把 case 连着写，共用一段语句和一个 break（[7.2](#s7-2) 节）。

</details>

**练习 2**：输入一个字符，w、s、a、d 分别输出 up、down、left、right，大写字母也要能认出来；其他字符输出 stop。

<details>
<summary>参考答案</summary>

```c
#include <stdio.h>

int main(void) {
    char c;
    scanf(" %c", &c);
    switch (c) {
        case 'w':
        case 'W':
            printf("up\n");
            break;
        case 's':
        case 'S':
            printf("down\n");
            break;
        case 'a':
        case 'A':
            printf("left\n");
            break;
        case 'd':
        case 'D':
            printf("right\n");
            break;
        default:
            printf("stop\n");
    }
    return 0;
}
```

case 后面的字符要用单引号（[7.1](#s7-1) 节）。

</details>

---

[← 第 6 章 条件判断](06-conditions.md) ｜ [目录](README.md) ｜ [第 8 章 循环 →](08-loops.md)
