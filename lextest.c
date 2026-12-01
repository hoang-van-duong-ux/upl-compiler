/* lextest.c - chay rieng bo phan tich tu vung, in bang token (dung cho phan 2 cua bai) */
#include <stdio.h>
#include <stdlib.h>
#include "upl.tab.h"

YYSTYPE yylval;
YYLTYPE yylloc;
extern FILE *yyin;
extern char *yytext;
extern int   lex_errors;
extern const char *g_file;
int yylex(void);

static const char *tname(int t)
{
    static char buf[8];
    switch (t) {
    case BEGIN_KW: return "BEGIN";   case END_KW:   return "END";
    case INT_KW:   return "INT";     case BOOL_KW:  return "BOOL";
    case IF_KW:    return "IF";      case THEN_KW:  return "THEN";
    case ELSE_KW:  return "ELSE";    case DO_KW:    return "DO";
    case WHILE_KW: return "WHILE";   case FOR_KW:   return "FOR";
    case PRINT_KW: return "PRINT";
    case GT: return "GT";  case GE: return "GE";  case EQ: return "EQ";
    case ID: return "ID";  case NUM: return "NUM"; case BOOL_LIT: return "BOOL_LIT";
    default: snprintf(buf, sizeof buf, "'%c'", t); return buf;
    }
}

int main(int argc, char **argv)
{
    int t;
    FILE *f;
    if (argc < 2) { fprintf(stderr, "Usage: %s <file.upl>\n", argv[0]); return 2; }
    f = fopen(argv[1], "r");
    if (!f) { perror(argv[1]); return 2; }
    yyin = f; g_file = argv[1];

    printf("%-6s %-5s %-10s %s\n", "LINE", "COL", "TOKEN", "LEXEME");
    while ((t = yylex()) != 0) {
        printf("%-6d %-5d %-10s %s\n", yylloc.first_line, yylloc.first_column, tname(t), yytext);
        if (t == ID) free(yylval.sval);
    }
    fclose(f);
    printf("-- %d lexical error(s)\n", lex_errors);
    return lex_errors ? 1 : 0;
}
