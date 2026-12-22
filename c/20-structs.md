# 第 20 章 结构体

<p>
<a href="#s20-7"><picture>
<source media="(prefers-color-scheme: dark)" srcset="../assets/c/20-dark.svg">
<img src="../assets/c/20.svg" width="100%" alt="红笔批改：*p.price 里的点比星号先结合，编译报错；要写 (*p).price，或者 p-&gt;price。见 20.7 节">
</picture></a>
</p>

本章内容：

- [20.1 结构体：把几项不同类型的数据组成一个整体](#s20-1)
- [20.2 读入和输出结构体的成员](#s20-2)
- [20.3 定义类型的同时定义变量；初始化](#s20-3)
- [20.4 结构体数组；整条记录一起赋值](#s20-4)
- [20.5 一直读到输入结束的结构体表格；\t 输出](#s20-5)
- [20.6 用 strcmp 找到对应记录：分类计数](#s20-6)
- [20.7 结构体指针和 ->](#s20-7)
- [20.8 typedef：给类型起一个短名字](#s20-8)
- [20.9 结构体作函数参数和返回值](#s20-9)
- [20.10 通过结构体指针带回整条记录](#s20-10)
- [20.11 结构体排序：比较成员，交换整条记录](#s20-11)
- [20.12 多关键字排序：价格相同再比书名](#s20-12)
- [20.13 综合练习：成绩单](#s20-13)
- [本章练习](#exercises)

## <a id="s20-1"></a>20.1 结构体：把几项不同类型的数据组成一个整体

**用途**：一本书有书名、价格、数量，类型各不相同。结构体把它们组合成一个整体，当作一个变量来使用。

**写法**：

```c
struct 类型名 {
    类型 成员1;
    类型 成员2;
};                       /* 末尾的分号不能少 */

struct 类型名 变量名;    /* 用这个类型声明变量 */
变量名.成员              /* 访问其中一个成员 */
```

结构体类型的定义写在 main 前面，这样 main 和其他函数都能用它。`struct 类型名` 两个词合起来才是这个新类型的名字。定义类型只是规定了“一本书由哪几项组成”，好比印好的空白表格，还没有存任何数据；写了 `struct book b;` 才真正有了一个变量 b，每个这种类型的变量都有自己的一套成员。

**例题**：定义图书类型（书名、价格、数量），给一本书赋值，输出书名和总价。

```c
#include <stdio.h>
#include <string.h>

struct book {
    char name[20];
    double price;
    int number;
};

int main(void) {
    struct book b;
    strcpy(b.name, "Python");
    b.price = 59.8;
    b.number = 12;
    printf("%s %.2f\n", b.name, b.price * b.number);
    return 0;
}
```

输出 `Python 717.60`。

**解释**：`b.name` 是一个 char 数组，所以用 strcpy 赋值（[14.4](14-strings.md#s14-4) 节）；`b.price` 是一个 double 变量，`b.number` 是一个 int 变量，和普通变量一样使用。

**易错**：

- 结构体定义末尾的 `};` 漏写分号，编译报错。
- 字符数组成员不能用 = 赋值：`b.name = "Python";` 编译报错（[14.4](14-strings.md#s14-4) 节），要写 `strcpy(b.name, "Python");`。
- 成员要通过变量访问：写 `b.price`，不能写 `book.price`。book 是类型名，不是变量，编译时会报 book 未声明。

## <a id="s20-2"></a>20.2 读入和输出结构体的成员

**规则**：scanf 读入数字成员时要加 &，写成 `&b.price`（& 作用于整个 b.price）；字符数组成员不加 &，写成 `b.name`（[14.2](14-strings.md#s14-2) 节）。

**例题**：读入一本书的编号、书名、价格、数量，按格式输出。

```c
#include <stdio.h>

struct book {
    char id[20];
    char name[50];
    double price;
    int number;
};

int main(void) {
    struct book b;
    scanf("%s %s %lf %d", b.id, b.name, &b.price, &b.number);
    printf("%s 《%s》 单价 %.2f 元，共 %d 本\n", b.id, b.name, b.price, b.number);
    return 0;
}
```

输入 `B12 时间简史 45 3`，输出 `B12 《时间简史》 单价 45.00 元，共 3 本`。

**解释**：“时间简史”4 个汉字，按 UTF-8 占 12 个 char（[14.3](14-strings.md#s14-3) 节），name 开到 50，留足余量。价格用 `%.2f` 输出，保留 2 位小数。

## <a id="s20-3"></a>20.3 定义类型的同时定义变量；初始化

**规则**：

- `struct student { ... } stu;` 在定义类型的同时定义了变量 stu。写在所有函数外面的变量叫全局变量，main 和其他函数都能直接使用。
- 初始化：`struct student s = {"Li Lei", 19, 88};` 按成员的顺序给值。
- 结构体数组初始化，每条记录用一对花括号：`{{"Li Lei", 19, 88}, {"Han Mei", 20, 95}}`。

**例题**：

```c
#include <stdio.h>

struct student {
    char name[10];
    int age;
    int score;
} stu[2] = {{"Li Lei", 19, 88}, {"Han Mei", 20, 95}};

int main(void) {
    int i;
    for (i = 0; i < 2; i++) {
        printf("%s,%d,%d\n", stu[i].name, stu[i].age, stu[i].score);
    }
    return 0;
}
```

输出 `Li Lei,19,88` 和 `Han Mei,20,95`。初始化时字符串中间可以有空格。

**扁平写法**：初始化时也可以省掉里层的花括号，值按顺序依次填进各个成员，结果也是对的；gcc 默认不提示，加 -Wall 编译时会给“缺少花括号”的警告。

```c
#include <stdio.h>

struct person {
    char name[8];
    int count;
};

int main(void) {
    struct person p[2] = {"Tom", 0, "Amy", 3};
    printf("%s %d %s %d\n", p[0].name, p[0].count, p[1].name, p[1].count);
    return 0;
}
```

输出 `Tom 0 Amy 3`。

成员里有数组时，扁平写法会依次填数组的元素：成员依次是 `int id; char name[10]; float score[3];` 时，`{1, "Tom", 95, 80, 88}` 里的 95、80、88 依次填进 score。

**易错**：用花括号一次给出所有成员的值，只能写在声明的同一句里。先写 `struct student s;`，再写 `s = {"Li Lei", 19, 88};`，编译报错。声明之后只能一个成员一个成员地赋值，字符数组成员用 strcpy。

## <a id="s20-4"></a>20.4 结构体数组；整条记录一起赋值

**规则**：

- `struct student s[3];` 中 s[i] 是第 i 条记录，s[i].score 是它的成绩。
- 同类型的结构体变量可以用 = 整体赋值，所有成员（包括里面的字符数组）一起复制：`best = s[i];`。这一点和数组不同：数组名代表一个固定的地址，不能放在 = 左边（[14.4](14-strings.md#s14-4)、[18.4](18-pointers-and-arrays.md#s18-4) 节）；结构体变量是一个整体，C 规定同类型的结构体可以整体复制，所以字符数组成员放在结构体里时，也跟着一起复制了。

**例题**：读入 3 个学生的姓名和成绩，输出成绩最高的学生。

```c
#include <stdio.h>

struct student {
    char name[20];
    int score;
};

int main(void) {
    struct student s[3], best;
    int i;
    for (i = 0; i < 3; i++) {
        scanf("%s %d", s[i].name, &s[i].score);
    }
    best = s[0];
    for (i = 1; i < 3; i++) {
        if (s[i].score > best.score) {
            best = s[i];
        }
    }
    printf("%s %d\n", best.name, best.score);
    return 0;
}
```

输入三行 `li 80`、`wang 95`、`sun 90`，输出 `wang 95`。做法和 [8.10](08-loops.md#s8-10) 节一样，只是“目前最好”保存的是一整条记录。

## <a id="s20-5"></a>20.5 一直读到输入结束的结构体表格；\t 输出

**例题**：不知道有几本书，一直读到输入结束（每本：书名 价格 数量）。先输出表头和每本书的信息（用 \t 隔开），再输出每本书的总价。

```c
#include <stdio.h>

struct book {
    char name[50];
    double price;
    int number;
};

int main(void) {
    struct book b[100];
    int n = 0, i;
    while (n < 100 &&
           scanf("%s %lf %d", b[n].name, &b[n].price, &b[n].number) == 3) {
        n++;
    }
    printf("书名\t价格\t数量\n");
    for (i = 0; i < n; i++) {
        printf("%s\t%.1f\t%d\n", b[i].name, b[i].price, b[i].number);
    }
    for (i = 0; i < n; i++) {
        printf("%s:%.2f\n", b[i].name, b[i].price * b[i].number);
    }
    return 0;
}
```

输入两行 `Python 59.8 12` 和 `Go 46.5 8`，输出（中间的空白是 \t）：

```text
书名    价格    数量
Python    59.8    12
Go    46.5    8
Python:717.60
Go:372.00
```

**解释**：

- scanf 成功读入 3 项才算读到一本书（[10.10](10-more-loops.md#s10-10) 节）；n < 100 防止超出数组：数组满了以后，&& 左边不成立，右边的 scanf 根本不会执行（[6.4](06-conditions.md#s6-4) 节）。
- n 既是已经读到的本数，也是下一本要存放的下标，所以读完一本 n++。
- `\t` 是制表符（[1.5](01-program-structure.md#s1-5) 节），屏幕上显示成一段空白。

## <a id="s20-6"></a>20.6 用 strcmp 找到对应记录：分类计数

**例题**：有 3 种水果，读入 5 个订单上的水果名，统计每种被点了几次；不在名单里的不算。

```c
#include <stdio.h>
#include <string.h>

struct fruit {
    char name[10];
    int count;
};

int main(void) {
    struct fruit f[3] = {{"apple", 0}, {"banana", 0}, {"pear", 0}};
    char name[10];
    int i, j;
    for (i = 0; i < 5; i++) {
        scanf("%s", name);
        for (j = 0; j < 3; j++) {
            if (strcmp(f[j].name, name) == 0) {
                f[j].count++;
            }
        }
    }
    for (j = 0; j < 3; j++) {
        printf("%-10s%d\n", f[j].name, f[j].count);
    }
    return 0;
}
```

输入 `pear apple pear grape pear`，输出：

```text
apple     1
banana    0
pear      3
```

**解释**：每读一个名字，就和每种水果比一遍，相同就给它加 1。grape 和三种都不相同，哪个都不加，“不在名单里的不算”就是这样做到的，不用另外判断。`f[j].count++` 先取到 f[j] 的 count 成员，再让它加 1。

## <a id="s20-7"></a>20.7 结构体指针和 ->

**用途**：函数要改 main 里的结构体变量时，传进去的是它的地址（[20.10](#s20-10) 节）；拿到结构体的地址后，用 -> 访问它的成员。

**规则**：

- `struct book *p = &b;` 让 p 指向结构体变量 b。
- `(*p).price` 表示 p 指向的结构体的 price 成员；更常用的写法是 `p->price`，两者完全相同。`->` 由减号和大于号组成。
- `(*p).price` 的括号不能省：`.` 比 `*` 先结合，`*p.price` 会被当成 `*(p.price)`，编译报错。
- 读入成员时，`&p->price` 就是 `&(p->price)`；字符数组成员 `p->name` 不加 &。

**例题**：

```c
#include <stdio.h>

struct book {
    char name[20];
    double price;
};

int main(void) {
    struct book b, *p = &b;
    scanf("%s %lf", p->name, &p->price);
    printf("%s %.1f %.1f\n", p->name, p->price, (*p).price);
    return 0;
}
```

输入 `Python 59.8`，输出 `Python 59.8 59.8`。

## <a id="s20-8"></a>20.8 typedef：给类型起一个短名字

**规则**：`typedef 原类型 新名字;`。例如 `typedef struct student { ... } STU;` 之后，STU 就等于 struct student，可以直接写 `STU a[10];`。struct 后面的名字也可以省略：`typedef struct { ... } STU;`。

**例题**：

```c
#include <stdio.h>

typedef struct {
    char name[10];
    int age;
} PERSON;

int main(void) {
    PERSON p = {"Tom", 18};
    printf("%s is %d\n", p.name, p.age);
    return 0;
}
```

输出 `Tom is 18`。

**对比**：[20.3](#s20-3) 节写的 `struct student { … } stu;` 里，右花括号后面的 stu 是变量；`typedef struct { … } PERSON;` 加了 typedef，右花括号后面的 PERSON 是新的类型名，相当于 int，还要再写 `PERSON p;` 才有变量。最简单的例子：`typedef int INT;` 之后，`INT x;` 就等于 `int x;`。

## <a id="s20-9"></a>20.9 结构体作函数参数和返回值

**规则**：

- 结构体作参数时，和 int 一样传的是复制品（[11.3](11-functions.md#s11-3) 节），函数里改形参不影响实参。
- 函数可以返回一个结构体：返回类型写结构体类型，return 一个结构体变量，调用处用整体赋值接收，如下面例题的 `y = fixSign(x);`。
- 常见写法：在函数里修改复制品，改好后 return 它。

**例题**：分数类型有分子和分母。写函数把分母的负号移到分子上。

```c
#include <stdio.h>

struct fraction {
    int num;    /* 分子 */
    int den;    /* 分母 */
};

struct fraction fixSign(struct fraction f) {
    if (f.den < 0) {
        f.num = -f.num;
        f.den = -f.den;
    }
    return f;
}

int main(void) {
    struct fraction x, y;
    char c;
    scanf("%d%c%d", &x.num, &c, &x.den);
    y = fixSign(x);
    printf("%d/%d %d/%d\n", x.num, x.den, y.num, y.den);
    return 0;
}
```

输入 `3/-4`，输出 `3/-4 -3/4`：x 没有变，改好的结果在 y 里。

## <a id="s20-10"></a>20.10 通过结构体指针带回整条记录

**规则**：形参写成结构体指针，比如下面例题的 `PERSON *t`，调用时传 `&m`。函数里 `*t = a[i];` 把整条记录写进 main 的 m；`t->age` 读取 m 当前的年龄。

**例题**：找出年龄最小的人，通过指针带回。

```c
#include <stdio.h>

typedef struct {
    char name[10];
    int age;
} PERSON;

void youngest(PERSON a[], int n, PERSON *t) {
    int i;
    *t = a[0];
    for (i = 1; i < n; i++) {
        if (a[i].age < t->age) {
            *t = a[i];
        }
    }
}

int main(void) {
    PERSON a[3] = {{"Tom", 17}, {"Amy", 15}, {"Bob", 18}}, m;
    youngest(a, 3, &m);
    printf("%s %d\n", m.name, m.age);
    return 0;
}
```

输出 `Amy 15`。

**解释**：做法还是和 [8.10](08-loops.md#s8-10) 节一样，只是“目前最小”的记录存在 \*t 里，也就是 main 的 m。形参 `PERSON a[]` 接收的是 main 里的数组（[18.10](18-pointers-and-arrays.md#s18-10) 节）。

把一条记录交回 main 有两种办法：像 [20.9](#s20-9) 节那样 return 一个结构体，或者像这里一样通过指针写进 main 的变量。两种效果一样，哪种用起来顺手就用哪种。

**易错**：

- 带回记录要写 `*t = a[i];`。写成 `t = &a[i];` 只是让函数里的指针 t 改指 a[i]，main 的 m 一点没变，和 [17.1](17-pointer-parameters.md#s17-1) 节交换指针的错误是一回事。
- 调用时漏写 &，写成 `youngest(a, 3, m);`：传的是 m 这条记录本身，不是地址，编译报错。

## <a id="s20-11"></a>20.11 结构体排序：比较成员，交换整条记录

**规则**：排序时比较的是某个成员（成绩、价格、姓名），交换的是整条记录：`t = a[i]; a[i] = a[j]; a[j] = t;`，这样每个人的各项信息始终在一起。中间变量 t 也要是同一种结构体类型。

**例题**：3 个学生按成绩从低到高冒泡排序（[13.10](13-arrays.md#s13-10) 节）。

```c
#include <stdio.h>

struct student {
    char name[20];
    int score;
};

int main(void) {
    struct student s[3] = {{"Tom", 78}, {"Amy", 98}, {"Bob", 86}}, t;
    int i, j;
    for (i = 0; i < 2; i++) {
        for (j = 0; j < 2 - i; j++) {
            if (s[j].score > s[j + 1].score) {
                t = s[j];
                s[j] = s[j + 1];
                s[j + 1] = t;
            }
        }
    }
    for (i = 0; i < 3; i++) {
        printf("%s,%d\n", s[i].name, s[i].score);
    }
    return 0;
}
```

输出三行：`Tom,78`、`Bob,86`、`Amy,98`。

按姓名排序时只换比较条件（[14.5](14-strings.md#s14-5) 节）：上面的冒泡写 `strcmp(s[j].name, s[j + 1].name) > 0`；用 [13.11](13-arrays.md#s13-11) 节的交换式排序时比较 a[i] 和 a[j]，写 `strcmp(a[i].name, a[j].name) > 0`。

**易错**：只交换成绩、不交换整条记录，比如把交换的三句写成 `t = s[j].score; s[j].score = s[j + 1].score; s[j + 1].score = t;`（t 改成 int）。成绩排好了，姓名却留在原位，本例会输出 `Tom,78`、`Amy,86`、`Bob,98`：Amy 和 Bob 的成绩对调了。

## <a id="s20-12"></a>20.12 多关键字排序：价格相同再比书名

**做法**：选择排序找“最应该排在前面”的 k 时，条件写成两层：价格更低就选它；价格相同、书名更靠前也选它。

**例题**：3 本书按价格从低到高排，价格相同按书名字典顺序。

```c
#include <stdio.h>
#include <string.h>

struct book {
    char name[52];
    float price;
};

int main(void) {
    struct book bk[3] = {{"Beta", 10.0}, {"Alpha", 10.0}, {"Cobol", 8.5}}, t;
    int n = 3, i, j, k;
    for (i = 0; i < n - 1; i++) {
        k = i;
        for (j = i + 1; j < n; j++) {
            if (bk[j].price < bk[k].price) {
                k = j;
            } else if (bk[j].price == bk[k].price &&
                       strcmp(bk[j].name, bk[k].name) < 0) {
                k = j;
            }
        }
        if (k != i) {
            t = bk[i];
            bk[i] = bk[k];
            bk[k] = t;
        }
    }
    for (i = 0; i < n; i++) {
        printf("%.1f, %s\n", bk[i].price, bk[i].name);
    }
    return 0;
}
```

输出三行：`8.5, Cobol`、`10.0, Alpha`、`10.0, Beta`。

## <a id="s20-13"></a>20.13 综合练习：成绩单

**要求**：输入 n（n ≤ 50）和 n 个学生的学号、姓名、成绩。写函数 findTop，通过指针带回成绩最高的学生（并列取先输入的），输出 `top:学号 姓名 成绩`。再按成绩从高到低（成绩相同按学号从小到大）输出全部学生，每行 `学号,姓名,成绩`。

按 [9.1](09-solving-a-problem.md#s9-1) 节的四个问题来拆：

1. 读入：用 typedef 定义学生类型，读进结构体数组（[20.8](#s20-8)、[20.2](#s20-2) 节）。
2. 重复：找最高分（[20.10](#s20-10) 节），排序（[20.12](#s20-12) 节，比较方向改成从高到低）。
3. 判断：成绩更高选它；成绩相同、学号更小也选它。
4. 输出：两种格式都按要求写。

```c
#include <stdio.h>

typedef struct {
    int id;
    char name[20];
    int score;
} STU;

void findTop(STU a[], int n, STU *t) {
    int i;
    *t = a[0];
    for (i = 1; i < n; i++) {
        if (a[i].score > t->score) {
            *t = a[i];
        }
    }
}

int main(void) {
    STU a[50], top, t;
    int n, i, j, k;
    scanf("%d", &n);
    for (i = 0; i < n; i++) {
        scanf("%d %s %d", &a[i].id, a[i].name, &a[i].score);
    }
    findTop(a, n, &top);
    printf("top:%d %s %d\n", top.id, top.name, top.score);
    for (i = 0; i < n - 1; i++) {
        k = i;
        for (j = i + 1; j < n; j++) {
            if (a[j].score > a[k].score) {
                k = j;
            } else if (a[j].score == a[k].score && a[j].id < a[k].id) {
                k = j;
            }
        }
        t = a[i];
        a[i] = a[k];
        a[k] = t;
    }
    for (i = 0; i < n; i++) {
        printf("%d,%s,%d\n", a[i].id, a[i].name, a[i].score);
    }
    return 0;
}
```

输入：

```text
4
3 li 90
1 wang 95
2 sun 90
4 zhao 60
```

输出：

```text
top:1 wang 95
1,wang,95
2,sun,90
3,li,90
4,zhao,60
```

## <a id="exercises"></a>本章练习

先自己写，写完再点开答案对照。

**练习 1**：定义 `struct point`，有 x、y 两个 double 成员。写函数 `struct point middle(struct point a, struct point b)`，返回两点连线的中点。输入 `0 0 4 7`，输出 `(2.0, 3.5)`。

<details>
<summary>参考答案</summary>

```c
#include <stdio.h>

struct point {
    double x, y;
};

struct point middle(struct point a, struct point b) {
    struct point m;
    m.x = (a.x + b.x) / 2;
    m.y = (a.y + b.y) / 2;
    return m;
}

int main(void) {
    struct point a, b, m;
    scanf("%lf %lf %lf %lf", &a.x, &a.y, &b.x, &b.y);
    m = middle(a, b);
    printf("(%.1f, %.1f)\n", m.x, m.y);
    return 0;
}
```

函数可以直接返回一个结构体，调用处整体赋值接住（[20.9](#s20-9) 节）。

</details>

**练习 2**：通讯录：输入 n（n ≤ 50）和 n 个人的姓名、电话，再输入一个姓名，输出这个人的电话；查不到就输出 Not found。例如输入下面的内容，输出 `0571`：

```text
3
Li 8801
Wang 0571
Sun 6620
Wang
```

<details>
<summary>参考答案</summary>

```c
#include <stdio.h>
#include <string.h>

struct person {
    char name[20];
    char phone[20];
};

int main(void) {
    struct person p[50];
    char key[20];
    int n, i;
    scanf("%d", &n);
    for (i = 0; i < n; i++) {
        scanf("%19s %19s", p[i].name, p[i].phone);
    }
    scanf("%19s", key);
    for (i = 0; i < n; i++) {
        if (strcmp(p[i].name, key) == 0) {
            printf("%s\n", p[i].phone);
            return 0;
        }
    }
    printf("Not found\n");
    return 0;
}
```

电话不拿来计算，前面还可能有 0，所以用字符串存。姓名用 strcmp 比较，不能用 ==（[14.5](14-strings.md#s14-5) 节）。找到就输出并 `return 0;`，循环走完还没结束，说明查不到（[10.8](10-more-loops.md#s10-8) 节）。

</details>

**练习 3**：积分榜：输入球队数 n（n ≤ 20）和每支球队的队名、胜场数、平场数。胜一场得 3 分，平一场得 1 分。按积分从高到低输出队名和积分，积分相同按队名的字典顺序。例如输入：

```text
3
Lions 5 2
Tigers 5 3
Bears 6 0
```

输出：

```text
Bears 18
Tigers 18
Lions 17
```

<details>
<summary>参考答案</summary>

```c
#include <stdio.h>
#include <string.h>

struct team {
    char name[20];
    int score;
};

int main(void) {
    struct team t[20], temp;
    int n, i, j, k, win, draw;
    scanf("%d", &n);
    for (i = 0; i < n; i++) {
        scanf("%19s %d %d", t[i].name, &win, &draw);
        t[i].score = win * 3 + draw;
    }
    for (i = 0; i < n - 1; i++) {
        k = i;
        for (j = i + 1; j < n; j++) {
            if (t[j].score > t[k].score) {
                k = j;
            } else if (t[j].score == t[k].score && strcmp(t[j].name, t[k].name) < 0) {
                k = j;
            }
        }
        temp = t[i];
        t[i] = t[k];
        t[k] = temp;
    }
    for (i = 0; i < n; i++) {
        printf("%s %d\n", t[i].name, t[i].score);
    }
    return 0;
}
```

胜场和平场算完积分就不再需要，不用存进结构体。选谁排在前面分两种情况：积分更高的；积分相同时，队名更靠前的（[20.12](#s20-12) 节）。交换的是整条记录（[20.11](#s20-11) 节）。

</details>

---

[← 第 19 章 sizeof 与二维数组的指针](19-sizeof-and-2d-pointers.md) ｜ [目录](README.md) ｜ [附录 A 速查表 →](appendix-cheatsheet.md)
