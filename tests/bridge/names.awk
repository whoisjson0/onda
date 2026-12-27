# Writes a film that has a thing of its own for each word it reads, all of one kind, and a paint
# function whose answers need every one of them. The word on line 8 makes line 8 of the film, so
# that a complaint about a line is one about a word. bridge.sh gives it the words it finds in what
# the bridge writes.
#
#   awk -v kind=table -f names.awk WORDS > film.c      -v check=1: for cc -fsyntax-only, which looks
#                                                      into a static function only if it is used
BEGIN {
  printf "#include \"onda.h\"\n#include <stdio.h>\n#include <stdlib.h>\n#include <string.h>\n" > top
  print "typedef struct { uint8_t r, g, b; } The_rgb;" > top
  print "static const The_rgb the_rows[] = {{1, 2, 3}, {4, 5, 6}};" > top
  print "static const int the_list[] = {5, 6, 7};\nstatic int the_now;" > top
  printf "#include \"%s\"\n", top
}
function line(before, body, parameter) {
  printf "%s static int ask_%d(int %s) { %s }", before, NR, parameter ? parameter : "the_i", body
  if (check)
    printf " int use_%d(void) { return ask_%d(1); }", NR, NR
  print ""
}
function uses(n) { # in ways for which the bridge adds something of its own
  return "const int *the_p = the_list + (" n " & 1); return the_rows[" n " & 1].b + " \
         "the_now % (" n " + 1) + abs(" n ") + *the_p;"
}
{ n = $1; numbers = "{{1, " NR "}, {2, 5}};"; rows = "tab_" NR "[the_i & 1]" }
NR == 1 { next } # the line of the #include
kind == "table" {
  line("static const The_rgb " n "[] = {{1, 2, " NR % 250 "}, {4, 5, " NR % 199 "}};",
       "return " n "[the_i & 1].b;")
}
kind == "inner" {
  line("", "static const The_rgb " n "[] = {{1, 2, " NR % 250 "}, {4, 5, " NR % 199 "}}; " \
       "return " n "[the_i & 1].b;")
}
kind == "value" || kind == "global" {
  line((kind == "value" ? "static " : "") "int " n "; static void set_" NR "(void) { " n " = " \
       NR * 3 "; }", "return " n " + the_i;")
}
kind == "type" {
  line("typedef struct { uint8_t the_a; int the_b; } " n "; static const " n " tab_" NR "[] = " \
       numbers, "const " n " *the_p = &" rows "; return the_p->the_b;")
}
kind == "struct" {
  line("struct " n " { uint8_t the_a; int the_b; }; static const struct " n " tab_" NR "[] = " \
       numbers, "return " rows ".the_b;")
}
kind == "function" {
  line("static int " n "(int the_i) { return the_i * " NR "; }", "return " n "(the_i) + 1;")
}
kind == "enum" {
  line("enum { " n " = " NR " }; static const struct { uint8_t the_a; int the_b; } tab_" NR \
       "[] = {{1, " n "}, {2, 5}};", "return " rows ".the_b + " n ";")
}
kind == "field" {
  line("static const struct { uint8_t the_a; int " n "; } tab_" NR "[] = " numbers,
       "return " rows "." n ";")
}
kind == "parameter" { line("", uses(n), n) }
kind == "local" { line("", "int " n " = the_i; " uses(n)) }
END {
  print "static int the_all(int the_which, int the_i) {\n  switch (the_which) {"
  for (i = 2; i <= NR; i++)
    print "  case " i ": return ask_" i "(the_i);"
  print "  }\n  return 0;\n}"
  print "static V the_paint(const Frame *f, Spot *s) {"
  print "  unsigned h = 0;\n  int from = s->id % 100 * " int(NR / 100) + 1 ";"
  print "  for (int k = from; k < from + " int(NR / 100) + 1 "; k++)"
  print "    h = h * 31u + (unsigned)the_all(k, s->id / 100);"
  print "  return v3(h & 4095, h >> 12 & 4095, h >> 24);\n}"
  print "static void the_begin(Frame *f) {\n  the_now = 1000;"
  for (i = 2; i <= NR && (kind == "value" || kind == "global"); i++)
    print "  set_" i "();"
  print "}\nstatic void the_scene(Frame *f) { camera(f, v3(0, 5, -20), v3(0, 0, 0), 45, 0, 0); }"
  print "static const Look the_looks[] = {{.haze = {1, 1, 1}}};"
  print "static const Material the_materials[] = {[GROUND] = {\"ground\", .paint = the_paint}};"
  print "static const Shot the_shots[] = {{1, the_scene, \"one\"}};"
  print "const Film film = {.shots = the_shots, .n_shots = 1, .looks = the_looks, .n_looks = 1,"
  print "                   .begin = the_begin, .materials = the_materials,"
  print "                   .n_materials = COUNT(the_materials)};"
}
