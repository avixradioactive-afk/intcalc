#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <ctype.h>

#define MAX_TOKENS 512
#define MAX_EXPR 1024

/* ==================== Tokenizer ==================== */

typedef enum {
    TOK_NUM, TOK_ID, TOK_PLUS, TOK_MINUS, TOK_MUL, TOK_DIV,
    TOK_POW, TOK_LPAREN, TOK_RPAREN, TOK_COMMA, TOK_END, TOK_ERR
} TokenType;

typedef struct {
    TokenType type;
    double num_val;
    char str_val[32];
} Token;

typedef struct {
    Token tokens[MAX_TOKENS];
    int pos;
    int len;
} TokenStream;

TokenStream lex(const char *input) {
    TokenStream ts = {0};
    int i = 0, ti = 0;
    while (input[i] && ti < MAX_TOKENS - 1) {
        while (input[i] == ' ') i++;
        if (!input[i]) break;

        if (isdigit(input[i]) || (input[i] == '.')) {
            char *end;
            ts.tokens[ti].num_val = strtod(input + i, &end);
            ts.tokens[ti].type = TOK_NUM;
            ti++;
            i = (int)(end - input);
        } else if (isalpha(input[i]) || input[i] == '_') {
            int j = 0;
            while ((isalnum(input[i]) || input[i] == '_') && j < 31)
                ts.tokens[ti].str_val[j++] = input[i++];
            ts.tokens[ti].str_val[j] = '\0';
            ts.tokens[ti].type = TOK_ID;
            ti++;
        } else {
            switch (input[i]) {
                case '+': ts.tokens[ti++].type = TOK_PLUS; break;
                case '-': ts.tokens[ti++].type = TOK_MINUS; break;
                case '*': ts.tokens[ti++].type = TOK_MUL; break;
                case '/': ts.tokens[ti++].type = TOK_DIV; break;
                case '^': ts.tokens[ti++].type = TOK_POW; break;
                case '(': ts.tokens[ti++].type = TOK_LPAREN; break;
                case ')': ts.tokens[ti++].type = TOK_RPAREN; break;
                case ',': ts.tokens[ti++].type = TOK_COMMA; break;
                default: ts.tokens[ti++].type = TOK_ERR; break;
            }
            i++;
        }
    }
    ts.tokens[ti].type = TOK_END;
    ts.len = ti;
    ts.pos = 0;
    return ts;
}

Token peek(TokenStream *ts) { return ts->tokens[ts->pos]; }
Token advance(TokenStream *ts) { return ts->tokens[ts->pos++]; }
int match(TokenStream *ts, TokenType t) {
    if (peek(ts).type == t) { advance(ts); return 1; }
    return 0;
}

/* ==================== AST ==================== */

typedef enum {
    NODE_CONST, NODE_VAR,
    NODE_ADD, NODE_SUB, NODE_MUL, NODE_DIV, NODE_NEG,
    NODE_POW,
    NODE_SIN, NODE_COS, NODE_TAN, NODE_SEC, NODE_CSC, NODE_COT,
    NODE_ARCSIN, NODE_ARCCOS, NODE_ARCTAN,
    NODE_EXP, NODE_LN, NODE_SQRT, NODE_ABS
} NodeType;

typedef struct Node {
    NodeType type;
    double value;
    struct Node *left;
    struct Node *right;
} Node;

Node *new_node(NodeType t) {
    Node *n = calloc(1, sizeof(Node));
    if (!n) { fprintf(stderr, "out of memory\n"); exit(1); }
    n->type = t;
    return n;
}

Node *make_const(double v) { Node *n = new_node(NODE_CONST); n->value = v; return n; }
Node *make_var(void) { return new_node(NODE_VAR); }
Node *make_add(Node *l, Node *r) { Node *n = new_node(NODE_ADD); n->left = l; n->right = r; return n; }
Node *make_sub(Node *l, Node *r) { Node *n = new_node(NODE_SUB); n->left = l; n->right = r; return n; }
Node *make_mul(Node *l, Node *r) { Node *n = new_node(NODE_MUL); n->left = l; n->right = r; return n; }
Node *make_div(Node *l, Node *r) { Node *n = new_node(NODE_DIV); n->left = l; n->right = r; return n; }
Node *make_neg(Node *c) { Node *n = new_node(NODE_NEG); n->left = c; return n; }
Node *make_pow(Node *b, Node *e) { Node *n = new_node(NODE_POW); n->left = b; n->right = e; return n; }

Node *make_fn(NodeType t, Node *a) {
    Node *n = new_node(t); n->left = a; return n;
}

Node *make_sin(Node *a) { return make_fn(NODE_SIN, a); }
Node *make_cos(Node *a) { return make_fn(NODE_COS, a); }
Node *make_tan(Node *a) { return make_fn(NODE_TAN, a); }
Node *make_sec(Node *a) { return make_fn(NODE_SEC, a); }
Node *make_csc(Node *a) { return make_fn(NODE_CSC, a); }
Node *make_cot(Node *a) { return make_fn(NODE_COT, a); }
Node *make_arcsin(Node *a) { return make_fn(NODE_ARCSIN, a); }
Node *make_arccos(Node *a) { return make_fn(NODE_ARCCOS, a); }
Node *make_arctan(Node *a) { return make_fn(NODE_ARCTAN, a); }
Node *make_exp(Node *a) { return make_fn(NODE_EXP, a); }
Node *make_ln(Node *a) { return make_fn(NODE_LN, a); }
Node *make_sqrt(Node *a) { return make_fn(NODE_SQRT, a); }
Node *make_abs(Node *a) { return make_fn(NODE_ABS, a); }

Node *clone(Node *n) {
    if (!n) return NULL;
    Node *c = new_node(n->type);
    c->value = n->value;
    c->left = clone(n->left);
    c->right = clone(n->right);
    return c;
}

void free_node(Node *n) {
    if (!n) return;
    free_node(n->left);
    free_node(n->right);
    free(n);
}

/* ==================== Parser ==================== */

/* Grammar:
   expr    → term (('+'|'-') term)*
   term    → factor (('*'|'/') factor)*
   factor  → unary ('^' unary)?
   unary   → ('+'|'-') unary | primary
   primary → NUMBER | VAR | '(' expr ')' | IDENTIFIER '(' expr ')'
*/

Node *parse_expr(TokenStream *ts);

Node *parse_primary(TokenStream *ts) {
    Token t = peek(ts);
    if (t.type == TOK_NUM) {
        advance(ts);
        return make_const(t.num_val);
    }
    if (t.type == TOK_ID) {
        advance(ts);
        if (peek(ts).type == TOK_LPAREN) {
            advance(ts);
            Node *arg = parse_expr(ts);
            if (!match(ts, TOK_RPAREN)) { free_node(arg); return NULL; }
            if (strcmp(t.str_val, "sin") == 0) return make_sin(arg);
            if (strcmp(t.str_val, "cos") == 0) return make_cos(arg);
            if (strcmp(t.str_val, "tan") == 0) return make_tan(arg);
            if (strcmp(t.str_val, "sec") == 0) return make_sec(arg);
            if (strcmp(t.str_val, "csc") == 0) return make_csc(arg);
            if (strcmp(t.str_val, "cot") == 0) return make_cot(arg);
            if (strcmp(t.str_val, "arcsin") == 0) return make_arcsin(arg);
            if (strcmp(t.str_val, "arccos") == 0) return make_arccos(arg);
            if (strcmp(t.str_val, "arctan") == 0) return make_arctan(arg);
            if (strcmp(t.str_val, "exp") == 0 || strcmp(t.str_val, "e") == 0) return make_exp(arg);
            if (strcmp(t.str_val, "ln") == 0 || strcmp(t.str_val, "log") == 0) return make_ln(arg);
            if (strcmp(t.str_val, "sqrt") == 0) return make_sqrt(arg);
            if (strcmp(t.str_val, "abs") == 0) return make_abs(arg);
            free_node(arg);
            fprintf(stderr, "unknown function: %s\n", t.str_val);
            return NULL;
        }
        if (strcmp(t.str_val, "x") == 0) return make_var();
        if (strcmp(t.str_val, "pi") == 0) return make_const(3.141592653589793);
        if (strcmp(t.str_val, "e") == 0) return make_const(2.718281828459045);
        fprintf(stderr, "unknown identifier: %s\n", t.str_val);
        return NULL;
    }
    if (match(ts, TOK_LPAREN)) {
        Node *n = parse_expr(ts);
        if (!match(ts, TOK_RPAREN)) { free_node(n); return NULL; }
        return n;
    }
    return NULL;
}

Node *parse_unary(TokenStream *ts) {
    if (match(ts, TOK_MINUS)) {
        Node *n = parse_unary(ts);
        if (!n) return NULL;
        if (n->type == NODE_CONST) { n->value = -n->value; return n; }
        return make_neg(n);
    }
    if (match(ts, TOK_PLUS)) return parse_unary(ts);
    return parse_primary(ts);
}

Node *parse_factor(TokenStream *ts) {
    Node *n = parse_unary(ts);
    if (!n) return NULL;
    while (peek(ts).type == TOK_POW) {
        advance(ts);
        Node *r = parse_unary(ts);
        if (!r) { free_node(n); return NULL; }
        n = make_pow(n, r);
    }
    return n;
}

Node *parse_term(TokenStream *ts) {
    Node *n = parse_factor(ts);
    if (!n) return NULL;
    while (peek(ts).type == TOK_MUL || peek(ts).type == TOK_DIV) {
        TokenType op = advance(ts).type;
        Node *r = parse_factor(ts);
        if (!r) { free_node(n); return NULL; }
        n = (op == TOK_MUL) ? make_mul(n, r) : make_div(n, r);
    }
    return n;
}

Node *parse_expr(TokenStream *ts) {
    Node *n = parse_term(ts);
    if (!n) return NULL;
    while (peek(ts).type == TOK_PLUS || peek(ts).type == TOK_MINUS) {
        TokenType op = advance(ts).type;
        Node *r = parse_term(ts);
        if (!r) { free_node(n); return NULL; }
        n = (op == TOK_PLUS) ? make_add(n, r) : make_sub(n, r);
    }
    return n;
}

Node *parse(const char *input) {
    TokenStream ts = lex(input);
    if (ts.tokens[0].type == TOK_ERR) {
        fprintf(stderr, "lex error\n");
        return NULL;
    }
    Node *n = parse_expr(&ts);
    if (!n || peek(&ts).type != TOK_END) {
        fprintf(stderr, "parse error near: ...\n");
        free_node(n);
        return NULL;
    }
    return n;
}

/* ==================== Simplifier ==================== */

int is_const(Node *n) { return n && n->type == NODE_CONST; }
int is_var(Node *n) { return n && n->type == NODE_VAR; }
int is_zero(Node *n) { return is_const(n) && fabs(n->value) < 1e-12; }
int is_one(Node *n) { return is_const(n) && fabs(n->value - 1.0) < 1e-12; }
int is_negative_one(Node *n) { return is_const(n) && fabs(n->value + 1.0) < 1e-12; }

Node *simplify(Node *n) {
    if (!n) return NULL;
    n->left = simplify(n->left);
    n->right = simplify(n->right);

    switch (n->type) {
        case NODE_ADD: {
            if (is_zero(n->left)) { Node *r = n->right; n->right = NULL; free_node(n); return r; }
            if (is_zero(n->right)) { Node *l = n->left; n->left = NULL; free_node(n); return l; }
            if (is_const(n->left) && is_const(n->right)) {
                double v = n->left->value + n->right->value;
                free_node(n); return make_const(v);
            }
            /* a + (-b) → a - b */
            if (n->right && n->right->type == NODE_NEG) {
                Node *inner = n->right->left;
                n->right->left = NULL;
                free_node(n->right);
                n->right = inner;
                n->type = NODE_SUB;
                return simplify(n);
            }
            /* (-a) + b → b - a */
            if (n->left && n->left->type == NODE_NEG) {
                Node *inner = n->left->left;
                n->left->left = NULL;
                free_node(n->left);
                n->left = n->right;
                n->right = inner;
                n->type = NODE_SUB;
                return simplify(n);
            }
            break;
        }
        case NODE_SUB: {
            if (is_zero(n->right)) { Node *l = n->left; n->left = NULL; free_node(n); return l; }
            if (is_const(n->left) && is_const(n->right)) {
                double v = n->left->value - n->right->value;
                free_node(n); return make_const(v);
            }
            /* a - (-b) → a + b */
            if (n->right && n->right->type == NODE_NEG) {
                Node *inner = n->right->left;
                n->right->left = NULL;
                free_node(n->right);
                n->right = inner;
                n->type = NODE_ADD;
                return simplify(n);
            }
            /* a - (c * (-b)) → a + (c * b) */
            if (n->right && n->right->type == NODE_MUL && n->right->right &&
                n->right->right->type == NODE_NEG) {
                Node *inner = n->right->right->left;
                n->right->right->left = NULL;
                free_node(n->right->right);
                n->right->right = inner;
                n->type = NODE_ADD;
                return simplify(n);
            }
            break;
        }
        case NODE_MUL: {
            if (is_zero(n->left) || is_zero(n->right)) { free_node(n); return make_const(0); }
            if (is_one(n->left)) { Node *r = n->right; n->right = NULL; free_node(n); return r; }
            if (is_one(n->right)) { Node *l = n->left; n->left = NULL; free_node(n); return l; }
            if (is_negative_one(n->left)) {
                Node *r = n->right; n->right = NULL; free_node(n);
                return make_neg(r);
            }
            if (is_negative_one(n->right)) {
                Node *l = n->left; n->left = NULL; free_node(n);
                return make_neg(l);
            }
            if (is_const(n->left) && is_const(n->right)) {
                double v = n->left->value * n->right->value;
                free_node(n); return make_const(v);
            }
            /* c * (expr / c) → expr */
            if (n->right && n->right->type == NODE_DIV && is_const(n->left) &&
                is_const(n->right->right) &&
                fabs(n->left->value - n->right->right->value) < 1e-12) {
                Node *inner = n->right->left;
                n->right->left = NULL;
                free_node(n);
                return inner;
            }
            /* c1 * (expr / c2) → (c1/c2) * expr */
            if (n->right && n->right->type == NODE_DIV && is_const(n->left) &&
                is_const(n->right->right)) {
                double ratio = n->left->value / n->right->right->value;
                Node *inner = n->right->left;
                n->right->left = NULL;
                if (fabs(ratio - 1.0) < 1e-12) { free_node(n); return inner; }
                if (fabs(ratio) < 1e-12) { free_node(n); free_node(inner); return make_const(0); }
                n->left->value = ratio;
                n->right = inner;
                return n;
            }
            /* (expr / c) * c → expr */
            if (n->left && n->left->type == NODE_DIV && is_const(n->right) &&
                is_const(n->left->right) &&
                fabs(n->right->value - n->left->right->value) < 1e-12) {
                Node *inner = n->left->left;
                n->left->left = NULL;
                free_node(n);
                return inner;
            }
            /* (expr / c1) * c2 → (c2/c1) * expr */
            if (n->left && n->left->type == NODE_DIV && is_const(n->right) &&
                is_const(n->left->right)) {
                double ratio = n->right->value / n->left->right->value;
                Node *inner = n->left->left;
                n->left->left = NULL;
                if (fabs(ratio - 1.0) < 1e-12) { free_node(n); return inner; }
                if (fabs(ratio) < 1e-12) { free_node(n); free_node(inner); return make_const(0); }
                n->right = inner;
                n->left->value = ratio;
                return n;
            }
            /* c1 * (c2 * expr) → (c1*c2) * expr */
            if (is_const(n->left) && n->right && n->right->type == NODE_MUL &&
                is_const(n->right->left)) {
                double newc = n->left->value * n->right->left->value;
                Node *inner = n->right->right;
                n->right->right = NULL;
                free_node(n->right);
                n->right = inner;
                n->left->value = newc;
                if (fabs(newc) < 1e-12) { free_node(n); return make_const(0); }
                if (fabs(newc - 1.0) < 1e-12) { Node *r = n->right; n->right = NULL; free_node(n); return r; }
                if (fabs(newc + 1.0) < 1e-12) { Node *r = n->right; n->right = NULL; free_node(n); return make_neg(r); }
                return n;
            }
            /* (c1 * expr) * c2 → (c1*c2) * expr */
            if (n->left && n->left->type == NODE_MUL && is_const(n->left->left) &&
                is_const(n->right)) {
                double newc = n->left->left->value * n->right->value;
                Node *inner = n->left->right;
                n->left->right = NULL;
                free_node(n->left);
                if (fabs(newc) < 1e-12) { free_node(n); free_node(inner); return make_const(0); }
                if (fabs(newc - 1.0) < 1e-12) { free_node(n); return inner; }
                if (fabs(newc + 1.0) < 1e-12) { free_node(n); return make_neg(inner); }
                n->left = make_const(newc);
                n->right = inner;
                return n;
            }
            break;
        }
        case NODE_DIV: {
            if (is_zero(n->left)) { free_node(n); return make_const(0); }
            if (is_one(n->right)) { Node *l = n->left; n->left = NULL; free_node(n); return l; }
            if (is_const(n->left) && is_const(n->right)) {
                double v = n->left->value / n->right->value;
                free_node(n); return make_const(v);
            }
            break;
        }
        case NODE_NEG: {
            if (is_zero(n->left)) { free_node(n); return make_const(0); }
            if (n->left->type == NODE_NEG) {
                Node *inner = n->left->left;
                n->left->left = NULL;
                free_node(n->left);
                free_node(n);
                return inner;
            }
            if (is_const(n->left)) {
                double v = -n->left->value;
                free_node(n); return make_const(v);
            }
            break;
        }
        case NODE_POW: {
            if (is_zero(n->right)) { free_node(n); return make_const(1); }
            if (is_one(n->right)) { Node *b = n->left; n->left = NULL; free_node(n); return b; }
            if (is_const(n->left) && is_const(n->right)) {
                double v = pow(n->left->value, n->right->value);
                free_node(n); return make_const(v);
            }
            break;
        }
        default: break;
    }
    return n;
}

/* ==================== Pattern Helpers ==================== */

int is_linear(Node *n, double *a, double *b) {
    if (!n) return 0;
    if (is_var(n)) { *a = 1.0; *b = 0.0; return 1; }
    if (is_const(n)) { *a = 0.0; *b = n->value; return 1; }
    if (n->type == NODE_ADD) {
        double al, bl, ar, br;
        int ll = is_linear(n->left, &al, &bl);
        int rl = is_linear(n->right, &ar, &br);
        if (ll && rl) { *a = al + ar; *b = bl + br; return 1; }
    }
    if (n->type == NODE_SUB) {
        double al, bl, ar, br;
        int ll = is_linear(n->left, &al, &bl);
        int rl = is_linear(n->right, &ar, &br);
        if (ll && rl) { *a = al - ar; *b = bl - br; return 1; }
    }
    if (n->type == NODE_MUL) {
        if (is_const(n->left) && is_var(n->right)) { *a = n->left->value; *b = 0.0; return 1; }
        if (is_var(n->left) && is_const(n->right)) { *a = n->right->value; *b = 0.0; return 1; }
        if (is_const(n->left)) {
            double ai, bi;
            if (is_linear(n->right, &ai, &bi)) {
                *a = n->left->value * ai;
                *b = n->left->value * bi;
                return 1;
            }
        }
        if (is_const(n->right)) {
            double ai, bi;
            if (is_linear(n->left, &ai, &bi)) {
                *a = n->right->value * ai;
                *b = n->right->value * bi;
                return 1;
            }
        }
    }
    return 0;
}

/* check if node is of form [var] (single variable x) */
int is_simple_var_arg(Node *n) {
    return is_var(n);
}

/* ==================== Integrator ==================== */

/* Forward declaration */
Node *integrate(Node *n);

/* Helper: integrate a function with linear argument handling */
Node *integrate_fn(Node *(*base_int)(Node *), Node *arg) {
    double a, b;
    int linear = is_linear(arg, &a, &b);
    Node *result = base_int(clone(arg));
    if (linear && fabs(a) > 1e-12 && fabs(a - 1.0) > 1e-12) {
        result = make_mul(make_const(1.0 / a), result);
    }
    return result;
}

/* Base integrals (without linear adjustment) */
Node *base_int_sin(Node *arg) { return make_neg(make_cos(arg)); }
Node *base_int_cos(Node *arg) { return make_sin(arg); }
Node *base_int_tan(Node *arg) { return make_neg(make_ln(make_abs(make_cos(arg)))); }
Node *base_int_sec2(Node *arg) { return make_tan(arg); }
Node *base_int_csc2(Node *arg) { return make_neg(make_cot(arg)); }
Node *base_int_sec_tan(Node *arg) { return make_sec(arg); }
Node *base_int_csc_cot(Node *arg) { return make_neg(make_csc(arg)); }
Node *base_int_exp(Node *arg) { return make_exp(arg); }

/* Check if node is a power of a specific function type */
int is_fn_pow(Node *n, NodeType ft, double exp_val) {
    if (!n) return 0;
    if (n->type != NODE_POW) return 0;
    if (!n->left || n->left->type != ft) return 0;
    if (!is_const(n->right)) return 0;
    return fabs(n->right->value - exp_val) < 1e-10;
}

Node *integrate(Node *n) {
    if (!n) return NULL;

    switch (n->type) {
        /* ∫ c dx = c*x */
        case NODE_CONST:
            return make_mul(clone(n), make_var());

        /* ∫ x dx = x²/2 */
        case NODE_VAR:
            return make_div(make_pow(make_var(), make_const(2.0)), make_const(2.0));

        /* ∫ (-f) dx = -∫f */
        case NODE_NEG: {
            Node *inner = integrate(n->left);
            if (!inner) return NULL;
            return make_neg(inner);
        }

        /* ∫ (f+g) = ∫f + ∫g */
        case NODE_ADD: {
            Node *l = integrate(n->left);
            Node *r = integrate(n->right);
            if (!l || !r) { free_node(l); free_node(r); return NULL; }
            return make_add(l, r);
        }

        /* ∫ (f-g) = ∫f - ∫g */
        case NODE_SUB: {
            Node *l = integrate(n->left);
            Node *r = integrate(n->right);
            if (!l || !r) { free_node(l); free_node(r); return NULL; }
            return make_sub(l, r);
        }

        /* ∫ (c * f) = c * ∫f */
        case NODE_MUL: {
            if (is_const(n->left)) {
                Node *r = integrate(n->right);
                if (!r) return NULL;
                return make_mul(clone(n->left), r);
            }
            if (is_const(n->right)) {
                Node *l = integrate(n->left);
                if (!l) return NULL;
                return make_mul(clone(n->right), l);
            }
            return NULL;
        }

        /* ∫ 1/x dx = ln|x|, ∫ c/x dx = c*ln|x|, ∫ 1/(a²+x²) dx = (1/a)arctan(x/a) */
        case NODE_DIV: {
            if (is_one(n->left) && is_var(n->right)) {
                return make_ln(make_abs(make_var()));
            }
            /* ∫ c/(a*x+b) dx = (c/a)*ln|a*x+b| */
            if (is_const(n->left) || is_one(n->left)) {
                double da, db;
                if (is_linear(n->right, &da, &db) && fabs(da) > 1e-12) {
                    return make_mul(make_const(n->left->value / da),
                                    make_ln(make_abs(clone(n->right))));
                }
            }
            if (is_one(n->left) && n->right->type == NODE_ADD) {
                double a_sq = -1.0;
                Node *add = n->right;
                if (is_const(add->left) && add->right->type == NODE_POW &&
                    is_var(add->right->left) && is_const(add->right->right) &&
                    fabs(add->right->right->value - 2.0) < 1e-10) {
                    a_sq = add->left->value;
                } else if (is_const(add->right) && add->left->type == NODE_POW &&
                           is_var(add->left->left) && is_const(add->left->right) &&
                           fabs(add->left->right->value - 2.0) < 1e-10) {
                    a_sq = add->right->value;
                }
                if (a_sq > 0) {
                    double a = sqrt(a_sq);
                    return make_mul(make_const(1.0 / a),
                                    make_arctan(make_div(make_var(), make_const(a))));
                }
            }
            /* ∫ 1/sqrt(a² - x²) dx = arcsin(x/a) */
            if (is_one(n->left) && n->right->type == NODE_SQRT &&
                n->right->left && n->right->left->type == NODE_SUB) {
                Node *sub = n->right->left;
                double a_sq = -1.0;
                if (is_const(sub->left) && sub->right->type == NODE_POW &&
                    is_var(sub->right->left) && is_const(sub->right->right) &&
                    fabs(sub->right->right->value - 2.0) < 1e-10) {
                    a_sq = sub->left->value;
                }
                if (a_sq > 0) {
                    double a = sqrt(a_sq);
                    return make_arcsin(make_div(make_var(), make_const(a)));
                }
            }
            return NULL;
        }

        /* ∫ xⁿ dx = xⁿ⁺¹/(n+1),  ∫ 1/x dx = ln|x|,  ∫ aˣ dx = aˣ/ln(a) */
        case NODE_POW: {
            if (is_var(n->left) && is_const(n->right)) {
                double e = n->right->value;
                if (fabs(e + 1.0) > 1e-12) {
                    return make_div(make_pow(make_var(), make_const(e + 1.0)),
                                    make_const(e + 1.0));
                }
            }
            /* ∫ a^(kx+b) dx = a^(kx+b) / (k*ln(a)) */
            if (is_const(n->left)) {
                double a_val = n->left->value;
                double ak, bk;
                if (is_linear(n->right, &ak, &bk)) {
                    if (fabs(ak) < 1e-12)
                        return make_mul(make_pow(clone(n->left), make_const(bk)), make_var());
                    return make_div(make_pow(clone(n->left), clone(n->right)),
                                    make_const(ak * log(a_val)));
                }
            }
            /* sec²(arg) → tan(arg) */
            if (n->left->type == NODE_SEC && is_const(n->right) && fabs(n->right->value - 2.0) < 1e-10) {
                return integrate_fn(base_int_sec2, n->left->left);
            }
            /* csc²(arg) → -cot(arg) */
            if (n->left->type == NODE_CSC && is_const(n->right) && fabs(n->right->value - 2.0) < 1e-10) {
                return integrate_fn(base_int_csc2, n->left->left);
            }
            return NULL;
        }

        /* sin(arg) */
        case NODE_SIN:
            return integrate_fn(base_int_sin, n->left);

        /* cos(arg) */
        case NODE_COS:
            return integrate_fn(base_int_cos, n->left);

        /* tan(arg) */
        case NODE_TAN:
            return integrate_fn(base_int_tan, n->left);

        /* sec(arg) alone is not elementary (∫ sec x = ln|sec x + tan x|) */
        /* but sec(arg)*tan(arg) is integrable */
        /* We handle sec(x)*tan(x) in MUL case via pattern matching */
        case NODE_SEC:
        case NODE_CSC:
        case NODE_COT:
            return NULL;

        /* e^x */
        case NODE_EXP: {
            double a, b;
            if (is_linear(n->left, &a, &b)) {
                if (fabs(a) < 1e-12) return make_mul(make_exp(make_const(b)), make_var());
                return make_div(make_exp(clone(n->left)), make_const(a));
            }
            return NULL;
        }

        /* ∫ ln(x) dx = x*ln(x) - x */
        case NODE_LN: {
            if (is_var(n->left)) {
                return make_sub(make_mul(make_var(), make_ln(make_var())), make_var());
            }
            return NULL;
        }

        /* ∫ 1/sqrt(a²-x²) dx = arcsin(x/a) */
        /* We detect this as power(sqrt(...), -1) or 1/sqrt(...) pattern */
        case NODE_SQRT:
            return NULL;

        default:
            return NULL;
    }
}

/* ==================== Printer ==================== */

int prec(NodeType t) {
    switch (t) {
        case NODE_ADD: case NODE_SUB: return 1;
        case NODE_MUL: case NODE_DIV: return 2;
        case NODE_NEG: return 3;
        case NODE_POW: return 4;
        default: return 5;
    }
}

int is_right_assoc(NodeType t) {
    return t == NODE_POW;
}

void print_node(Node *n, int parent_prec) {
    if (!n) return;

    switch (n->type) {
        case NODE_CONST: {
            if (fabs(n->value - 2.718281828459045) < 1e-6)
                printf("e");
            else if (n->value == floor(n->value) && fabs(n->value) < 1e12)
                printf("%.0f", n->value);
            else
                printf("%g", n->value);
            break;
        }
        case NODE_VAR:
            printf("x");
            break;
        case NODE_ADD: {
            int need_paren = parent_prec > prec(NODE_ADD);
            if (need_paren) printf("(");
            print_node(n->left, prec(NODE_ADD));
            printf(" + ");
            print_node(n->right, prec(NODE_ADD) + 1);
            if (need_paren) printf(")");
            break;
        }
        case NODE_SUB: {
            int need_paren = parent_prec > prec(NODE_SUB);
            if (need_paren) printf("(");
            print_node(n->left, prec(NODE_SUB));
            printf(" - ");
            print_node(n->right, prec(NODE_SUB) + 1);
            if (need_paren) printf(")");
            break;
        }
        case NODE_MUL: {
            int p = prec(NODE_MUL);
            int need_paren = p < parent_prec;
            /* c * (-expr) → -c*expr */
            if (n->right && n->right->type == NODE_NEG && is_const(n->left)) {
                if (need_paren) printf("(");
                double v = n->left->value;
                if (v == floor(v) && fabs(v) < 1e12)
                    printf("%.0f", -v);
                else
                    printf("%g", -v);
                printf("*");
                print_node(n->right->left, p);
                if (need_paren) printf(")");
                break;
            }
            /* c * (-expr) via left NEG (less common) */
            if (n->left && n->left->type == NODE_NEG && is_const(n->right)) {
                if (need_paren) printf("(");
                double v = n->right->value;
                if (v == floor(v) && fabs(v) < 1e12)
                    printf("%.0f", -v);
                else
                    printf("%g", -v);
                printf("*");
                print_node(n->left->left, p);
                if (need_paren) printf(")");
                break;
            }
            int left_is_simple = is_const(n->left) || is_var(n->left) ||
                                 n->left->type == NODE_SIN || n->left->type == NODE_COS ||
                                 n->left->type == NODE_TAN || n->left->type == NODE_SEC ||
                                 n->left->type == NODE_CSC || n->left->type == NODE_COT ||
                                 n->left->type == NODE_EXP || n->left->type == NODE_LN ||
                                 n->left->type == NODE_SQRT || n->left->type == NODE_ABS ||
                                 n->left->type == NODE_NEG ||
                                 n->left->type == NODE_ARCSIN || n->left->type == NODE_ARCCOS ||
                                 n->left->type == NODE_ARCTAN;
            if (need_paren) printf("(");
            if (is_const(n->left) && fabs(n->left->value) < 1e-12) { printf("0"); break; }
            if (is_negative_one(n->left) && need_paren) {
                printf("-");
                print_node(n->right, p);
            } else if (is_negative_one(n->left)) {
                print_node(n->right, p);
            } else {
                if (left_is_simple)
                    print_node(n->left, p);
                else {
                    printf("(");
                    print_node(n->left, p);
                    printf(")");
                }
                printf("*");
                print_node(n->right, p + 1);
            }
            if (need_paren) printf(")");
            break;
        }
        case NODE_DIV: {
            int need_paren = parent_prec > prec(NODE_DIV);
            if (need_paren) printf("(");
            print_node(n->left, prec(NODE_DIV) + 1);
            printf("/");
            if (n->right->type == NODE_ADD || n->right->type == NODE_SUB ||
                n->right->type == NODE_MUL || n->right->type == NODE_DIV)
                printf("(");
            print_node(n->right, prec(NODE_DIV) + 1);
            if (n->right->type == NODE_ADD || n->right->type == NODE_SUB ||
                n->right->type == NODE_MUL || n->right->type == NODE_DIV)
                printf(")");
            if (need_paren) printf(")");
            break;
        }
        case NODE_NEG: {
            if (is_const(n->left)) { printf("%g", -n->left->value); break; }
            printf("-");
            if (n->left->type == NODE_ADD || n->left->type == NODE_SUB) printf("(");
            print_node(n->left, prec(NODE_NEG));
            if (n->left->type == NODE_ADD || n->left->type == NODE_SUB) printf(")");
            break;
        }
        case NODE_POW: {
            int p = prec(NODE_POW);
            int need_paren = p < parent_prec;
            if (need_paren) printf("(");
            /* base: wrap in parens if it's an op with lower precedence (is guaranteed), or functions for ^2 etc */
            if (n->left->type == NODE_ADD || n->left->type == NODE_SUB)
                printf("(");
            print_node(n->left, p);
            if (n->left->type == NODE_ADD || n->left->type == NODE_SUB)
                printf(")");
            printf("^");
            print_node(n->right, p + 1);
            if (need_paren) printf(")");
            break;
        }
        case NODE_SIN: printf("sin("); print_node(n->left, 0); printf(")"); break;
        case NODE_COS: printf("cos("); print_node(n->left, 0); printf(")"); break;
        case NODE_TAN: printf("tan("); print_node(n->left, 0); printf(")"); break;
        case NODE_SEC: printf("sec("); print_node(n->left, 0); printf(")"); break;
        case NODE_CSC: printf("csc("); print_node(n->left, 0); printf(")"); break;
        case NODE_COT: printf("cot("); print_node(n->left, 0); printf(")"); break;
        case NODE_ARCSIN: printf("arcsin("); print_node(n->left, 0); printf(")"); break;
        case NODE_ARCCOS: printf("arccos("); print_node(n->left, 0); printf(")"); break;
        case NODE_ARCTAN: printf("arctan("); print_node(n->left, 0); printf(")"); break;
        case NODE_EXP: printf("e^("); print_node(n->left, 0); printf(")"); break;
        case NODE_LN: printf("ln("); print_node(n->left, 0); printf(")"); break;
        case NODE_SQRT: printf("sqrt("); print_node(n->left, 0); printf(")"); break;
        case NODE_ABS: printf("|"); print_node(n->left, 0); printf("|"); break;
    }
}

void print_expr(Node *n) {
    print_node(simplify(n), 0);
}

/* ==================== Main ==================== */

int main() {
    char input[MAX_EXPR];

    printf("Indefinite Integral Calculator (variable: x)\n");
    printf("Enter expressions like: 3*x^2 + sin(2*x) + 1/x\n");
    printf("Supported: sin, cos, tan, sec, csc, cot, arcsin, arccos, arctan, exp, ln, sqrt\n");
    printf("Type 'exit' to quit.\n\n");

    while (1) {
        printf("∫ ");
        if (!fgets(input, sizeof(input), stdin)) break;
        input[strcspn(input, "\n")] = '\0';
        if (strcmp(input, "exit") == 0 || strcmp(input, "quit") == 0) break;
        if (strlen(input) == 0) continue;

        Node *expr = parse(input);
        if (!expr) {
            printf("  (parse error)\n\n");
            continue;
        }

        Node *result = integrate(expr);
        if (!result) {
            printf("  (cannot integrate)\n\n");
            free_node(expr);
            continue;
        }

        result = simplify(result);
        printf("  = ");
        print_expr(result);
        printf(" + C\n\n");

        free_node(expr);
        free_node(result);
    }

    printf("Goodbye!\n");
    return 0;
}
