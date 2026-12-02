/* ast.h - Cay cu phap truu tuong (AST) cho ngon ngu UPL */
#ifndef UPL_AST_H
#define UPL_AST_H

typedef enum {
    N_PROGRAM, N_BLOCK, N_DECL, N_ASSIGN, N_IF, N_DOWHILE, N_FOR,
    N_PRINT, N_BINOP, N_NUM, N_BOOL, N_ID
} NodeKind;

/*
 * Bo cuc cac con (kids) theo tung loai nut:
 *  PROGRAM / BLOCK : kids[0] = danh sach phat bieu (lien ket bang ->next)
 *  DECL   : text2 = kieu (int/bool), text = ten bien, kids[0] = bieu thuc khoi tao (co the NULL)
 *  ASSIGN : text = ten bien, kids[0] = ve phai
 *  IF     : kids[0] = dieu kien, kids[1] = khoi then, kids[2] = khoi else (co the NULL)
 *  DOWHILE: kids[0] = than vong lap, kids[1] = dieu kien
 *  FOR    : kids[0] = init, kids[1] = cond, kids[2] = update (cac phan nay co the NULL), kids[3] = than
 *  PRINT  : kids[0] = bieu thuc
 *  BINOP  : text = toan tu, kids[0] = trai, kids[1] = phai
 *  NUM    : ival ;  BOOL : ival (0/1) ;  ID : text
 */
typedef enum { TYPE_ERROR, TYPE_INT, TYPE_BOOL } UplType;

typedef struct Node {
    UplType type;
    /* Non-owning links into the AST. Declaration nodes are symbol records. */
    struct Node *declaration, *previous_visible;
    unsigned scope_id, symbol_id;
    NodeKind     kind;
    int          line;
    char        *text;
    char        *text2;
    int          ival;
    struct Node *kids[4];
    struct Node *next;      /* noi cac phat bieu trong cung mot danh sach */
} Node;

Node *mk_program(Node *stmts, int line);
Node *mk_block(Node *stmts, int line);
Node *mk_decl(const char *type, char *name, Node *init, int line);
Node *mk_assign(char *name, Node *value, int line);
Node *mk_if(Node *cond, Node *then_b, Node *else_b, int line);
Node *mk_dowhile(Node *body, Node *cond, int line);
Node *mk_for(Node *init, Node *cond, Node *update, Node *body, int line);
Node *mk_print(Node *expr, int line);
Node *mk_binop(const char *op, Node *l, Node *r, int line);
Node *mk_num(int v, int line);
Node *mk_bool(int v, int line);
Node *mk_id(char *name, int line);

Node *append_stmt(Node *list, Node *stmt);   /* an toan voi stmt == NULL */
void  print_ast(const Node *root);
int check_semantics(Node *root);
void  free_ast(Node *n);

/* Bien toan cuc dung chung giua lexer / parser */
extern int         lex_errors;
extern int         syn_errors;
extern const char *g_file;

#endif
