# 第 17 章 指针作函数参数

<p>
<a href="#s17-1"><picture>
<source media="(prefers-color-scheme: dark)" srcset="../assets/c/17-dark.svg">
<img src="../assets/c/17.svg" width="100%" alt="红笔批改：swap(a, b); 传进去的是两个数，不是地址，换不了；要写 swap(&amp;a, &amp;b);。见 17.1 节">
</picture></a>
</p>

本章内容：

- [17.1 通过指针交换两个变量](#s17-1)
- [17.2 让一个函数带回两个结果](#s17-2)
- [本章练习](#exercises)

## <a id="s17-1"></a>17.1 通过指针交换两个变量

回顾 [11.3](11-functions.md#s11-3) 节：函数只拿到实参的复制品，改形参影响不到 main。把变量的地址交给函数，函数沿着地址就能改到原来的变量。

**例题**：输入两个整数，用函数交换后输出。

```c
#include <stdio.h>

void swap(int *x, int *y) {
    int temp = *x;
    *x = *y;
    *y = temp;
}

int main(void) {
    int a, b;
    scanf("%d %d", &a, &b);
    swap(&a, &b);
    printf("%d %d\n", a, b);
    return 0;
}
```

输入 `3 8`，输出 `8 3`。

| 执行到 | 发生了什么 |
| --- | --- |
| `swap(&a, &b);` | x 得到 a 的地址，y 得到 b 的地址 |
| `int temp = *x;` | \*x 就是 a，temp 得到 3 |
| `*x = *y;` | 把 b 的值 8 写进 a |
| `*y = temp;` | 把 3 写进 b |
| 函数结束 | x、y、temp 消失，但 a = 8、b = 3 已经改好 |

**为什么能改到 a、b**：x、y 也是复制品（[11.3](11-functions.md#s11-3) 节），但复制的是地址。地址的复制品仍然指向 main 的 a、b，所以 `*x`、`*y` 就是 a、b 本身，改它们就是改 a、b。

**易错**：

- 调用时漏写 &，写成 `swap(a, b);`：传进去的是两个数，不是地址，gcc 14 及以后直接报错。
- 中间变量写成 `int *temp; *temp = *x;`：temp 没有指向任何变量（[16.4](16-pointers.md#s16-4) 节），等于往不确定的地方写数据。中间变量存的是值，用普通的 `int temp`。

还有一种错误是交换了指针本身，而不是它们指向的值：

```c
void swap(int *x, int *y) {
    int *t = x;
    x = y;
    y = t;
}
```

这只让函数里的两个复制品 x、y 互换了指向，main 的 a、b 没有动：输入 `3 8`，仍输出 `3 8`。要交换的是 `*x` 和 `*y` 这两个值。

## <a id="s17-2"></a>17.2 让一个函数带回两个结果

**用途**：return 只能交回一个值。想让函数同时算出两个结果，就把 main 里准备接收结果的变量的地址交给函数，函数沿着地址把结果直接写进这些变量。

**写法**：

```c
void 函数名(输入参数, 结果类型 *结果1, 结果类型 *结果2) {
    *结果1 = 计算式1;
    *结果2 = 计算式2;
}
函数名(输入值, &变量1, &变量2);    /* 在 main 中调用 */
```

**例题**：输入两个正整数 a、b，用一个函数同时求出 a 除以 b 的商和余数，在 main 中输出。

```c
#include <stdio.h>

void divide(int a, int b, int *q, int *r) {
    *q = a / b;
    *r = a % b;
}

int main(void) {
    int a, b, quot, rem;
    scanf("%d %d", &a, &b);
    divide(a, b, &quot, &rem);
    printf("%d %d\n", quot, rem);
    return 0;
}
```

输入 `17 5`，输出 `3 2`。quot 存商，rem 存余数。

| 执行到 | 发生了什么 |
| --- | --- |
| `divide(a, b, &quot, &rem);` | divide 的 a 得到 17、b 得到 5（复制品）；q 得到 quot 的地址，r 得到 rem 的地址 |
| `*q = a / b;` | \*q 就是 main 的 quot，quot 变成 3 |
| `*r = a % b;` | \*r 就是 main 的 rem，rem 变成 2 |
| 函数结束 | 形参都消失；3 和 2 已经写进 main 的 quot、rem，输出 `3 2` |

divide 里的 a、b 和 main 里的 a、b 同名，但它们是两组不同的变量。能改到 main 的，只有沿地址写入的 \*q、\*r。

**易错**：

- 调用时漏写 &，写成 `divide(a, b, quot, rem)`：传进去的是 quot 里不确定的数，不是地址。gcc 14 及以后的版本直接报错，旧版本只警告。
- 函数里漏写 \*，写成 `q = a / b;`：等于把一个整数当成地址存进 q，同样报错；就算能运行，quot 也拿不到结果。

**常见变体**：一个结果用 return 交回，另一个用指针写回。

```c
int divide2(int a, int b, int *r) {
    *r = a % b;
    return a / b;
}
```

main 中写 `quot = divide2(a, b, &rem);`。

## <a id="exercises"></a>本章练习

先自己写，写完再点开答案对照。

**练习 1**：写函数 `void toHMS(int sec, int *h, int *m, int *s)`，把秒数换算成时、分、秒，由 main 输出。输入 `3725`，输出 `1:02:05`。

<details>
<summary>参考答案</summary>

```c
#include <stdio.h>

void toHMS(int sec, int *h, int *m, int *s) {
    *h = sec / 3600;
    *m = sec % 3600 / 60;
    *s = sec % 60;
}

int main(void) {
    int sec, h, m, s;
    scanf("%d", &sec);
    toHMS(sec, &h, &m, &s);
    printf("%d:%02d:%02d\n", h, m, s);
    return 0;
}
```

要带回三个结果，就传三个地址（[17.2](#s17-2) 节）。sec 只是用来算的，传值就行。

</details>

**练习 2**：写函数 `int solve(int a, int b, int *x)` 解方程 ax = b：有整数解就返回 1，并通过 x 带回这个解；没有就返回 0。main 输出这个解或者 none，a 是 0 时也输出 none。输入 `3 12` 输出 4，输入 `3 10` 输出 none。

<details>
<summary>参考答案</summary>

```c
#include <stdio.h>

int solve(int a, int b, int *x) {
    if (a == 0 || b % a != 0) {
        return 0;
    }
    *x = b / a;
    return 1;
}

int main(void) {
    int a, b, x;
    scanf("%d %d", &a, &b);
    if (solve(a, b, &x)) {
        printf("%d\n", x);
    } else {
        printf("none\n");
    }
    return 0;
}
```

返回值说明“成没成功”，真正的结果由指针带回，这种分工在 C 里很常见，scanf 就是这样。`a == 0` 要写在 `||` 左边：它成立时右边不再计算，避开了对 0 取余（[6.4](06-conditions.md#s6-4) 节）。

</details>

---

[← 第 16 章 指针基础](16-pointers.md) ｜ [目录](README.md) ｜ [第 18 章 指针与数组 →](18-pointers-and-arrays.md)
