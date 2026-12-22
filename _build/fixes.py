"""The same mistakes as in the pictures, turned into questions: what the line is for, and which cells count as finding it."""
import re
from figs import FIGS, PYFIG
R = lambda a, z: list(range(a, z + 1))
ASK = {
 '00': ('想输出 Hi，编译却报错。', [0]),
 '01': ('想输出 Hi，拼写都对，编译却报错。', [13, 14]),
 '02': ('想把 9.8 存进 x。', [0, 1, 2]),
 '03': ('想读一个整数，存进 n。', [11, 12]),
 '04': ('想把华氏温度 f 换成摄氏温度，结果总是 0。', R(0, 4)),
 '05': ('想算 a 的立方。', [1]),
 '06': ('想判断 x 是不是 0。', [6]),
 '07': ('输入 4 时，想让 d 等于 30。', [15, 16]),
 '08': ('想从 1 加到 100，程序却停不下来。', [16]),
 '10': ('判断 n 是不是素数，i 从 2 开始试，这是继续试下去的条件。', [6]),
 '11': ('想定义一个函数，求两个数里较大的那个。', [14, 15]),
 '12': ('想用递归求 1 加到 n，程序却崩溃了。', R(9, 21)),
 '13': ('想给数组的最后一个元素赋值。', R(10, 13)),
 '14': ('想存下字符串 abc。', [6, 7, 8]),
 '15': ('想用到最后一行的第 0 个数。', [14, 15, 16]),
 '16': ('想通过指针 p 写进一个 10。', R(4, 9)),
 '17': ('swap 要靠地址交换两个变量，这样调用会报错。', R(5, 8)),
 '18': ('p 指向数组开头，想取下标为 2 的元素。', [0, 1]),
 '19': ('p 指向数组 int b[5]，想知道这个数组占几个字节。', [7]),
 '20': ('p 是结构体指针，想取它的 price。', [0, 1, 2]),
 'a':  ('x 是 double，想读一个小数。', [7, 8]),
}


def items():
    """key -> everything the page needs, as plain data"""
    o = {}
    for k, (ask, ok) in list(ASK.items()) + [('py', ('想算 3 加 4。', [0, 1, 2, 6, 7, 8]))]:
        f = PYFIG if k == 'py' else FIGS[k]; bad = f['bad']; ring = f['ring']
        if ring != 'res' and ring[1] >= len(bad): bad = bad.ljust(ring[1] + 1)
        why = re.sub(r'^红笔批改：|(?:。|；)?见(?:第)? ?[\d.]+ 节$', '', f['alt']).strip()
        why = re.sub(r'^Python 里 ', '', why)
        o[k] = dict(ask=ask, bad=bad, ok=ok, ring=list(ring) if ring != 'res' else 'res', note=f['note'], good=f['good'], red=list(f['red']), res=list(f['res']) if 'res' in f else None,
                    lab=f.get('label2', '订正'), why=why + ('' if why.endswith('。') else '。'), sec=f.get('sec') or '第 2 节')
    return o


if __name__ == '__main__':
    for k, v in items().items(): print(k, v['ask'], '|', v['bad'], '|', ''.join(v['bad'][i] for i in v['ok']), '|', v['why'])
