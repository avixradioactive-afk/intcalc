# Intcalc — Indefinite Integral Calculator

A symbolic indefinite integral calculator written in C. Parses mathematical expressions and returns the antiderivative with respect to `x`.

## Usage

```bash
./intcalc
```

Enter an expression at the prompt:

```
I 3*x^2 + 2*x + 1
  = x^3 + x^2 + x + C
```

## Supported Integrals

| Pattern | Example | Result |
|---------|---------|--------|
| Power | `x^n` | `x^(n+1)/(n+1)` |
| Constant multiple | `c*f(x)` | `c * ∫f` |
| Sum/Difference | `f ± g` | `∫f ± ∫g` |
| Sine | `sin(ax+b)` | `-(1/a)*cos(ax+b)` |
| Cosine | `cos(ax+b)` | `(1/a)*sin(ax+b)` |
| Tangent | `tan(ax+b)` | `-(1/a)*ln\|cos(ax+b)\|` |
| Secant squared | `sec²(ax+b)` | `(1/a)*tan(ax+b)` |
| Cosecant squared | `csc²(ax+b)` | `-(1/a)*cot(ax+b)` |
| Exponential | `e^(ax+b)` | `(1/a)*e^(ax+b)` |
| General exponential | `a^(kx+b)` | `a^(kx+b)/(k*ln a)` |
| Natural log | `ln(x)` | `x*ln(x) - x` |
| Rational (linear) | `c/(ax+b)` | `(c/a)*ln\|ax+b\|` |
| Arctangent | `1/(a²+x²)` | `(1/a)*arctan(x/a)` |
| Arcsine | `1/√(a²-x²)` | `arcsin(x/a)` |

All functions support linear arguments (e.g. `sin(2*x)`, `e^(3*x+1)`, `1/(2*x+1)`).

## Build

Requires a C99-compatible compiler:

```bash
gcc -o intcalc intcalc.c -lm
```

## Design

See [docs/plans/2026-07-27-integral-calculator-design.md](docs/plans/2026-07-27-integral-calculator-design.md).
