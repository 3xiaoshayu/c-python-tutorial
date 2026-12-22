# 第 5 章 拆数位、数学函数和字符

<p>
<a href="#s5-3"><picture>
<source media="(prefers-color-scheme: dark)" srcset="../assets/c/05-dark.svg">
<img src="../assets/c/05.svg" width="100%" alt="红笔批改：C 语言里 ^ 不是乘方，a 的立方要写成 a * a * a。见 5.3 节">
</picture></a>
</p>

本章内容：

- [5.1 拆出个位、十位、百位](#s5-1)
- [5.2 负数与 abs](#s5-2)
- [5.3 乘方 pow](#s5-3)
- [5.4 四舍五入 round 和小数绝对值 fabs](#s5-4)
- [5.5 字符就是整数编码](#s5-5)
- [本章练习](#exercises)

## <a id="s5-1"></a>5.1 拆出个位、十位、百位

**写法**（n 是正整数）：

| 要什么 | 写法 |
| --- | --- |
| 个位 | `n % 10` |
| 十位 | `n / 10 % 10` |
| 百位 | `n / 100 % 10` |
| 四位数的千位 | `n / 1000` |

**解释**：n / 10 是整数除法，去掉了个位；再 % 10 取出新的个位，就是原来的十位。百位同理：n / 100 去掉后两位，再 % 10 取出最后一位。对三位数来说 n / 100 本身就是百位，后面加 % 10 是为了位数更多时也对：1472 / 100 得 14，14 % 10 才得到百位 4。

**例题**：输入三位数，分别输出百位、十位、个位。

```c
#include <stdio.h>

int main(void) {
    int n, hundreds, tens, ones;
    scanf("%d", &n);
    hundreds = n / 100 % 10;
    tens = n / 10 % 10;
    ones = n % 10;
    printf("%d %d %d\n", hundreds, tens, ones);
    return 0;
}
```

**过程**（输入 472）：472/100 = 4，4%10 = 4；472/10 = 47，47%10 = 7；472%10 = 2。输出 `4 7 2`。

## <a id="s5-2"></a>5.2 负数与 abs

**规则**：负数取余结果也是负的，-472 % 10 得 -2。负数也要按各位数字计算时，先取绝对值：`n = abs(n);`。abs 求整数的绝对值，使用它要在开头加 `#include <stdlib.h>`。

**例题**：输入 -472，输出各位数字之和 13。

```c
#include <stdio.h>
#include <stdlib.h>

int main(void) {
    int n;
    scanf("%d", &n);
    n = abs(n);
    printf("%d\n", n / 100 + n / 10 % 10 + n % 10);
    return 0;
}
```

**易错**：忘了写 `#include <stdlib.h>`，新版 gcc 直接报错 `implicit declaration of function 'abs'`，并提示 include '&lt;stdlib.h>'；老版本只给警告。看到 implicit declaration，就去开头补头文件。

## <a id="s5-3"></a>5.3 乘方 pow

**用途**：计算 x 的 y 次方 `pow(x, y)`。使用它要在开头加 `#include <math.h>`。pow 的结果是 double。

**例题**：2000 元存 5 年，年利率 0.03，按复利计算，输出到期本利和，保留 2 位小数。本利和 = 2000 × (1 + 0.03)⁵。

```c
#include <stdio.h>
#include <math.h>

int main(void) {
    double money = 2000, rate = 0.03;
    printf("%.2f\n", money * pow(1 + rate, 5));
    return 0;
}
```

输出 `2318.55`。

**易错**：

- pow 的结果是小数，输出要用 `%f` 系列，不能用 `%d`。
- C 里没有乘方符号。数学上有时写 `1^3`、`(1+rate)^year`；代码里立方写 `a*a*a`，一般的次方用 pow。写成 `a^3` 能编译、不报错，但结果是错的（`^` 在 C 里是另一种运算）。
- 忘了写 `#include <math.h>`：新版 gcc 报错 `implicit declaration of function 'pow'`，老版本只给警告。

## <a id="s5-4"></a>5.4 四舍五入 round 和小数绝对值 fabs

**用途**：`%.2f` 只管显示，变量里的数不变。要先把数四舍五入、再拿去计算（比如“先四舍五入到分，再相加”）时，用 round 真正改掉这个数；求两个小数相差多少时，用 fabs 取绝对值。

- `round(x)`：把 x 四舍五入成整数值，结果仍是 double，如 round(2.5) 得 3.0。
- 四舍五入到分（保留 2 位）：`round(x * 100) / 100`。
- `fabs(x)`：小数的绝对值（整数的绝对值用 abs）。
- 两个函数都在 math.h 里。

**例题**：x = 7.256，先四舍五入到分，再求两者之差的绝对值。

```c
#include <stdio.h>
#include <math.h>

int main(void) {
    double x = 7.256, y;
    y = round(x * 100) / 100;
    printf("%.2f %.6f\n", y, fabs(x - y));
    return 0;
}
```

**过程**：7.256×100 = 725.6，round 得 726，再除以 100 得 7.26；|7.256 − 7.26| = 0.004，输出 `7.26 0.004000`。

**易错**：小数的绝对值要用 fabs。用 abs 会先把小数截成整数：`abs(-0.004)` 得 0，`fabs(-0.004)` 才得 0.004。

## <a id="s5-5"></a>5.5 字符就是整数编码

**规则**：char 里存的其实是字符的编号（ASCII 码）。'A' 是 65，'a' 是 97，'0' 是 48，同一个字母的大写比小写小 32。字符可以做加减运算、比较大小；用 `%c` 输出是字符，用 `%d` 输出是编号。

**例题**：输入一个小写字母，输出对应的大写字母和它的编号。

```c
#include <stdio.h>

int main(void) {
    char c;
    scanf(" %c", &c);
    c = c - 32;
    printf("%c %d\n", c, c);
    return 0;
}
```

输入 `b`，输出 `B 66`。

**过程**：'b' 的编号是 98，减 32 得 66，正好是 'B' 的编号，所以 c 变成了 'B'。同一个 c，用 `%c` 输出是 B，用 `%d` 输出是 66。

**常用**：字母、数字的编号都是连续的，所以判断小写字母可以写 `c >= 'a' && c <= 'z'`（&& 见 [6.4](06-conditions.md#s6-4) 节）。

## <a id="exercises"></a>本章练习

先自己写，写完再点开答案对照。

**练习 1**：输入一个三位数，把百位和个位对调后输出。输入 `472`，输出 `274`；输入 `120`，输出 `21`。

<details>
<summary>参考答案</summary>

```c
#include <stdio.h>

int main(void) {
    int n, h, t, o;
    scanf("%d", &n);
    h = n / 100;
    t = n / 10 % 10;
    o = n % 10;
    printf("%d\n", o * 100 + t * 10 + h);
    return 0;
}
```

先拆出三个数字（[5.1](#s5-1) 节），再按新的位置乘 100、乘 10 拼回去。120 对调后是 021，作为整数就是 21。

</details>

**练习 2**：一种细菌每小时数量翻一倍。输入开始的数量和经过的小时数，输出最后有多少个。输入 `5 10`，输出 `5120`。

<details>
<summary>参考答案</summary>

```c
#include <stdio.h>
#include <math.h>

int main(void) {
    int start, hours;
    scanf("%d %d", &start, &hours);
    printf("%.0f\n", start * pow(2, hours));
    return 0;
}
```

翻 10 次就是乘 2 的 10 次方。pow 的结果是 double，用 `%.0f` 输出，不显示小数部分（[5.3](#s5-3) 节）。

</details>

**练习 3**：输入一个小写字母，输出它是字母表里的第几个，再输出它后面的第 3 个字母；数到 z 以后从 a 接着数。输入 `c`，输出 `3 f`；输入 `y`，输出 `25 b`。

<details>
<summary>参考答案</summary>

```c
#include <stdio.h>

int main(void) {
    char c;
    scanf(" %c", &c);
    printf("%d %c\n", c - 'a' + 1, (c - 'a' + 3) % 26 + 'a');
    return 0;
}
```

`c - 'a'` 把 a～z 变成 0～25（[5.5](#s5-5) 节）。加 3 以后对 26 取余，超过 25 就绕回开头，最后加上 'a' 变回字母。

</details>

---

[← 第 4 章 算术运算](04-arithmetic.md) ｜ [目录](README.md) ｜ [第 6 章 条件判断 →](06-conditions.md)
