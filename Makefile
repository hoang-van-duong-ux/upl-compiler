# GNU Make with a POSIX shell (MSYS2 on Windows).
CC = gcc
CFLAGS = -Wall -Wextra -g
PYTHON ?= python3
GEN = build/generated
BIN = build/bin
CPPFLAGS += -Isrc -Isrc/frontend -Isrc/ir -Isrc/backend -I$(GEN)
ifeq ($(OS),Windows_NT)
EXE = .exe
endif
UPL = $(BIN)/upl$(EXE)
LEXTEST = $(BIN)/lextest$(EXE)
SOURCES = src/main.c src/frontend/ast.c src/frontend/semantic.c src/ir/tac.c src/backend/jasmin.c
HEADERS = $(wildcard src/*.h src/frontend/*.h src/ir/*.h src/backend/*.h)

.PHONY: all upl lextest test test-jvm clean
all: $(UPL) $(LEXTEST)
upl: $(UPL)
lextest: $(LEXTEST)

$(GEN) $(BIN):
	mkdir -p $@

$(GEN)/upl.tab.c $(GEN)/upl.tab.h &: src/frontend/upl.y | $(GEN)
	bison -d -v -o $(GEN)/upl.tab.c $<

$(GEN)/lex.yy.c: src/frontend/upl.l | $(GEN)
	flex -o $@ $<

$(UPL): $(SOURCES) $(HEADERS) $(GEN)/upl.tab.c $(GEN)/upl.tab.h $(GEN)/lex.yy.c | $(BIN)
	$(CC) $(CPPFLAGS) $(CFLAGS) -o $@ $(SOURCES) $(GEN)/upl.tab.c $(GEN)/lex.yy.c

$(LEXTEST): tools/lextest.c $(GEN)/lex.yy.c $(GEN)/upl.tab.h $(HEADERS) | $(BIN)
	$(CC) $(CPPFLAGS) $(CFLAGS) -o $@ tools/lextest.c $(GEN)/lex.yy.c

test: all
	$(PYTHON) tests/semantic/check.py
	$(PYTHON) tests/tac/check.py

test-jvm: $(UPL)
	$(PYTHON) tests/jvm/check.py "$(JASMIN_JAR)"

clean:
	rm -rf build
