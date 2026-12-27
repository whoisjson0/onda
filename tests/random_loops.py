# random_loops.py SEED COUNT JOBS: makes up loops of nothing but arithmetic, each as a `for` and
# once more as a `while`. Such a `for` is written otherwise in C (write_plain.onda): several rounds
# go at once, and whether all places are there is asked before it. A `while` never is. Both must
# print the same, and stop at the same place. tests/random.sh starts it.
import os, re, sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from random_looks import (R, REPO, Fault, TooFew, Voice, c_compilers, difference, many, printed,
                          translate, trouble, written)

FUNCTIONS, LEAST, CALLS = 12, 6, 4
HEAD = '''use system
struct S { a: float = 0; b: int = 0 }
struct M { v: vec3 = (1, 2, 3); c: colour = #808080; n: int = 0 }
var kept: [int] = []
var few_: [int; 4] = [0, 0, 0, 0]
let few = [3, 1, 4, 1, 5, 9, 2, 6, 5, 3]
let some = [.5, 1.25, -3, 7, 0, 2.5, -.75, 40]
var grid: [[int; 8]; 4] = [[1, 2, 3, 4, 5, 6, 7, 8], [3; 8], [9; 8], [0; 8]]
let ragged: [[int]; 4] = [[1, 2, 3, 4, 5, 6, 7, 8, 9], [1, 2], [], [4, 5, 6, 7]]
fn shown(xs: [int]) -> text = join(["{x}" for x in xs], " ")
fn shown_f(xs: [float]) -> text = join(["{x}" for x in xs], " ")
fn shown_s(xs: [S]) -> text = join(["{x.a}/{x.b}" for x in xs], " ")
fn upset(var x, y: int, var to: [int]) -> [int; 9] {
  x = 0; y = 3; to = [1]; few_[1] = 2; kept = [2, 5]; return [3, -1, 4, 1, -5, 9, 2, 6, 5]
}
fn first_(var x: int, var to: [int]) -> int { x = -7; to = [5, 6]; kept = [4]; return 0 }
fn upwind(u, a, b: int) -> int = u > 0 ? a : b
fn bent(x: float) -> float { let y = x * .5; if y < -3 { return y } return y * y }
fn halved(x: int) -> int {
  var y = x; var n = 0; while y & 1 == 0 && n < 9 { y = y >> 1; n += 1 } return n
}
fn some_of(x: int) -> int = few[x & 7] + 1
fn moved(x: int) -> int { few_[x & 3] += 1; if x & 7 == 5 { kept = [x] } return x & 3 }
fn noted(x: int) -> int { few_[x & 3] += 1; return x }
fn noted_f(x: float) -> float { if x > 1 { few_[int(x) & 3] += 2 } return x * .5 }
'''
LISTS = {'xs': 'int', 'fs': 'float', 'to': 'int', 'tf': 'float', 'kept': 'int', 'few': 'int',
         'few_': 'int', 'fx': 'int', 'rows[r]': 'int', 'rows[r - 1]': 'int', 'rows[c]': 'int'}
CHANGED = ['to', 'tf', 'ps', 'kept', 'fx', 'few_', 'rows[r]', 'rows[r - 1]']
# what the loop makes larger or smaller all the time, and by which of the two
BEST = [('most', 'int', 'max'), ('least', 'int', 'min'), ('high', 'float', 'max'),
        ('low', 'float', 'min'), ('s.a', 'float', 'max'), ('s.b', 'int', 'min'),
        ('v.x', 'float', 'max'), ('v.y', 'float', 'min'), ('m.v.x', 'float', 'min'),
        ('m.c.r', 'float', 'max'), ('m.n', 'int', 'max')]
WHOLE = {'v.x': 'v', 'v.y': 'v', 'm.v.x': 'm.v', 'm.c.r': 'm.c'}
TAKES = ('n, from, c, r: int, xs: [int], fs: [float], var to: [int], var tf: [float], '
         'var ps: [S], starts: [int], var rows: [[int]]')
VARS = ('  var most = c; var least = 5; var high = 0.5; var low = float(c); var s = S(1, 2); '
        'var n_ = 0; var sum = 0; var all = 0.0; var last = 0; '
        'var fx: [int; 8] = [1, 2, 3, 4, 5, 6, 7, 8]; var v: vec3 = (1, 2, 3); var m = M()')
GIVES = ('  return "{most} {least} {high} {low} {s.a} {s.b} {n_} {sum} {all} {last} {v} {m.v} '
         '{m.c} {m.n} {shown([x for x in fx])}"')
BEGINS = ('few_ = [0, 1, 0, 0]; kept = %s; var to: [int] = %s; var tf: [float] = %s; '
          'var ps: [S] = %s; var rows: [[int]] = [%s, %s]')
ENDS = ('print("{shown(kept)} | {shown([x for x in few_])} | {shown(to)} | {shown_f(tf)} | '
        '{shown_s(ps)} | {shown(rows[0])} | {shown(rows[1])}")')


def ints(n):
    return '[%s]' % ', '.join(str(R.randint(-9, 9)) for _ in range(n))


def floats(n):
    return '[%s]' % ', '.join(R.choice(['.5', '1.75', '-2', '3e3', '0', '7.1', '-.25', '1e-9'])
                              for _ in range(n))


class Function:
    def __init__(s, k):
        s.k, s.made, s.over, s.places = k, 0, '', []
        s.scope = [('c', 'int'), ('from', 'int')]
        s.is_plain = R.random() < .8                    # only what can go together
        s.is_sure = s.is_plain and R.random() < .5      # and only places that are there
        s.is_far = R.random() < .1                      # near the largest or the least number
        # what must not go together, in some of them only: else hardly any loop is written otherwise
        s.odd = R.choice([None, None, None, s.part_and_whole, s.seen_by_all])
        s.heads()
        s.body = [s.statement(2) for _ in range(R.randint(1, 5))]
        if s.odd:
            s.body.insert(R.randint(0, len(s.body)), s.odd())
        s.calls = [s.call() for _ in range(CALLS)]
        s.wrong = None          # the call that found a fault: from then on only this one is tried

    def heads(s):               # the same loop, as a for and as a while
        way = R.choice(['up', 'up', 'up', 'to', 'by', 'list', 'list', 'things'])
        way = 'up' if s.is_far else way
        if way in ('up', 'to', 'by'):
            low, high = ('from', 'n') if s.is_far else R.choice(
                [('0', 'n'), ('from', 'n'), ('0', 'xs.count'), ('from', 'from + n'),
                 ('1', 'to.count'), ('0', '9'), ('c', 'n - 1')])
            to = '..=' if way == 'to' or R.random() < .2 else '..'
            by = R.choice([2, 3, -1, -1, -2, 1]) if way == 'by' else 1
            if not s.is_far and R.random() < .06:       # its head changes what is asked before it
                low = 'first_(&most, &to)'
            if by < 0:
                low, high = high, low
            s.scope.append(('i', 'i'))
            s.for_ = 'for i in %s%s%s%s {' % (low, to, high, '' if by == 1 else ' by %d' % by)
            sign = ('<' if by > 0 else '>') + '=' * (to == '..=')
            s.while_ = ('var i_ = long(%s); let end_ = %s; while i_ %s end_ { let i = int(i_)'
                        % (low, high, sign))
            s.step = 'i_ += %d }' % by
            return
        l = R.choice(['xs', 'to', 'few', 'kept'] if way == 'list' else ['fs', 'tf'])
        s.scope.append(('x', LISTS[l]))
        named = way == 'list' or R.random() < .5
        if named:
            s.scope.append(('i', 'i'))
            s.over = l
        if way == 'list' and R.random() < .1:
            l, s.over = 'upset(&most, &least, &to)', ''
        s.for_ = 'for x%s in %s {' % (', i' if named else '', l)
        s.while_ = ('let over_ = %s; var i_ = 0; '
                    'while i_ < over_.count { let i = i_; let x = over_[i]' % l)
        s.step = 'i_ += 1 }'

    def call(s):
        is_long = R.random() < .5                       # then most places are there

        def n():
            return R.randint(9, 14) if is_long else R.randint(0, 9)
        numbers = [R.randint(0, 9), R.choice([0, 0, 1, 2, 3, -1]), R.choice([0, 1, 2, 5, -1, -4])]
        if s.is_far:
            base = R.choice([2147483640, -2147483648])
            numbers = [base + R.randint(0, 7) for _ in 'nf'] + [R.choice([base, 0, base + 7])]
        numbers.append(R.choice([0, 1, 1, 0, 2]))
        things = '[%s]' % ', '.join('S(%d, %d)' % (R.randint(-3, 3), i) for i in range(n()))
        begins = BEGINS % (ints(n()), ints(n()), floats(n()), things, ints(n()), ints(n()))
        hands = '%s, %s, %s, &to, &tf, &ps, [1, %d], &rows' % (
            ', '.join(map(str, numbers)), ints(n()), floats(n()), R.randint(0, 2))
        return begins, hands

    def tests(s):               # even: the for, odd: the while
        first, only = 2 * CALLS * s.k, s.wrong is not None
        return range(first + 2 * (s.wrong or 0), first + 2 * (s.wrong + 1 if only else CALLS))

    def height(s):              # lines of the for, and as many of the while
        return len(s.body) + 6

    def text(s):
        lines = []
        for name, first, end in ('f', s.for_, '}'), ('w', s.while_, s.step):
            lines += ['fn %s_%d(%s) -> text {' % (name, s.k, TAKES), VARS, '  ' + first]
            lines += ['    ' + written([statement]) for statement in s.body]
            lines += ['  ' + end, GIVES, '}']
        for n in s.tests():
            begins, hands = s.calls[n // 2 % CALLS]
            lines.append('export fn t_%d() { %s; print(%s_%d(%s)); %s }'
                         % (n, begins, 'fw'[n % 2], s.k, hands, ENDS))
        return '\n'.join(lines)

    # ---- values ----
    def new(s, letter, t):
        s.made += 1
        name = '%s%d' % (letter, s.made)
        s.scope.append((name, t))
        return name

    def names(s, t):
        return [n for n, of in s.scope if of == t]

    def i(s):
        return 'i' if s.names('i') else 'c'

    def place(s):               # mostly one that goes up with the loop
        i, c = s.i(), R.choice(['1', '2', 'c', 'from', '3', 'n'])
        some = [i, i, i + ' + ' + c, i + ' - ' + c, 'from + ' + i, 'c - ' + i, 'n - 1 - ' + i,
                i + ' + from + 1', i + ' & 3', 'c', '2', 'xs.count - 1 - ' + i]
        if s.is_plain:
            return R.choice(some + ['fx[0] + ' + i, 'few_[1] + ' + i, 'kept.count - 2',
                                    R.choice(s.places or [i])])
        return R.choice(some + ['min(%s + 1, 7)' % i, 'max(%s - 1, 0)' % i, 'clamp(%s, 0, 5)' % i,
                                'starts[1] + ' + i, 'few[%s & 7]' % i, 'int(%s * .5)' % i,
                                '%s + 1 < 9 ? %s + 1 : 0' % (i, i), R.choice(s.names('int'))])

    def at(s, t):
        if not s.is_sure:
            return '%s[%s]' % (R.choice([l for l, of in LISTS.items() if of == t]), s.place())
        if s.over and R.random() < .3 and LISTS[s.over] == t:
            return s.over + '[i]'                       # of the list that the loop goes over
        i, l = s.i(), R.choice(['few', 'fx', 'few_'] if t == 'int' else ['some'])
        place = R.choice([i, i, i + ' + 1', 'c', '3 - ' + i])
        return '%s[%s & %d]' % (l, place, 3 if l == 'few_' else 7)

    def behind(s, t):           # a place that is there only where a condition holds
        l = R.choice([l for l, of in LISTS.items() if of == t])
        here = R.choice(['%s + %s', '%s + %s', '%s - (%s)']) % (
            s.i(), R.choice(['1', '2', '1', 'c & 3', 'from']))
        there = R.choice(['{0} < {1}.count && {0} >= 0', '{0} >= 0 && {0} < {1}.count',
                          '!({0} < 0 || {0} >= {1}.count)']).format(here, l)
        if R.random() < .05:
            there = there.replace('.count', '.count + 1')
        return '(%s ? %s[%s] : %s)' % (there, l, here, R.choice([s.value(t, 0), s.at(t)]))

    def yes(s, deep):
        k = R.random()
        if k < .35 or deep <= 0:
            t = R.choice(['int', 'float'])
            sign = R.choice(['<', '>', '<=', '>=', '==', '!='])
            return '%s %s %s' % (s.value(t, deep - 1), sign, s.value(t, 0))
        if k < .5 and s.names('bool'):
            return R.choice(s.names('bool'))
        if k < .8:
            return '(%s) %s (%s)' % (s.yes(deep - 1), R.choice(['&&', '||']), s.yes(deep - 1))
        return '!(%s)' % s.yes(deep - 1)

    def now_and_then(s):        # it holds in some rounds and not in others
        return R.choice(['%s & 3 == %d' % (s.i(), R.randint(0, 3)), s.yes(0)])

    def value(s, t, deep):
        if t == 'bool':
            return s.yes(deep)
        k, whole = R.random(), t == 'int'
        if deep <= 0 or k < .3:
            if R.random() < .75:
                return R.choice(s.names(t) + s.names('i') * whole or ['c'])
            return R.choice(['0', '1', '2', '7', '-3', '100'] if whole else
                            ['.5', '0', '1.25', '-2', '1e3', 'float(c)'])
        if k < .34:
            return s.behind(t)
        if k < .5:
            if R.random() < .8 or s.is_sure:
                return s.at(t)
            return 'ps[%s].%s' % (s.place(), 'b' if whole else 'a')
        one, two = s.value(t, deep - 1), s.value(t, deep - 1)
        if k < .75:
            more = ['&', '|', '^'] if whole else ['/ 1.0 *', '/ .7 -']
            return '(%s %s %s)' % (one, R.choice(['+', '-', '*'] + more), two)
        if k < .83:
            return '%s(%s, %s)' % (R.choice(['min', 'max']), one, two)
        if k < .88:
            return 'abs(%s)' % one
        if k < .94:
            return '(%s ? %s : %s)' % (s.yes(deep - 1), one, two)
        notes = s.odd == s.seen_by_all or not s.is_plain
        if not whole:
            return R.choice(['sqrt(%s)', 'float(int(%s))', 'smooth(0, 4, %s)', 'len((%s, 1, 2))',
                             'mix(1, 3, %s)', 'bent(%s)'] + ['noted_f(%s)'] * notes) % one
        if not s.is_sure and R.random() < .15:          # a place on the way to a place
            i = s.i()
            return R.choice(['grid[moved(%s)][%s & 7]', 'grid[moved(%s)].count + %s'] * notes + [
                'grid[%s & 3][%s & 7]', 'rows[few[%s & 7] & 1][%s]', 'ragged[%s & 3][%s & 1]',
                'ragged[c & 3][%s] + %s']) % (i, i)
        return R.choice(['noted(%s)' % one] * notes + ['some_of(%s)' % one, 'halved(%s)' % one,
                         'upwind(%s, %s, %s)' % (one, two, s.value('int', 0)),
                         'int(%s)' % s.value('float', deep - 1), 'xs.count', 'from', 'n',
                         'rows[c].count', 'rows[r - 1].count'])

    # ---- statements ----
    def block(s, deep):
        scope, places = s.scope[:], s.places[:]
        block = [s.statement(deep) for _ in range(R.randint(1, 3))]
        s.scope, s.places = scope, places
        return block

    def best(s, x, t, f, e=None):
        return ['%s = %s(%s, %s)' % (x, f, x, e or s.value(t, 2))]

    def part_and_whole(s):      # the loop changes v, and v.x in another way
        x, t, f = R.choice([b for b in BEST if b[0] in WHOLE])
        one, two = s.value('float', 0), s.value('float', 0)
        by = 'rgb(%s, .5, .25)' % one if x == 'm.c.r' else '(%s, %s, 0)' % (one, two)
        whole = ['%s %s %s' % (WHOLE[x], R.choice(['+=', '-=']), by)]
        return ['if %s ' % s.yes(1), [whole, ['if %s ' % s.now_and_then(), [s.best(x, t, f)]]]]

    def seen_by_all(s):         # a call that changes a top, where a condition holds
        t = R.choice(['int', 'int', 'float'])
        call = '%s(%s)' % ('noted' if t == 'int' else 'noted_f', s.value(t, 1))
        x, t, f = R.choice([b for b in BEST if b[1] == t])
        if R.random() < .3:
            return ['if %s && %s > 0 ' % (s.now_and_then(), call), [s.best(x, t, f)]]
        s.made += 1
        name = 'l%d' % s.made
        return ['if %s ' % s.now_and_then(),
                [['let %s = %s' % (name, call)], s.best(x, t, f, name)]]

    def statement(s, deep):
        k = R.random()
        if k < .2:
            if R.random() < .3 and not s.is_sure:
                e = s.place()
                s.places.append(s.new('l', 'int'))
                return ['let %s = %s' % (s.places[-1], e)]
            t = R.choice(['int', 'float', 'bool', 'int'])
            e = s.value(t, 2)
            return ['let %s = %s' % (s.new('l', t), e)]
        if k < .27:
            t = R.choice(['int', 'float'])
            e = s.value(t, 1)
            return ['var %s: %s = %s' % (s.new('v', t), t, e)]
        if k < .43 and deep > 0:
            statement = ['if %s ' % s.yes(1), s.block(deep - 1)]
            while R.random() < .25:
                statement += [' else if %s ' % s.yes(1), s.block(deep - 1)]
            if R.random() < .35:
                statement += [' else ', s.block(deep - 1)]
            return statement
        if k < .73:
            x, t, f = R.choice(BEST)
            return s.best(x, t, f if R.random() < .96 else R.choice(['min', 'max']))
        if k < .76:
            return [R.choice(['n_ += 1', 'sum += ' + s.value('int', 1),
                              'all -= ' + s.value('float', 1)])]
        own = [(n, t) for n, t in s.scope if n[0] == 'v']
        if k < .86 and own:
            name, t = R.choice(own)
            return ['%s %s %s' % (name, R.choice(['=', '+=', '=']), s.value(t, 1))]
        if k < .89 and not s.is_plain:                  # a list gets longer, or another one
            return [R.choice(['kept += [%s]' % s.value('int', 0), 'to = to[0..min(to.count, 3)]',
                              'kept = xs', 'rows[r & 1] = [c, from]', 'tf += [.5]', 'sum += most',
                              'last = ' + s.value('int', 1), 'sum = sum + 1'])]
        if s.is_sure:
            return ['%s %s %s' % (R.choice(['fx[%s & 7]', 'few_[%s & 3]']) % s.i(),
                                  R.choice(['=', '+=']), s.value('int', 1))]
        l, p = R.choice(CHANGED), s.place()
        if l == 'ps':
            return [R.choice(['ps[%s].a = %s' % (p, s.value('float', 1)),
                              'ps[%s].b += %s' % (p, s.value('int', 1))])]
        return ['%s[%s] %s %s' % (l, p, R.choice(['=', '=', '+=', '-=']), s.value(LISTS[l], 1))]


# ---- who is asked -------------------------------------------------------------------------------
def set_up(tmp):                # sure: it asks where the compiler took something for granted
    here, own, ccs = REPO + '/bin/onda-language', REPO + '/language/own', c_compilers(tmp)
    checked = ['-O1', '-fsanitize=undefined', '-fno-sanitize-recover=undefined']
    return ([Voice('sure', here, own, ccs[0] + checked)] +
            [Voice('quick-' + cc[0], here, own, cc + ['-O3', '-ffp-contract=off']) for cc in ccs])


def told(said, down):           # what a test says, the lines of the while as if they were the for's
    first = HEAD.count('\n')

    def line(m):
        return 'line %d:' % (int(m[1]) - (down if int(m[1]) > first else 0))
    said = re.sub(r'\bmade_up\.onda:(\d+):', line, said)
    # of two places in one line either may be the first
    return re.sub(r'(line \d+: there is no) .*', r'\1 such place', said)


def compare(functions, folder, voices):         # how many functions, and loops written otherwise
    left, otherwise = functions, 0
    for v in voices:
        d = '%s/%s' % (folder, v.name)
        os.makedirs(d, exist_ok=True)
        left = translate(v, d, functions, left, HEAD, ['--sure'] * (v.name == 'sure'))
        if len(left) < min(LEAST, len(functions)):
            raise TooFew('%d of %d functions are taken' % (len(left), len(functions)), [], v)
        with open(d + '/out.c') as file:
            otherwise = len(re.findall(r'if \(fits_\(|_before_\d+_ = ', file.read()))
        said = printed(v, d, left, Function.tests)
        for f in left:
            for n in f.tests()[::2]:
                a, b = (told(said.get(k, 'runtime error: it has not run'), down)
                        for k, down in ((n, 0), (n + 1, f.height())))
                wrong = trouble(a) or trouble(b)
                if wrong or a != b:
                    f.wrong = n // 2 % CALLS
                if wrong:
                    raise Fault('%s: %s' % (v.name, wrong), [f], v)
                if a != b:
                    raise Fault(v.name + ': ' + difference(a, 'the while', b, 'the for'), [f], v)
    return len(left), otherwise


def made_up(seed):
    R.seed(seed)
    return [Function(k) for k in range(FUNCTIONS)]


def sum_up(good, otherwise, seeds):
    if otherwise < seeds // 4:
        print('FAILED: loops: hardly one is written otherwise in C, so nothing was tested')
    return ('%d loops print what the same while prints; C has it in another way in %d places'
            % (good, otherwise)), otherwise >= seeds // 4


if __name__ == '__main__':
    many(set_up, made_up, compare, HEAD, 'loops ', sum_up)
