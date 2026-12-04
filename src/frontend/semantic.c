#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "semantic.h"

typedef struct {
    Node *visible;
    unsigned scope, last_scope, last_symbol;
    int errors;
} Checker;

static const char *type_name(UplType type)
{
    return type == TYPE_INT ? "int" : "bool";
}

static void diagnose(Checker *c, Node *n, const char *format, ...)
{
    va_list args;
    fprintf(stderr, "%s:%d: semantic error: ", g_file, n->line);
    va_start(args, format);
    vfprintf(stderr, format, args);
    va_end(args);
    fputc('\n', stderr);
    c->errors++;
}

static Node *lookup(const Checker *c, const char *name)
{
    Node *d;
    for (d = c->visible; d; d = d->previous_visible)
        if (strcmp(d->text, name) == 0) return d;
    return NULL;
}

static UplType resolve(Checker *c, Node *n)
{
    n->declaration = lookup(c, n->text);
    if (n->declaration) return n->declaration->type;
    diagnose(c, n, "undeclared variable '%s'", n->text);
    return TYPE_ERROR;
}

static UplType expression(Checker *c, Node *n)
{
    if (n->kind == N_NUM) return n->type = TYPE_INT;
    if (n->kind == N_BOOL) return n->type = TYPE_BOOL;
    if (n->kind == N_ID) return n->type = resolve(c, n);

    UplType left = expression(c, n->kids[0]);
    UplType right = expression(c, n->kids[1]);
    int equality = strcmp(n->text, "==") == 0;
    if (left == TYPE_ERROR || right == TYPE_ERROR) return n->type = TYPE_ERROR;
    if (left != right || (!equality && left != TYPE_INT)) {
        diagnose(c, n, "operator '%s' expects %s, got %s and %s", n->text,
                 equality ? "matching types" : "two int operands",
                 type_name(left), type_name(right));
        return n->type = TYPE_ERROR;
    }
    return n->type = (equality || n->text[0] == '>') ? TYPE_BOOL : TYPE_INT;
}

static void check_value(Checker *c, Node *n, UplType expected)
{
    if (!n->kids[0]) return;
    UplType actual = expression(c, n->kids[0]);
    if (expected != TYPE_ERROR && actual != TYPE_ERROR && actual != expected)
        diagnose(c, n, "'%s' expects %s, got %s", n->text,
                 type_name(expected), type_name(actual));
}

static void declare(Checker *c, Node *n)
{
    Node *old = lookup(c, n->text);
    n->type = strcmp(n->text2, "int") == 0 ? TYPE_INT : TYPE_BOOL;
    check_value(c, n, n->type);
    if (old && old->scope_id == c->scope) {
        diagnose(c, n, "duplicate declaration of '%s' (first declared on line %d)",
                 n->text, old->line);
        return;
    }
    n->scope_id = c->scope;
    n->symbol_id = ++c->last_symbol;
    n->declaration = n;
    n->previous_visible = c->visible;
    c->visible = n;
}

static void condition(Checker *c, Node *n)
{
    if (n && expression(c, n) == TYPE_INT)
        diagnose(c, n, "condition expects bool, got int");
}

static void statement(Checker *c, Node *n)
{
    if (!n) return;
    switch (n->kind) {
    case N_PROGRAM:
    case N_BLOCK:
    case N_FOR: {
        Node *saved = c->visible;
        unsigned outer = c->scope;
        c->scope = ++c->last_scope;
        if (n->kind == N_FOR) {
            statement(c, n->kids[0]);
            condition(c, n->kids[1]);
            statement(c, n->kids[2]);
            statement(c, n->kids[3]);
        } else {
            for (Node *s = n->kids[0]; s; s = s->next) statement(c, s);
        }
        c->visible = saved;
        c->scope = outer;
        break;
    }
    case N_DECL: declare(c, n); break;
    case N_ASSIGN:
        n->type = resolve(c, n);
        check_value(c, n, n->type);
        break;
    case N_PRINT: expression(c, n->kids[0]); break;
    case N_IF:
        condition(c, n->kids[0]);
        statement(c, n->kids[1]);
        statement(c, n->kids[2]);
        break;
    case N_DOWHILE:
        statement(c, n->kids[0]);
        condition(c, n->kids[1]);
        break;
    default: break;
    }
}

int check_semantics(Node *root)
{
    Checker checker = {0};
    statement(&checker, root);
    return checker.errors;
}
