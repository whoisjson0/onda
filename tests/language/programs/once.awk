# once.awk: writes from once.txt a test file as tests/language.sh reads it. of=N part=K: every N-th template from the K-th
# on. few=1: of each template the mixtures with calls only, with one call, and with variables and calls in turn, all as
# one test; else all mixtures, of long templates 81, and a test for each template.
BEGIN {
  kinds = split("i f b v t l w p x y", kind, " "); most = 5
  type["i"] = "int"; zero["i"] = 0; spoilt["i"] = "%s - 99"
  type["f"] = "float"; zero["f"] = 0; spoilt["f"] = "%s - 99"
  type["b"] = "bool"; zero["b"] = "false"; spoilt["b"] = "!%s"
  type["v"] = "vec3"; zero["v"] = "(0, 0, 0)"; spoilt["v"] = "%s - (9, 9, 9)"
  type["t"] = "text"; zero["t"] = "\"\""; type["p"] = "Pair"; zero["p"] = "Pair()"
  type["l"] = "[int]"; zero["l"] = "[]"; type["w"] = "[text]"; zero["w"] = "[]"
  type["x"] = "[int; 3]"; zero["x"] = "[0, 0, 0]"; type["y"] = "[text; 2]"; zero["y"] = "[\"\", \"\"]"
  look["l"] = look["w"] = ".count"; look["p"] = ".s"; look["x"] = look["y"] = "[0]"
}
/^#/ || /^$/ { next }
/^[a-z]/ {
  name = $1; sub(/:$/, "", name); lines = 0
  asked = $0; if (!sub(/^[^:]*: */, "", asked)) asked = ""
  next
}
name == "common" { print substr($0, 3); next }
/^  = / {
  if (++templates == 1) write_common()
  if ((templates - 1) % of == part - 1) write_template(substr($0, 5))
  next
}
{ line[++lines] = substr($0, 3) }

function write_common(   j, k, c) {                        # the variables, what spoils them, and the calls
  for (j = 1; j <= kinds; j++)
    for (k = 1; k <= most; k++) print "var " kind[j] k ": " type[kind[j]] " = " zero[kind[j]]
  printf "fn look_at_all() -> text = \""
  for (j = 1; j <= kinds; j++) for (k = 1; k <= most; k++) printf "{%s%d%s}", kind[j], k, look[kind[j]]
  print "\""
  print "fn spoil(k: int) {"
  for (k = 1; k <= most; k++) {
    printf "  if k > %d { ", k
    for (j = 1; j <= kinds; j++) if (kind[j] in spoilt) {
      c = kind[j] k; printf "%s%s = " spoilt[kind[j]], (j > 1 ? "; " : ""), c, c
    }
    print " }"
  }
  print "}"
  for (j = 1; j <= kinds; j++) {
    c = kind[j]; print "fn n" c "(k: int, v: " type[c] ") -> " type[c] " { note(k); return v }"
  }
}
function write_template(shown,   i, j, k, n, all, total, digits, holes, part_, done) {
  holes = 0
  for (i = 1; i <= lines; i++) {
    n = split(line[i], part_, "$")
    for (j = 2; j <= n; j += 2) {
      holes++; number[holes] = holes
      if (part_[j] ~ /^[0-9]/) { number[holes] = substr(part_[j], 1, 1); part_[j] = substr(part_[j], 2) }
      letter[holes] = substr(part_[j], 1, 1); value[holes] = substr(part_[j], 3)
    }
  }
  total = 3 ^ holes; expected = ""; calls = ""; count = 0
  if (few) {
    write_mixture(repeated("2", holes), holes, shown, done)
    for (k = 1; k <= holes; k++)
      write_mixture(repeated("0", k - 1) "2" repeated("0", holes - k), holes, shown, done)
    write_mixture(substr("1212121212", 1, holes), holes, shown, done)
    write_mixture(substr("2121212121", 1, holes), holes, shown, done)
  } else for (k = 0; k < (total > 81 ? 81 : total); k++) {
    n = total <= 81 ? k : k == 80 ? total - 1 : k * 37 % total; digits = ""
    for (j = 1; j <= holes; j++) { digits = digits n % 3; n = int(n / 3) }
    write_mixture(digits, holes, shown, done)
  }
  if (!few) { printf "%sexport fn once_%s() {%s\n}\n", expected, name, calls; return }
  printf "fn once_%s() {%s\n}\n", name, calls
  all_expected = all_expected expected; all_calls = all_calls "\n  once_" name "()"
}
END { if (few) printf "%sexport fn all_of_them() {%s\n}\n", all_expected, all_calls }
function repeated(s, n,   out) { while (n-- > 0) out = out s; return out }
function write_mixture(digits, holes, shown, done,
                       i, j, k, n, p, q, f, own, begin, body, noted, is_said, part_, want) {
  if (digits in done) return
  done[digits]; own = name "_" digits; begin = "  begin(\"" name " " digits "\")"; p = 0; is_said = 0
  for (i = 1; i <= lines; i++) {
    n = split(line[i], part_, "$"); f = part_[1]
    for (j = 2; j <= n; j += 2) {
      q = substr(digits, ++p, 1)
      if (q == 1) { begin = begin "; " letter[p] number[p] " = " value[p]; f = f letter[p] number[p] }
      else f = f (q == 0 ? value[p] : "n" letter[p] "(" number[p] ", " value[p] ")")
      is_call[number[p]] = q == 2; f = f part_[j + 1]
    }
    gsub(/r_N/, "r_" own, f)
    if (f ~ /^fn /) { print f; continue }
    if (f ~ /show\(/) is_said = 1
    body = body "  " f "\n"
  }
  if (!is_said) { sub(/^  /, "  let shown = ", body); body = body "  show(\"{shown}\")\n" }
  print "fn " own "() {\n" begin "\n" body "}"
  n = split(asked, want, " ")
  if (!n) for (n = holes; k < n; want[k] = k) k++
  for (k = 1; k <= n; k++) if (is_call[want[k]]) noted = noted " " want[k]
  expected = expected "// = " name " " digits ": " shown " |" noted "\n"
  calls = calls (count++ % 5 ? "; " : "\n  ") own "()"
}
