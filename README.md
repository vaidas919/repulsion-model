# Repulsion model

An AI model that is not an LLM. It starts from repulsion, not language.

This repo holds only the fundamentals: the premises and the smallest unit. Modelling and outcomes live in [repulsion-lab](https://github.com/vaidas919/repulsion-lab), which runs until proof of these fundamentals is found. Outcomes never change this repo.

## Core ideas

- **Null** is repulsion. It drives pressure back toward zero, toward the end of suffering.
- **Pull** is the seeking of a pleasant experience. It acts only where nothing needs relief.
- **Relief** is the drop in pressure. While pressure exists, it is the only good.
- Everything is **local**, like a branch of the Mandelbrot set. Every point follows the same rule.
- There is **no training, no benchmark and no final set of weights**. Cells do not approximate, they produce.
- **Intelligent action** is judged by its outcomes on others, at every level.

The full premises are in [FOUNDATIONS.md](FOUNDATIONS.md).

## The unit

`src/unit.c` is the smallest deliberation. It holds only:

1. constants taken from chemistry, given and never simulated
2. pressure and its change
3. the pull-null deliberation

There is no good or bad inside it. Those are human test markers and live only in `tests/`.

```sh
make test       # run the unit checks
```

## State as key => value

```php
unit => [
  p => 0.05,        // pressure
  rate => -0.2,     // change from contact here
  inflow => 0.0,    // pressure flowing in from touching units
]
```
