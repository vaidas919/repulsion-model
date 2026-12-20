/*
 * Life: pull-null nodes in an open world.
 *
 * The model knows nothing about plants, roots or leaves. A node is only a
 * place with two pressures, one for each thing the world can relieve:
 *
 *   a: lack of water  (relieved only in soil cells that hold water)
 *   b: lack of light  (relieved only in air cells the sun reaches)
 *
 * Both pressures grow exponentially. A node can only:
 *   - stay and take relief where it is (draining the soil: outcome on others)
 *   - hand pressure to touching nodes (handover)
 *   - spawn into an empty neighbour when near null (costs it pressure)
 *   - die when a pressure escapes
 *
 * Shading is an outcome on others: a node above takes light from those below.
 * The world (sun, rain) is outside the model. By default a simple day/night
 * driver feeds it; with -i, lines "sun => 0.4" or "rain => 1" on stdin do.
 *
 * We do not look for a flower. We look for any structure that keeps itself
 * inside the bounded set by its own actions.
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/select.h>
#include <unistd.h>

#define W 80
#define H 36
#define SOIL 14              /* bottom rows are soil */
#define GROUND (H - SOIL)    /* first soil row */
#define BASE 0.05
#define DEATH 5.0

typedef struct { int alive; double a, b; } Node;

static Node   node[H][W];
static double water[H][W];
static double sun = 1.0, day_len = 240;   /* steps per day */
static int    ext_input = 0, quiet = 0;
static long   steps = 6000;

static double rnd(void) { return (double)rand() / RAND_MAX; }

/* ---- the world: outside the model ---- */

static void rain(double amount) {
    for (int x = 0; x < W; x++)
        for (int y = GROUND; y < GROUND + 4; y++)
            water[y][x] = fmin(1.0, water[y][x] + amount * 0.25);
}

static void read_input(void) {
    fd_set fs; struct timeval tv = {0, 0};
    FD_ZERO(&fs); FD_SET(0, &fs);
    while (select(1, &fs, NULL, NULL, &tv) > 0) {
        char line[128]; double v;
        if (!fgets(line, sizeof line, stdin)) { ext_input = 0; return; }
        if (sscanf(line, " sun => %lf", &v) == 1) sun = v;
        else if (sscanf(line, " rain => %lf", &v) == 1) rain(v);
        FD_ZERO(&fs); FD_SET(0, &fs);
    }
}

static double light_now(long t) {
    if (ext_input) return sun;
    double l = sin(2 * M_PI * t / day_len);
    return l > 0 ? l * sun : 0;
}

/* ---- the model: one rule set for every node ---- */

static void step(long t, double dt) {
    double L = light_now(t);

    /* soil slowly regains water and water seeps down; rain when no outside input */
    for (int y = H - 1; y >= GROUND; y--)
        for (int x = 0; x < W; x++) {
            water[y][x] = fmin(1.0, water[y][x] + 0.003 * dt * 10);
            if (y > GROUND && water[y - 1][x] > water[y][x]) {
                double s = (water[y - 1][x] - water[y][x]) * 0.05;
                water[y - 1][x] -= s; water[y][x] += s;
            }
        }
    if (!ext_input && rnd() < 0.004) rain(1.0);

    /* light falls from above; every node takes some, shading those below */
    static double light[H][W];
    for (int x = 0; x < W; x++) {
        double l = L;
        for (int y = 0; y < H; y++) {
            if (y >= GROUND) { light[y][x] = 0; continue; }
            light[y][x] = l;
            if (node[y][x].alive) l *= 0.35;
        }
    }

    /* pressures grow, relief is taken where it exists */
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) {
            Node *n = &node[y][x];
            if (!n->alive) continue;
            n->a = fmax(BASE, n->a) * exp(0.08 * dt);
            n->b = fmax(BASE, n->b) * exp(0.08 * dt);
            if (y >= GROUND && water[y][x] > 0 && n->a > BASE) {
                /* take only what relieves the pressure: no hoarding */
                double u = fmin(fmin(water[y][x], 0.06 * dt * 10), (n->a - BASE) / 2.0);
                water[y][x] -= u;
                n->a = fmax(BASE, n->a - u * 2.0);
            }
            if (light[y][x] > 0)
                n->b = fmax(BASE, n->b - light[y][x] * 0.12 * dt * 10);
        }

    /* handover: pressure flows to touching nodes with less of it */
    static const int DX[4] = {1, -1, 0, 0}, DY[4] = {0, 0, 1, -1};
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) {
            Node *n = &node[y][x];
            if (!n->alive) continue;
            for (int k = 0; k < 2; k++) {          /* right and left/down pairs once */
                int nx = x + DX[k * 2], ny = y + DY[k * 2];
                if (k == 1) { nx = x; ny = y + 1; }
                if (nx >= W || ny >= H || !node[ny][nx].alive) continue;
                Node *m = &node[ny][nx];
                double fa = (n->a - m->a) * 0.25, fb = (n->b - m->b) * 0.25;
                n->a -= fa; m->a += fa; n->b -= fb; m->b += fb;
            }
        }

    /* spawn near null, die on escape */
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) {
            Node *n = &node[y][x];
            if (!n->alive) continue;
            if (n->a > DEATH || n->b > DEATH) {
                n->alive = 0;
                if (y >= GROUND) water[y][x] = fmin(1.0, water[y][x] + 0.3);
                continue;
            }
            /* intelligent action: spawn only if the touching nodes are near null
               too, since a new node raises their pressure (outcome on others) */
            double around = 0; int cnt = 0;
            for (int k = 0; k < 4; k++) {
                int ax = x + DX[k], ay = y + DY[k];
                if (ax < 0 || ay < 0 || ax >= W || ay >= H || !node[ay][ax].alive) continue;
                around += node[ay][ax].a + node[ay][ax].b; cnt++;
            }
            if (cnt) around /= cnt;
            if (n->a + n->b < 0.5 && around < 0.5 && rnd() < 0.04 * dt * 10) {
                int k = rand() % 4, nx = x + DX[k], ny = y + DY[k];
                if (nx < 0 || ny < 0 || nx >= W || ny >= H || node[ny][nx].alive) continue;
                node[ny][nx] = (Node){1, n->a, n->b};
                n->a += 0.15; n->b += 0.15;          /* growing costs pressure */
            }
        }
}

/* ---- observation: we read the outcome, the model never does ---- */

static void stats(int *count, int *top, int *bottom, double *pa, double *pb) {
    *count = 0; *top = H; *bottom = -1; *pa = *pb = 0;
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++)
            if (node[y][x].alive) {
                (*count)++; *pa += node[y][x].a; *pb += node[y][x].b;
                if (y < *top) *top = y;
                if (y > *bottom) *bottom = y;
            }
    if (*count) { *pa /= *count; *pb /= *count; }
}

static void render(long t) {
    printf("t %ld  light %.2f\n", t, light_now(t));
    for (int y = 0; y < H; y++) {
        for (int x = 0; x < W; x++) {
            if (node[y][x].alive) putchar('o');
            else if (y >= GROUND) putchar(water[y][x] > 0.5 ? ':' : water[y][x] > 0.15 ? '.' : ' ');
            else putchar(' ');
        }
        putchar('\n');
    }
}

int main(int argc, char **argv) {
    int c, every = 0, seed = 0;
    while ((c = getopt(argc, argv, "n:r:s:d:iq")) != -1) {
        switch (c) {
        case 'n': steps = atol(optarg); break;
        case 'r': every = atoi(optarg); break;
        case 's': seed = atoi(optarg); break;
        case 'd': day_len = atof(optarg); break;
        case 'i': ext_input = 1; break;
        case 'q': quiet = 1; break;
        default:
            fprintf(stderr,
                "usage: %s [-n steps] [-r render_every] [-s seed] [-d day_length] [-i] [-q]\n"
                "  -i  world from stdin: lines like 'sun => 0.4' or 'rain => 1'\n", argv[0]);
            return 1;
        }
    }
    srand(seed ? (unsigned)seed : 12345u);
    for (int y = GROUND; y < H; y++)
        for (int x = 0; x < W; x++) water[y][x] = 0.4 + 0.6 * rnd();

    /* one seed node at the surface */
    node[GROUND][W / 2] = (Node){1, 0.2, 0.2};

    long born_dead_at = -1;
    for (long t = 0; t < steps; t++) {
        if (ext_input) read_input();
        step(t, 0.1);
        int n, top, bot; double pa, pb;
        stats(&n, &top, &bot, &pa, &pb);
        if (!quiet && t % 200 == 0)
            printf("t %5ld  nodes %4d  height %2d  depth %2d  water-p %.2f  light-p %.2f\n",
                   t, n, n ? GROUND - top : 0, n ? bot - GROUND + 1 : 0, pa, pb);
        if (every && t % every == 0) render(t);
        if (n == 0) { born_dead_at = t; break; }
    }
    int n, top, bot; double pa, pb;
    stats(&n, &top, &bot, &pa, &pb);
    if (born_dead_at >= 0) printf("\nall nodes died at t %ld\n", born_dead_at);
    else printf("\nstill alive after %ld steps: %d nodes\n", steps, n);
    render(steps);
    return 0;
}
