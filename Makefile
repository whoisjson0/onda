CFLAGS = -std=c11 -O2 -Wall -Wextra

FILM = $(wildcard workspaces/sierra-night-train/*.c)
FILM_ONDA = $(wildcard workspaces/sierra-night-train-onda/*.onda)
ENGINE = $(wildcard engine/*.c)
ENGINE_ONDA = $(wildcard engine/*.onda)
ENGINE_BOTH = $(wildcard engine/both/*.onda)
HEADERS = $(wildcard workspaces/sierra-night-train/*.h engine/*.h) language/own/onda-run.h

ifeq ($(shell uname),Darwin)
WINDOW = bin/onda-window
else
SPARE = -Wl,--as-needed# gcc needs nothing of libm for the command, and loading it slows every start
endif
all: bin/onda $(WINDOW) bin/onda-language

# Its files in Onda as C, which cli/glue.c includes, with their header beside them: so tests that compile
# cli/*.c need to know nothing of it.
build/cli/cli-onda.c: $(wildcard cli/*.onda) language/own/system.onda language/own/onda-run.h bin/onda-language $(wildcard cli)
	@mkdir -p $(@D)
	cp language/own/onda-run.h $(@D)/onda-run.h
	bin/onda-language system language/own $@ $(filter cli/%.onda,$^)

bin/onda: $(wildcard cli/*.c) cli/cli.h build/cli/cli-onda.c Makefile
	@mkdir -p bin
	$(CC) $(CFLAGS) $(filter cli/%.c,$^) -o $@ $(SPARE) -lm

# The compiler for films and for the engine's files in Onda, a program of its own. It is written in
# Onda; the seed is the C that it made of itself, so cc is all that is needed here. It works out
# constants itself and has to round as the film does: hence the strict flags.
bin/onda-language: $(wildcard language/seed/*) tests/strict.flags Makefile
	@mkdir -p bin
	$(CC) -std=gnu11 $$(cat tests/strict.flags) -O1 -w -include language/seed/onda-language.c \
	  language/seed/glue.c -o $@ -lm

# After a change in language/: a new seed, if the compiler that comes out passes its tests.
language: all
	CC="$(CC)" language/renew.sh
	@$(MAKE) bin/onda-language

# The window of onda play, a program of its own.
bin/onda-window: cli/window.m Makefile
	@mkdir -p bin
	$(CC) -O2 -Wall -Wextra -fobjc-arc $< -o $@ -framework AppKit -framework Metal -framework QuartzCore

# The Sierra film built like the reference, for tests/compare.sh: in C, and in Onda.
strict: build/strict/film
strict-onda: build/strict/film-onda

# The engine's files in Onda as C, which engine/glue.c includes.
build/strict/engine-onda.c: $(ENGINE_ONDA) language/own/system.onda bin/onda-language $(wildcard engine)
	@mkdir -p $(@D)
	bin/onda-language system language/own $@ $(ENGINE_ONDA)

# Those that the graphics chip uses, too: a program of their own, which engine/both.c includes.
engine/both: ; # a folder: without this line make would build a program of that name from both.c
build/strict/both-onda.c: $(ENGINE_BOTH) language/own/system.onda bin/onda-language $(wildcard engine/both)
	@mkdir -p $(@D)
	bin/onda-language system language/own $@ $(ENGINE_BOTH)

# The folders are listed so that a deleted file rebuilds it as well.
build/strict/film: $(FILM) $(ENGINE) build/strict/engine-onda.c build/strict/both-onda.c $(HEADERS) tests/strict.flags $(wildcard engine workspaces/sierra-night-train)
	@test -n "$(FILM)" || { echo "make strict: workspaces/sierra-night-train/ has no .c file yet" >&2; exit 1; }
	@mkdir -p $(@D)
	$(CC) $$(cat tests/strict.flags) -I engine -DONDA_ENGINE -isystem $(@D) -isystem language/own \
	  $(FILM) $(ENGINE) -o $@ -lm

build/strict/film-onda: $(FILM_ONDA) $(ENGINE) build/strict/engine-onda.c build/strict/both-onda.c \
  $(wildcard engine/*.h language/own/*) bin/onda-language tests/strict.flags \
  $(wildcard engine workspaces/sierra-night-train-onda)
	@test -n "$(FILM_ONDA)" || { echo "make strict-onda: workspaces/sierra-night-train-onda/ has no .onda file" >&2; exit 1; }
	@mkdir -p $@.c
	bin/onda-language film --rate 24 language/own $@.c $(FILM_ONDA)
	$(CC) -std=gnu11 $$(cat tests/strict.flags) -w -I engine -DONDA_ENGINE -isystem $(@D) \
	  -isystem language/own $@.c/film.c $(ENGINE) -o $@ -lm

test: all strict
	tests/all.sh

clean:
	rm -rf bin build

.PHONY: all language strict strict-onda test clean
.DELETE_ON_ERROR:
