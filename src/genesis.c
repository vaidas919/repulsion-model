/*
 * Genesis: structure from a single seed.
 *
 * Start with one node, like a single line on an oscilloscope. Its outcome is
 * fed back into itself (z -> z^2 + c). Every surviving node produces new
 * outcomes around it (outcome1 -> outcomes^n). A node whose pressure escapes
 * to infinity dies. A node whose pressure stays bounded survives and grows
 * further. When a generation adds no survivors, the set is stable.
 *
 * Nothing is drawn or designed: the shape is only what survived.
 *
 *   pressure = |z|
 *   escape   = |z| > 2 within max_iter steps (it would go to infinity)
 *   null     = stays bounded
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

enum { UNSEEN = 0, ALIVE, DEAD };

static int W = 120, H = 48, MAXIT = 200, animate = 0;
static const double RE0 = -2.2, RE1 = 0.8, IM0 = -1.2, IM1 = 1.2;

/* Feed the outcome back into itself. Returns 1 if pressure stays bounded. */
static int bounded(double cr, double ci) {
    double zr = 0, zi = 0;
    for (int i = 0; i < MAXIT; i++) {
        double r2 = zr * zr, i2 = zi * zi;
        if (r2 + i2 > 4.0) return 0;          /* escaped: pressure to infinity */
        zi = 2 * zr * zi + ci;
        zr = r2 - i2 + cr;
    }
    return 1;
}

static void place(int x, int y, double *cr, double *ci) {
    *cr = RE0 + (RE1 - RE0) * (x + 0.5) / W;
    *ci = IM0 + (IM1 - IM0) * (y + 0.5) / H;
}

static void render(const unsigned char *g) {
    for (int y = 0; y < H; y++) {
        for (int x = 0; x < W; x++) {
            unsigned char s = g[y * W + x];
            putchar(s == ALIVE ? '#' : s == DEAD ? '.' : ' ');
        }
        putchar('\n');
    }
}

int main(int argc, char **argv) {
    int c;
    while ((c = getopt(argc, argv, "w:h:i:a")) != -1) {
        switch (c) {
        case 'w': W = atoi(optarg); break;
        case 'h': H = atoi(optarg); break;
        case 'i': MAXIT = atoi(optarg); break;
        case 'a': animate = 1; break;
        default:
            fprintf(stderr, "usage: %s [-w width] [-h height] [-i max_iter] [-a]\n"
                            "  -a  animate: redraw after every generation\n", argv[0]);
            return 1;
        }
    }

    unsigned char *grid = calloc((size_t)W * H, 1);
    int *cur = malloc(sizeof(int) * W * H), *next = malloc(sizeof(int) * W * H);
    if (!grid || !cur || !next) return 1;

    /* The seed: one node at c = 0, the single line. */
    int sx = (int)((0.0 - RE0) / (RE1 - RE0) * W), sy = H / 2;
    grid[sy * W + sx] = ALIVE;
    cur[0] = sy * W + sx;
    int ncur = 1, gen = 0, alive = 1, dead = 0;
    printf("gen   0: seed at c = 0, alive 1\n");

    while (ncur > 0) {
        int nnext = 0, born = 0, died = 0;
        for (int k = 0; k < ncur; k++) {
            int x0 = cur[k] % W, y0 = cur[k] / W;
            /* outcome1 -> outcomes^n: each survivor produces its 8 neighbours */
            for (int dy = -1; dy <= 1; dy++)
                for (int dx = -1; dx <= 1; dx++) {
                    int x = x0 + dx, y = y0 + dy;
                    if ((!dx && !dy) || x < 0 || y < 0 || x >= W || y >= H) continue;
                    int idx = y * W + x;
                    if (grid[idx] != UNSEEN) continue;
                    double cr, ci;
                    place(x, y, &cr, &ci);
                    if (bounded(cr, ci)) { grid[idx] = ALIVE; next[nnext++] = idx; born++; }
                    else                 { grid[idx] = DEAD; died++; }
                }
        }
        gen++; alive += born; dead += died;
        int *t = cur; cur = next; next = t; ncur = nnext;
        if (animate) {
            printf("\033[H\033[2J");
            render(grid);
            usleep(60000);
        }
        printf("gen %3d: +%d survived, %d escaped, alive %d\n", gen, born, died, alive);
    }

    printf("\nstable after %d generations: %d alive, %d escaped at the edge\n\n", gen, alive, dead);
    render(grid);
    free(grid); free(cur); free(next);
    return 0;
}
