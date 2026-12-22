# 第 12 章 递归

<p>
<a href="#s12-1"><picture>
<source media="(prefers-color-scheme: dark)" srcset="../assets/c/12-dark.svg">
<img src="../assets/c/12.svg" width="100%" alt="红笔批改：递归只写 return n + sum(n - 1); 没有停止条件，会一直调用自己直到崩溃；前面要补上 if (n == 1) return 1;。见 12.1 节">
</picture></a>
</p>

本章内容：

- [12.1 递归：函数调用自己](#s12-1)
- [12.2 照着分段公式写递归](#s12-2)
- [12.3 数根：循环写法和递归写法](#s12-3)
- [本章练习](#exercises)

## <a id="s12-1"></a>12.1 递归：函数调用自己

**规则**：函数在自己的函数体里调用自己，叫递归。递归必须有两部分：

1. 停止条件：规模小到能直接给出答案时，直接 return。
2. 缩小规模：把问题变成规模更小的同一个问题，调用自己去算。

**例题**：用递归求 1 + 2 + … + n。

```c
#include <stdio.h>

int sum(int n) {
    if (n == 1) {
        return 1;
    }
    return n + sum(n - 1);
}

int main(void) {
    printf("%d\n", sum(3));
    return 0;
}
```

| 调用 | 做什么 | 返回 |
| --- | --- | --- |
| sum(3) | 要算 3 + sum(2)，先去算 sum(2) | sum(2) 回来后返回 3 + 3 = 6 |
| sum(2) | 要算 2 + sum(1)，先去算 sum(1) | sum(1) 回来后返回 2 + 1 = 3 |
| sum(1) | 满足停止条件 | 直接返回 1 |

调用一层层往下展开，直到 sum(1) 直接给出答案；然后结果一层层往回传，最后 sum(3) 得到 6，输出 6。

**每次调用都有自己的 n**：每调用一次 sum，就新建一份形参 n（[11.3](11-functions.md#s11-3) 节）。sum(3) 里的 n 一直是 3，不会因为调用 sum(2) 而变成 2。按时间顺序看：

1. sum(3) 执行到 `n + sum(n - 1)`，先去调用 sum(2)，自己暂停等结果。
2. sum(2) 同样暂停，去调用 sum(1)。
3. sum(1) 满足停止条件，返回 1。
4. sum(2) 拿到 1，算出 2 + 1 = 3，返回 3。
5. sum(3) 拿到 3，算出 3 + 3 = 6，返回 6。

**易错**：没有停止条件，或者调用时规模没有变小，函数会无限调用自己，程序最后崩溃。停止条件还必须碰得到：调用 sum(0) 时，n 依次变成 −1、−2……永远等不到 n == 1，程序崩溃（Linux 上显示 Segmentation fault）。写停止条件时，要想一想最小可能输入几，让它也能停下来。

## <a id="s12-2"></a>12.2 照着分段公式写递归

**用途**：已经有分情况的公式（“n = 1 时等于……，n > 2 时 f(n) = ……”）时，照着公式一行一行翻译成递归函数，不用自己想计算过程。

**例题**：数列 f(1) = 1，f(2) = 2，n > 2 时 f(n) = f(n−1) + 2×f(n−2)。求 f(5)。

```c
#include <stdio.h>

int f(int n) {
    if (n == 1) {
        return 1;
    } else if (n == 2) {
        return 2;
    } else {
        return f(n - 1) + 2 * f(n - 2);
    }
}

int main(void) {
    printf("%d\n", f(5));
    return 0;
}
```

f(3) = 2 + 2×1 = 4，f(4) = 4 + 2×2 = 8，f(5) = 8 + 2×4 = 16，输出 16。

**解释**：公式分几种情况，函数就写几个分支，逐字照着翻译。一次调用两次自己（f(n−1) 和 f(n−2)）也没有问题：两次调用各有各的 n（[12.1](#s12-1) 节），谁先算都不影响结果。

**注意速度**：这样写，算 f(n) 要先把 f(n−1) 和 f(n−2) 各算一遍，它们又各自再调用两次……n 每大 1，调用次数大约多一半以上。n 到 45 左右，就要调用二十多亿次，得跑好几秒。所以 n 不大时可以照公式写递归；n 可能很大时（比如算斐波那契数列第 60 项），改用 [8.15](08-loops.md#s8-15) 节的循环，一项一项往后推。

**易错**：公式里直接给出答案的情况有两个（n = 1 和 n = 2），两个都要写成停止条件。漏写 n == 2，f(2) 会去算 f(0)，f(0) 又去算 f(−1)、f(−2)……永远停不下来，程序崩溃。

## <a id="s12-3"></a>12.3 数根：循环写法和递归写法

**题意**：把正整数的各位数字相加得到新数；新数不是一位数就重复这一步，直到得到一位数。例如 345 → 3+4+5 = 12 → 1+2 = 3。

循环写法（[8.9](08-loops.md#s8-9) 节外面再套一层循环，sum 每轮清零）：

```c
int n, sum;
scanf("%d", &n);
while (n >= 10) {
    sum = 0;
    while (n > 0) {
        sum += n % 10;
        n /= 10;
    }
    n = sum;
}
printf("%d\n", n);
```

递归写法：

```c
#include <stdio.h>

int digitRoot(int n) {
    int sum = 0;
    if (n < 10) {
        return n;
    }
    while (n > 0) {
        sum += n % 10;
        n /= 10;
    }
    return digitRoot(sum);
}

int main(void) {
    int n;
    scanf("%d", &n);
    printf("%d\n", digitRoot(n));
    return 0;
}
```

两种写法输入 345 都输出 3，输入 9 都输出 9。以 345 为例：循环写法第 1 轮把 345 拆成 3 + 4 + 5 = 12，n 变成 12；12 还不是一位数，第 2 轮算 1 + 2 = 3，n 变成 3，外层条件 `n >= 10` 不成立，输出 3。递归写法一样：digitRoot(345) 把 12 交给 digitRoot(12)，digitRoot(12) 把 3 交给 digitRoot(3)，3 < 10，直接返回 3。

**解释**：停止条件是 n < 10，直接返回 n；否则求出各位之和，交给 digitRoot 继续处理。

## <a id="exercises"></a>本章练习

先自己写，写完再点开答案对照。

**练习 1**：用递归写函数 `int power(int x, int n)`，求 x 的 n 次方（n ≥ 0）。输入 `2 10`，输出 `1024`；输入 `3 0`，输出 `1`。

<details>
<summary>参考答案</summary>

```c
#include <stdio.h>

int power(int x, int n) {
    if (n == 0) {
        return 1;
    }
    return x * power(x, n - 1);
}

int main(void) {
    int x, n;
    scanf("%d %d", &x, &n);
    printf("%d\n", power(x, n));
    return 0;
}
```

x 的 n 次方 = x × x 的 n−1 次方。n 每次减 1，减到 0 时直接返回 1（[12.1](#s12-1) 节）。

</details>

**练习 2**：用递归把一个正整数的各位数字从左到右输出，每个数字后面跟一个空格。输入 `472`，输出 4 7 2。

<details>
<summary>参考答案</summary>

```c
#include <stdio.h>

void show(int n) {
    if (n >= 10) {
        show(n / 10);
    }
    printf("%d ", n % 10);
}

int main(void) {
    int n;
    scanf("%d", &n);
    show(n);
    printf("\n");
    return 0;
}
```

用 `n % 10` 取数字，总是先拿到最后一位（[8.9](08-loops.md#s8-9) 节）。这里先让 `show(n / 10)` 把前面的数字都输出完，再输出自己这一位，顺序就正过来了。

</details>

**练习 3**：上楼梯，每次可以走 1 级或 2 级。走完 n 级一共有多少种走法？输入 `3`，输出 `3`；输入 `5`，输出 `8`。

<details>
<summary>参考答案</summary>

```c
#include <stdio.h>

int ways(int n) {
    if (n == 1) {
        return 1;
    }
    if (n == 2) {
        return 2;
    }
    return ways(n - 1) + ways(n - 2);
}

int main(void) {
    int n;
    scanf("%d", &n);
    printf("%d\n", ways(n));
    return 0;
}
```

看最后一步：走 1 级，前面是 n−1 级的走法；走 2 级，前面是 n−2 级的走法，两种加起来。公式列出来以后，照着翻译成函数就行（[12.2](#s12-2) 节）。

</details>

---

[← 第 11 章 函数](11-functions.md) ｜ [目录](README.md) ｜ [第 13 章 一维数组 →](13-arrays.md)
