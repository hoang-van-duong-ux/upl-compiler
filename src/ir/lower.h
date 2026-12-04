#ifndef UPL_LOWER_H
#define UPL_LOWER_H

#include "ast.h"
#include "tac.h"

/* Input must have passed check_semantics. The returned code owns its operands. */
TacProgram generate_tac(const Node *root);

#endif
