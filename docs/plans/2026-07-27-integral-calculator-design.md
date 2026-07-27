# Indefinite Integral Calculator — Design

## Goal
A C program that reads a mathematical expression string, symbolically integrates it with respect to `x`, and prints the result (with `+ C`).

## Input / Output
- Input: a single-line expression like `3*x^2 + sin(2*x)`
- Output: the indefinite integral, e.g. `x^3 - (1/2)*cos(2*x) + C`

## Architecture

```
Input String
  → Lexer (tokenize)
    → Parser (recursive descent → AST)
      → Integrator (recursive rule matching → result AST)
        → Simplifier (normalize/constant-fold → final AST)
          → Printer (AST → string)
```

## Components

### 1. Lexer
- Token types: NUMBER, IDENTIFIER, OPERATOR(+,-,*,/,^), LPAREN, RPAREN, COMMA
- Strips whitespace

### 2. AST Nodes
| Node Type     | Fields                          |
|---------------|----------------------------------|
| CONSTANT      | double value                     |
| VARIABLE      | —                                |
| BINARY_OP     | op, left*, right*                |
| FUNCTION      | func_type (SIN/COS/...), arg*    |

### 3. Parser (recursive descent)
Grammar:
```
expr     → term (('+'|'-') term)*
term     → factor (('*'|'/') factor)*
factor   → power ('^' power)?
power    → unary ('^' unary)?
unary    → ('+'|'-') unary | primary
primary  → NUMBER | VARIABLE | '(' expr ')' | IDENTIFIER '(' expr ')'
```

### 4. Integrator
Recursive integration rules:

1. **Sum rule**: ∫(f+g) = ∫f + ∫g
2. **Constant multiple**: ∫(c·f) = c·∫f
3. **Power rule**: ∫xⁿ = xⁿ⁺¹/(n+1),  ∫1/x = ln|x|
4. **Exp**: ∫eˣ = eˣ,  ∫aˣ = aˣ/ln(a)
5. **Trig**: sin→-cos, cos→sin, tan→-ln|cos|, sec²→tan, csc²→-cot, sec·tan→sec, csc·cot→-csc
6. **Inverse trig**: 1/√(a²-x²)→arcsin(x/a), 1/(a²+x²)→(1/a)arctan(x/a)
7. **Log**: ∫ln(x) = x·ln(x)−x
8. **Linear substitution**: f(ax+b) → (1/a)·F(ax+b) where F = ∫f

### 5. Simplifier
- `0 + f → f`, `f + 0 → f`
- `1 * f → f`, `0 * f → 0`
- `f / 1 → f`
- `f - f → 0`
- Constant folding (numeric eval of constant sub-expressions)

### 6. Printer
- Standard infix notation with parentheses only where needed
- Precedence-aware: `*` binds tighter than `+`, `^` binds tightest
- Functions printed as `name(arg)`

## Supported Functions
xⁿ, eˣ, aˣ, sin, cos, tan, sec, csc, cot, arcsin, arccos, arctan, ln, sqrt, and all with linear arguments (ax+b).

## Limitations
- Product rule (∫u·dv = uv − ∫v·du) not implemented
- Substitution beyond linear not implemented
- Only single variable `x`
