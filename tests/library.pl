# library.pl: what tests/library.sh reads in the files of a library, and what it changes in copies of them.
#
#   heads FILE...         what they export, one a line: thing hut (foot: vec3, size: float = 4)
#   empty FILE...         in place: nothing stands in a world, scenery, over or casters any more
#   mute FILE...          in place: what they export draws nothing. If they draw nothing by themselves, their
#                         functions give 0. Prints "draws", "gives" or "neither"
#   within TEXT FILE...   the film in FILE... with what TEXT declares in the place of what has the same name
#   settings GUIDE HEADS  the settings in the tables of GUIDE that are not as HEADS say
#   together FILE...      one shot with all that stands in the shots there: world, scenery, moods
#   by_night LOOK FILE... each film gets the look night, and at its end its last shot once more with it
#   seen W H A B          of a thousand pixels: how many differ in the two pictures; how many do outside the
#                         worst corner, a third wide and high; how many of A have its commonest colour, nearly
#   dark W H A B C D      how light by night, in thousandths: the thing of its own light by day, the land of
#                         its own, the thing of the land. A: by day, B: without the thing; C, D: by night
use strict;
use warnings;

my $skip = qr/"(?:[^"\\]|\\.)*+"|\/\/[^\n]*+/;                            # a text, a comment
my $round = qr/(\((?:[^()"\/]++|$skip|\/(?!\/)|(?-1))*+\))/;             # ( ... )
my $curly = qr/(\{(?:[^{}"\/]++|$skip|\/(?!\/)|(?-1))*+\})/;             # { ... }

sub text_of { local ($/, @ARGV) = (undef, @_); join "\n", <> }
sub change { # FILE CODE: the text goes through CODE
  my ($file, $code) = @_;
  local $_ = text_of($file);
  $code->();
  open my $out, ">", $file or die "$file: $!\n";
  print $out $_;
  close $out or die "$file: $!\n";
}

sub heads {
  my ($all) = @_; my @heads;
  while ($all =~ /^export\s+(\w+)\s+(\w+(?:\s*,\s*\w+)*)\s*((?:$round)?[^\n{]*)/gm) {
    my ($word, $names, $rest) = ($1, $2, $3);
    $rest =~ s/$skip//g; $rest =~ s/\s+/ /g;
    push @heads, [$word, $_, $rest] for split /\s*,\s*/, $names;
  }
  @heads;
}

sub values_of { # "(from, to: vec3, size: float = 1)": of each its name, type, and what it is without a word
  my ($list) = @_; my (@pieces, @done, @names) = ""; my $deep = 0;
  for my $piece ($list =~ /$skip|[(\[{]|[)\]}]|,|[^"\/()\[\]{},]+|./gs) {
    $deep-- if $piece =~ /^[)\]}]$/;
    if ($piece eq "," && $deep == 1) { push @pieces, "" } elsif ($deep > 0) { $pieces[-1] .= $piece }
    $deep++ if $piece =~ /^[(\[{]$/;
  }
  for (@pieces) {
    next unless /^\s*(\w+)\s*(?::\s*(.*?)\s*(?:=\s*(.*?)\s*)?)?$/s;
    push @names, $1;
    next unless defined $2;
    my ($type, $is) = ($2, $3 // "");
    push @done, map { [$_, $type, $is] } splice @names;
  }
  @done;
}

# ---- without what they draw ---------------------------------------------------------------------
my $drawn = 0;
sub empty {
  s/($skip)|\b(world|scenery|over|casters)\s*$curly/defined $1 ? $1 : do { $drawn++; "$2 { }" }/ge;
}
sub first_of { # TYPE LIST: the first in a list of values that has this type
  my ($type, $list) = @_;
  my ($found) = map { $_->[0] } grep { $_->[1] eq $type } values_of($list);
  $found // "";
}
sub always { # what is true, but the compiler does not know that: it refuses lines that nothing reaches
  my ($list) = @_;
  my $place = first_of("vec3", $list); return "$place.x < 1e30" if $place;
  my $number = first_of("float", $list); return "$number < 1e30" if $number;
  "t >= 0";
}
sub mute_things {
  $drawn += s!^(export\s+thing\s+\w+\s*$round?\s*\{)!$1 . " if " . always($2 // "") . " { return }"!gme;
}
my %none = (vec3 => "(0, 0, 0)", vec2 => "(0, 0)", float => "0", int => "0", bool => "false");
sub without { # HEAD LIST TYPE SIGN: how a function begins that gives nothing; a colour goes out as it came in
  my ($head, $list, $type, $sign) = @_;
  my $none = $type eq "colour" ? first_of("colour", $list) : $none{$type} // "";
  return "$head$sign" if $none eq "";
  $drawn++;
  my $yes = always($list);
  $sign eq "=" ? "$head= $yes ? $none :" : "$head\{ if $yes \{ return $none \}";
}
sub mute_functions {
  s/^(export\s+fn\s+\w+\s*$round\s*->\s*(\w+)\s*)([\{=])/without($1, $2, $3, $4)/gme;
}

# ---- a piece of code in a film ------------------------------------------------------------------
my $first = qr/(?:film|ink|look|material|dial|mood|ground|scenery|world|casters|light|over|shot|pass|use|enum
  |struct|extern|given|export|let|var|fn|thing)\b/x;
sub declarations {
  my ($all) = @_; my @parts = (""); my $deep = 0;
  while ($all =~ /\G($skip|[(\[{]|[)\]}]|[;\n]|[^"\/(\[{)\]};\n]+|.)/gs) {
    my $piece = $1; $parts[-1] .= $piece;
    $deep++ if $piece =~ /^[(\[{]$/;
    $deep-- if $piece =~ /^[)\]}]$/;
    push @parts, "" if $piece =~ /^[;\n]$/ && $deep == 0 && $all =~ /\G(?=[ \t]*$first)/;
  }
  @parts;
}
sub names_in { # DECLARATION: what it says; two that say the same cannot both stand in a film
  my ($part) = @_;
  $part =~ s/^\s*(?:$skip\s*)*(?:export\s+)?//;
  return "$1 $2" if $part =~ /^(shot|look|use)\s*("[^"]*"|\w+)/;
  return $1 if $part =~ /^(film|ground|scenery|world|casters|light|over)\b/;
  my $named = qr/let|var|dial|fn|thing|struct|enum|mood|material|pass/;
  $part =~ /^(?:$named)\s+(\w+(?:\s*,\s*\w+)*)/ ? split /\s*,\s*/, $1 : ();
}
sub within {
  my ($text, @files) = @_;
  return $text if $text =~ /^film\b/m;
  my %new = map { $_ => 1 } map { names_in($_) } declarations($text);
  my @kept = grep { !grep { $new{$_} } names_in($_) } declarations(text_of(@files));
  join("", @kept) . "\n" . $text;
}

# ---- what the page says -------------------------------------------------------------------------
sub settings {
  my ($guide, $heads) = @_; my %is; my $number = qr/^-?(?:\d+\.?\d*|\.\d+)$/;
  for (split /\n/, text_of($heads)) {
    my ($word, $name, $rest) = split " ", $_, 3; $rest //= "";
    push @{$is{$name}}, $rest =~ /=\s*(\S+)\s*$/ && $word eq "dial" ? $1 : "";
    push @{$is{$_->[0]}}, $_->[2] for $rest =~ /^$round/ ? values_of($1) : ();
  }
  for (split /\n/, text_of($guide)) {
    next unless /^\| *`/;
    my (undef, $names, $said) = split /\s*\|\s*/;
    for my $name ($names =~ /`(\w+)[^`]*`/g) {
      my @is = grep { /$number/ } @{$is{$name} // []};
      if (!$is{$name}) { print "`$name`: the library exports nothing that has this name\n" }
      elsif (@is && ($said // "") =~ $number && !grep { $_ == $said } @is) {
        print "`$name` is $is[0] without a word, not $said\n";
      }
    }
  }
}

sub together {
  my ($all) = @_; my %in = (world => "", scenery => "", use => ""); my $n = 0;
  while ($all =~ /^shot\b[^\n{]*$curly/gm) {
    my $shot = substr $1, 1, -1; my $deep = 0;
    my @parts = ("");                                                      # what it says, one by one
    while ($shot =~ /\G($skip|[(\[{]|[)\]}]|[;\n]|[^"\/(\[{)\]};\n]+|.)/gs) {
      my $piece = $1;
      $deep++ if $piece =~ /^[(\[{]$/;
      $deep-- if $piece =~ /^[)\]}]$/;
      if ($piece =~ /^[;\n]$/ && $deep == 0) { push @parts, "" } else { $parts[-1] .= $piece }
    }
    s/^\s+|\s*(?:\/\/[^\n]*)?$//g for @parts;
    my @lets = grep { /^let\b/ } @parts;
    if (my @moods = grep { /^use\b/ } @parts) {                            # they stand side by side there
      my $part = join "\n", @lets, @moods, ""; $n++;
      for my $name (map { /^let\s+(\w+)/ } @lets) { $part =~ s/(?<!\.)\b$name\b(?!\s*:)/${name}_$n/g }
      $in{use} .= $part;
    }
    for (@parts) {
      next unless /^(world|scenery)\s*$curly/;
      my $lets = join "\n", $1 eq "world" ? @lets : grep { !/\bt\b/ } @lets; # scenery knows no time
      $in{$1} .= "if height(0, 0) < 1e30 {\n$lets\n" . substr($2, 1, -1) . "\n}\n";     # names of its own
    }
  }
  return qq(\nshot "All together" 8s {\n  sun = (-.6, .45, -.5)\n)
    . "  camera = Camera(from: (0, height(0, -170) + 40, -170), to: (0, 40, 0), angle: 60°)\n$in{use}"
    . join("", map { "$_ {\n$in{$_}}\n" } grep { $in{$_} ne "" } "scenery", "world") . "}\n";
}
sub by_night {
  my ($look) = @_;
  s/^(shot\b[^\n{]*\{)(?!\s*look\b)/$1 look = day;/gm;                   # two looks: each shot names its own
  my @shots = /^(shot\b[^\n{]*$curly)/gm;
  my $last = $shots[-2] // die "there is no shot\n";
  $last =~ s/^(shot\s*"[^"]*)/$1 by night/;
  $last =~ s/\blook\s*=\s*\w+/look = night/;
  $_ .= "\n$look$last\n";
}

# ---- pictures -----------------------------------------------------------------------------------
sub pictures {
  my ($w, $h, @files) = @_;
  my @all = map { open my $in, "<:raw", $_ or die "$_: $!\n"; local $/; <$in> } @files;
  length == 3 * $w * $h or die "not a picture of ${w}x$h\n" for @all;
  @all;
}
sub seen {
  my ($w, $h, @files) = @_;
  my ($one, $two) = pictures(@_);
  my $all = $w * $h; my ($differ, %corner, %colour) = 0;
  for my $i (0 .. $all - 1) {
    my $rgb = substr $one, 3 * $i, 3;
    $colour{$rgb & "\xF0\xF0\xF0"}++;
    next if $rgb eq substr $two, 3 * $i, 3;
    $differ++;
    my ($x, $y) = (int(3 * ($i % $w) / $w), int(3 * int($i / $w) / $h));
    $corner{"$x $y"}++ if $x != 1 && $y != 1;
  }
  my ($worst) = sort { $b <=> $a } values %corner, 0;
  my ($most) = sort { $b <=> $a } values %colour;
  printf "%d %d %d\n", map { 1000 * $_ / $all } $differ, $differ - $worst, $most;
}

sub light { my ($r, $g, $b) = unpack "C3", substr $_[0], 3 * $_[1], 3; .21 * $r + .72 * $g + .07 * $b }
sub other { # do they differ there, and not by a trifle?
  my ($i, @two) = @_; my @c = map { [unpack "C3", substr $_, 3 * $i, 3] } @two;
  (grep { abs($c[0][$_] - $c[1][$_]) > 12 } 0 .. 2) > 0;
}
sub dark {
  my ($w, $h) = @_; my ($day, $day_bare, $night, $night_bare) = pictures(@_);
  my ($n, $its_day, $its_night, $land_n, $land_day, $land_night) = (1e-9) x 6;
  for my $i (0 .. $w * $h - 1) {
    if ($i >= $w * int(2 * $h / 3)) {                                      # below, there is land
      $land_n++; $land_day += light($day_bare, $i); $land_night += light($night_bare, $i);
    }
    next unless other($i, $day, $day_bare) && other($i, $night, $night_bare);
    $n++; $its_day += light($day, $i); $its_night += light($night, $i);
  }
  printf "%d %d %d\n", map { 1000 * $_ } $its_night / $its_day, $land_night / $land_day,
    $its_night / $n / ($land_night / $land_n);
}

my $what = shift // "";
if ($what eq "heads") { print "@$_\n" for heads(text_of(@ARGV)) }
elsif ($what eq "empty") { change($_, \&empty) for @ARGV }
elsif ($what eq "mute") {
  change($_, sub { empty(); mute_things() }) for @ARGV;
  print "draws\n" and exit if $drawn;
  change($_, \&mute_functions) for @ARGV;
  print $drawn ? "gives\n" : "neither\n";
} elsif ($what eq "within") { print within(text_of(shift), @ARGV) }
elsif ($what eq "settings") { settings(@ARGV) }
elsif ($what eq "together") { print together(text_of(@ARGV)) }
elsif ($what eq "by_night") { my $look = text_of(shift); change($_, sub { by_night($look) }) for @ARGV }
elsif ($what eq "seen") { seen(@ARGV) }
elsif ($what eq "dark") { dark(@ARGV) }
else { die "library.pl: there is no \"$what\"\n" }
