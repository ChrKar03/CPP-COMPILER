CC = gcc
LEX = flex
YACC = bison

LEXER = lexer.l
PARSER = parser.y

LIB_SUBDIRS := lib/frontend lib/analysis lib/ir lib/opt lib/util

SRC := $(wildcard src/*.c)
LIB := $(foreach d,$(LIB_SUBDIRS),$(wildcard $(d)/*.c))

LIB_HEADERS := $(foreach d,$(LIB_SUBDIRS),$(wildcard $(d)/*.h))

BIN := bin/TriX++

OBJ := build/parser.tab.o build/lex.yy.o \
       $(patsubst src/%.c,    build/%.o,        $(SRC)) \
       $(patsubst lib/%.c,    build/lib/%.o,    $(LIB))

INC := -Ilib/frontend -Ilib/analysis -Ilib/ir -Ilib/opt -Ilib/util

CFLAGS := -Wall -g $(INC) -fsanitize=address
LFLAGS := -lm

DIRS := src build bin

.PHONY: all run clean help count

all: $(DIRS) $(BIN)

$(DIRS):
	@mkdir -p $@

build/%.tab.o: src/%.tab.c src/%.tab.h
	$(CC) $(CFLAGS) -c $< -o $@

build/lex.yy.o: src/lex.yy.c
	$(CC) $(CFLAGS) -c $< -o $@

build/%.o: src/%.c
	$(CC) $(CFLAGS) -c $< -o $@

build/lib/%.o: lib/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

src/lex.yy.c: $(LEXER)
	$(LEX) -o $@ $<

src/parser.tab.c src/parser.tab.h: $(PARSER)
	$(YACC) -vd -o src/parser.tab.c $<

$(BIN): $(OBJ)
	$(CC) $(CFLAGS) $^ -o $@ $(LFLAGS)

run: all
	$(BIN) tests/simple.cpp

clean:
	-@rm -rf build/* src/* bin/TriX++

help:
	@echo "Makefile targets:"
	@echo "  all    - Build the compiler"
	@echo "  run    - Run the compiler on a test file"
	@echo "  clean  - Clean up build files"
	@echo "  help   - Show this help message"
	@echo "  count  - Count lines and characters in source files"

count:
	wc -l -c Makefile $(LIB) $(LIB_HEADERS) $(LEXER) $(PARSER)
