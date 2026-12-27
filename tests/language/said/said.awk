# said.awk: reads one of the .txt files here. A program begins with "=== NAME KIND" and ends with
# what the compiler has to say of it: "--- LINE:COLUMN: words", "--- note LINE:COLUMN: words" for a
# remark, or "--- right". Lines count from its first. KIND: T stands at the top of small.onda, W in
# its world, F is a whole film, S a system file.
#   "=== NAME KIND COMMAND" has all that is printed behind it, line for line, and the status.
# COMMAND: check, rated N (fps of onda.conf), explain WORD. "==> NAME.onda" begins another file, the
# first is p.onda; "==> library/rain/a.onda" one of a library beside the film. \xNN is a byte.
#   "@9 let a# = a#+ + 1" is that line nine times: # counts from 0, #+ is one more.
#   -v to=FOLDER      writes each to FOLDER/NUMBER/, with KIND and COMMAND in kind and the names of
#                     its files in files. The folders are there
#   -v from=FOLDER    prints the file again, with what was said now: status, err and out lie there
BEGIN {
  while ((getline line < small) > 0) { beginning = beginning line "\n"; lines++ }
  shot = "shot \"One\" 2s { camera = Camera(from: (0, 2, -9), to: (0, 1, 0)) }\n"
}
/^=== / {
  if (n) finish()
  n++; name = $2; kind = $3; body = ""; command = $4 ($5 ? " " $5 : "")
  before = kind == "F" ? 0 : kind == "S" ? 1 : lines + (kind == "W")
  if (from) print
  next
}
/^--- / { next }
{ body = body $0 "\n"; if (from) print }
END { if (n) finish() }

function finish(   folder, line, i, k, file, text) {
  if (from && command) { tell_all(from "/" n "/"); return }
  if (from) { tell(from "/" n "/"); return }
  folder = to "/" n "/"; print kind, command > (folder "kind"); close(folder "kind")
  k = split(body, line, "\n"); file = "p.onda"
  for (i = 1; i < k; i++)
    if (line[i] ~ /^==> /) { write(folder, file, text); file = substr(line[i], 5); text = "" }
    else text = text (line[i] ~ /^@[0-9]+ / ? repeated(line[i]) : line[i] "\n")
  write(folder, file, text)
  close(folder "files")
}
function write(folder, file, text,   dir) {
  if (file == "p.onda") {
    if (body ~ /^==> /) return
    if (kind == "S") text = "use system\n" text
    if (kind == "W") text = "world {\n" text "}\n"
    if (kind == "T" || kind == "W") text = beginning text (has_shot(body) ? "" : shot)
  }
  if (file ~ /\//) { # of a library: the film's own are named to the compiler, it finds the others
    dir = folder file; sub(/\/[^\/]*$/, "", dir); system("mkdir -p " in_quotes(dir))
  }
  if (file !~ /\// || file ~ /\/example\//) print file > (folder "files")
  printf "%s", text > (folder file); close(folder file)
}
function in_quotes(word) { # for the shell
  gsub(/'/, "'\"'\"'", word)
  return "'" word "'"
}
function repeated(line,   times, i, one, all) {
  times = substr(line, 2) + 0; sub(/^@[0-9]+ /, "", line)
  for (i = 0; i < times; i++) {
    one = line; gsub(/#\+/, i + 1, one); gsub(/#/, i, one)
    all = all one "\n"
  }
  return all
}
function has_shot(text,   all, i, k) { # a shot of its own, not in a comment and not shot.length
  if (name ~ /^shot_/) return 1
  k = split(text, all, "\n")
  for (i = 1; i <= k; i++) {
    sub(/\/\/.*/, "", all[i])
    if ((" " all[i] " ") ~ /[^A-Za-z0-9_]shot[^A-Za-z0-9_.]/) return 1
  }
  return 0
}
function tell(folder,   line, status, words) {
  getline status < (folder "status"); close(folder "status")
  if (status > 1) { print "--- ended with " status; return }
  while ((getline line < (folder "err")) > 0) {
    if (line ~ /^    the same in /) line = "(" substr(line, 5) ")"
    if (line ~ /^ /) continue
    words = words "--- " answer(line) "\n"
  }
  close(folder "err")
  if (status != (words != "")) words = "--- status " status " with these words:\n" words
  if (!status) words = "--- right\n" words
  while ((getline line < (folder "out")) > 0) words = words "--- " answer(line) "\n"
  close(folder "out")
  printf "%s", words
}
function tell_all(folder,   line, status) {
  while ((getline line < (folder "err")) > 0) { look_where(line); print "--- " shifted(elsewhere(line)) }
  while ((getline line < (folder "out")) > 0) { look_where(line); print "--- " shifted(elsewhere(line)) }
  getline status < (folder "status"); print "--- status " status
  close(folder "err"); close(folder "out"); close(folder "status")
}
function answer(line,   note, part) {
  if (sub(/^note: /, "", line)) note = "note "
  if (line ~ /^p\.onda:[0-9]+:[0-9]+: /) {
    split(line, part, ":")
    line = part[2] - before ":" part[3] ":" substr(line, length(part[1] part[2] part[3]) + 4)
    in_first = 1
  } else look_where(line)
  return note shifted(elsewhere(line))
}
function look_where(line) { # is "line 3" one of p.onda? What begins with a blank or ( belongs to the one before
  if (line !~ /^[ (]/) in_first = line !~ /^[a-z_\/]+\.onda:[0-9]+:[0-9]+: / || line ~ /^p\.onda:/
}
function elsewhere(line,   at) { # in Onda's own files lines change with every comment: N
  while (match(line, /onda\/[a-z]+\.onda:[0-9]+/)) {
    at = substr(line, RSTART, RLENGTH); sub(/[0-9]+$/, "N", at)
    line = substr(line, 1, RSTART - 1) at substr(line, RSTART + RLENGTH)
  }
  return line
}
function shifted(line,   done, at) { # "line 12" and "p.onda:12" in the words
  while (match(line, /(p\.onda:|line )[0-9]+/)) {
    at = substr(line, RSTART, RLENGTH)
    done = done substr(line, 1, RSTART - 1)
    line = substr(line, RSTART + RLENGTH)
    if (at !~ /^p/ && (done ~ /[A-Za-z0-9_]$/ || !in_first)) { done = done at; continue } # sunline 5
    match(at, /[0-9]+$/)
    done = done substr(at, 1, RSTART - 1) (substr(at, RSTART) - before)
  }
  return done line
}
