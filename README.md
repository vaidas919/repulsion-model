# Repulsion model

An AI model that is not an LLM. It starts from repulsion, not language.

A living being first needs to get away from harm, or stop taking it in. Everything else grows from that.

## Core ideas

- **Repulsion** is avoidance of negative outcomes. It is a number.
- **Felt** repulsion is a pressure, like tiredness or hunger. It grows exponentially until relieved.
- **Learned** repulsion is a memory attached to an object and an action.
- **Relief** is the drop in repulsion. It is the only "good" while pressure exists.
- **Pull**, the seeking of pleasure, only acts where nothing needs relief.
- Everything is **local**, like a branch of the Mandelbrot set. Tired legs do not make the wings tired.
- There is **no final set of weights** and no tick. A `while (1)` loop runs on feedback.

## Three routes to relief

1. **Rest**: pressure drains slowly.
2. **Outcome**: reaching the goal clears it suddenly.
3. **Handover**: another branch takes the load.

## The ladybird

A ladybird climbs a blade of grass with segments at different inclines.

- Leg tiredness grows faster on steep segments.
- She insists while legs are below tolerance + hunger. Above that, the legs win and she rests.
- At the tip, the legs get sudden relief and flight unlocks. The wings take over.
- At the flower she eats. Food is the end of suffering.
- With nothing to relieve, pull is free. Then a new blade starts.

## Programs

| Program | What it is |
|---|---|
| `src/unit.c` | The smallest pull-null deliberation. Pressure and its change only. |
| `tests/test_unit.c` | Checks for the unit, named with human markers like "bad thing here". |
| `src/life.c` | Nodes built from the unit alone, in an open world of soil, water and sun. |
| `src/genesis.c` | One seed, fed back into itself. What stays bounded survives. |
| `src/model.c` | The first ladybird, with hand-written rules. |
| `web/index.html` | The ladybird in the browser. |

The premises are in [FOUNDATIONS.md](FOUNDATIONS.md).

```sh
make            # build everything
make test       # run the unit checks
./life -r 2000  # a colony from one seed, drawn every 2000 steps
./genesis -a    # watch the set grow from one seed
```

## Run the ladybird

C version, in the terminal:

```sh
make
./ladybird                # runs forever, Ctrl-C prints the mesh
./ladybird -f -d 120      # fast, 120 simulated seconds
./ladybird -g 0.15 -s 70  # hungrier, steeper blades
```

Options: `-k` leg growth, `-t` tolerance, `-g` hunger growth, `-s` max blade angle, `-x` time speed, `-d` duration, `-f` fast, `-q` quiet.

Web version: open `web/index.html` in a browser.

## State as key => value

```php
she => [
  phase => 'climb',
  tolerance => 2.5,
  pull => [route => [climb, tip, fly, food], mode => 'relief'],
  felt => [hunger => 0.8, growth => 0.06],
  legs => [felt => [tiredness => 0.1, growth => 0.55, decay => 0.5]],
  wings => [felt => [tiredness => 0.1, growth => 0.35, decay => 0.6]],
]
```

The numbers are starting guesses for the model, not measured ladybird biology.
