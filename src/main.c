#include <stdio.h>
#include <string.h>
#include "upl.tab.h"
#include "semantic.h"
#include "lower.h"
#include "jasmin.h"

extern FILE *yyin;
extern Node *g_root;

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
