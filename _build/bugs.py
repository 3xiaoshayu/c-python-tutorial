"""Paste-an-error look-up. Causes and links are taken from the tutorial's own tables; `extra` rows cover other compilers."""
import re
# language, pattern (after curly quotes became straight), text that identifies the table row
RULES = [
 ('c', r"extra tokens at end of #include|#include 指[令示].{0,8}多余|\bC4067\b", 'x:extra'),
 ('c', r"stray '|stray \"|stray .{1,14} in program|unexpected character <U\+|treating Unicode character|non-ASCII characters are not allowed|source file is not valid UTF-8|程序中有游离的|\bC2018\b|: (?:error|warning|错误|警告)[:：] ?.*[“”（）；]|\[(?:Error|Warning)\].*[“”（）；]", 'stray'),
 ('c', r"unknown type name '([^']+)'|未知的?类型名 ?'([^']+)'|'(?:Int|INT|Char|Float|Double|Void|[Ss]tring|[Bb]ool|boolean)' ?(?:undeclared|was not declared|未声明)|undeclared identifier '(?:Int|INT|Char|Float|Double|Void|[Ss]tring|[Bb]ool|boolean)'|did you mean '(?:int|char|float|double|void)'", 'x:type'),
 ('c', r"'for' loop initial declarations are only allowed", 'x:c99for'),
 ('c', r"This function or variable may be unsafe|_CRT_SECURE_NO_WARNINGS|\bC4996\b", 'x:msvc'),
 ('c', r"implicit declaration of function '([^']+)'|call to undeclared (?:library )?function '([^']+)'|implicitly declaring library function '([^']+)'|隐式声明函数'([^']+)'|\bC4013\b|\bC3861\b|'((?:printf|scanf|puts|gets|getchar|putchar|strlen|strcpy|strcmp|strcat|abs|fabs|sqrt|pow|round|rand|srand|time|malloc|free|system|exit))' (?:was not declared in this scope|undeclared)", 'implicit declaration'),
 ('c', r"'([^']+)' undeclared|use of undeclared identifier '([^']+)'|'([^']+)' was not declared in this scope|'([^']+)' ?未声明|\bC2065\b", 'undeclared'),
 ('c', r"'else' without a previous 'if'|'else'之前没有|\bC2181\b", "'else' without"),
 ('c', r"missing terminating (?:'\"'|\"|'\\'')|缺少结尾的|\bC2001\b", 'missing terminating'),
 ('c', r"expected declaration or statement at end of input|expected '\}'|\bC1075\b|\bC1004\b|缺少“}”|missing '\}' before", 'expected declaration or statement'),
 ('c', r"return type defaults to 'int'|type specifier missing, defaults to 'int'|requires a type specifier for all declarations|ISO C\+\+ forbids declaration of 'main'|返回类型默认为|\bC4430\b", 'return type defaults'),
 ('c', r"fatal error: '?([^:']+)'?(?::| file not found)|致命错误： ?([^：:]+)[：:]|\bC1083\b", 'fatal error'),
 ('c', r"redeclaration of '([^']+)'|redefinition of '([^']+)'|'([^']+)' ?(?:重定义|重声明)|\bC2086\b|\bC237[014]\b", 'redeclaration'),
 ('c', r"multiple definition of '_?main'|'_?main'被多次定义|LNK2005.*\b_?main\b|C2084.*\bmain\b", 'x:twomain'),
 ('c', r"undefined reference to '(?:WinMain|w?main|_main)|\"_main\", referenced from|对'_?(?:WinMain|w?main)[^']*'未定义的引用|(?:外部符号|external symbol) \"?_?(?:WinMain|w?main)\b", "undefined reference to 'main'"),
 ('c', r"undefined reference to '((?:pow|sqrt|round|fabs|floor|ceil|sin|cos|tan|log|log10|exp|fmod)f?)'|对'((?:pow|sqrt|round|fabs|floor|ceil|sin|cos|tan|log|log10|exp|fmod)f?)'未定义的引用", "undefined reference to 'pow'"),
 ('c', r"undefined reference to '([^']+)'|Undefined symbols for architecture|对'([^']+)'未定义的引用|\bLNK20(?:19|01)\b", 'x:undef'),
 ('c', r"of 'char' from '(?:const )?char ?\*'|incompatible pointer to integer conversion (?:initializing|assigning to) 'char'|invalid conversion from 'const char\*' to 'char'|初始化将指针赋给整数|C4047.*[“']char[”'](?:与| differs).*[“']char ?[\[*]", "initialization of 'char'"),
 ('c', r"case label does not reduce to an integer constant|pointers are not permitted as case values|expression is not an integer constant expression|conversion from 'const char\*' to '[^']+' in a converted constant expression|is not usable in a constant expression|integer constant expression must have integer type|case 标号不能还原|\bC2051\b", 'case label'),
 ('c', r"too (?:few|many) arguments (?:to|provided to) function|提供给函数'([^']+)'的实参太[少多]|\bC219[78]\b|\bC4020\b", 'too few arguments'),
 ('c', r"void value not ignored|with an expression of incompatible type 'void'|invalid use of void expression|void 值未如预期|\bC2186\b", 'void value'),
 ('c', r"assignment to expression with array type|array type '[^']+' is not assignable|incompatible types in assignment of '[^']+' to 'char ?\[", 'assignment to expression'),
 ('c', r"makes pointer from integer without a cast|incompatible integer to pointer conversion|invalid conversion from 'int' to '\w+ ?\*'|将整数赋给指针|\bC4047\b|\bC4024\b", 'makes pointer from integer'),
 ('c', r"invalid type argument of unary '\*'|indirection requires pointer operand|一元 ?'\*' ?参数类型无效|\bC2100\b", 'invalid type argument'),
 ('c', r"lvalue required as (?:increment|decrement) operand|cannot (?:increment|decrement) value of type|自[增减]操作数必须是左值|\bC2105\b", 'lvalue required as increment'),
 ('c', r"lvalue required as left operand of assignment|expression is not assignable|左操作数必须是左值|\bC2106\b", 'x:lvalue'),
 ('c', r"did you mean to use '->'|member reference type '[^']+' is a pointer|which is of pointer type|\bC2231\b|\bC2223\b", 'is a pointer; did you mean'),
 ('c', r"format '%l?f' expects argument of type 'float ?\*'.*'double ?\*'|format specifies type 'float ?\*' but the argument has type 'double ?\*'|格式 '%l?f' 需要类型 'float ?\*'.*'double ?\*'|C4477.*scanf.*[“']%f[”'].*[“']double ?\*", 'x:scanff'),
 ('c', r"expects a matching|more '%' conversions than data arguments|\bC4473\b", 'x:fewval'),
 ('c', r"too many arguments for format|提供给格式字符串的实参太多|data argument not used by format string|\bC4474\b", 'x:manyval'),
 ('c', r"format '[^']+' expects argument of type '[^']+\*'.*has type|format specifies type '[^']+\*' but the argument has type|格式 '[^']+' 需要类型 '[^']+\*'|C4477.*scanf", "type 'int *'"),
 ('c', r"format '[^']+' expects argument of type|format specifies type '[^']+' but the argument has type|格式 '[^']+' 需要类型|\bC4477\b", "has type 'double'"),
 ('c', r"is used uninitialized|may be used uninitialized|is uninitialized when used|未经初始化被使用|\bC4700\b|\bC6001\b|without being initialized", 'is used uninitialized'),
 ('c', r"suggest parentheses around assignment|using the result of an assignment as a condition|建议在用作真值|\bC4706\b|\bC6282\b", 'suggest parentheses'),
 ('c', r"clause does not guard|(?:if|for|while) (?:statement|loop) has empty body|suggest braces around empty body|misleading indentation|\bC4390\b", 'clause does not guard'),
 ('c', r"control reaches end of non-void function|non-void function does not return a value|no return statement in function returning non-void|控制流程到达函数尾|\bC471[56]\b", 'control reaches end'),
 ('c', r"expected (?:identifier or '\('|unqualified-id) before '\{'|\bC2447\b", 'x:header'),
 ('c', r"empty character constant|空的?字符常[量数]|\bC2137\b", 'x:emptychar'),
 ('c', r"conflicting types for '([^']+)'|与'([^']+)' ?类型冲突", 'x:conflict'),
 ('c', r"above array bounds|past the end of the array|数组下标.{0,8}(?:边界|越界)|\bC6(?:201|385|386)\b", 'x:bound'),
 ('c', r"\bC6031\b", 'x:c6031'),
 ('c', r"\bC4819\b", 'x:encode'),
 ('c', r"\bC4(?:244|305|267)\b", 'x:lose'),
 ('c', r"Permission denied|权限不够|\bLNK1168\b", 'x:running'),
 ('c', r"expected '\)'|缺少“\)”|missing '\)' before", "expected ')'"),
 ('c', r"expected (?:'=', ',', ';'|',' or ';'|';')|缺少“;”|前面应有“;”|missing ';' before", "expected ';'"),
 ('c', r"expected (?:expression|primary-expression|identifier|unqualified-id|initializer|declaration|statement|'\(')|\bC2(?:059|061|062|143|144|145|146)\b", 'x:csyntax'),
 ('c', r"unused variable|未使用的变量|set but not used|被设定但未被使用|\bC4101\b", 'x:unused'),
 ('c', r"ld returned 1 exit status|ld 返回 1|\bLNK1(?:120|169)\b", 'x:ld'),
 ('c', r"stack smashing detected|\*\*\* buffer overflow detected|Stack around the variable", 'x:smash'),
 ('c', r"stack overflow|3221225725|0xC00000FD|-1073741571", 'x:stack'),
 ('c', r"segmentation fault|段错误|3221225477|0xC0000005|-1073741819", 'Segmentation fault'),
 ('c', r"floating point exception|浮点数例外|3221225620|0xC0000094|-1073741676", 'Floating point exception'),
 ('py', r"SyntaxError: expected ':'", "expected ':'"),
 ('py', r"SyntaxError: '[(\[{]' was never closed|SyntaxError: (?:unmatched|closing parenthesis)|SyntaxError: unexpected EOF", 'was never closed'),
 ('py', r"unterminated (?:triple-quoted )?(?:f-)?string literal|EOL while scanning string literal", 'unterminated string'),
 ('py', r"invalid (?:non-printable )?character(?: in identifier| '|\s)", 'invalid character'),
 ('py', r"Maybe you meant '=='|cannot assign to .+ here", 'Maybe you meant'),
 ('py', r"Missing parentheses in call to 'print'", 'x:print'),
 ('py', r"expected an indented block", 'expected an indented block'),
 ('py', r"unexpected indent|unindent does not match|TabError", 'unexpected indent'),
 ('py', r"'(?:break|continue)' (?:outside|not properly in) loop|'return' outside function", 'x:outside'),
 ('py', r"SyntaxError: ", 'x:syntax'),
 ('py', r"NameError: name '([^']+)' is not defined", 'is not defined'),
 ('py', r"can only concatenate str|unsupported operand type\(s\) for .*'str'", 'can only concatenate'),
 ('py', r"not supported between instances of", 'not supported between'),
 ('py', r"does not support item assignment", 'item assignment'),
 ('py', r"missing \d+ required positional argument|takes \d+ positional arguments? but \d+ (?:was|were) given|takes from \d+ to \d+ positional", 'missing 1 required'),
 ('py', r"unsupported operand type\(s\) for .*'NoneType'", 'x:none'),
 ('py', r"object is not callable", 'x:call'),
 ('py', r"math domain error|expected a nonnegative input", 'x:domain'),
 ('py', r"UnboundLocalError|local variable '([^']+)' referenced before assignment", 'x:local'),
 ('py', r"'int' object is not iterable", 'x:iter'),
 ('py', r"'str' object cannot be interpreted as an integer", 'x:strint'),
 ('py', r"invalid literal for int\(\)", 'invalid literal'),
 ('py', r"could not convert string to float", 'x:tofloat'),
 ('py', r"not enough values to unpack|too many values to unpack", 'values to unpack'),
 ('py', r"index out of range", 'index out of range'),
 ('py', r"KeyError: (.+)", 'KeyError'),
 ('py', r"ZeroDivisionError", 'ZeroDivisionError'),
 ('py', r"'NoneType' object", 'NoneType'),
 ('py', r"No module named '?([^'\s]+)'?", 'No module named'),
 ('py', r"AttributeError: (?:partially initialized )?module '([^']+)'", 'x:modattr'),
 ('py', r"AttributeError: '[^']+' object has no attribute '([^']+)'", 'x:attr'),
 ('py', r"KeyboardInterrupt", 'x:ctrlc'),
 ('py', r"EOFError", 'EOFError'),
 ('py', r"RecursionError", 'x:recur'),
]
# not in the tutorial's tables: other compilers, other wording. cause, links (book, anchor, label)
EXTRA = {
 'c99for': ('编译器的版本比较老，不允许在 for 的括号里声明变量。把 <code>int i;</code> 写到 for 的前面', [('c/08-loops.html#s8-2', '8.2 节')]),
 'msvc': ('这是 Visual Studio 特有的提示，不是代码写错了。在文件第一行加上 <code>#define _CRT_SECURE_NO_WARNINGS</code>，再重新编译', [('c/03-input.html#s3-1', '3.1 节')]),
 'undef': ('函数只有声明、没有定义，或者调用时名字拼错了', [('c/11-functions.html#s11-4', '11.4 节')]),
 'lvalue': ('等号左边必须是一个变量。看看是不是把两边写反了，或者把 <code>==</code> 写成了 <code>=</code>；数组名也不能放在等号左边，字符串要用 strcpy', [('c/02-variables-and-output.html#s2-1', '2.1 节'), ('c/06-conditions.html#s6-2', '6.2 节'), ('c/14-strings.html#s14-4', '14.4 节')]),
 'extra': ('#include 那一行的末尾多写了东西，多半是分号。去掉它', [('c/01-program-structure.html#s1-3', '1.3 节')]),
 'twomain': ('同一个项目里有两个 main 函数，一个项目只能有一个。做新题时新建一个项目，或者先把旧文件移出项目', [('c/01-program-structure.html#s1-1', '1.1 节')]),
 'fewval': ('双引号里的占位符比后面给的值多：漏了一个变量，或者双引号和变量之间漏了逗号', [('c/02-variables-and-output.html#s2-1', '2.1 节')]),
 'manyval': ('后面给的值比双引号里的占位符多，漏写了 <code>%d</code> 这样的占位符', [('c/02-variables-and-output.html#s2-1', '2.1 节')]),
 'header': ('左花括号的上一行多写了分号，比如 <code>int main(void);</code>。去掉这个分号', [('c/01-program-structure.html#s1-3', '1.3 节')]),
 'emptychar': ("两个单引号中间什么都没写。想表示空格，要写成 <code>' '</code>，中间敲一个空格", [('c/02-variables-and-output.html#s2-2', '2.2 节')]),
 'type': ('类型名写错了，或者用了 C 里没有的类型。C 的类型名都是小写；没有 string，存字符串要用 char 数组', [('c/02-variables-and-output.html#s2-2', '2.2 节'), ('c/14-strings.html#s14-1', '14.1 节')]),
 'conflict': ('函数的声明和定义对不上，或者先调用、后面才定义。检查返回类型和参数是不是写得一样', [('c/11-functions.html#s11-4', '11.4 节')]),
 'bound': ('数组的下标超出了范围。<code>int a[5]</code> 只有 a[0] 到 a[4]', [('c/13-arrays.html#s13-1', '13.1 节')]),
 'c6031': ('Visual Studio 的提醒：没有检查 scanf 有没有读成功。不影响运行，刚开始学可以不管', [('c/10-more-loops.html#s10-10', '10.10 节')]),
 'encode': ('源文件里有中文，保存的编码 Visual Studio 认不出来。把文件另存为“带签名的 UTF-8”，再重新编译', [('c/01-program-structure.html#s1-3', '1.3 节')]),
 'lose': ('把小数存进了整数变量，或者把大的类型存进了小的类型，数据可能会丢一部分。看看这是不是你想要的', [('c/02-variables-and-output.html#s2-2', '2.2 节'), ('c/04-arithmetic.html#s4-3', '4.3 节')]),
 'running': ('上一次运行的窗口还开着，程序文件被占用了。关掉那个窗口，再重新编译', [('c/00-getting-started.html', '开始之前')]),
 'csyntax': ('这一行或者它的上一行写法不对。先查上一行末尾有没有漏写或者多写分号，括号和引号是不是成对；调用函数时，参数前面不要再写类型', [('c/01-program-structure.html#s1-3', '1.3 节'), ('c/11-functions.html#s11-1', '11.1 节')]),
 'unused': ('定义了变量，后面却没有用到。不影响运行；如果本来想用它，看看是不是名字写错了', [('c/02-variables-and-output.html#s2-1', '2.1 节')]),
 'ld': ('这一句只是说没有生成程序，真正的原因写在它的上面几行，把上面的也粘进来', [('c/appendix-errors.html', '附录 B')]),
 'scanff': ('变量是 double，读入却写了 <code>%f</code>。scanf 读 double 要用 <code>%lf</code>', [('c/03-input.html#s3-2', '3.2 节')]),
 'smash': ('写到了数组外面。检查下标有没有越界，字符数组有没有给结束符留位置', [('c/13-arrays.html#s13-1', '13.1 节'), ('c/14-strings.html#s14-1', '14.1 节')]),
 'stack': ('递归停不下来，把内存用光了。检查停止条件', [('c/12-recursion.html#s12-1', '12.1 节')]),
 'recur': ('函数一直在调用自己，停不下来。检查有没有写停止的条件，以及每次调用时数据有没有变小', [('python/index.html#p16', '16 节')]),
 'print': ('Python 3 里 print 后面要加括号：<code>print("你好")</code>', [('python/index.html#p1', '1 节')]),
 'syntax': ('这一行的写法 Python 看不懂。先查有没有漏冒号，括号和引号是不是成对；都没问题，就看它的上一行', [('python/index.html#p1', '1 节'), ('python/index.html#p8', '8 节')]),
 'outside': ('这一句的缩进不对，跑到循环或者函数的外面去了', [('python/index.html#p9', '9 节'), ('python/index.html#p16', '16 节')]),
 'none': ('有一个值是 None。函数里忘了写 <code>return</code>，调用它得到的就是 None', [('python/index.html#p16', '16 节')]),
 'call': ('把变量起成了函数的名字，比如 <code>sum = 0</code>、<code>list = [1, 2]</code>，后面就不能再当函数用了；也可能是两个括号中间漏了运算符', [('python/index.html#p3', '3 节')]),
 'domain': ('<code>math.sqrt()</code> 里给了负数。先判断是不是负数，再开平方', [('python/index.html#p19', '19 节')]),
 'local': ('函数里面给这个名字赋了值，它就成了函数自己的变量，可是用到它的时候还没有值。需要的数据用参数传进来', [('python/index.html#p16', '16 节')]),
 'modattr': ('模块里没有这个名字，先查有没有拼错；如果自己的文件也叫 random.py 或 math.py，要改个名字', [('python/index.html#p18', '18 节'), ('python/index.html#p19', '19 节')]),
 'attr': ('这种数据没有这个用法。看看名字有没有拼错，再用 <code>type()</code> 看看它到底是什么类型', [('python/index.html#p4', '4 节')]),
 'ctrlc': ('是你按 Ctrl+C 让它停下来的，代码没有报错。如果是因为它停不下来，检查循环条件', [('python/index.html#p10', '10 节')]),
 'iter': ('for 后面直接写了一个数。想循环 5 次，要写 <code>range(5)</code>', [('python/index.html#p9', '9 节')]),
 'strint': ('该给整数的地方给了字符串。<code>input()</code> 得到的是字符串，要先用 int 转换', [('python/index.html#p2', '2 节'), ('python/index.html#p4', '4 节')]),
 'tofloat': ('要转成小数的内容不是数字，比如空字符串，或者里面夹着文字、单位', [('python/index.html#p4', '4 节')]),
}


def table_rows(page, fix):
    """(text of the first cell, cause, links) for every row of the look-up tables on a page"""
    o = []
    for s in page.sections:
        if page.kind == 'python' and s['id'] != 'pc': continue
        for n in s['body']:
            for tr in (n.find_all('tr') if hasattr(n, 'find_all') else []):
                td = tr.find_all('td')
                if len(td) == 3: o.append((td[0].get_text(), fix(td[1].decode_contents()), [(fix_href(a['href'], page), a.get_text() + ('' if a.get_text().endswith('节') or not a.get_text()[0].isdigit() else ' 节')) for a in td[2].find_all('a')]))
    return o


def fix_href(u, page):
    p, _, a = u.partition('#'); base = 'c/' if page.kind == 'c' else 'python/'
    p = (p.replace('.md', '.html') if p else ('index.html' if page.kind == 'python' else 'appendix-errors.html')); return base + p + ('#' + a if a else '')


def rules(cpage, pypage):
    R = {'c': table_rows(cpage, str), 'py': table_rows(pypage, str)}; o = []
    for lang, pat, key in RULES:
        re.compile(pat)
        if key.startswith('x:'): cause, links = EXTRA[key[2:]]
        else:
            hit = [r for r in R[lang] if key in r[0]]; assert len(hit) == 1, (key, [h[0] for h in hit]); cause, links = hit[0][1], hit[0][2]
        o.append([lang, pat, cause, [[u, re.sub(r'^(\d+ 节)$', r'第 \1', t)] for u, t in links]])
    used = {k for _, _, k in RULES}; miss = [r[0] for l in R for r in R[l] if not any(k in r[0] for k in used)]
    return o, miss


if __name__ == '__main__':
    from t_book import pages
    P = {p.path: p for p in pages()}; r, miss = rules(P['c/appendix-errors.md'], P['python/README.md']); print(len(r), '条规则'); print('表里有、不能靠粘贴查到的（现象类）：', miss); print(r[3]); print(r[40])
