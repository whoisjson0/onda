# random_looks.py SEED COUNT JOBS: makes up functions in Onda and compares what several compilers
# make of them. tests/random.sh starts it and says what it is for. random_loops.py goes on with the
# second half of this file: how compilers are asked, and how a fault is cut down.
import collections, concurrent.futures, filecmp, functools, io, itertools, os, random, re, resource
import shutil, subprocess, sys, tarfile, tempfile, time

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
FUNCTIONS, LEAST = 100, 50      # of a seed. If fewer than LEAST are taken, nothing was tested
R = random.Random()

# Every [int] has one thing or more, every [[int]] and [Bird] two or more: [0] and [1] are there.
HEAD = r'''use system
struct Bird { name: text; eggs: [int] = [0] }
struct Nest {
  rows, more: [[int]]; birds: [Bird]; name: text; k: [int]; by: [text: [int]] = [:]
  three: [int; 3] = [1, 2, 3]
}
struct Tree { nest: Nest; nests: [Nest]; row: [int] }
extern fn ask_back(h: fn(int) -> int, k: int) -> int
var kept: [[int]] = []
var word = ""
var flock: [Bird] = []
var nest = nest_of(0)
var tree = tree_of(0)
fn begin() {
  kept = rows_of(1); word = name_of(2); flock = birds_of(3); nest = nest_of(4); tree = tree_of(5)
}
fn row(k: int) -> [int] = [k, k + 1]
fn rows_of(k: int) -> [[int]] = [[k], [k + 1, k + 2]]
fn name_of(k: int) -> text = "name {k}"
fn bird_of(k: int) -> Bird = Bird(name_of(k), row(k))
fn birds_of(k: int) -> [Bird] = [bird_of(k), bird_of(k + 1)]
fn nest_of(k: int) -> Nest =
  Nest(rows_of(k), rows_of(k + 5), birds_of(k), name_of(k), [k, 1, 2], by_of(k), three_of(k))
fn three_of(k: int) -> [int; 3] = [k, k, 1]
fn by_of(k: int) -> [text: [int]] {
  var all: [text: [int]] = [:]; all["a"] = row(k); all["b"] = [k]; return all
}
fn tree_of(k: int) -> Tree = Tree(nest_of(k), nests_of(k + 1), row(k))
fn nests_of(k: int) -> [Nest] = [nest_of(k), nest_of(k + 1)]
fn take(v: [text: [int]], k: text) -> [int]? = v[k]
fn some_l(yes: bool, v: [int]) -> [int]? {
  let r = v; if !yes { return none("no {r.count}") } return r
}
fn show_l(v: [int]) -> text =
  v.count > 40 ? "[{v.count}: {sum(v)}]" : "[{join(["{x}" for x in v], " ")}]"
fn show_r(v: [[int]]) -> text =
  v.count > 40 ? "\{{v.count}}" : "\{{join([show_l(x) for x in v], ",")}}"
fn show_x(v: [int; 3]) -> text = show_l(v)
fn show_t(v: text) -> text = v.count > 200 ? "<{v.count}>" : "<{v}>"
fn show_b(v: Bird) -> text = "B({show_t(v.name)}{show_l(v.eggs)})"
fn show_f(v: [Bird]) -> text =
  v.count > 40 ? "F{v.count}" : "F{join([show_b(x) for x in v], ",")}"
fn show_d(v: [text: [int]]) -> text {
  var all = "D"; for x, k in v { all += "{k}{show_l(x)}" } return show_t(all)
}
fn show_n(v: Nest) -> text {
  let all = "{show_r(v.rows)}{show_r(v.more)}{show_f(v.birds)}{show_t(v.name)}{show_l(v.k)}"
  return "N({all}{show_d(v.by)}{show_x(v.three)})"
}
fn show_m(v: [Nest]) -> text = "M{join([show_n(x) for x in v], ",")}"
fn show_k(v: Tree) -> text = "K({show_n(v.nest)}{show_m(v.nests)}{show_l(v.row)})"
fn same_l(v: [int]) -> [int] = v
fn same_x(v: [int; 3]) -> [int; 3] = v
fn same_t(v: text) -> text = v
fn same_r(v: [[int]]) -> [[int]] = v
fn same_b(v: Bird) -> Bird = v
fn same_f(v: [Bird]) -> [Bird] = v
fn same_d(v: [text: [int]]) -> [text: [int]] = v
fn same_n(v: Nest) -> Nest = v
fn same_m(v: [Nest]) -> [Nest] = v
fn same_k(v: Tree) -> Tree = v
fn way_l(f: fn([int]) -> [int], v: [int]) -> [int] = f(v)
fn with_l(v: [int], k: int) -> [int] = v + [k]
fn with_t(v: text, k: int) -> text = "{v}, {k}"
fn first_l(v: [[int]], n: int) -> [int] {
  let r = v[0]; for x in v { let q = x; if x.count > n { return q } } return r
}
fn egg_l(v: [Bird], yes: bool) -> [int] {
  let b = v[1]; let e = yes ? b.eggs : row(6); return e
}
fn go_l(var v: [int]) -> int { let r = v; v = [7, 7, 7]; v[0] = r[0]; return 0 }
fn go_x(var v: [int; 3]) -> int { v = three_of(v[0] + 40); return 0 }
fn go_t(var v: text) -> int {
  let r = v; v = "gone {r.count}"; v += r; if v.count > 60 { v = "short" } return 0
}
fn go_r(var v: [[int]]) -> int { let r = v[1]; v = [[8, 8], [9]]; v[0] = [r[0], 3]; return 1 }
fn go_b(var v: Bird) -> int { let r = v.eggs; v = bird_of(20); v.eggs = [r[0]]; return 0 }
fn go_f(var v: [Bird]) -> int {
  let r = v[0]; v = birds_of(30); v[1] = Bird("{r.name}", [r.eggs[0]])
  if r.name.count > 60 { v = birds_of(3) }
  return 1
}
fn go_d(var v: [text: [int]]) -> int { let r = v; v = by_of(50); v["a"] = [r.count]; return 0 }
fn go_n(var v: Nest) -> int { let r = v.k; v = nest_of(40); v.k += r; return 0 }
fn go_m(var v: [Nest]) -> int { v = nests_of(41); return 1 }
fn go_k(var v: Tree) -> int { v.nests = [v.nest, v.nests[0]]; v = tree_of(43); return 0 }
fn go_kept(k: int) -> int { kept = rows_of(60 + k); return k }
fn go_word(k: int) -> int { word = "another word {k}"; return k }
fn go_flock(k: int) -> int { flock = birds_of(70 + k); return k }
fn go_nest(k: int) -> int { nest = nest_of(80 + k); return k }
fn go_tree(k: int) -> int { tree = tree_of(90 + k); return k }
fn go_deep(k: int) -> int {
  if k > 0 { return go_deep(k - 1) } return go_kept(1) + go_nest(0) + go_tree(0)
}
fn does(f: fn(int) -> int, k: int) -> int = f(k)
fn asks(f: fn(int) -> int, k: int) -> int = ask_back(f, k)
fn on(k: int) -> bool = k % 3 != 0
'''

# A type is one letter; in the names above, l, r, t ... are the same ones.
TYPE = dict(I='int', L='[int]', X='[int; 3]', R='[[int]]', T='text', B='Bird', F='[Bird]',
            D='[text: [int]]', N='Nest', M='[Nest]', K='Tree')
FIELDS = dict(B=dict(name='T', eggs='L'), K=dict(nest='N', nests='M', row='L'),
              N=dict(rows='R', more='R', birds='F', name='T', k='L', by='D', three='X'))
ITEM = dict(L='I', X='I', R='L', F='B', M='N', D='L')
TOPS = dict(kept='R', word='T', flock='F', nest='N', tree='K')
NEW = dict(L='row(4)', X='three_of(4)', R='rows_of(4)', T='name_of(4)', B='bird_of(4)',
           F='birds_of(4)', D='by_of(4)', N='nest_of(4)', M='nests_of(4)', K='tree_of(4)')


@functools.cache
def below(t, wanted):           # what lies in a t, as deep as .nests[#].birds[#].eggs; #: 0 or 1
    all = [('', t)]
    for place, u in all:
        if place.count('.') + place.count('[') > 4:
            continue
        all += [('%s.%s' % (place, field), w) for field, w in FIELDS.get(u, {}).items()]
        if u in ITEM and u != 'D':                      # what a table has may not be there
            all.append((place + ('[0]' if ITEM[u] == 'I' else '[#]'), ITEM[u]))
    return [place for place, u in all if u == wanted]


def somewhere(names, wanted, sign=''):                  # a place in one of these, or nothing
    all = [name + place for name, t in names for place in below(t, wanted) if sign in place]
    return all and re.sub('#', lambda _: R.choice('01'), R.choice(all))


def with_index(place, index):   # in place of the last one
    at = place.rindex('[')
    return place[:at + 1] + index + place[at + 2:]


# A block is a list of statements, a statement a list of texts and blocks: so one can take some out.
class Function:
    def __init__(s, k):
        s.k = k
        s.made = s.loops = 0
        s.names = [{}]          # by block: the names in it, each with its type; is it a var?
        s.only = False
        s.takes, s.gives = R.choice([None, *'LRBTFNDM']), R.choice([None, *'LTRBF'])
        s.is_lent = R.random() < .5
        if s.takes:
            s.names[0]['p'] = s.takes, s.is_lent
        s.body = [s.statement(2) for _ in range(R.randrange(3, 9))]
        if s.gives:
            s.body.append(['return ', s.value(s.gives, 1)])

    def text(s):                # with the test that calls it, all of it one line of the program
        head, test, call, end = '', '', '', ''
        if s.takes:
            head = ', %sp: %s' % ('var ' * s.is_lent, TYPE[s.takes])
            test, call = 'var a = %s; ' % NEW[s.takes], ', %sa' % ('&' * s.is_lent)
            end = '; print("{show_%s(a)}")' % s.takes.lower()
        call = 'f_%d(g, k%s)' % (s.k, call)
        if s.gives:
            head += ') -> ' + TYPE[s.gives]
            call = 'let r = %s; print("= {show_%s(r)}")' % (call, s.gives.lower())
        else:
            head += ')'
        tops = ''.join('{show_%s(%s)}' % (t.lower(), name) for name, t in TOPS.items())
        return ('export fn t_%d() { begin(); for g, k in [true, false] { %s%s%s; print("%s") } } '
                'fn f_%d(g: bool, k: int%s { %s }'
                % (s.k, test, call, end, tops, s.k, head, written(s.body)))

    # ---- names and places ----
    def new(s, t=None, var=False):
        s.made += 1
        if t:
            s.names[-1]['v%d' % s.made] = t, var
        return 'v%d' % s.made

    def mine(s, only_vars=False):
        return [(name, t) for names in s.names for name, (t, var) in names.items()
                if var or not only_vars]

    def place(s, wanted, to_change=False):              # mostly below one of the last names
        mine = s.mine(to_change)
        last = mine[-4:] if s.only or R.random() < .55 else []
        return somewhere(last, wanted) or somewhere(mine + [*TOPS.items()], wanted)

    # ---- values. deep: how many more may stand inside ----
    def number(s, deep):
        r = R.random()
        if deep <= 0 or r < .2:
            return str(R.randrange(9))
        if r < .5:
            return s.place('L') + R.choice(['[0]', '.count'])
        if r < .6:
            return '(%s).count' % s.value(R.choice('LTR'), deep - 1)
        if r < .7:
            return 'sum(%s)' % s.value('L', deep - 1)
        if r < .85:
            return s.index(deep)
        return '%s + %s' % (s.number(deep - 1), s.number(deep - 1))

    def index(s, deep):         # 0 or 1, and on the way there it may change something
        r = R.random()
        if deep <= 0 or r < .6:
            return R.choice('01')
        if r < .8:
            t = R.choice('LTRBFNDMK')
            return 'go_%s(&%s)' % (t.lower(), s.place(t, True))
        if r < .86:
            return 'on(%s) ? 1 : 0' % s.number(deep - 1)
        return 'go_%s(%s)' % (R.choice([*TOPS, 'deep']), R.choice('01'))

    def yes(s, deep=1):
        return R.choice(['g', '!g', 'on(k)', 'kept[0].count == 1', 'on(%s)' % s.number(deep),
                         '%s == %s' % (s.place('T'), s.place('T')), '5 in %s' % s.place('L')])

    def value(s, t, deep):
        def v(u):
            return s.value(u, deep - 1)
        if t == 'I':
            return s.number(deep)
        r = R.random()
        if deep <= 0 or r < .45:
            return s.place(t)
        if r < .7:
            return '(%s ? %s : %s)' % (s.yes(deep - 1), v(t), v(t))
        if r < .78:
            return 'same_%s(%s)' % (t.lower(), v(t))
        return R.choice(dict(
            L=['[%s, %s]' % (v('I'), v('I')), 'row(%s)' % v('I'), 'first_l(%s, 1)' % v('R'),
               'egg_l(%s, %s)' % (v('F'), s.yes(deep - 1)), '[x_ + 1 for x_ in %s]' % v('L'),
               '%s[0..1]' % s.place('L'), '%s + %s' % (v('L'), v('L')), 'reversed(%s)' % v('L'),
               'pick(.9, %s)' % v('R'), '%s.eggs' % v('B'), 'way_l(same_l, %s)' % v('L'),
               'same_l(%s)' % v('X'), '%s[0..2]' % v('X')],
            X=['three_of(%s)' % v('I'), 'same_x([%s, %s, %s])' % (v('I'), v('I'), v('I')),
               '%s.three' % v('N')],
            R=['[%s, %s]' % (v('L'), v('L')), 'rows_of(%s)' % v('I'), '%s[0..2]' % s.place('R'),
               '[y_ + %s for y_ in %s]' % (v('L'), v('R')), '[y_ for y_ in %s]' % v('R'),
               '%s + %s' % (v('R'), v('R'))],
            T=['"fixed"', 'name_of(%s)' % v('I'), '"{%s}|{%s}"' % (s.place('T'), v('I')),
               '%s[0..2]' % s.place('T'), 'join([%s, %s], "+")' % (v('T'), v('T')),
               '%s.name' % v('B')],
            B=['Bird(%s, %s)' % (v('T'), v('L')), 'bird_of(%s)' % v('I'), 'Bird(%s)' % v('T')],
            F=['[%s, %s]' % (v('B'), v('B')), '[z_ for z_ in %s]' % v('F'),
               '%s + %s' % (v('F'), v('F'))],
            D=['by_of(%s)' % v('I'), '%s.by' % v('N')],
            N=['nest_of(%s)' % v('I'),
               'Nest(%s, %s, %s, %s, [1, 2])' % (v('R'), v('R'), v('F'), v('T')),
               'Nest(%s, [], %s, "", %s, %s)' % (v('R'), v('F'), v('L'), v('D'))],
            M=['[%s, %s]' % (v('N'), v('N')), '%s.nests' % v('K')],
            K=['Tree(%s, %s, %s)' % (v('N'), v('M'), v('L'))])[t])

    def about(s, look, t, wanted):      # a value for which one needs this look, a t
        names, s.names, s.only = s.names, [{look: (t, False)}], True
        for _ in range(99):
            v = s.value(wanted, R.choice([0, 1, 1, 2]))
            if look in v:
                break
        s.names, s.only = names, False
        return v

    # ---- statements. deep: how many more blocks may stand inside ----
    def block(s, count, deep, names={}):
        s.names.append(dict(names))
        all = [s.statement(deep) for _ in range(count)]
        s.names.pop()
        return all

    def leave(s):
        return ['return ', s.place(s.gives)] if s.gives else ['return']

    def shown(s):
        t = R.choice('LLXRTBFDNMK')
        mine = [(name, u) for name, u in s.mine() if u != 'I']
        v, t = R.choice(mine) if mine and R.random() < .7 else (s.value(t, 1), t)
        return '{show_%s(%s)}' % (t.lower(), v)

    def statement(s, deep):
        r = R.random()
        if r < .25:
            return s.look_and_change()
        if r < .30:
            return s.value_from_a_block()
        if r < .35:
            return s.what_may_be_missing()
        if r < .53:
            t = R.choice('LLLXRRTTBBFDNMK')
            var = R.random() < .2
            v = s.value(t, R.choice([1, 1, 2]))         # before there is the name
            return ['%s %s = %s' % ('var' if var else 'let', s.new(t, var), v)]
        if r < .68:
            t = R.choice('LLLXRTTBBFDNMI')
            to = s.place(t, True)
            if '[' in to and R.random() < .5:           # there may be no second number
                to = with_index(to, s.index(1) if t != 'I' else 'go_%s(0)' % R.choice([*TOPS]))
            grows = t in 'LRTFMI' and s.loops < 2 and R.random() < .25
            return ['%s %s %s' % (to, '+=' if grows else '=', s.value(t, R.choice([1, 1, 2])))]
        if r < .74:
            return ['let _ = %s + 0' % s.index(2)]
        if r < .85 or deep <= 0:
            return ['print("%s")' % ' '.join(s.shown() for _ in range(R.choice([1, 1, 2])))]
        if r < .91:
            inner = s.block(R.randrange(1, 4), deep - 1)
            if R.random() < .5:
                inner.append(R.choice([s.leave()] + [['break'], ['continue']] * (s.loops > 0)))
            other = [' else ', s.block(2, deep - 1)] if R.random() < .4 else []
            return ['if %s ' % s.yes(), inner, *other]
        s.loops += 1
        if r < .97:
            t = R.choice('RRFLXDM')
            over, e = s.value(t, 1), s.new()
            inner = s.block(R.randrange(1, 5), deep - 1, {e: (ITEM[t], False)})
            enough = 'if i_%s %s { break }' % (e, '> 1' if t != 'D' else '== "b"')
            loop = ['for %s, i_%s in %s ' % (e, e, over), inner + [[enough]]]
        else:
            loop = ['for %s in 0..2 ' % s.new(), s.block(R.randrange(2, 5), deep - 1)]
        s.loops -= 1
        return loop

    def value_from_a_block(s):
        t = R.choice('LLTRB')
        outside, s.loops, s.gives = (s.loops, s.gives), 0, t
        s.names.append({})
        inner = [s.statement(0) for _ in range(R.randrange(1, 4))]
        if R.random() < .5:
            inner.append(['if %s ' % s.yes(), [['return ', s.value(t, 1)]]])
        inner.append(['return ', s.value(t, 1)])
        s.names.pop()
        s.loops, s.gives = outside
        return ['let %s = ' % s.new(t), inner]

    def what_may_be_missing(s):
        key, table = R.choice(['"a"', '"b"', s.place('T')]), s.place('D')
        if R.random() < .4:
            return ['%s[%s] = %s' % (s.place('D', True), key, s.value('L', 1))]
        v = R.choice(['%s[%s]' % (table, key), 'take(%s, %s)' % (s.value('D', 1), key),
                      'some_l(%s, %s)' % (s.yes(), s.value('L', R.choice([1, 2]))),
                      '%s[(%s ? %s : %s)]' % (table, s.yes(), key, s.value('T', 1))])
        end = [['print(why)'], s.leave()]               # before there is the name
        return ['let %s = %s else why ' % (s.new('L'), v), end]

    # ---- what all this is for: somebody looks at a place, it changes, the look is needed yet ----
    def look_and_change(s):
        t = R.choice('LLLTTRBFDX')
        mine = [(name, u) for name, u in s.mine(True) if below(u, t)]
        tops = [(name, u) for name, u in TOPS.items() if below(u, t)]
        root, u = R.choice(mine if mine and R.random() < .4 else tops)
        place = somewhere([(root, u)], t)
        go = 'go_%s(%s)' % ((root, R.choice('01')) if root in TOPS else (u.lower(), '&' + root))
        if root in TOPS and R.random() < .3:            # C may call back, too
            go = R.choice(['does(go_%s, 1)', 'ask_back(go_%s, 1)', 'asks(go_%s, 1)']) % root
        change = [R.choice(['let _ = %s + 0' % go] * 2 + ['%s = %s' % (place, s.other(t)),
                                                          '%s = %s' % (root, NEW[u])])]
        s.names.append({})
        all, look = s.look(place, t)
        need = s.need(look, t)
        if R.random() < .2:
            all.append(s.statement(0))
        w = R.choice('LTB') if t != 'D' else 'D'
        to = somewhere([(name, x) for name, x in TOPS.items() if name != root], w, '[')
        r = R.random()
        if r < .15 and to:      # an index on the left changes it
            all.append(['%s = %s' % (with_index(to, go), s.about(look, t, w))])
        elif r < .30:           # the new value needs it, and may change it, too
            around = R.choice([(place, t), (root, u)])
            if around[1] in 'LRTFM' and R.random() < .3:
                v = s.longer(*around, look, t)
            else:
                v = s.about(look, t, around[1])
                if around[1] in 'LT' and R.random() < .5:
                    v = 'with_%s(%s, %s)' % (around[1].lower(), v, go)
            all.append(['%s = %s' % (around[0], v)])
        elif r < .40 and t in ITEM:                     # a loop goes over it
            e, over = s.new(), R.choice([look, s.either(place, t)])
            shown = e if ITEM[t] == 'I' else 'show_%s(%s)' % (ITEM[t].lower(), e)
            all.append(['for %s in %s ' % (e, over), [change, ['print("{%s}")' % shown]]])
        elif r < .50:           # it changes behind the place that needs it, which comes once more
            all.append(['for %s in 0..2 ' % s.new(), [need, change]])
        else:
            all.append(['if %s ' % s.yes(), [change]] if R.random() < .2 else change)
            if R.random() < .2:
                all.append(s.statement(0))
            all.append(need)
        s.names.pop()
        return ['if k >= 0 ', all]

    def look(s, place, t):      # statements, and by which name or value one sees the place then
        all = []
        if R.random() < .3 and re.search(r'[.\[]', place):              # what it lies in, first
            at = R.choice([m.start() for m in re.finditer(r'[.\[]', place)])
            all.append(['let %s = %s' % (s.new(), place[:at])])
            place = 'v%d%s' % (s.made, place[at:])
        look = R.choice([place, place, s.either(place, t), s.either(place, t, s.place(t))])
        for more in .85, .4:                                            # a let, and a let of that
            if R.random() < more:
                all.append(['let %s = %s' % (s.new(t), look)])
                look = 'v%d' % s.made
                if R.random() < .4:
                    look = s.either(look, t)
        return all, look

    def either(s, look, t, other=None):
        sides = [look, other or s.other(t)]
        R.shuffle(sides)
        return '(%s ? %s : %s)' % (s.yes(0), *sides)

    def longer(s, place, u, look, t):   # the place and more, for which one needs the look at it
        if u == 'T':
            return '"{%s}, {%s}"' % (place, s.about(look, t, u))
        if R.random() < .3:
            return '%s + %s' % (place, s.about(look, t, u))
        return '%s + [%s, %s]' % (place, *(s.about(look, t, ITEM[u]) for _ in range(2)))

    def other(s, t):
        return NEW[t] if R.random() < .7 else s.value(t, 1)

    def need(s, look, t):
        w = R.choice([t, t, t, *'LTRB']) if t != 'D' else 'D'       # of a table one gets no part
        v = s.about(look, t, w)
        print_ = ['print("{show_%s(%s)}")' % (w.lower(), v)]
        kept = 'let e_ = [%s, %s]; print("{e_.count}{show_%s(e_[0])}")' % (v, s.other(w), w.lower())
        return R.choice([
            print_, print_, ['if %s ' % s.yes(), [print_]], ['for i_ in 0..2 ', [print_]], [kept],
            ['for e_ in %s ' % s.about(look, t, 'L' if t != 'D' else 'D'), [
                ['print("{%s}")' % ('e_' if t != 'D' else 'show_l(e_)')]]]])


def written(block):
    return '; '.join(''.join(p if isinstance(p, str) else '{ %s }' % written(p) for p in statement)
                     for statement in block)


# ---- the compilers ------------------------------------------------------------------------------
Voice = collections.namedtuple('Voice', 'name compiler own cc')     # own: Onda's own files
CHECKED = '-fsanitize=address,undefined -fno-sanitize-recover=undefined'.split()


def cannot(why):
    print('random: ' + why, file=sys.stderr)
    sys.exit(2)


def run(folder, *words, seconds=600):           # of work, for each process
    def limit():
        resource.setrlimit(resource.RLIMIT_CPU, (seconds, seconds))
    p = subprocess.run(words, cwd=folder, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                       preexec_fn=limit)
    return p.returncode, p.stdout.decode(errors='replace')


def c_compilers(tmp):
    ccs = [[cc] for cc in ('clang', 'gcc') if shutil.which(cc)]     # clang's checkers are quicker
    if len(ccs) > 1 and 'clang' in run(tmp, 'gcc', '--version')[1].lower():
        ccs.pop()               # a Mac: both are one
    # The first builds with the checkers. On Linux clang can be there without them: they are a package of their own
    ccs = ccs or [['cc']]
    with open(tmp + '/checkers.c', 'w') as file:
        file.write('int main(void) { return 0; }\n')
    said = ''
    for cc in ccs:
        status, why = run(tmp, *cc, *CHECKED, 'checkers.c', '-o', 'checkers')
        if not status:
            return [cc] + [other for other in ccs if other != cc]
        said += why
    cannot('no C compiler here has the checkers for memory and undefined C (Debian, Ubuntu: '
           'libclang-rt-dev, or gcc):\n' + said)


def set_up(tmp):                # all who are asked
    def compiler(name, c, glue, own):
        with open(REPO + '/tests/strict.flags') as file:
            strict = file.read().split()
        status, said = run(tmp, *ccs[0], '-std=gnu11', *strict, '-O0', '-w', '-include', c, glue,
                           '-I', own, '-o', name, '-lm')
        if status:
            cannot('cc does not take the compiler "%s": %s' % (name, said))
        return '%s/%s' % (tmp, name)

    ccs = c_compilers(tmp)
    here, own = REPO + '/bin/onda-language', REPO + '/language/own'
    voices = [Voice('looks', here, own, ccs[0] + CHECKED)]
    voices += [Voice('again', here, own, cc) for cc in ccs[1:]]

    # Who copies: three functions of the compiler say no at once. It does not take lines that are
    # never reached, hence the condition.
    shutil.copytree(REPO + '/language/compiler', tmp + '/compiler')
    for name, function, number in [('write_looks', 'c_can_look(b, l: int)', 'b'),
                                   ('write_looks', 'c_is_looked_at(k: int)', 'k'),
                                   ('write_values', 'c_shows_one(n: int)', 'n')]:
        path, head = '%s/compiler/%s.onda' % (tmp, name), 'fn %s -> bool {\n' % function
        with open(path, encoding='utf-8') as file:
            text = file.read()
        if text.count(head) != 1:
            cannot('%s.onda has no more: %s' % (name, head))
        with open(path, 'w', encoding='utf-8') as file:
            file.write(text.replace(head, '%s  if %s >= 0 { return false }\n' % (head, number)))
    files = sorted(f for f in os.listdir(tmp + '/compiler') if f.endswith('.onda'))
    status, said = run(tmp + '/compiler', here, 'system', own, '../copies.c', *files)
    if status:
        cannot('the compiler that copies does not come about: ' + said)
    program = compiler('copies', 'copies.c', 'compiler/glue.c', own)
    voices.append(Voice('copies', program, own, ccs[0]))

    old = os.environ.get('ONDA_OLD')
    if old:
        old = os.path.abspath(old)
        if not os.access(old + '/bin/onda-language', os.X_OK):
            cannot('there is no %s/bin/onda-language' % old)
        voices.append(Voice('old', old + '/bin/onda-language', old + '/language/own', ccs[0]))
        return voices
    p = subprocess.run(['git', '-C', REPO, 'archive', 'main', 'language'], stdout=subprocess.PIPE,
                       stderr=subprocess.DEVNULL)
    if p.returncode:
        print('random: no branch main here, no older compiler is asked. ONDA_OLD=FOLDER names one')
        return voices
    tarfile.open(fileobj=io.BytesIO(p.stdout)).extractall(tmp + '/main', filter='data')
    seed = 'language/seed/onda-language.c'
    if filecmp.cmp('%s/main/%s' % (tmp, seed), '%s/%s' % (REPO, seed), shallow=False):
        print('random: main has this compiler, no older one is asked. ONDA_OLD=FOLDER names one')
        return voices
    own = tmp + '/main/language/own'
    old = compiler('old', 'main/' + seed, 'main/language/seed/glue.c', own)
    return voices + [Voice('old', old, own, ccs[0])]


class Fault(Exception):         # among: functions of which one has it; voice: who says otherwise
    def __init__(s, what, among, voice):
        s.what, s.among, s.voice = what, among, voice


class TooFew(Fault):
    pass


def translate(voice, folder, functions, left, head=HEAD, options=()):
    """Into folder/out.c. Gives those functions that the compiler takes."""
    texts = [f.text() + '\n' for f in functions]
    whose = [f for f, t in zip(functions, texts) for _ in range(t.count('\n'))]
    first = head.count('\n') + 1
    while True:                 # who is not left has empty lines: so all name the same lines
        with open(folder + '/made_up.onda', 'w', encoding='utf-8') as file:
            file.write(head + ''.join(t if f in left else '\n' * t.count('\n')
                                      for f, t in zip(functions, texts)))
        status, said = run(folder, voice.compiler, 'system', *options, voice.own, 'out.c',
                           'made_up.onda')
        if status == 0:
            return left
        wrong = re.findall(r'(?m)^made_up\.onda:(\d+):', said)
        for more in re.findall(r'(?m)^ *the same in (.*)', said):
            wrong += re.findall(r'\d+', more)
        wrong = {int(n) - first for n in wrong}
        if status != 1 or not wrong or min(wrong) < 0:
            said = '%s: the compiler ends with %s: %s' % (voice.name, status, said[:900])
            raise Fault(said, left, voice)
        wrong = [whose[n] for n in wrong]
        left = [f for f in left if f not in wrong]


def printed(voice, folder, functions, tests=lambda f: [f.k]):       # by the number of each test
    with open(folder + '/tests.inc', 'w') as file:
        file.write(''.join('X(t_%d)\n' % k for f in functions for k in tests(f)))
    status, said = run(folder, voice.cc[0], '-O0', *voice.cc[1:], '-std=gnu11', '-w',
                       '-I', voice.own, '-I', '.', 'out.c',
                       REPO + '/tests/language/programs/driver.c', '-o', 'run', '-lm')
    if status:
        raise Fault('%s: cc refuses the C: %s' % (voice.name, said[:900]), functions, voice)
    # memory that is gone can hold a list without an end
    parts = re.split(r'(?m)^== t_(\d+)\n', run(folder, './run', seconds=5)[1])[1:]
    return dict(zip(map(int, parts[::2]), parts[1::2]))


def trouble(said):              # what the checkers for memory and undefined C say, or nothing
    told = re.search('.*(Sanitizer|runtime error|ended by signal).*', said)
    return re.sub(r'==\d+==| on (unknown )?address .*', '', told[0])[:300] if told else ''


def compare(functions, folder, voices):         # how many functions, and how many `old` takes, too
    left, taken = functions, {}
    for v in voices:
        os.makedirs('%s/%s' % (folder, v.name), exist_ok=True)
        taken[v.name] = translate(v, '%s/%s' % (folder, v.name), functions, left)
        if v.name != 'old':
            left = taken[v.name]
    if len(left) < min(LEAST, len(functions)):
        raise TooFew('%d of %d functions are taken' % (len(left), len(functions)), [], voices[0])
    mine = printed(voices[0], folder + '/looks', left)
    for f in left:
        told = trouble(mine.get(f.k, 'runtime error: it has not run'))
        if told:
            raise Fault('looks: ' + told, [f], voices[0])
    for v in voices[1:]:
        said = printed(v, '%s/%s' % (folder, v.name), taken[v.name]) if taken[v.name] else {}
        for f in taken[v.name]:
            if f not in left:
                continue
            a, b = mine[f.k], said.get(f.k, 'nothing')
            if v.name == 'old':                 # it may tell a stop in other words
                a, b = (re.sub(r'(?m)^(made_up\.onda:\d+:).*', r'\1', x) for x in (a, b))
            if a != b:
                raise Fault(difference(a, v.name, b), [f], v)
    return len(left), len(taken.get('old', []))


def difference(mine, name, other, me='looks'):  # what stands round the first letter that differs
    lines = itertools.zip_longest(mine.split('\n'), other.split('\n'), fillvalue='nothing more')
    for a, b in lines:
        if a != b:
            at = max(len(os.path.commonprefix([a, b])) - 40, 0)
            return '%s prints ... %s\n%s prints ... %s' % (me, a[at:at + 200], name, b[at:at + 200])


# ---- a fault, cut down --------------------------------------------------------------------------
def fault_of(functions, folder, voices, compare):
    try:
        compare(functions, folder, voices)
    except TooFew:
        return None
    except Fault as fault:
        return fault


def blocks(block):
    yield block
    for statement in block:
        for part in statement:
            if isinstance(part, list):
                yield from blocks(part)


def cut_down(fault, folder, looks, compare):    # one function without what the fault does not need
    voices, some = [looks] + [fault.voice] * (fault.voice != looks), fault.among
    while len(some) > 1:
        half = some[:len(some) // 2]
        some = half if fault_of(half, folder, voices, compare) else some[len(half):]
    f, goes_on = some[0], True
    while goes_on:
        goes_on = False
        for block in blocks(f.body):
            for i in reversed(range(len(block))):
                was = block[:]
                inside = [x for part in was[i] if isinstance(part, list) for x in part]
                for instead in [[], inside] if inside else [[]]:
                    block[i:i + 1] = instead
                    found = fault_of([f], folder, voices, compare)
                    if found:
                        fault, goes_on = found, True
                        break
                    block[:] = was
    return f, fault


def made_up(seed):
    R.seed(seed)
    return [Function(k) for k in range(FUNCTIONS)]


def ask(tmp, voices, made_up, compare, seed):   # how many functions are good, and what is wrong
    with tempfile.TemporaryDirectory(dir=tmp) as folder:
        try:
            return compare(made_up(seed), folder, voices), ''
        except Fault as fault:
            return (0, 0), fault.what


def show(tmp, voices, made_up, compare, seed, head, name):      # what is wrong, in few words
    with tempfile.TemporaryDirectory(dir=tmp) as folder:
        fault = fault_of(made_up(seed), folder, voices, compare)
        if not fault:
            return
        f, fault = cut_down(fault, folder, voices[0], compare)
    path = '%s/build/random/%s%d.onda' % (REPO, name.replace(' ', '-'), seed)
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, 'w', encoding='utf-8') as file:
        file.write(head + f.text() + '\n')
    print('\nSeed %d, cut down: %s\n%s\n%s\n' % (seed, path, f.text(), fault.what))


def many(set_up, made_up, compare, head, name, sum_up):     # the seeds of the command line
    first, count, jobs = (int(x) for x in sys.argv[1:])
    started, seeds, bad, good, more = time.time(), range(first, first + count), [], 0, 0
    os.environ['ASAN_OPTIONS'] = 'hard_rss_limit_mb=700'
    with tempfile.TemporaryDirectory(dir=REPO + '/build', prefix='random.') as tmp:
        voices = set_up(tmp)
        with concurrent.futures.ProcessPoolExecutor(jobs) as pool:
            answers = pool.map(functools.partial(ask, tmp, voices, made_up, compare), seeds)
            for n, (counts, what) in zip(seeds, answers):
                good, more = good + counts[0], more + counts[1]
                if what:
                    bad.append(n)
                    print('FAILED: %sseed %d: %s' % (name, n, what), flush=True)
        if bad:                         # the others: tests/random.sh SEED 1
            show(tmp, voices, made_up, compare, bad[0], head, name)
    words, is_enough = sum_up(good, more, count - len(bad))
    print('random: %d seeds, %d failed; %s; %d s with %d at a time'
          % (count, len(bad), words, time.time() - started, jobs))
    sys.exit(bool(bad) or not is_enough)


def sum_up(good, known, _):
    return '%d functions good, %d of them with the older compiler, too' % (good, known), True


if __name__ == '__main__':
    many(set_up, made_up, compare, HEAD, '', sum_up)
