# 第 9 章 怎样把一道题写成程序

<p>
<a href="#s9-1"><picture>
<source media="(prefers-color-scheme: dark)" srcset="../assets/c/09-dark.svg">
<img src="../assets/c/09.svg" width="100%" alt="红笔圈题目：输入正整数 n，输出 1～n 中所有能同时被 3 和 5 整除的数。先圈出读入什么、重复什么、判断什么、输出什么。见 9.1 节">
</picture></a>
</p>

本章内容：

- [9.1 动手前先问四个问题](#s9-1)
- [9.2 综合练习：统计成绩](#s9-2)
- [本章练习](#exercises)

## <a id="s9-1"></a>9.1 动手前先问四个问题

看到一道题，先按顺序回答四个问题，每个问题都对应前面的几节：

1. **读入什么？** 有几个数据、什么类型、用什么格式读？对应第 3 章。
2. **重复什么？** 有没有“对每个数”“从几到几”“直到”？重复几次、从哪里开始到哪里结束？对应第 8 章。
3. **判断什么？** 每次要检查什么条件？有几种情况？对应第 6、7 章。
4. **输出什么、有什么特殊情况？** 按要求的格式输出；想一想 0、负数、一个都没有、并列（几个数一样大时取哪一个）这些情况。对应 [2.4](02-variables-and-output.md#s2-4)、[2.5](02-variables-and-output.md#s2-5)、[8.6](08-loops.md#s8-6)、[8.7](08-loops.md#s8-7) 节。

**示范**：输入正整数 n，输出 1～n 中所有能同时被 3 和 5 整除的数，每个占一行。n 不在 1～1000 时输出 `Invalid`；一个都没有时输出 `None`。

1. 读入：一个整数 n（[3.1](03-input.md#s3-1) 节）。
2. 重复：从 1 逐个试到 n（[8.2](08-loops.md#s8-2)、[8.11](08-loops.md#s8-11) 节）。
3. 判断：每个数判断是否能同时被 3 和 5 整除（[6.4](06-conditions.md#s6-4) 节）；在循环之前先判断 n 是否合法（[6.6](06-conditions.md#s6-6) 节）。
4. 输出：每个数占一行；一个都没有时输出 None（[8.6](08-loops.md#s8-6) 节）。

拼起来：

```c
#include <stdio.h>

int main(void) {
    int n, i, found = 0;
    scanf("%d", &n);
    if (n < 1 || n > 1000) {
        printf("Invalid\n");
        return 0;
    }
    for (i = 1; i <= n; i++) {
        if (i % 3 == 0 && i % 5 == 0) {
            printf("%d\n", i);
            found = 1;
        }
    }
    if (!found) {
        printf("None\n");
    }
    return 0;
}
```

输入 30 输出 15 和 30（各占一行）；输入 10 输出 None；输入 2000 输出 `Invalid`。

## <a id="s9-2"></a>9.2 综合练习：统计成绩

**要求**：输入人数 n，再输入 n 个整数成绩（0～100）。输出最高分、最低分、平均分（保留 1 位小数）和及格（≥ 60）人数，用空格隔开。n ≤ 0 时只输出 No data。

先自己按上一节的四个问题拆，再看下面的拆法：

1. 读入：n；然后在循环里每次读一个成绩（[8.3](08-loops.md#s8-3) 节）。
2. 重复：读 n 个成绩。第一个成绩同时作为最高分和最低分的初值，所以先单独读，循环读剩下 n−1 个（[8.10](08-loops.md#s8-10) 节）。
3. 判断：比最高分大就替换；比最低分小就替换；≥ 60 就计数（[8.4](08-loops.md#s8-4) 节）。
4. 输出：先特判 n ≤ 0（[8.7](08-loops.md#s8-7) 节）；平均分要转换成小数（[4.3](04-arithmetic.md#s4-3) 节）。

```c
#include <stdio.h>

int main(void) {
    int n, i, x, max, min, sum, pass = 0;
    scanf("%d", &n);
    if (n <= 0) {
        printf("No data\n");
        return 0;
    }
    scanf("%d", &x);
    max = x;
    min = x;
    sum = x;
    if (x >= 60) {
        pass++;
    }
    for (i = 1; i < n; i++) {
        scanf("%d", &x);
        if (x > max) {
            max = x;
        }
        if (x < min) {
            min = x;
        }
        sum += x;
        if (x >= 60) {
            pass++;
        }
    }
    printf("%d %d %.1f %d\n", max, min, (double)sum / n, pass);
    return 0;
}
```

输入 `5` 和 `77 54 92 73 60`，输出 `92 54 71.2 4`。

**注意**：第一个成绩也要算进总和、也要判断是否及格。

## <a id="exercises"></a>本章练习

先自己写，写完再点开答案对照。

**练习 1**：步数统计：输入天数 n（n ≥ 1）和这 n 天每天的步数。输出总步数、达标的天数（8000 步及以上算达标），以及最长连续达标了几天，用空格隔开。先按 [9.1](#s9-1) 节的四个问题拆一遍，再动手写。

输入 `7` 和 `9000 8500 3000 8000 12000 8100 500`，输出 `49100 5 3`。

<details>
<summary>参考答案</summary>

```c
#include <stdio.h>

int main(void) {
    int n, i, x, total = 0, days = 0, run = 0, best = 0;
    scanf("%d", &n);
    for (i = 0; i < n; i++) {
        scanf("%d", &x);
        total += x;
        if (x >= 8000) {
            days++;
            run++;
            if (run > best) {
                best = run;
            }
        } else {
            run = 0;
        }
    }
    printf("%d %d %d\n", total, days, best);
    return 0;
}
```

难点是“最长连续”。run 记录到今天为止已经连续达标几天：达标就加 1，不达标就清零。best 记录 run 出现过的最大值。总步数和达标天数用 [8.4](08-loops.md#s8-4) 节的累加和计数。

</details>

---

[← 第 8 章 循环](08-loops.md) ｜ [目录](README.md) ｜ [第 10 章 循环进阶 →](10-more-loops.md)
