<a href="#p1"><img src="../assets/cover-python.png" align="right" width="26%" alt="Python 基础速查手册的封面"></a>

# Python 基础速查手册

一份可以从头读、也可以随手查的 Python 基础语法手册。适合学过一遍、想理清重点的人，也适合写代码时忘了写法来查。看不懂报错，查[附录 C](#pc)；学完想检验一下，做[附录 D](#pd) 的 12 道题。

每个知识点按同一个顺序写：**是什么 → 写法 → 常见用法 → 易错 → 什么时候用**。代码注释里的结果都实际运行过。

**怎么运行这些代码**：到 [python.org](https://www.python.org/) 下载安装 Python 3，打开自带的 IDLE，新建文件，粘贴代码，保存成 `.py` 结尾，按 F5 运行。习惯命令行的，写 `python 文件名.py`（macOS、Linux 上写 `python3`）。

**离线看或打印**：下载 [PDF 版](../pdf/python-handbook.pdf)。

**想边看边运行**：用[网站版](https://3xiaoshayu.github.io/c-python-tutorial/python/)，每段代码都能直接运行，也能改了再运行。

<br clear="right">

<p>
<a href="#p2"><picture>
<source media="(prefers-color-scheme: dark)" srcset="../assets/python/top-dark.svg">
<img src="../assets/python/top.svg" width="100%" alt="红笔批改：Python 里 &quot;3&quot; + &quot;4&quot; 得 34，带引号的是文字，只会拼起来；先用 int 转成整数再加，才得 7。见第 2 节">
</picture></a>
</p>

## 目录

<table>
<tr><th width="300">基础</th><th width="300">流程控制、数据和函数</th><th width="300">工具和附录</th></tr>
<tr valign="top">
<td><a href="#p1">1 输出 print()</a><br><a href="#p2">2 输入 input()</a><br><a href="#p3">3 变量与赋值</a><br><a href="#p4">4 数据类型与转换</a><br><a href="#p5">5 运算符</a><br><a href="#p6">6 字符串</a><br><a href="#p7">7 f-string 格式化</a></td>
<td><a href="#p8">8 条件判断 if / elif / else</a><br><a href="#p9">9 for 循环和 range</a><br><a href="#p10">10 while 循环</a><br><a href="#p11">11 嵌套循环</a><br><a href="#p12">12 列表 list</a><br><a href="#p13">13 元组 tuple</a><br><a href="#p14">14 三种序列对比：列表、元组、字符串</a><br><a href="#p15">15 字典 dict</a><br><a href="#p16">16 函数</a><br><a href="#p17">17 返回多个值</a></td>
<td><a href="#p18">18 random 模块</a><br><a href="#p19">19 math 模块</a><br><a href="#p20">20 累加、累乘、计数</a><br><a href="#p21">21 min / max、break、for-else</a><br><a href="#pa">附录 A 常用写法汇总</a><br><a href="#pb">附录 B 输出格式检查</a><br><a href="#pc">附录 C 报错对照表</a><br><a href="#pd">附录 D 自测 12 题</a><br><a href="#pe">附录 E 学习顺序建议</a></td>
</tr>
</table>

## <a id="p1"></a>1 输出 print()

**是什么**：把内容显示到屏幕。

**写法**：

```python
name = "小明"
age = 18
print("你好")                  # 你好
print(name, age)               # 小明 18，多个值之间默认隔一个空格
print(2026, 12, 25, sep="-")   # 2026-12-25，sep 指定分隔符
print("加载中", end="")        # 加载中，end="" 表示末尾不换行
print("……完成")              # ……完成，接在上一句后面
```

**常见用法**：

- 直接输出一句话，或者输出拼好的 f-string（[第 7 节](#p7)）。
- 几个值之间要用固定的符号隔开，用 `sep`：`print("a", "b", "c", sep=" | ")` 输出 `a | b | c`。
- 每行输出一个值，连续写几个 `print` 就行，它会自动换行。

**易错**：

- `sep` 只出现在值与值之间，开头和结尾不会加：`print("a", "b", sep="|")` 输出 `a|b`。
- 用逗号隔开多个值时，中间会自动补一个空格。不想要空格，就用 f-string 拼成一个字符串，或者写 `sep=""`。

**什么时候用**：任何要把结果显示出来的地方。

## <a id="p2"></a>2 输入 input()

**是什么**：从键盘读一行，得到的永远是字符串。

**写法**：

```python
s = input()                        # 读一行文字
name = input("你的名字：")         # 先显示提示语，再读
n = int(input())                   # 读一个整数
x = float(input())                 # 读一个小数
a, b = input().split()             # 一行读两个，用空格隔开，得到两个字符串
c, d = map(int, input().split())   # 一行读两个整数
```

最后一句里，`split()` 先把一行拆开，`map(int, …)` 再把拆出来的每一个都转成整数。

**常见用法**：

- 名字、编号、一段文字，直接 `input()`，本来就要字符串。
- 价格、身高、温度这类可能带小数的，用 `float(input())`。
- 个数、年龄这类整数，用 `int(input())`。
- 输入分成几行，就写几个 `input()`，顺序和输入一致。

**易错**：

- ⚠️ 得到的是字符串。做数学运算前要先转成 `int` 或 `float`，否则会报错，或者变成拼接：`"3" + "4"` 是 `"34"`。
- 编号前面带 0 时不要转成整数：`int("007")` 是 `7`，前面的 0 就没了。
- 几个输入的顺序写反了，程序不会报错，但结果全错。

**什么时候用**：需要用户提供数据时。后面要计算，就套上 `int()` 或 `float()`。

## <a id="p3"></a>3 变量与赋值

**是什么**：给一个值起名字，后面用名字来取它。

**写法**：

```python
name = "小明"
age = 18
a, b = 1, 2       # 同时给几个变量赋值
a, b = b, a       # 交换两个变量，现在 a 是 2，b 是 1
a, b = b, a + b   # 右边先全部算完，再一起赋给左边
print(a, b)       # 1 3
```

**易错**：

- 变量名区分大小写，`Age` 和 `age` 是两个变量。
- `a, b = b, a + b` 不等于先写 `a = b` 再写 `b = a + b`。分两句写，第二句用到的 a 已经变了。
- 变量要先赋值再使用，否则报 `NameError`。

**什么时候用**：计算之前，先把已知的量都存成变量，式子更清楚，也不容易写错。

## <a id="p4"></a>4 数据类型与转换

**是什么**：最常用的三种是 `int`（整数）、`float`（小数）、`str`（字符串）。判断的结果是第四种 `bool`，只有 `True` 和 `False` 两个值。

**写法**：

```python
int("123")          # 123，字符串转整数
int(3.9)            # 3，直接去掉小数部分，不四舍五入
float("3.5")        # 3.5，字符串转小数
str(123)            # '123'，转成字符串
type("abc")         # <class 'str'>，查看类型
len("36.5℃")       # 5，字符个数
round(3.14159, 2)   # 3.14，保留 2 位小数，得到的还是数字
```

**易错**：

- `type()` 打印出来是 `<class 'str'>` 这样完整的一串。
- 汉字、`℃`、`°` 在 `len()` 里都算 1 个字符。
- `int("3.5")` 会报错。字符串里是小数时，先转 `float`，再转 `int`：`int(float("3.5"))`。
- `round()` 得到的是数字，末尾的 0 会省掉：`round(2.50, 2)` 显示 `2.5`。要固定显示几位小数，用 f-string 的 `:.2f`（[第 7 节](#p7)）。
- 恰好在正中间时，`round()` 取偶数的一边：`round(2.5)` 是 `2`，`round(3.5)` 是 `4`。

**什么时候用**：`input()` 之后要计算，或者想知道一个值是什么类型、有多长。

## <a id="p5"></a>5 运算符

**是什么**：加减乘除、取余和乘方。

**写法**：

| 写法 | 含义 | 例子 | 结果 |
| --- | --- | --- | --- |
| `+` `-` `*` | 加、减、乘 | `3 + 4 * 2` | `11` |
| `/` | 除，结果一定是小数 | `48 / 2` | `24.0` |
| `//` | 整除，只要整数部分 | `17 // 5` | `3` |
| `%` | 取余数 | `17 % 5` | `2` |
| `**` | 乘方 | `1.5 ** 2` | `2.25` |

**常见用法**：

- 判断奇偶：`n % 2 == 0` 成立就是偶数。判断能不能被 5 整除：`n % 5 == 0`。
- 取个位：`n % 10`。去掉个位：`n // 10`。
- 在原来的值上改：`total += x` 等于 `total = total + x`，`-=`、`*=`、`/=` 同理。

**易错**：

- ⚠️ `/` 的结果一定是小数，能除尽也一样：`48 / 2` 是 `24.0`，不是 `24`。想要整数就用 `//`。
- 乘方是 `**`，不是 `^`。`3 ^ 2` 不报错，但结果是 `1`，因为 `^` 是另一种运算。
- 负数整除往小的方向取：`-7 // 2` 是 `-4`。

**什么时候用**：所有计算。看到“平均分成几份”用 `/`，“每几个一组、分成几组、剩几个”用 `//` 和 `%`。

## <a id="p6"></a>6 字符串

**是什么**：一串字符。可以按编号取，可以切一段，可以查找、拆分。

**写法**：

```python
s = "hello, python"
s[0]                 # 'h'，第 1 个字符，编号从 0 开始
s[-1]                # 'n'，最后一个字符
s[0:5]               # 'hello'，编号 0 到 4，不含 5
s[7:]                # 'python'，从编号 7 到末尾
len(s)               # 13，字符个数
s + "!"              # 'hello, python!'，拼接
"py" in s            # True，是否包含
"42".zfill(5)        # '00042'，左边补 0，补到 5 位
"a b c".split()      # ['a', 'b', 'c']，按空白拆开
"1,2,3".split(",")   # ['1', '2', '3']，按逗号拆开
"A".isalpha()        # True，是不是字母
"7".isdigit()        # True，是不是数字
```

**常见用法**：

- 取出一段：`"20261225"[0:4]` 是年份 `'2026'`，`"20261225"[4:6]` 是月份 `'12'`。
- 编号补零：`"NO-" + "42".zfill(6)` 是 `'NO-000042'`。
- 拆开一行输入：`a, b = input().split()`。
- 数一段文字里有几个字母、几个数字：`for ch in s` 配合 `isalpha()`、`isdigit()`，[第 20 节](#p20)有完整例子。

**易错**：

- ⚠️ 切片包含开头、不包含结尾：`s[1:5]` 是编号 1、2、3、4，一共 4 个字符。
- ⚠️ 编号从 0 开始，第 1 个字符是 `s[0]`。
- 字符串不能就地修改，`s[0] = "H"` 会报错。要改就拼一个新的：`"H" + s[1:]`。
- `split()` 得到的是列表，里面每一项还是字符串，要计算得再转一次。
- `isalpha()` 对汉字也返回 `True`。文字里有汉字、又只想数英文字母时，写 `ch.isascii() and ch.isalpha()`。

**什么时候用**：提取某几位、补零、拆分、查是否包含、逐个字符统计。

## <a id="p7"></a>7 f-string 格式化

**是什么**：在字符串前面加 `f`，用 `{}` 把变量放进去，还能控制小数位数。

**写法**：

```python
name = "小明"
x = 3.14159
f"姓名：{name}"   # '姓名：小明'
f"{x:.2f}"        # '3.14'，保留 2 位小数
f"{x:.1f}"        # '3.1'，保留 1 位小数
f"{50:.2f}"       # '50.00'，位数不够会补 0
f"{3 + 4}"        # '7'，大括号里可以直接写算式
```

一次输出好几行，用三个引号：

```python
item = "苹果"
price = 4.5
count = 3
text = f"""商品：{item}
单价：{price:.2f} 元
合计：{price * count:.2f} 元"""
print(text)
```

输出：

```text
商品：苹果
单价：4.50 元
合计：13.50 元
```

**易错**：

- 位数不够时会补零：用 `:.2f`，`227.5` 显示 `227.50`，`50.0` 显示 `50.00`；用 `:.1f`，`50.0` 才显示 `50.0`。
- 大括号里直接写变量名，不加引号。
- 忘了写前面的 `f`，大括号会原样打印出来。
- 三引号里的缩进会原样输出，所以里面各行要顶格写，不能跟着代码缩进。

看别人的代码时还会遇到旧写法 `"{0:.2f}".format(x)`，效果和 `f"{x:.2f}"` 相同。

**什么时候用**：要按固定格式输出，或者要固定显示几位小数。

## <a id="p8"></a>8 条件判断 if / elif / else

**是什么**：条件成立才执行某段代码。

**写法**：

```python
score = 85
if score >= 90:
    print("优秀")
elif score >= 60:
    print("及格")
else:
    print("不及格")
```

输出 `及格`。从上往下依次判断，只执行第一个成立的分支。

| 写法 | 含义 |
| --- | --- |
| `>` `<` `>=` `<=` | 大于、小于、大于等于、小于等于 |
| `==` `!=` | 等于、不等于 |
| `and` `or` `not` | 并且、或者、不 |
| `60 <= score <= 100` | 在区间里，等于 `score >= 60 and score <= 100` |

**常见用法**：

- 只在成立时做一件事，单独写 `if`，不用写 `else`。
- 二选一，用 `if … else`；分成好几档，中间加 `elif`。
- 两个条件满足一个就行：`if day == "周六" or day == "周日":`。

**易错**：

- ⚠️ 行尾的冒号不能漏。
- ⚠️ 同一层的代码缩进要对齐，统一用 4 个空格。
- ⚠️ 分支按从大到小（或从小到大）的顺序写。先判断 `score >= 60`，95 分就会停在“及格”，走不到“优秀”。
- 判断相等用 `==`。一个 `=` 是赋值，写在 `if` 里会报语法错误。
- 和文字比较要加引号：`== "是"`。
- `if day == "周六" or "周日":` 是错的，这样写永远成立。`or` 两边都要写成完整的条件。

**什么时候用**：是或否、分档、落在哪个区间。

## <a id="p9"></a>9 for 循环和 range

**是什么**：把一段代码重复执行，每次换一个值。

**写法**：

```python
for i in range(1, 6):            # i 依次是 1、2、3、4、5
    print(i, end=" ")
print()
for i in range(5, 0, -1):        # 倒着数：5、4、3、2、1
    print(i, end=" ")
print()
for fruit in ["苹果", "香蕉"]:   # 逐个取出列表里的元素
    print(fruit)
for ch in "abc":                 # 逐个取出字符串里的字符
    print(ch)
```

**常见用法**：求 1～10 中所有偶数的和。

```python
n = 10
total = 0
for i in range(1, n + 1):
    if i % 2 == 0:
        total += i
print(total)   # 30
```

**易错**：

- ⚠️ `range` 取不到右端：`range(1, 11)` 是 1～10。要包含 n，就写 `range(1, n + 1)`。
- 倒着数时第三个参数写 `-1`，终点要比最后一个数再小 1：数到 1，写 `range(10, 0, -1)`。
- 遍历列表和字符串，拿到的是元素本身，不是编号。

**什么时候用**：知道要重复几次，或者要对一组数据逐个处理。

## <a id="p10"></a>10 while 循环

**是什么**：只要条件成立就一直重复。

**写法**：1000 元每年涨 10%，几年后能翻倍？

```python
money = 1000
year = 0
while money < 2000:           # 还没翻倍就继续
    money *= 1.1
    year += 1
print(year, f"{money:.2f}")   # 8 2143.59
```

**易错**：

- ⚠️ 循环体里必须改变条件用到的变量，否则永远停不下来，叫死循环。真遇到了，按 Ctrl+C 强行停止。
- 条件写的是“继续”的条件。要“涨到 2000 就停”，写的是 `while money < 2000`。
- 累加和计数要写在循环体里，注意缩进。

**什么时候用**：不知道要重复几次，只知道什么时候停。知道次数就用 `for`。

## <a id="p11"></a>11 嵌套循环

**是什么**：循环里面再套循环。外层走一步，内层从头走完一圈。

**写法**：九九乘法表。

```python
for i in range(1, 10):          # 外层：第几行
    line = []
    for j in range(1, i + 1):   # 内层：第 i 行有 i 个算式
        line.append(f"{j}×{i}={j * i}")
    print("\t".join(line))      # 用制表符连成一行，再输出
```

输出的前三行：

```text
1×1=1
1×2=2	2×2=4
1×3=3	2×3=6	3×3=9
```

**易错**：

- 内层的范围是 `range(1, i + 1)`，第 i 行只有 i 个算式，不是固定 9 个。
- 输出整行的 `print` 要和内层的 `for` 对齐。缩进多了，每算一个就会输出一次。
- `"\t".join(列表)` 只能连接字符串。列表里是数字时，要先转成字符串再放进去。

**什么时候用**：按行按列输出，或者要把两组数据两两搭配。

## <a id="p12"></a>12 列表 list

**是什么**：按顺序存放一组数据，可以随时添加和修改。

**写法**：

```python
lst = [3, 8, 5]       # 创建
lst.append(10)        # 末尾添加，变成 [3, 8, 5, 10]
lst[1] = 7            # 改第 2 个，变成 [3, 7, 5, 10]
len(lst)              # 4，元素个数
sum(lst)              # 25，求和
sum(lst) / len(lst)   # 6.25，平均值
lst[1:]               # [7, 5, 10]，切片
5 in lst              # True，是否包含
for x in lst:         # 逐个取出
    print(x)
```

**常见用法**：一行输入一组数，个数不定，一次全读进列表。

```python
nums = list(map(int, input().split()))
print(len(nums), sum(nums))
```

输入 `3 8 5`，输出 `3 16`。

**易错**：

- ⚠️ 编号从 0 开始，第 2 个是 `lst[1]`。编号超出范围会报 `IndexError`。
- `append` 直接改原来的列表。写成 `lst = lst.append(10)`，`lst` 会变成 `None`。
- 列表是空的时候 `len(lst)` 是 0，不能拿来求平均。
- 列表的 `in` 要求有一个元素和它完全相等：`"苹" in ["苹果"]` 是 `False`。

**什么时候用**：一组同类的数据，要保存、修改、求和、求平均。

## <a id="p13"></a>13 元组 tuple

**是什么**：和列表很像，但创建之后不能改。

**写法**：

```python
p = ("小明", 18, "北京")
p[0]                  # '小明'
p[1:]                 # (18, '北京')
18 in p               # True
name, age, city = p   # 一次拆给三个变量
print(city)           # 北京
```

**易错**：

- 元组不能修改，`p[1] = 19` 会报 `TypeError`。
- 只有一个元素时要多写一个逗号：`(5,)` 是元组，`(5)` 只是数字 5。

**什么时候用**：一组不会变的信息。函数一次返回多个值时，得到的也是元组（[第 17 节](#p17)）。

## <a id="p14"></a>14 三种序列对比：列表、元组、字符串

| 操作 | 列表 | 元组 | 字符串 |
| --- | --- | --- | --- |
| `s[i]` | 取元素 | 取元素 | 取字符 |
| `s[a:b]` | 得到列表 | 得到元组 | 得到字符串 |
| `len(s)` | 元素个数 | 元素个数 | 字符个数 |
| `x in s` | 有没有完全相等的元素 | 有没有完全相等的元素 | 是不是其中的一段 |
| 能不能改 | 能 | 不能 | 不能 |

记住一句话：字符串按**字符**算，列表和元组按**元素**算。所以：

```python
len("小明,18,北京")            # 8，每个字符都算，逗号也算
len(["小明", 18, "北京"])      # 3，三个元素
"明" in "小明,18,北京"         # True，是其中的一段
"明" in ["小明", 18, "北京"]   # False，没有哪个元素正好是"明"
```

## <a id="p15"></a>15 字典 dict

**是什么**：按名字存取数据。每一项是一对“键: 值”，拿着键就能查到值，好比拿着姓名查电话。

**写法**：

```python
phone = {"小明": "8801", "小红": "0571"}   # 创建，键和值之间用冒号
phone["小明"]                              # '8801'，用键取值
phone["小刚"] = "6620"                     # 键不存在，就新增一对
phone["小明"] = "9902"                     # 键已经存在，就修改它的值
len(phone)                                 # 3，有几对
"小红" in phone                            # True，查的是键，不是值
phone.get("小李", "没有")                  # '没有'，键不存在时用后面的默认值，不报错
del phone["小红"]                          # 删掉一对
for name in phone:                         # 逐个取出键
    print(name, phone[name])
```

**常见用法**：统计每样东西出现了几次。

```python
count = {}
for fruit in ["苹果", "香蕉", "苹果", "梨", "苹果"]:
    count[fruit] = count.get(fruit, 0) + 1
print(count)                    # {'苹果': 3, '香蕉': 1, '梨': 1}
for name, n in count.items():   # 键和值一起取出来
    print(name, n)
```

`count.get(fruit, 0)` 的意思是：以前数过，就取出原来的次数；没数过，就当作 0。

**易错**：

- ⚠️ 用不存在的键取值会报 `KeyError`。不确定有没有，就先用 `in` 判断，或者用 `get`。
- 键不能重复。给同一个键再赋一次值，原来的值就被覆盖了。
- 字典没有“第几个”的说法，`phone[0]` 是在找名字为 `0` 的键。
- 列表不能当键，会报 `TypeError`。字符串、数字、元组都可以。

**什么时候用**：要按名字、编号查数据，或者要统计每样东西出现了几次。

## <a id="p16"></a>16 函数

**是什么**：把一段功能起个名字，需要时直接调用。

### 定义和调用

```python
def area(width, height):   # width、height 叫形参，只是占位
    return width * height

s = area(3, 4)             # 3、4 叫实参，是真正传进去的值
print(s)                   # 12
```

### return 和 print 的区别

`print` 只是把内容显示到屏幕，函数外面拿不到这个值；`return` 把结果交回给调用的地方，可以存起来、接着算。

```python
def add1(a, b):
    print(a + b)

def add2(a, b):
    return a + b

x = add1(1, 2)   # 3，这是 add1 自己打印的
print(x)         # None，add1 没有交回结果
y = add2(1, 2)
print(y * 10)    # 30，拿到结果还能接着算
```

### 传参数的几种方式

```python
def introduce(name, age=18, city="北京"):     # age、city 有默认值
    print(name, age, city)

introduce("小明")                             # 小明 18 北京，不传就用默认值
introduce("小明", 20)                         # 小明 20 北京，按位置传
introduce("小明", city="上海")                # 小明 18 上海，按名字传
introduce(age=20, name="小明", city="上海")   # 小明 20 上海，全按名字传，顺序随意
```

### 返回 True 或 False，直接放进 if

```python
import math

def is_prime(n):
    if n < 2:
        return False
    for i in range(2, int(math.sqrt(n)) + 1):
        if n % i == 0:
            return False
    return True

num = 17
if is_prime(num):
    print(num, "是素数")   # 17 是素数
else:
    print(num, "不是素数")
```

素数只能被 1 和它自己整除。因子总是成对出现，较小的那个不会超过平方根，所以只需要试到平方根。

### 把计算都放进函数

```python
def calc(a, op, b):
    if op == "+":
        return a + b
    elif op == "-":
        return a - b
    elif op == "*":
        return a * b
    elif op == "/":
        if b == 0:       # 除之前先检查，除以 0 会报错
            return "除数不能是 0"
        return a / b
    return "不认识的运算符"

print(calc(6, "/", 4))   # 1.5
print(calc(6, "/", 0))   # 除数不能是 0
```

**易错**：

- ⚠️ 定义了不调用，函数里的代码不会执行。
- ⚠️ 一执行到 `return`，函数立即结束，后面的代码不再运行。
- 光调用、不接住返回值，结果就丢了。要用变量接住，或者直接 `print` 出来。
- 按位置传的参数要写在按名字传的前面：`introduce(name="小明", 20)` 会报错。
- 有默认值的形参要放在后面：`def f(age=18, name):` 会报错。

**什么时候用**：同一段功能要用好几次，或者想把一段计算和其余的代码分开。

## <a id="p17"></a>17 返回多个值

**写法**：

```python
def min_and_max(nums):
    return min(nums), max(nums)      # 用逗号隔开，实际交回的是一个元组

low, high = min_and_max([3, 9, 5])   # 用几个变量按顺序接住
print(low, high)                     # 3 9
```

**易错**：接收的变量个数要和返回的个数一样多，顺序一一对应。个数不对会报 `ValueError`。

**什么时候用**：一个函数要同时给出两三个结果。

## <a id="p18"></a>18 random 模块

**写法**：

```python
import random

random.seed(1)                # 固定种子，每次运行得到的数都一样；不写这句，每次都不同
print(random.random())        # 0 到 1 之间的随机小数，可能是 0，不会是 1
print(random.randint(1, 6))   # 1 到 6 的随机整数，两头都能取到
if random.random() < 0.3:     # 大约有 30% 的可能成立
    print("中奖了")
```

**易错**：

- `seed` 在程序开头写一次就够。放进循环里，每一轮得到的数都一样。
- 别忘了 `import random`。
- 自己的文件不要取名 `random.py`，否则 `import random` 导入的是你自己的文件。`math.py` 同理。

**什么时候用**：模拟、抽签、掷骰子。想让别人能重现你的结果，就固定种子。

## <a id="p19"></a>19 math 模块

**写法**：

```python
import math

math.sqrt(16)   # 4.0，平方根，结果是小数
math.pi         # 3.141592653589793，圆周率
```

**易错**：

- `math.sqrt()` 的结果是小数，放进 `range()` 之前要先用 `int()` 转成整数。要包含平方根本身，还得加 1：`range(2, int(math.sqrt(n)) + 1)`。
- 负数不能开平方，`math.sqrt(-1)` 会报错。

**什么时候用**：开平方，或者要用圆周率。

## <a id="p20"></a>20 累加、累乘、计数

循环里最常用的三种写法，区别在初值和每次做什么。

```python
# 累加：初值是 0
total = 0
for i in range(1, 101):
    total += i
print(total)             # 5050

# 累乘：初值是 1
result = 1
for i in range(1, 6):
    result *= i
print(result)            # 120，也就是 5 的阶乘

# 计数：初值是 0，满足条件才加 1
letters = 0
digits = 0
for ch in "abc123!":
    if ch.isalpha():
        letters += 1
    elif ch.isdigit():
        digits += 1
print(letters, digits)   # 3 3
```

每一项由前两项算出来，也是同样的思路，比如斐波那契数列：

```python
a, b = 1, 1
fib = []
for i in range(10):
    fib.append(a)
    a, b = b, a + b
print(fib)   # [1, 1, 2, 3, 5, 8, 13, 21, 34, 55]
```

**易错**：

- ⚠️ 累加的初值是 0，累乘的初值是 1。累乘从 0 开始，结果永远是 0。
- 初值写在循环外面，加 1 写在循环里面。初值写进循环，每一轮都会清零。

只是求一串连续整数的和，写 `sum(range(1, n + 1))` 就够了。

**什么时候用**：求和、求积、阶乘、数出现了几次。

## <a id="p21"></a>21 min / max、break、for-else

**写法**：

```python
print(min(3, 9, 5), max(3, 9, 5))   # 3 9
score = 105
print(min(100, score))              # 100，超过 100 就按 100 算
```

`break` 提前结束循环；`for` 后面的 `else`，只有循环正常走完、没被 `break` 打断时才执行：

```python
nums = [4, 8, 9, 6]
for x in nums:
    if x % 2 == 1:
        print("找到奇数", x)   # 找到奇数 9
        break                  # 找到了，后面的不用再看
else:
    print("没有奇数")
```

**易错**：

- 这里的 `else` 要和 `for` 对齐，不是和 `if` 对齐。
- `break` 只跳出它所在的那一层循环。

**什么时候用**：找最大最小、给结果设上限或下限、找到就停、判断“一个都没有”。

## <a id="pa"></a>附录 A 常用写法汇总

写代码时忘了格式，直接到这里抄。

```python
# 输入
n = int(input())                      # 一个整数
x = float(input())                    # 一个小数
s = input()                           # 一行文字
a, b = map(float, input().split())    # 一行两个小数，空格隔开
c, d = map(int, input().split(","))   # 一行两个整数，逗号隔开
```

```python
# 输出
x, name = 3.14159, "小明"
print(f"{x:.2f}")           # 3.14
print(f"{name}：{x:.1f}")   # 小明：3.1
print(1, 2, 3, sep=" | ")   # 1 | 2 | 3
```

```python
# 判断和循环
x, n = 75, 5
if 60 <= x <= 100:
    print("在区间里")       # 在区间里
for i in range(1, n + 1):   # 1 到 n
    print(i, end=" ")
for i in range(n, 0, -1):   # n 到 1
    print(i, end=" ")
while n > 0:                # 循环里要改变 n
    n -= 1
```

```python
# 列表和字符串
lst = [1, 2, 3]
lst.append(4)
lst[1] = 99
print(sum(lst) / len(lst))      # 26.75
s = "20261225"
print(s[0:4], s[4:6], s[6:])    # 2026 12 25
print("7".zfill(3), "2" in s)   # 007 True
```

```python
# 字典
count = {}
for ch in "banana":
    count[ch] = count.get(ch, 0) + 1
print(count)   # {'b': 1, 'a': 3, 'n': 2}
```

```python
# 函数
def func(a, b=1):
    return a + b

print(func(2), func(2, 5))   # 3 7
```

## <a id="pb"></a>附录 B 输出格式检查

要按固定格式输出时（比如交给在线判题系统，或者让别的程序读取），差一个符号就对不上。逐条检查：

1. **冒号和括号**：中文的 `：`、`（）` 和英文的 `:`、`()` 是不同的字符，要照着要求的格式写。
2. **空格**：`print` 里用逗号隔开的值，中间会多一个空格。不要空格就用 f-string。
3. **小数位数**：`:.1f`、`:.2f` 别用混，位数不够会自动补零。
4. **单位**：数字和单位要连在一起，写成 `f"{x:.1f}kg"`。
5. **换行**：每个 `print` 末尾自动换行；一个字符串里要换行，用 `\n` 或三引号。
6. **除法的结果**：`/` 算出来是小数，`48 / 2` 会显示 `24.0`。
7. **提示语**：`input("请输入：")` 里的提示语也会显示出来，不需要时就写 `input()`。

## <a id="pc"></a>附录 C 报错对照表

先看报错的**最后一行**，它写着错误的名字和原因；再看上面的 `line 几`，那是出错的行号。那一行看不出问题，就看它的上一行。

| 看到的报错 | 多半是什么问题 | 看哪里 |
| --- | --- | --- |
| `SyntaxError: expected ':'` | if、elif、else、for、while、def 那一行的末尾漏了冒号 | [8 节](#p8) |
| `SyntaxError: '(' was never closed` | 括号没有成对 | [1 节](#p1) |
| `SyntaxError: unterminated string literal` | 引号没有成对，或者字符串里面又用了同一种引号 | [1 节](#p1) |
| `SyntaxError: invalid character '，'` | 代码里混进了中文标点 | [附录 B](#pb) |
| `SyntaxError: … Maybe you meant '==' …` | if 里把 `==` 写成了 `=` | [8 节](#p8) |
| `IndentationError: expected an indented block` | 冒号下面的代码没有缩进 | [8 节](#p8) |
| `IndentationError: unexpected indent`、`unindent does not match…` | 多缩进了，或者同一层的代码没有对齐 | [8 节](#p8) |
| `NameError: name 'x' is not defined` | 变量还没赋值；名字拼错；或者文字忘了加引号 | [3 节](#p3) |
| `TypeError: can only concatenate str (not "int") to str` | 字符串和数字直接相加。`input()` 得到的是字符串，要先转换 | [2 节](#p2)、[4 节](#p4) |
| `TypeError: '>' not supported between instances of 'str' and 'int'` | 拿字符串和数字比大小，同样要先转换 | [2 节](#p2) |
| `TypeError: 'str' object does not support item assignment` | 想就地修改字符串。换成 `tuple` 就是想修改元组 | [6 节](#p6)、[13 节](#p13) |
| `TypeError: f() missing 1 required positional argument` | 调用函数时少给了一个值 | [16 节](#p16) |
| `ValueError: invalid literal for int()` | 要转成整数的内容不是整数，比如 `"3.5"`、空字符串、文字 | [4 节](#p4) |
| `ValueError: not enough values to unpack`、`too many values to unpack` | 等号左边的变量个数，和右边的值的个数不一样 | [2 节](#p2)、[17 节](#p17) |
| `IndexError: list index out of range` | 编号超出了列表的范围 | [12 节](#p12) |
| `KeyError: 'x'` | 字典里没有这个键 | [15 节](#p15) |
| `ZeroDivisionError` | 除以 0，或者对 0 取余。先判断除数 | [16 节](#p16) |
| `AttributeError: 'NoneType' object has no attribute 'append'` | 写了 `lst = lst.append(…)`，lst 变成了 None | [12 节](#p12) |
| `ModuleNotFoundError: No module named 'x'` | 模块名拼错了，或者这个模块要另外安装 | [18 节](#p18) |
| `EOFError: EOF when reading a line` | `input()` 写的次数，比实际输入的行数多 | [2 节](#p2) |

没有报错、但结果不对，就在中间加几句 `print`，把变量的值打印出来，看从哪一步开始和自己算的不一样。

## <a id="pd"></a>附录 D 自测 12 题

先自己写，再点开答案。答案不止一种，结果对就行。

**1.** 一行输入两个整数，用一条 `print` 输出它们的和、差、积，中间用 ` | ` 隔开。输入 `3 5`，输出 `8 | -2 | 15`。

<details>
<summary>参考答案</summary>

```python
a, b = map(int, input().split())
print(a + b, a - b, a * b, sep=" | ")
```

`print` 里可以直接写算式，`sep` 指定隔开它们的符号（[1](#p1)、[2](#p2) 节）。

</details>

**2.** 输入总分钟数，换算成几小时几分钟。输入 `135`，输出 `2 小时 15 分钟`。

<details>
<summary>参考答案</summary>

```python
m = int(input())
print(f"{m // 60} 小时 {m % 60} 分钟")
```

`//` 得到整小时，`%` 得到剩下的分钟（[5](#p5)、[7](#p7) 节）。

</details>

**3.** 门票每张 40 元：6 岁以下免费，60 岁及以上半价。输入年龄，输出票价（整数）。输入 `5`、`30`、`65`，分别输出 `0`、`40`、`20`。

<details>
<summary>参考答案</summary>

```python
age = int(input())
if age < 6:
    price = 0
elif age >= 60:
    price = 40 // 2
else:
    price = 40
print(price)
```

半价写成 `40 / 2` 会输出 `20.0`，因为 `/` 的结果一定是小数（[5](#p5)、[8](#p8) 节）。

</details>

**4.** 下面的代码有三处错误，找出来并改对：

```python
age = input("年龄：")
if age >= 18
    print("成年")
else:
print("未成年")
```

<details>
<summary>参考答案</summary>

```python
age = int(input("年龄："))
if age >= 18:
    print("成年")
else:
    print("未成年")
```

① `input()` 得到字符串，要先转成整数才能和 18 比大小；② `if` 那一行末尾漏了冒号；③ `else` 下面的 `print` 没有缩进（[2](#p2)、[8](#p8) 节）。Python 一次只报一处错，改好一处再运行，才会看到下一处。

</details>

**5.** 1～100 里，能被 3 整除、但不能被 5 整除的数有多少个？

<details>
<summary>参考答案</summary>

```python
count = 0
for i in range(1, 101):
    if i % 3 == 0 and i % 5 != 0:
        count += 1
print(count)
```

输出 `27`。要包含 100，`range` 的终点就得写 101（[9](#p9)、[20](#p20) 节）。

</details>

**6.** 第 1 天存 1 元，以后每天都比前一天多存 1 元。第几天的时候，总数会超过 1000 元？

<details>
<summary>参考答案</summary>

```python
day = 0
total = 0
while total <= 1000:
    day += 1
    total += day
print(day)
```

输出 `45`。不知道要循环几次，只知道什么时候停，用 `while`。条件写的是“继续存”的条件（[10](#p10) 节）。

</details>

**7.** 输入一个单词，把它倒过来输出。输入 `hello`，输出 `olleh`。

<details>
<summary>参考答案</summary>

```python
s = input()
result = ""
for ch in s:
    result = ch + result
print(result)
```

每次把新取到的字符放到最前面，取完就倒过来了（[6](#p6)、[9](#p9) 节）。切片还可以写第三个数，表示步长，`s[::-1]` 一句就能倒过来。

</details>

**8.** 把列表 `[3, -1, 4, -5]` 里的负数都改成 0，输出 `[3, 0, 4, 0]`。

<details>
<summary>参考答案</summary>

```python
lst = [3, -1, 4, -5]
for i in range(len(lst)):
    if lst[i] < 0:
        lst[i] = 0
print(lst)
```

要修改列表，得用编号 `lst[i]`。写成 `for x in lst` 再给 x 赋值，改的只是取出来的 x，列表不变（[9](#p9)、[12](#p12) 节）。

</details>

**9.** 一行输入几个评委的打分（整数，至少 3 个），去掉一个最高分和一个最低分，输出剩下的平均分，保留 1 位小数。输入 `9 8 10 7 8`，输出 `8.3`。

<details>
<summary>参考答案</summary>

```python
nums = list(map(int, input().split()))
total = sum(nums) - max(nums) - min(nums)
print(f"{total / (len(nums) - 2):.1f}")
```

不用真的把那两个数删掉，从总和里减去就行，个数也要减 2（[12](#p12)、[21](#p21) 节）。

</details>

**10.** 写函数 `count_vowels(s)`，返回英文单词 s 里有几个元音字母（a、e、i、o、u）。输入 `banana`，输出 `3`。

<details>
<summary>参考答案</summary>

```python
def count_vowels(s):
    count = 0
    for ch in s:
        if ch in "aeiou":
            count += 1
    return count

print(count_vowels(input()))
```

`ch in "aeiou"` 比连写五个 `==` 简单。结果用 `return` 交回，由外面的 `print` 输出（[6](#p6)、[16](#p16) 节）。

</details>

**11.** 模拟掷两个骰子 10000 次，算出“点数之和是 7”占多少。

<details>
<summary>参考答案</summary>

```python
import random

count = 0
for i in range(10000):
    if random.randint(1, 6) + random.randint(1, 6) == 7:
        count += 1
print(count / 10000)
```

每次运行的结果不一样，但都在 0.167 左右：两个骰子有 36 种组合，和是 7 的有 6 种，6 ÷ 36 ≈ 0.167（[18](#p18) 节）。

</details>

**12.** 一行输入若干个单词，按第一次出现的顺序，输出每个单词出现了几次。输入 `a b a c b a`，输出三行：`a 3`、`b 2`、`c 1`。

<details>
<summary>参考答案</summary>

```python
count = {}
for word in input().split():
    count[word] = count.get(word, 0) + 1
for word, n in count.items():
    print(word, n)
```

没见过的单词，`get` 给出 0，再加 1 就是第一次。字典会保持放进去的先后顺序（[15](#p15) 节）。

</details>

## <a id="pe"></a>附录 E 学习顺序建议

时间不够时，按这个顺序学。

1. **先学会**：输入和类型转换（[2](#p2)、[4](#p4)）、运算符（[5](#p5)）、f-string（[7](#p7)）、条件判断（[8](#p8)）、for 循环（[9](#p9)）、累加累乘计数（[20](#p20)）。大多数小程序靠这几块就能写出来。
2. **再学**：函数（[16](#p16)、[17](#p17)）、字符串（[6](#p6)）、列表（[12](#p12)）、字典（[15](#p15)）。
3. **最后补**：while（[10](#p10)）、嵌套循环（[11](#p11)）、元组和序列对比（[13](#p13)、[14](#p14)）、random 和 math（[18](#p18)、[19](#p19)）、break 和 for-else（[21](#p21)）。用到时照着写法改就行。
