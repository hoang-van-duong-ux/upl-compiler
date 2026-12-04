#include <stdlib.h>
#include <string.h>
#include "lower.h"

static const Operand none = { TAC_NONE, TYPE_ERROR, 0, 0 };

static Operand variable(const Node *n)
{
    return (Operand){ TAC_VARIABLE, n->type, 0, n->declaration->symbol_id };
}

static Operand label(TacProgram *p)
{
    return (Operand){ TAC_TARGET, TYPE_ERROR, 0, p->labels++ };
}

static void emit(TacProgram *p, TacOp op, Operand a, Operand b, Operand dst)
{
    if (p->count == p->capacity) {
        if (p->capacity > (size_t)-1 / sizeof(Quad) / 2) {
            fputs("TAC too large\n", stderr);
            exit(2);
        }
        size_t capacity = p->capacity ? 2 * p->capacity : 32;
        Quad *code = realloc(p->code, capacity * sizeof(*code));
        if (!code) { fputs("out of memory\n", stderr); exit(2); }
        p->code = code;
        p->capacity = capacity;
    }
    p->code[p->count++] = (Quad){ op, a, b, dst };
}

static const char *const binary_ops[] = {
    [TAC_ADD] = "+", [TAC_MUL] = "*", [TAC_GT] = ">",
    [TAC_GE] = ">=", [TAC_EQ] = "=="
};

static Operand expression(TacProgram *p, const Node *n)
{
    if (n->kind == N_ID) return variable(n);
    if (n->kind == N_NUM || n->kind == N_BOOL)
        return (Operand){ TAC_LITERAL, n->type, n->ival, 0 };

    Operand left = expression(p, n->kids[0]);
    Operand right = expression(p, n->kids[1]);
    Operand result = { TAC_TEMP, n->type, 0, p->temps++ };
    for (TacOp op = TAC_ADD; op <= TAC_EQ; ++op) {
        if (strcmp(n->text, binary_ops[op]) == 0) {
            emit(p, op, left, right, result);
            return result;
        }
    }
    abort();  /* Unreachable for a type-checked UPL expression. */
}

static void statement(TacProgram *p, const Node *n)
{
    if (!n) return;
    switch (n->kind) {
    case N_PROGRAM:
    case N_BLOCK:
        for (const Node *s = n->kids[0]; s; s = s->next) statement(p, s);
        break;
    case N_DECL:
    case N_ASSIGN: {
        Operand value = n->kids[0] ? expression(p, n->kids[0])
                                   : (Operand){ TAC_LITERAL, n->type, 0, 0 };
        emit(p, TAC_COPY, value, none, variable(n));
        break;
    }
    case N_PRINT:
        emit(p, TAC_PRINT, expression(p, n->kids[0]), none, none);
        break;
    case N_IF: {
        Operand otherwise = label(p);
        Operand end = n->kids[2] ? label(p) : otherwise;
        emit(p, TAC_IF_FALSE, expression(p, n->kids[0]), none, otherwise);
        statement(p, n->kids[1]);
        if (n->kids[2]) {
            emit(p, TAC_GOTO, none, none, end);
            emit(p, TAC_LABEL, none, none, otherwise);
            statement(p, n->kids[2]);
        }
        emit(p, TAC_LABEL, none, none, end);
        break;
    }
    case N_DOWHILE:
    case N_FOR: {
        int post_test = n->kind == N_DOWHILE;
        Operand start = label(p);
        Operand end = label(p);
        if (!post_test) statement(p, n->kids[0]);
        emit(p, TAC_LABEL, none, none, start);
        if (post_test) statement(p, n->kids[0]);
        if (n->kids[1])
            emit(p, TAC_IF_FALSE, expression(p, n->kids[1]), none, end);
        if (!post_test) {
            statement(p, n->kids[3]);
            statement(p, n->kids[2]);
        }
        emit(p, TAC_GOTO, none, none, start);
        if (n->kids[1]) emit(p, TAC_LABEL, none, none, end);
        break;
    }
    default: abort();
    }
}

TacProgram generate_tac(const Node *root)
{
    TacProgram program = {0};
    statement(&program, root);
    return program;
}

static void operand(FILE *out, Operand a)
{
    switch (a.kind) {
    case TAC_LITERAL:
        if (a.type == TYPE_BOOL) fputs(a.value ? "true" : "false", out);
        else fprintf(out, "%d", a.value);
        break;
    case TAC_VARIABLE: fprintf(out, "v%u", a.id); break;
    case TAC_TEMP: fprintf(out, "t%u", a.id); break;
    case TAC_TARGET: fprintf(out, "L%u", a.id); break;
    default: abort();
    }
}

int write_tac(FILE *out, const TacProgram *program)
{
    for (size_t i = 0; i < program->count; ++i) {
        const Quad *q = &program->code[i];
        switch (q->op) {
        case TAC_PRINT:
            fputs("print ", out);
            operand(out, q->arg1);
            break;
        case TAC_LABEL:
            operand(out, q->result);
            fputc(':', out);
            break;
        case TAC_IF_FALSE:
            fputs("ifFalse ", out);
            operand(out, q->arg1);
            fputs(" goto ", out);
            operand(out, q->result);
            break;
        case TAC_GOTO:
            fputs("goto ", out);
            operand(out, q->result);
            break;
        default:
            operand(out, q->result);
            fputs(" = ", out);
            operand(out, q->arg1);
            if (q->op != TAC_COPY) {
                fprintf(out, " %s ", binary_ops[q->op]);
                operand(out, q->arg2);
            }
        }
        fputc('\n', out);
    }
    return fflush(out) == 0 && !ferror(out);
}

void free_tac(TacProgram *program)
{
    free(program->code);
    *program = (TacProgram){0};
}
