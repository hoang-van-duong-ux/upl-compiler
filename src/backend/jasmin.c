#include "jasmin.h"

static unsigned slot(Operand operand, unsigned variables)
{
    return operand.kind == TAC_TEMP ? variables + 1 + operand.id : operand.id;
}

static void load(FILE *out, Operand operand, unsigned variables)
{
    if (operand.kind == TAC_LITERAL)
        fprintf(out, "    ldc %d\n", operand.value);
    else
        fprintf(out, "    iload %u\n", slot(operand, variables));
}

static unsigned peak(TacOp op)
{
    /* Each template starts and ends with an empty operand stack. */
    switch (op) {
    case TAC_LABEL: case TAC_GOTO: return 0;
    case TAC_COPY: case TAC_IF_FALSE: return 1;
    default: return 2; /* Two operands, or PrintStream and its argument. */
    }
}

int write_jasmin(FILE *out, const TacProgram *p)
{
    unsigned variables = 0, stack = 0;
    for (size_t i = 0; i < p->count; ++i) {
        const Quad *q = &p->code[i];
        /* Every UPL declaration emits an initializing copy, even without an initializer. */
        if (q->result.kind == TAC_VARIABLE && q->result.id > variables)
            variables = q->result.id;
        unsigned depth = peak(q->op);
        if (depth > stack) stack = depth;
    }
    if (variables >= 65535 || p->temps > 65534 - variables) {
        fputs("JVM main exceeds the 65535 local slot limit\n", stderr);
        return 0;
    }

    fputs(".class public UplMain\n.super java/lang/Object\n\n"
          ".method public static main([Ljava/lang/String;)V\n", out);
    fprintf(out, "    .limit stack %u\n    .limit locals %u\n",
            stack, 1 + variables + p->temps);

    for (size_t i = 0; i < p->count; ++i) {
        const Quad *q = &p->code[i];
        switch (q->op) {
        case TAC_LABEL: fprintf(out, "L%u:\n", q->result.id); continue;
        case TAC_GOTO: fprintf(out, "    goto_w L%u\n", q->result.id); continue;
        case TAC_IF_FALSE:
            load(out, q->arg1, variables);
            fprintf(out, "    ifne Next%zu\n    goto_w L%u\nNext%zu:\n",
                    i, q->result.id, i);
            continue;
        case TAC_PRINT:
            fputs("    getstatic java/lang/System/out Ljava/io/PrintStream;\n", out);
            load(out, q->arg1, variables);
            fprintf(out, "    invokevirtual java/io/PrintStream/println(%c)V\n",
                    q->arg1.type == TYPE_BOOL ? 'Z' : 'I');
            continue;
        case TAC_COPY:
            load(out, q->arg1, variables);
            break;
        case TAC_ADD: case TAC_MUL:
            load(out, q->arg1, variables);
            load(out, q->arg2, variables);
            fputs(q->op == TAC_ADD ? "    iadd\n" : "    imul\n", out);
            break;
        case TAC_GT: case TAC_GE: case TAC_EQ: {
            const char *branch = q->op == TAC_GT ? "gt" : q->op == TAC_GE ? "ge" : "eq";
            load(out, q->arg1, variables);
            load(out, q->arg2, variables);
            fprintf(out, "    if_icmp%s True%zu\n    iconst_0\n    goto Join%zu\n"
                         "True%zu:\n    iconst_1\nJoin%zu:\n", branch, i, i, i, i);
            break;
        }
        }
        fprintf(out, "    istore %u\n", slot(q->result, variables));
    }
    fputs("    return\n.end method\n", out);
    if (fflush(out) || ferror(out)) {
        perror("writing Jasmin");
        return 0;
    }
    return 1;
}
