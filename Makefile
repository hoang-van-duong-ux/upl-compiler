# Build: make        Chay thu: make test        Don dep: make clean
# Yeu cau: gcc, flex, bison >= 3.0  (macOS: brew install bison flex; Windows: win_flex / win_bison)
CC     = gcc
CFLAGS = -Wall -g

all: upl lextest

upl.tab.c upl.tab.h: upl.y ast.h
	bison -d -v -o upl.tab.c upl.y

lex.yy.c: upl.l upl.tab.h ast.h
	flex upl.l

upl: upl.tab.c lex.yy.c ast.c semantic.c tac.c jasmin.c tac.h jasmin.h ast.h
	$(CC) $(CFLAGS) -o $@ upl.tab.c lex.yy.c ast.c semantic.c tac.c jasmin.c

lextest: lextest.c lex.yy.c upl.tab.h
	$(CC) $(CFLAGS) -o $@ lextest.c lex.yy.c

test: all
	@for f in examples/*.upl; do \
	  echo "=================== $$f ==================="; \
	  ./lextest $$f > /dev/null 2>&1; \
	  ./upl $$f; \
	done

clean:
	rm -f upl lextest lex.yy.c upl.tab.c upl.tab.h upl.output
