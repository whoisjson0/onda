# offered.awk: what a film can use, one name a line: Struct.field, FLAG and function(). Of
# engine/onda.h, or of files in language/own/: there a dial counts as a field of Frame and of Sky,
# a trait as a flag
{ sub(/ *\/\/.*/, ""); in_c = FILENAME ~ /\.h$/ }
/^#/ || goes_on { goes_on = /\\$/; next }         # a macro
{ text = text " " $0 }
function take() {                                 # what match() has found, out of the text
  piece = substr(text, RSTART, RLENGTH)
  text = substr(text, 1, RSTART - 1) " " substr(text, RSTART + RLENGTH)
}
function inside(s) { sub(/^[^{]*\{/, "", s); sub(/\}.*/, "", s); return s }
function fields(of, names,   n, i, name) {        # the last word before each comma
  gsub(/\[[^]]*\]/, "", names); n = split(names, name, ",")
  for (i = 1; i <= n; i++) if (match(name[i], /[A-Za-z_]+ *$/)) {
    name[i] = substr(name[i], RSTART); sub(/ +$/, "", name[i]); print of "." name[i]
  }
}
function of_c(   n, i, item, name) {
  while (match(text, /\(\*[a-z_]+\)\(([^()]|\([^()]*\))*\)/)) { # a pointer to a function: its name
    name = substr(text, RSTART + 2, RLENGTH - 2); sub(/\).*/, "", name)
    text = substr(text, 1, RSTART - 1) name substr(text, RSTART + RLENGTH)
  }
  while (match(text, /struct( [A-Za-z]+)? \{[^{}]*\}( [A-Za-z]+)?;/)) {
    take(); name = piece; sub(/^struct */, "", name); sub(/\{.*\}/, "", name)
    gsub(/[ ;]/, "", name); if (name ~ /^Frame[A-Z]/) sub(/^Frame/, "", name) # FrameFlash is Flash in Onda
    n = split(inside(piece), item, ";"); for (i = 1; i <= n; i++) fields(name, item[i])
  }
  while (match(text, /enum *\{[^{}]*\}/)) {
    take(); n = split(inside(piece), item, ",")
    for (i = 1; i <= n; i++) if (match(item[i], /[A-Z_]+/)) print substr(item[i], RSTART, RLENGTH)
  }
  while (gsub(/\{[^{}]*\}/, ";", text)) ;         # what functions do
  while (match(text, /[a-z_0-9]+\([^()]*\) *;/)) { take(); sub(/\(.*/, "()", piece); print piece }
}
function of_onda(   name, all) {
  while (match(text, /(struct|fields) [A-Z][a-z]* \{[^{}]*\}/)) {
    take(); split(piece, name, " "); all = inside(piece)
    while (match(all, /[a-z_]+(, [a-z_]+)*:/)) {
      piece = substr(all, RSTART, RLENGTH - 1); all = substr(all, RSTART + RLENGTH)
      fields(name[2], piece)
    }
  }
  if (match(text, /enum Trait \{[^{}]*\}/)) {
    take(); all = toupper(inside(piece)); gsub(/[ ,]+/, "\n", all); print substr(all, 2)
  }
  while (match(text, /dial [a-z_]+/)) { take(); fields("Frame", piece); fields("Sky", piece) }
  while (match(text, /(fn|thing) [a-z_]+\(/)) {
    take(); sub(/^[a-z]+ /, "", piece); print piece ")"
  }
}
END { if (in_c) of_c(); else of_onda() }
