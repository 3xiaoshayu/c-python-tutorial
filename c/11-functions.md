# 第 11 章 函数

<p>
<a href="#s11-1"><picture>
<source media="(prefers-color-scheme: dark)" srcset="../assets/c/11-dark.svg">
<img src="../assets/c/11.svg" width="100%" alt="红笔批改：int max(int a, b) 编译报错，每个形参都要单独写类型，写成 int a, int b。见 11.1 节">
</picture></a>
</p>

本章内容：

- [11.1 函数：定义、调用和 return](#s11-1)
- [11.2 void：不交回结果的函数](#s11-2)
- [11.3 形参是实参的复制品；函数里的变量各管各的](#s11-3)
- [11.4 函数声明：函数定义写在 main 后面时](#s11-4)
- [11.5 判断函数返回 1 或 0；return 立即结束函数](#s11-5)
- [11.6 函数里用 switch，每个 case 直接 return](#s11-6)
- [11.7 返回小数的函数](#s11-7)
- [本章练习](#exercises)

## <a id="s11-1"></a>11.1 函数：定义、调用和 return

**用途**：把一段功能写成函数，起个名字，需要时“调用”它。

**写法**：

```c
返回类型 函数名(类型 参数1, 类型 参数2) {
    ...
    return 结果;
}
```

函数写在 main 的前面。在 main 里写 `函数名(值1, 值2)` 就是调用，这个调用式本身就代表函数交回的结果。

**例题**：写函数 cube 求立方，在 main 里输出 3 的立方和 4 的立方。

```c
#include <stdio.h>

int cube(int x) {
    return x * x * x;
}

int main(void) {
    int a = 3, r;
    r = cube(a);
    printf("%d %d\n", r, cube(a + 1));
    return 0;
}
```

输出 `27 64`。

| 执行到 | 发生了什么 |
| --- | --- |
| `r = cube(a);` | 把 a 的值 3 交给 cube 的 x，转去执行 cube |
| `return x * x * x;` | 算出 27；cube 结束，27 回到调用的位置 |
| 回到 `r = cube(a);` | 调用式 cube(a) 的值是 27，赋给 r |
| `cube(a + 1)` | 先算出 4 交给 x，cube 返回 64，64 直接作为 printf 的参数 |

**术语**：定义函数时括号里的变量（这里的 x）叫形参；调用时写的值（a、a + 1）叫实参。返回类型 int 表示函数交回一个整数，交回的值叫返回值。

**易错**：

- 有几个形参，就要分别写几个类型。`int max(int a, int b)` 正确，`int max(int a, b)` 编译报错。调用时实参按顺序一一交给形参：第 1 个实参给第 1 个形参，第 2 个给第 2 个。
- 算出结果后一定要 return。cube 里只写 `int r = x * x * x;` 却不写 `return r;`，交回的值不可预料：同一段代码，gcc 不开优化时碰巧输出 27，加 `-O2` 优化后输出 0。

## <a id="s11-2"></a>11.2 void：不交回结果的函数

**规则**：返回类型写 void，表示函数只做事、不交回结果。函数体里不写 `return 值;`，调用时单独写成一句。

**例题**：写函数 line(n)，输出 n 个减号再换行。

```c
#include <stdio.h>

void line(int n) {
    int i;
    for (i = 0; i < n; i++) {
        printf("-");
    }
    printf("\n");
}

int main(void) {
    line(5);
    line(3);
    return 0;
}
```

输出两行：`-----` 和 `---`。

**输出和返回不是一回事**：printf 是把内容显示到屏幕上；return 是把一个值交给调用它的地方，调用处还能拿它赋值、参加计算。要求函数“返回”某个结果时，用 return 交回，由 main 输出；只有要求函数自己“输出”时，才在函数里 printf。

**易错**：void 函数没有结果可交，不能写 `int x = line(5);`，也不能放进 printf 当参数。前一种 gcc 报错 `void value not ignored as it ought to be`，后一种报错 `invalid use of void expression`。

## <a id="s11-3"></a>11.3 形参是实参的复制品；函数里的变量各管各的

**规则**：调用时，实参的值被复制一份交给形参。函数里改形参，改的只是复制品，main 里的变量不受影响。函数里声明的变量（包括形参）叫局部变量，只在这个函数里存在，函数结束就消失；不同函数里的同名变量互不相干。

**例题**：

```c
#include <stdio.h>

void addOne(int x) {
    x = x + 1;
    printf("in function: %d\n", x);
}

int main(void) {
    int x = 5;
    addOne(x);
    printf("in main: %d\n", x);
    return 0;
}
```

输出 `in function: 6` 和 `in main: 5`。执行过程：

1. `addOne(x);` 把 main 里 x 的值 5 复制一份，交给 addOne 的形参 x。
2. addOne 把自己的 x 改成 6 并输出。
3. addOne 结束，它的 x 跟着消失；回到 main，main 的 x 从来没被改过，还是 5。

main 的 x 和 addOne 的 x 只是同名，是两个变量。

**例题 2**：写一个交换两个变量的函数，看看为什么换不了。

```c
#include <stdio.h>

void swap(int a, int b) {
    int temp = a;
    a = b;
    b = temp;
}

int main(void) {
    int a, b;
    scanf("%d %d", &a, &b);
    swap(a, b);
    printf("%d %d\n", a, b);
    return 0;
}
```

输入 `3 8`，输出 `3 8`，没有交换。swap 换的是自己那两个复制品，函数一结束它们就消失了，main 的 a、b 原封不动。想让函数改到 main 里的变量，要用指针（[17.1](17-pointer-parameters.md#s17-1) 节会把这个 swap 改对）。

## <a id="s11-4"></a>11.4 函数声明：函数定义写在 main 后面时

**规则**：编译器从上往下读代码，调用一个函数之前必须先知道它的样子。如果函数定义写在 main 后面，就要在 main 前面写一行函数声明（也叫原型）：函数头加分号。

```c
#include <stdio.h>

int add(int a, int b);

int main(void) {
    printf("%d\n", add(3, 5));
    return 0;
}

int add(int a, int b) {
    return a + b;
}
```

输出 `8`。第 3 行 `int add(int a, int b);` 是声明，末尾有分号；main 后面的才是带函数体的定义。声明里的形参名可以省略，写成 `int add(int, int);` 也一样。

**易错**：删掉第 3 行的声明，gcc 14 及以后的版本直接报错 `implicit declaration of function 'add'`，意思是用到 add 时还没见过它。解决办法是补上声明，或者把 add 的定义整个挪到 main 前面。

## <a id="s11-5"></a>11.5 判断函数返回 1 或 0；return 立即结束函数

**规则**：return 一执行，函数马上结束并交回结果，后面的语句都不执行。判断类的函数常写成：符合返回 1，不符合返回 0；调用处直接写在 if 里。

**例题**：写函数 isPrime(x)，输出 10～30 中的素数。

```c
#include <stdio.h>

int isPrime(int x) {
    int i;
    if (x < 2) {
        return 0;
    }
    for (i = 2; i * i <= x; i++) {
        if (x % i == 0) {
            return 0;
        }
    }
    return 1;
}

int main(void) {
    int n;
    for (n = 10; n <= 30; n++) {
        if (isPrime(n)) {
            printf("%d ", n);
        }
    }
    printf("\n");
    return 0;
}
```

输出 `11 13 17 19 23 29 `。

**解释**：找到一个因子就 `return 0;`，函数直接结束，不需要 break；循环全部试完都没有返回，说明没有因子，执行最后的 `return 1;`。

**易错**：不能在循环里写 `else return 1;`。那样 i = 2 除不尽就立刻返回 1，3、4…… 都没试。上面的程序这样写会输出 `11 13 15 17 19 21 23 25 27 29 `，15、21、25、27 也被当成了素数。

## <a id="s11-6"></a>11.6 函数里用 switch，每个 case 直接 return

**规则**：case 里写 return 时，函数直接结束，所以后面不用再写 break。

**例题**：写函数 calc(a, op, b)，op 是 '+' 返回 a+b，是 '\*' 返回 a\*b，其他返回 0。main 读入形如 `3*4` 的式子并输出结果，运算符前后可能有空格。

```c
#include <stdio.h>

int calc(int a, char op, int b) {
    switch (op) {
        case '+': return a + b;
        case '*': return a * b;
        default: return 0;
    }
}

int main(void) {
    int a, b;
    char op;
    scanf("%d %c%d", &a, &op, &b);
    printf("%d\n", calc(a, op, b));
    return 0;
}
```

输入 `3*4` 输出 12；输入 `3   +  4` 输出 7。

**解释**：`"%d %c%d"` 中，第一个 `%d` 读 3；空格跳过运算符前面的所有空格（[3.4](03-input.md#s3-4) 节）；`%c` 读运算符；最后的 `%d` 会自动跳过运算符后面的空格（[3.3](03-input.md#s3-3) 节）。所以有没有空格、有几个空格都能读对。如果写成 `"%d%c%d"`（%c 前面没有空格），输入 `3 + 4` 时 %c 读到的是 3 后面的空格，运算符不对，程序输出 0。

**易错**：case 后面的运算符用单引号，写 `'+'`。写成双引号 `"+"` 是字符串，不是字符，编译报错。

## <a id="s11-7"></a>11.7 返回小数的函数

**用途**：函数的结果是小数时，返回类型写 double；形参和函数里参与计算的变量也用 double。调用处用 `%f` 系列输出（[2.4](02-variables-and-output.md#s2-4) 节）。

**例题**：写函数 c2f，把摄氏度换算成华氏度（F = C × 9 / 5 + 32），输出原值和结果，各保留 2 位小数。

```c
#include <stdio.h>

double c2f(double c) {
    return c * 9 / 5 + 32;
}

int main(void) {
    double c;
    scanf("%lf", &c);
    printf("%.2f %.2f\n", c, c2f(c));
    return 0;
}
```

输入 37.5，输出 `37.50 99.50`。

**解释**：调用 c2f(37.5) 时，先算 37.5 × 9 = 337.5，再除以 5 得 67.5，加 32 得 99.5。返回类型是 double，99.5 原样交回，用 `%.2f` 输出 99.50。

**易错**：

- 返回类型错写成 int，return 时小数部分被直接舍去，c2f(37.5) 交回 99。
- 公式不能写成 `9 / 5 * c + 32`：先算 9 / 5，两个整数相除得 1（[4.2](04-arithmetic.md#s4-2) 节），结果变成 c + 32，输入 37.5 输出 `37.50 69.50`。

## <a id="exercises"></a>本章练习

先自己写，写完再点开答案对照。

**练习 1**：写函数 `int digits(int n)`，返回正整数 n 有几位。main 读入两个正整数，输出位数多的那个；位数一样就输出 same。输入 `345 12` 输出 345，输入 `12 34` 输出 same。

<details>
<summary>参考答案</summary>

```c
#include <stdio.h>

int digits(int n) {
    int count = 0;
    while (n > 0) {
        count++;
        n /= 10;
    }
    return count;
}

int main(void) {
    int a, b, da, db;
    scanf("%d %d", &a, &b);
    da = digits(a);
    db = digits(b);
    if (da > db) {
        printf("%d\n", a);
    } else if (da < db) {
        printf("%d\n", b);
    } else {
        printf("same\n");
    }
    return 0;
}
```

函数里把 n 一直除到 0，main 的 a、b 却没有变，因为函数改的是自己那份复制品（[11.3](#s11-3) 节）。

</details>

**练习 2**：写函数 `void line(char side, char mid, int n)`，输出一行 n 个字符：两端是 side，中间全是 mid。用它画一个宽 w、高 h 的方框（w、h 都不小于 2）。输入 `5 3`，输出：

```text
+---+
|   |
+---+
```

<details>
<summary>参考答案</summary>

```c
#include <stdio.h>

void line(char side, char mid, int n) {
    int i;
    printf("%c", side);
    for (i = 0; i < n - 2; i++) {
        printf("%c", mid);
    }
    printf("%c\n", side);
}

int main(void) {
    int w, h, i;
    scanf("%d %d", &w, &h);
    line('+', '-', w);
    for (i = 0; i < h - 2; i++) {
        line('|', ' ', w);
    }
    line('+', '-', w);
    return 0;
}
```

三种行看起来不同，其实都是“两端一种字符，中间一种字符”。把不同的地方做成参数，一个函数就够用（[11.2](#s11-2) 节）。

</details>

**练习 3**：下面的程序想输出 3.5，实际输出 3。问题出在哪里？怎么改？

```c
#include <stdio.h>

int half(int x) {
    return x / 2.0;
}

int main(void) {
    printf("%d\n", half(7));
    return 0;
}
```

<details>
<summary>参考答案</summary>

`x / 2.0` 算出来的确实是 3.5，但返回类型是 int，return 时小数部分被舍去了（[11.7](#s11-7) 节）。把返回类型改成 double，输出改用 `%.1f`：

```c
#include <stdio.h>

double half(int x) {
    return x / 2.0;
}

int main(void) {
    printf("%.1f\n", half(7));
    return 0;
}
```

</details>

---

[← 第 10 章 循环进阶](10-more-loops.md) ｜ [目录](README.md) ｜ [第 12 章 递归 →](12-recursion.md)
