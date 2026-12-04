#ifndef UPL_TAC_H
#define UPL_TAC_H

#include <stdio.h>
#include "upl_type.h"

typedef enum { TAC_NONE, TAC_LITERAL, TAC_VARIABLE, TAC_TEMP, TAC_TARGET } OperandKind;
typedef struct {
    OperandKind kind;
    UplType type;
    int value;       /* Used by literals. */
    unsigned id;     /* Used by variables, temporaries and labels. */
} Operand;

typedef enum {
    TAC_COPY, TAC_ADD, TAC_MUL, TAC_GT, TAC_GE, TAC_EQ,
    TAC_LABEL, TAC_GOTO, TAC_IF_FALSE, TAC_PRINT
} TacOp;

typedef struct {
    TacOp op;
    Operand arg1, arg2, result;
} Quad;

typedef struct {
    Quad *code;
    size_t count, capacity;
    unsigned temps, labels;
} TacProgram;

int write_tac(FILE *out, const TacProgram *program);
void free_tac(TacProgram *program);

#endif
