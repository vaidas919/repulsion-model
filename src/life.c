/*
 * Life, built from the unit alone.
 *
 * A node is a set of two units, one for each thing the world can relieve:
 * water (in soil) and light (in air). Nothing in here knows about plants.
 *
 * The node adds no rules of its own. It only composes its units:
 *   - if any unit dies, the node dies
 *   - the node may grow only when every unit says pull
 *     (at null, and nothing flowing in from touching nodes)
 *   - each unit takes only what relieves it
 *
 * Touching nodes hand pressure to each other. Pressure flowing in is what
 * a unit reads as "neighbours suffering", and it holds back.
 *
 * The world (sun, rain) is outside the model. By default a simple day/night
 * driver feeds it; with -i, lines "sun => 0.4" or "rain => 1" on stdin do.
 *
 * Previous version (hand-written rules, collapsed every run) is in git history.
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/select.h>
#include <unistd.h>
#include "unit.h"

#define W 80
#define H 36
#define SOIL 14
#define GROUND (H - SOIL)
#define NU 2                     /* units per node: 0 water, 1 light */

typedef struct { int alive; Unit u[NU]; } Node;

/* constants from chemistry: given, not fitted */
static const Chem CHEM = { 0.08, 0.05, 5.0 };

static Node   node[H][W];
static double water[H][W];
static double sun = 1.0, day_len = 240;
static int    ext_input = 0, quiet = 0;
static long   steps = 20000;

static const int DX[4] = {1, -1, 0, 0}, DY[4] = {0, 0, 1, -1};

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

static void world_step(void) {
    for (int y = H - 1; y >= GROUND; y--)
        for (int x = 0; x < W; x++) {
            water[y][x] = fmin(1.0, water[y][x] + 0.003);
            if (y > GROUND && water[y - 1][x] > water[y][x]) {
                double s = (water[y - 1][x] - water[y][x]) * 0.05;
                water[y - 1][x] -= s; water[y][x] += s;
            }
        }
    if (!ext_input && rnd() < 0.004) rain(1.0);
}

/* ---- the model: nodes composed of units ---- */

static void step(long t, double dt) {
    static double light[H][W], inflow[H][W][NU];
    double L = light_now(t);

    /* light falls from above; each node takes some, shading those below */
    for (int x = 0; x < W; x++) {
        double l = L;
        for (int y = 0; y < H; y++) {
            light[y][x] = y >= GROUND ? 0 : l;
            if (y < GROUND && node[y][x].alive) l *= 0.35;
        }
    }

    /* handover: pressure flows between touching nodes, toward less */
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++)
            for (int k = 0; k < NU; k++) inflow[y][x][k] = 0;
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) {
            if (!node[y][x].alive) continue;
            for (int d = 0; d < 4; d += 2) {           /* right and down, each pair once */
                int nx = x + (d == 0), ny = y + (d == 2);
                if (nx >= W || ny >= H || !node[ny][nx].alive) continue;
                for (int k = 0; k < NU; k++) {
                    double f = (node[y][x].u[k].p - node[ny][nx].u[k].p) * 0.25 * dt * 10;
                    inflow[y][x][k] -= f; inflow[ny][nx][k] += f;
                }
            }
        }

    /* each unit feels: its own growth, relief taken here, pressure flowing in */
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) {
            Node *n = &node[y][x];
            if (!n->alive) continue;
            double cw = 0, cl = 0;
            if (y >= GROUND) {
                double take = fmin(fmin(water[y][x], 0.06 * dt * 10), unit_take_limit(&n->u[0], &CHEM) / 2.0);
                water[y][x] -= take;
                cw = -take * 2.0;
            }
            if (light[y][x] > 0)
                cl = -fmin(light[y][x] * 0.12 * dt * 10, unit_take_limit(&n->u[1], &CHEM));
            unit_feel(&n->u[0], &CHEM, cw, inflow[y][x][0], dt);
            unit_feel(&n->u[1], &CHEM, cl, inflow[y][x][1], dt);
        }

    /* the node composes its units' deliberations */
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) {
            Node *n = &node[y][x];
            if (!n->alive) continue;
            int pull = 1, dead = 0;
            for (int k = 0; k < NU; k++) {
                Act a = unit_decide(&n->u[k], &CHEM, 0);   /* nodes cannot move */
                if (a == U_DEAD) dead = 1;
                if (a != U_PULL) pull = 0;
            }
            if (dead) {
                n->alive = 0;
                if (y >= GROUND) water[y][x] = fmin(1.0, water[y][x] + 0.3);
                continue;
            }
            if (pull && rnd() < 0.4 * dt) {
                int d = rand() % 4, nx = x + DX[d], ny = y + DY[d];
                if (nx < 0 || ny < 0 || nx >= W || ny >= H || node[ny][nx].alive) continue;
                Node *m = &node[ny][nx];
                m->alive = 1;
                for (int k = 0; k < NU; k++) {
                    unit_init(&m->u[k], &CHEM, n->u[k].p);
                    unit_spend(&n->u[k], 0.15);              /* growing costs pressure */
                }
            }
        }
}

/* ---- observation: we read the outcome, the model never does ---- */

static void stats(int *count, int *top, int *bottom, double *pw, double *pl) {
    *count = 0; *top = H; *bottom = -1; *pw = *pl = 0;
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++)
            if (node[y][x].alive) {
                (*count)++; *pw += node[y][x].u[0].p; *pl += node[y][x].u[1].p;
                if (y < *top) *top = y;
                if (y > *bottom) *bottom = y;
            }
    if (*count) { *pw /= *count; *pl /= *count; }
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

    /* one seed node at the surface, starting at null */
    Node *s = &node[GROUND][W / 2];
    s->alive = 1;
    for (int k = 0; k < NU; k++) unit_init(&s->u[k], &CHEM, CHEM.base);

    long died_at = -1;
    int peak = 0;
    for (long t = 0; t < steps; t++) {
        if (ext_input) read_input();
        world_step();
        step(t, 0.1);
        int n, top, bot; double pw, pl;
        stats(&n, &top, &bot, &pw, &pl);
        if (n > peak) peak = n;
        if (!quiet && t % 1000 == 0)
            printf("t %5ld  nodes %4d  height %2d  depth %2d  water-p %.2f  light-p %.2f\n",
                   t, n, n ? GROUND - top : 0, n ? bot - GROUND + 1 : 0, pw, pl);
        if (every && t % every == 0) render(t);
        if (n == 0) { died_at = t; break; }
    }
    int n, top, bot; double pw, pl;
    stats(&n, &top, &bot, &pw, &pl);
    if (died_at >= 0) printf("\nall nodes died at t %ld (peak %d nodes)\n", died_at, peak);
    else printf("\nstill alive after %ld steps: %d nodes (peak %d)\n", steps, n, peak);
    render(steps);
    return 0;
}
