/* upl.y - Bo phan tich cu phap (Bison/Yacc) + xay dung AST + bat loi nhieu dong */
%code requires {
#include "ast.h"
}

%{
#include <stdio.h>
#include "jasmin.h"
#include <stdlib.h>
#include <string.h>
#include "ast.h"

int   yylex(void);
void  yyerror(const char *msg);
extern FILE *yyin;

int   syn_errors = 0;
Node *g_root     = NULL;
%}

%locations
%define parse.error verbose

%union {
    int         ival;
    char       *sval;
    const char *cstr;
    Node       *node;
}

%token BEGIN_KW "begin"  END_KW "end"
%token INT_KW "int"      BOOL_KW "bool"
%token IF_KW "if"        THEN_KW "then"   ELSE_KW "else"
%token DO_KW "do"        WHILE_KW "while" FOR_KW "for"
%token PRINT_KW "print"
%token GT ">"  GE ">="  EQ "=="
%token <sval> ID       "identifier"
%token <ival> NUM      "number"
%token <ival> BOOL_LIT "boolean literal"

%type <cstr> type
%type <node> stmt_list stmt block assign for_init for_update opt_expr
%type <node> expr add_expr mul_expr factor

/* Giai phong bo nho cua cac ky hieu bi bo di trong luc phuc hoi loi */
%destructor { free($$); }     <sval>
%destructor { free_ast($$); } <node>

%start program

%%

program
    : BEGIN_KW stmt_list END_KW
        { g_root = mk_program($2, @1.first_line); }
    ;

stmt_list
    : /* rong */            { $$ = NULL; }
    | stmt_list stmt        { $$ = append_stmt($1, $2); }
    ;

stmt
    : type ID ';'
        { $$ = mk_decl($1, $2, NULL, @2.first_line); }
    | type ID '=' expr ';'
        { $$ = mk_decl($1, $2, $4, @2.first_line); }
    | assign ';'
        { $$ = $1; }
    | IF_KW '(' expr ')' THEN_KW block
        { $$ = mk_if($3, $6, NULL, @1.first_line); }
    | IF_KW '(' expr ')' THEN_KW block ELSE_KW block
        { $$ = mk_if($3, $6, $8, @1.first_line); }
    | DO_KW block WHILE_KW '(' expr ')' ';'
        { $$ = mk_dowhile($2, $5, @1.first_line); }
    | FOR_KW '(' for_init ';' opt_expr ';' for_update ')' block
        { $$ = mk_for($3, $5, $7, $9, @1.first_line); }
    | PRINT_KW '(' expr ')' ';'
        { $$ = mk_print($3, @1.first_line); }
    | error ';'
        { yyerrok; $$ = NULL; }      /* phuc hoi: bo qua den het dau ';' roi tiep tuc */
    ;

block
    : '{' stmt_list '}'     { $$ = mk_block($2, @1.first_line); }
    ;

type
    : INT_KW                { $$ = "int"; }
    | BOOL_KW               { $$ = "bool"; }
    ;

assign
    : ID '=' expr           { $$ = mk_assign($1, $3, @1.first_line); }
    ;

for_init
    : /* rong */            { $$ = NULL; }
    | type ID '=' expr      { $$ = mk_decl($1, $2, $4, @2.first_line); }
    | assign                { $$ = $1; }
    ;

for_update
    : /* rong */            { $$ = NULL; }
    | assign                { $$ = $1; }
    ;

opt_expr
    : /* rong */            { $$ = NULL; }
    | expr                  { $$ = $1; }
    ;

/* So sanh (khong ket hop) < cong (+) < nhan (*) < ngoac / toan hang */
expr
    : add_expr
    | add_expr GT add_expr  { $$ = mk_binop(">",  $1, $3, @2.first_line); }
    | add_expr GE add_expr  { $$ = mk_binop(">=", $1, $3, @2.first_line); }
    | add_expr EQ add_expr  { $$ = mk_binop("==", $1, $3, @2.first_line); }
    ;

add_expr
    : mul_expr
    | add_expr '+' mul_expr { $$ = mk_binop("+", $1, $3, @2.first_line); }
    ;

mul_expr
    : factor
    | mul_expr '*' factor   { $$ = mk_binop("*", $1, $3, @2.first_line); }
    ;

factor
    : NUM                   { $$ = mk_num($1, @1.first_line); }
    | BOOL_LIT              { $$ = mk_bool($1, @1.first_line); }
    | ID                    { $$ = mk_id($1, @1.first_line); }
    | '(' expr ')'          { $$ = $2; }
    ;

%%

void yyerror(const char *msg)
{
    fprintf(stderr, "%s:%d:%d: %s\n", g_file, yylloc.first_line, yylloc.first_column, msg);
    syn_errors++;
}

int main(int argc, char **argv)
{
    int rc;
    FILE *f;

    int check = argc == 3 && strcmp(argv[1], "--check") == 0;
    int tac = argc == 3 && strcmp(argv[1], "--tac") == 0;
    int jasmin = argc == 3 && strcmp(argv[1], "--jasmin") == 0;
    if (argc != 2 && !check && !tac && !jasmin) {
        fprintf(stderr, "Usage: %s [--check|--tac|--jasmin] <file.upl>\n", argv[0]);
        return 2;
    }
    f = fopen(argv[argc-1], "r");
    if (!f) { perror(argv[argc-1]); return 2; }
    yyin   = f;
    g_file = argv[argc-1];

    rc = yyparse();
    fclose(f);

    if (rc == 0 && lex_errors == 0 && syn_errors == 0) {
        if (check || tac || jasmin) {
            int errors = check_semantics(g_root);
            int status = errors ? 1 : 0;
            if (!errors && (tac || jasmin)) {
                TacProgram program = generate_tac(g_root);
                if (jasmin) {
                    if (!write_jasmin(stdout, &program)) status = 2;
                } else if (!write_tac(stdout, &program)) {
                    perror("writing TAC");
                    status = 2;
                }
                free_tac(&program);
            } else if (!errors) {
                puts("Semantic analysis successful.");
            }
            free_ast(g_root);
            return status;
        }
        printf("Parsing successful. AST:\n");
        print_ast(g_root);
        free_ast(g_root);
        return 0;
    }
    fprintf(tac || jasmin ? stderr : stdout, "Failed: %d lexical error(s), %d syntax error(s). AST not printed.\n",
           lex_errors, syn_errors);
    free_ast(g_root);
    return 1;
}
