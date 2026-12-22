# 第 14 章 字符串

<p>
<a href="#s14-1"><picture>
<source media="(prefers-color-scheme: dark)" srcset="../assets/c/14-dark.svg">
<img src="../assets/c/14.svg" width="100%" alt="红笔批改：char s[3] = &quot;abc&quot;; 放不下结尾的 &#x27;\0&#x27;，输出时可能跟着乱码；长度至少要写 4。见 14.1 节">
</picture></a>
</p>

本章内容：

- [14.1 字符串：字符数组加结束符 '\0'](#s14-1)
- [14.2 用 %s 读写字符串](#s14-2)
- [14.3 strlen：字符串长度；逐个字符处理](#s14-3)
- [14.4 strcpy：复制字符串](#s14-4)
- [14.5 strcmp：比较两个字符串](#s14-5)
- [本章练习](#exercises)

## <a id="s14-1"></a>14.1 字符串：字符数组加结束符 '\0'

**规则**：

- C 没有专门的字符串类型。字符串存放在 char 数组里，最后跟一个结束符 '\0'（编号为 0 的字符），表示“到这里结束”。
- "abc" 要占 4 个位置：'a'、'b'、'c'、'\0'。所以数组长度至少要比可能的最长字符串多 1。
- 声明 `char s[20];`；初始化 `char s[20] = "abc";`；空字符串 `char best[85] = "";`。
- 用 `%s` 输出时，从数组开头一直输出到 '\0' 为止。

**例题**：

```c
char s[10] = "abc";
printf("%s %c %d\n", s, s[1], s[3]);
```

输出 `abc b 0`：s[1] 是 'b'；s[3] 是结束符 '\0'，它的编号是 0。

数组 s 里实际存的是：

| 下标 | 0 | 1 | 2 | 3 | 4～9 |
| --- | --- | --- | --- | --- | --- |
| 内容 | 'a' | 'b' | 'c' | '\0' | '\0' |
| 编号 | 97 | 98 | 99 | 0 | 0 |

初始化时没用到的位置也补 0（同 [13.2](13-arrays.md#s13-2) 节），所以 s[4]～s[9] 也是 '\0'。

**易错**：数组要给 '\0' 留位置。`char s[3] = "abc";` 只放得下 a、b、c，放不下 '\0'，用 `%s` 输出时会一直往后读，直到碰巧遇到一个 0 才停，后面可能跟着乱码。

## <a id="s14-2"></a>14.2 用 %s 读写字符串

**规则**：

- `scanf("%s", s);` 读入一个“词”：先跳过空白，然后一直读到下一个空格或换行为止，并自动在末尾加 '\0'。所以 `%s` 读不了中间有空格的句子。
- s 前面不加 &。数组名本身就代表数组开头的地址，[18.1](18-pointers-and-arrays.md#s18-1) 节会详细讲。
- `%84s` 表示最多读 84 个字符，防止超出 `char s[85]`。
- 输出宽度：`%10s` 右对齐占 10 列，`%-10s` 左对齐占 10 列（规则同 [2.5](02-variables-and-output.md#s2-5) 节）。

**例题**：输入名字和分数，名字左对齐占 10 列，后面紧跟分数。

```c
char name[20];
int score;
scanf("%s %d", name, &score);
printf("[%-10s][%d]\n", name, score);
```

输出 `[Tom       ][95]`，Tom 后面补了 7 个空格。name 不加 &，score 是普通变量要加 &。

## <a id="s14-3"></a>14.3 strlen：字符串长度；逐个字符处理

**规则**：`strlen(s)` 得到字符串的长度，也就是 '\0' 之前的字符个数。使用 strlen、strcpy、strcmp 都要 `#include <string.h>`。逐个处理字符：`for (i = 0; i < len; i++)`，每次处理 s[i]。

**例题**：输入一个单词，输出它的长度，以及其中字母 a 的个数。

```c
char s[100];
int i, len, count = 0;
scanf("%s", s);
len = strlen(s);
for (i = 0; i < len; i++) {
    if (s[i] == 'a') {
        count++;
    }
}
printf("%d %d\n", len, count);
```

输入 `banana`，输出 `6 3`。

**汉字**：源文件按 UTF-8 编码保存时（Linux、macOS 和多数新编辑器的默认设置），一个常用汉字占 3 个 char，所以 strlen("张明") 是 6；Windows 上如果按 GBK 编码保存，一个汉字占 2 个 char，结果是 4。保存汉字的数组要开大，例如“人工智能导论”6 个汉字，按 UTF-8 占 18 个 char，至少要 `char[19]`。

**strlen 的结果怎么输出**：strlen 的结果不是 int 类型，直接赋给 int 变量没问题；要直接用 `%d` 输出时，写 `(int)strlen(s)` 转换一下：

```c
printf("%d\n", (int)strlen("张明"));
```

按 UTF-8 保存时输出 `6`。

## <a id="s14-4"></a>14.4 strcpy：复制字符串

**规则**：数组不能用 `=` 整体赋值，`best = s;` 编译不通过。复制字符串用 `strcpy(目标, 来源);`，目标数组要足够大。

**用途**：保存“目前最好的那个字符串”。循环里 s 每次都会被下一次 scanf 覆盖，找到更好的就要马上复制一份到 best。

**例题**：依次输入 3 个单词，输出最长的那个；一样长时输出先输入的。

```c
char s[85], best[85] = "";
int i, len, maxLen = -1;
for (i = 0; i < 3; i++) {
    scanf("%84s", s);
    len = strlen(s);
    if (len > maxLen) {
        maxLen = len;
        strcpy(best, s);
    }
}
printf("%s\n", best);
```

输入 `li wang sun` 输出 `wang`；输入 `ab cd ef` 输出 `ab`。

**解释**：maxLen 初值 -1，第一个单词一定比它长，会被记下（[10.9](10-more-loops.md#s10-9) 节）。只在“严格大于”时更新，一样长时保留先输入的。

**易错**：strcpy 的参数是“目标在前、来源在后”，和赋值 `best = s` 的方向一样。写反成 `strcpy(s, best);`，是把空的 best 复制进 s，best 始终是空串，最后输出一个空行。

## <a id="s14-5"></a>14.5 strcmp：比较两个字符串

**规则**：`strcmp(s1, s2)` 从第一个字符开始逐个比较编号，遇到第一个不同的字符就定下结果（字典顺序）：s1 排在前面得负数，完全相同得 0，s1 排在后面得正数。一个是另一个的开头时，短的排在前面，例如 "app" 排在 "apple" 前面。

- 判断相同：`strcmp(s1, s2) == 0`。不能写 `s1 == s2`，那样比较的是两个数组的地址，永远不相等。
- 判断 s1 排在 s2 前面：`strcmp(s1, s2) < 0`。
- 只能和 0 比，不能写 `strcmp(s1, s2) == 1` 或 `== -1`：结果只保证正负，不一定是 1 或 -1。同样是比较 pear 和 apple：从输入读进来再比较，在 Linux 上得 15（'p' 的编号 112 减 'a' 的 97）；直接写 `strcmp("pear", "apple")`，gcc 在编译时就把结果算好了，得 1。

**例题**：输入两个单词，按字典顺序先输出排在前面的；两个相同就输出 same。

```c
char a[20], b[20];
scanf("%s %s", a, b);
if (strcmp(a, b) == 0) {
    printf("same\n");
} else if (strcmp(a, b) < 0) {
    printf("%s %s\n", a, b);
} else {
    printf("%s %s\n", b, a);
}
```

输入 `pear apple` 输出 `apple pear`；输入 `Zoo apple` 输出 `Zoo apple`，因为大写 'Z' 的编号 90 比小写 'a' 的 97 小。

## <a id="exercises"></a>本章练习

先自己写，写完再点开答案对照。

**练习 1**：输入一个单词，判断它倒过来读是不是还一样。输入 `level` 输出 Yes，输入 `hello` 输出 No。

<details>
<summary>参考答案</summary>

```c
#include <stdio.h>
#include <string.h>

int main(void) {
    char s[100];
    int i, j, same = 1;
    scanf("%99s", s);
    i = 0;
    j = (int)strlen(s) - 1;
    while (i < j) {
        if (s[i] != s[j]) {
            same = 0;
            break;
        }
        i++;
        j--;
    }
    if (same) {
        printf("Yes\n");
    } else {
        printf("No\n");
    }
    return 0;
}
```

i 从头、j 从尾往中间走，和数组逆置的走法一样（[13.8](13-arrays.md#s13-8) 节），只是把交换换成了比较。只要有一对不同，就可以下结论，不用再往下比。

</details>

**练习 2**：输入一个单词，大写字母变成小写，小写字母变成大写，其他字符不变。输入 `aBc9`，输出 `AbC9`。

<details>
<summary>参考答案</summary>

```c
#include <stdio.h>

int main(void) {
    char s[100];
    int i;
    scanf("%99s", s);
    for (i = 0; s[i] != '\0'; i++) {
        if (s[i] >= 'a' && s[i] <= 'z') {
            s[i] -= 32;
        } else if (s[i] >= 'A' && s[i] <= 'Z') {
            s[i] += 32;
        }
    }
    printf("%s\n", s);
    return 0;
}
```

同一个字母的大写比小写小 32（[5.5](05-digits-math-chars.md#s5-5) 节）。循环条件写 `s[i] != '\0'`，走到结束符就停，不用先求长度（[14.1](#s14-1) 节）。要写 else if：写成两个独立的 if，刚变成大写的字母又会被变回小写。

</details>

**练习 3**：输入两个单词，把第二个接到第一个后面，输出连起来的单词和它的长度。不用现成的连接函数，自己写循环。输入 `sun flower`，输出 `sunflower 9`。

<details>
<summary>参考答案</summary>

```c
#include <stdio.h>
#include <string.h>

int main(void) {
    char a[100], b[50];
    int n, j;
    scanf("%49s %49s", a, b);
    n = (int)strlen(a);
    for (j = 0; b[j] != '\0'; j++) {
        a[n + j] = b[j];
    }
    a[n + j] = '\0';
    printf("%s %d\n", a, n + j);
    return 0;
}
```

第二个单词的第 j 个字符，放到 a 的第 n + j 个位置。最后必须自己补上 '\0'，否则输出时不知道在哪里停（[14.1](#s14-1) 节）。a 要开得够大，两个单词都放得下。

</details>

---

[← 第 13 章 一维数组](13-arrays.md) ｜ [目录](README.md) ｜ [第 15 章 二维数组 →](15-2d-arrays.md)
