# expected.awk: what the tests of a .onda file must print, from the comments in front of each:
#   // = TEXT        a line that is printed
#   // stop +N: TEXT        the program stops in the Nth line of the function (0: its head) and says so
#   // stop in NAME: TEXT   it stops in the line where that function or pass is declared
/^(fn|pass) / { split($2, part, /[(\[]/); declared[part[1]] = FNR }
/^\/\/ stop in / { split($4, part, ":"); at = 0; line_of = declared[part[1]]; said = substr($0, index($0, ": ") + 2); next }
/^\/\/ = / { line[++n] = substr($0, 6); next }
/^\/\/ =$/ { line[++n] = ""; next }
/^\/\/ stop [+-][0-9]+: / { match($0, /[+-][0-9]+/); at = substr($0, RSTART, RLENGTH) + 0; said = substr($0, RSTART + RLENGTH + 2); next }
/^export fn / {
  match($0, /fn [a-z0-9_]+/); print "== " substr($0, RSTART + 3, RLENGTH - 3)
  for (i = 1; i <= n; i++) print line[i]
  if (said != "") { print name ":" (line_of ? line_of : FNR + at) ": " said; print "exit 1" }
  n = 0; said = ""; line_of = 0
}
