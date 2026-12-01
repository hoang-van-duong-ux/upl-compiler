/* upl.l - Bo phan tich tu vung (Flex) cho ngon ngu UPL */
%option noyywrap nounput noinput yylineno nodefault

%{
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ast.h"
#include "upl.tab.h"

int         lex_errors = 0;
const char *g_file     = "<stdin>";

static int g_col = 1;                 /* cot hien tai (tinh tu 1) */
static int cmt_line, cmt_col;         /* vi tri mo comment, de bao loi khi khong dong */

/* Moi lan khop token: cap nhat vi tri (yylloc) cho Bison */
#define YY_USER_ACTION                                   \
    yylloc.first_line   = yylloc.last_line = yylineno;   \
    yylloc.first_column = g_col;                         \
    yylloc.last_column  = g_col + yyleng - 1;            \
    g_col += yyleng;

static void lex_error(int line, int col, const char *msg, const char *text)
{
    fprintf(stderr, "%s:%d:%d: lexical error: %s '%s'\n", g_file, line, col, msg, text);
    lex_errors++;
}
%}

LETTER  [A-Za-z]
DIGIT   [0-9]

%x COMMENT

%%

[ \t\r]+                 { /* bo qua khoang trang */ }
\n                       { g_col = 1; }

"//"[^\n]*               { /* comment mot dong */ }
"/*"                     { cmt_line = yylineno; cmt_col = g_col - 2; BEGIN(COMMENT); }
<COMMENT>"*/"            { BEGIN(INITIAL); }
<COMMENT>\n              { g_col = 1; }
<COMMENT>.               { /* noi dung comment */ }
<COMMENT><<EOF>>         { lex_error(cmt_line, cmt_col, "unterminated comment starting at", "/*");
                           BEGIN(INITIAL); return 0; }

"begin"                  { return BEGIN_KW; }
"end"                    { return END_KW; }
"int"                    { return INT_KW; }
"bool"                   { return BOOL_KW; }
"if"                     { return IF_KW; }
"then"                   { return THEN_KW; }
"else"                   { return ELSE_KW; }
"do"                     { return DO_KW; }
"while"                  { return WHILE_KW; }
"for"                    { return FOR_KW; }
"print"                  { return PRINT_KW; }
"true"                   { yylval.ival = 1; return BOOL_LIT; }
"false"                  { yylval.ival = 0; return BOOL_LIT; }

">="                     { return GE; }
"=="                     { return EQ; }
">"                      { return GT; }
[+*=(){};]              { return yytext[0]; }

{LETTER}+{DIGIT}*        { yylval.sval = strdup(yytext); return ID; }

{LETTER}+{DIGIT}+{LETTER}({LETTER}|{DIGIT})*  {
                           lex_error(yylineno, g_col - yyleng,
                                     "invalid identifier (digits allowed only at the end)", yytext);
                           yylval.sval = strdup(yytext); return ID; }
{DIGIT}+{LETTER}({LETTER}|{DIGIT})*  {
                           lex_error(yylineno, g_col - yyleng,
                                     "invalid identifier (must start with a letter)", yytext);
                           yylval.sval = strdup(yytext); return ID; }

{DIGIT}+                 { yylval.ival = atoi(yytext); return NUM; }

.                        { lex_error(yylineno, g_col - 1, "illegal character", yytext); }

%%
