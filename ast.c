/* ast.c - xay dung, in va giai phong AST */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ast.h"

static Node *new_node(NodeKind k, int line)
{
    Node *n = (Node *)calloc(1, sizeof(Node));
    if (!n) { fprintf(stderr, "out of memory\n"); exit(2); }
    n->kind = k;
    n->line = line;
    return n;
}

static char *dupstr(const char *s)
{
    char *p = (char *)malloc(strlen(s) + 1);
    if (!p) { fprintf(stderr, "out of memory\n"); exit(2); }
    strcpy(p, s);
    return p;
}

Node *mk_program(Node *s, int line) { Node *n = new_node(N_PROGRAM, line); n->kids[0] = s; return n; }
Node *mk_block(Node *s, int line)   { Node *n = new_node(N_BLOCK, line);   n->kids[0] = s; return n; }

Node *mk_decl(const char *type, char *name, Node *init, int line)
{
    Node *n = new_node(N_DECL, line);
    n->text2 = dupstr(type);
    n->text = name;                 /* nhan quyen so huu chuoi */
    n->kids[0] = init;
    return n;
}

Node *mk_assign(char *name, Node *value, int line)
{
    Node *n = new_node(N_ASSIGN, line);
    n->text = name;
    n->kids[0] = value;
    return n;
}

Node *mk_if(Node *c, Node *t, Node *e, int line)
{
    Node *n = new_node(N_IF, line);
    n->kids[0] = c; n->kids[1] = t; n->kids[2] = e;
    return n;
}

Node *mk_dowhile(Node *body, Node *cond, int line)
{
    Node *n = new_node(N_DOWHILE, line);
    n->kids[0] = body; n->kids[1] = cond;
    return n;
}

Node *mk_for(Node *i, Node *c, Node *u, Node *body, int line)
{
    Node *n = new_node(N_FOR, line);
    n->kids[0] = i; n->kids[1] = c; n->kids[2] = u; n->kids[3] = body;
    return n;
}

Node *mk_print(Node *e, int line)
{
    Node *n = new_node(N_PRINT, line);
    n->kids[0] = e;
    return n;
}

Node *mk_binop(const char *op, Node *l, Node *r, int line)
{
    Node *n = new_node(N_BINOP, line);
    n->text = dupstr(op);
    n->kids[0] = l; n->kids[1] = r;
    return n;
}

Node *mk_num(int v, int line)  { Node *n = new_node(N_NUM, line);  n->ival = v; return n; }
Node *mk_bool(int v, int line) { Node *n = new_node(N_BOOL, line); n->ival = v; return n; }
Node *mk_id(char *name, int line) { Node *n = new_node(N_ID, line); n->text = name; return n; }

Node *append_stmt(Node *list, Node *stmt)
{
    Node *t;
    if (!stmt) return list;         /* phat bieu loi da bi bo qua */
    if (!list) return stmt;
    for (t = list; t->next; t = t->next) ;
    t->next = stmt;
    return list;
}

/* ---------- In AST dang cay thut le ---------- */

static const char *child_label(const Node *n, int i)
{
    switch (n->kind) {
    case N_DECL:    return "init";
    case N_IF:      { static const char *l[] = {"cond", "then", "else"}; return l[i]; }
    case N_DOWHILE: { static const char *l[] = {"body", "cond"};         return l[i]; }
    case N_FOR:     { static const char *l[] = {"init", "cond", "update", "body"}; return l[i]; }
    case N_BINOP:   { static const char *l[] = {"left", "right"};        return l[i]; }
    default:        return NULL;
    }
}

static void describe(const Node *n, char *buf, size_t sz)
{
    switch (n->kind) {
    case N_PROGRAM: snprintf(buf, sz, "Program");                         break;
    case N_BLOCK:   snprintf(buf, sz, "Block");                           break;
    case N_DECL:    snprintf(buf, sz, "Decl: %s %s", n->text2, n->text);  break;
    case N_ASSIGN:  snprintf(buf, sz, "Assign: %s", n->text);             break;
    case N_IF:      snprintf(buf, sz, "If");                              break;
    case N_DOWHILE: snprintf(buf, sz, "DoWhile");                         break;
    case N_FOR:     snprintf(buf, sz, "For");                             break;
    case N_PRINT:   snprintf(buf, sz, "Print");                           break;
    case N_BINOP:   snprintf(buf, sz, "BinOp: %s", n->text);              break;
    case N_NUM:     snprintf(buf, sz, "Num: %d", n->ival);                break;
    case N_BOOL:    snprintf(buf, sz, "Bool: %s", n->ival ? "true" : "false"); break;
    case N_ID:      snprintf(buf, sz, "Id: %s", n->text);                 break;
    }
}

static void print_node(const Node *n, const char *prefix, int last, const char *label);

static void print_children(const Node *n, const char *prefix)
{
    int i, cnt = 0, idx[4];
    const Node *c;

    if (n->kind == N_PROGRAM || n->kind == N_BLOCK) {
        for (c = n->kids[0]; c; c = c->next)
            print_node(c, prefix, c->next == NULL, NULL);
        return;
    }
    for (i = 0; i < 4; i++)
        if (n->kids[i] || (n->kind == N_FOR && i < 3))   /* FOR: hien thi ca phan rong */
            idx[cnt++] = i;
    for (i = 0; i < cnt; i++)
        print_node(n->kids[idx[i]], prefix, i == cnt - 1, child_label(n, idx[i]));
}

static void print_node(const Node *n, const char *prefix, int last, const char *label)
{
    char desc[128], childpfx[512];

    printf("%s%s", prefix, last ? "`-- " : "|-- ");
    if (label) printf("%s: ", label);
    if (!n) { printf("<empty>\n"); return; }
    describe(n, desc, sizeof desc);
    printf("%s  [line %d]\n", desc, n->line);

    snprintf(childpfx, sizeof childpfx, "%s%s", prefix, last ? "    " : "|   ");
    print_children(n, childpfx);
}

void print_ast(const Node *root)
{
    char desc[128];
    if (!root) return;
    describe(root, desc, sizeof desc);
    printf("%s  [line %d]\n", desc, root->line);
    print_children(root, "");
}

void free_ast(Node *n)
{
    while (n) {
        Node *nx = n->next;
        int i;
        for (i = 0; i < 4; i++) free_ast(n->kids[i]);
        free(n->text);
        free(n->text2);
        free(n);
        n = nx;
    }
}
