/*
 * Ladybird repulsion model.
 *
 * No reward anywhere. A ladybird climbs a blade of grass driven only by
 * repulsion (felt pressure that grows exponentially) and relief (any drop
 * in that pressure). Reaching the tip gives sudden relief and unlocks
 * flight; food at the flower relieves hunger; with nothing left to relieve,
 * pull (pleasure seeking) is free.
 *
 * There is no tick: the loop runs forever and every update uses the real
 * elapsed time since the last pass (feedback, not a clock step).
 */
#include <math.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#define BASE    0.1   /* floor for felt values: exp() needs something to grow */
#define NSEG    6
#define SEG_LEN 58.0
#define PI      3.14159265358979323846

typedef enum { CLIMB, REST, FLY, EAT, FREE } Phase;
static const char *PHASE[] = { "climb", "rest", "fly", "eat", "free" };

typedef struct { double tiredness, growth, decay; } Felt;

typedef struct {
    Phase  phase;
    double tolerance, insist_limit;
    double hunger, hunger_growth;
    Felt   legs, wings;
} She;

typedef struct {
    int    number, segment, incline;
    double angle[NSEG];          /* radians from vertical */
} Blade;

typedef struct {
    double k, tol, hg, steep, speed, duration;
    int    fast, quiet;
} Params;

static She    she;
static Blade  blade;
static Params P = { 0.55, 2.5, 0.06, 45, 1.5, 0, 0, 0 };
static double pos, t, flight, wait_t;
static int    insisted;
static volatile sig_atomic_t running = 1;

static void on_sigint(int s) { (void)s; running = 0; }

static double now_s(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec + ts.tv_nsec / 1e9;
}

static void event(const char *msg) {
    if (!P.quiet) printf("[%7.1fs] %s\n", t, msg);
}

static void grow(Felt *f, double r, double dt) { f->tiredness = fmax(BASE, f->tiredness) * exp(r * dt); }
static void ease(Felt *f, double r, double dt) { f->tiredness = fmax(BASE, f->tiredness * exp(-r * dt)); }

static void make_blade(void) {
    double max = P.steep * PI / 180.0;
    for (int i = 0; i < NSEG; i++)
        blade.angle[i] = ((double)rand() / RAND_MAX * 2.0 - 1.0) * max;
    blade.number++;
    pos = 0; insisted = 0;
    she.phase = CLIMB;
}

static void step(double dt) {
    char msg[160];
    t += dt;
    she.tolerance = P.tol;
    she.legs.growth = P.k;
    she.hunger_growth = P.hg;
    if (she.phase != EAT && she.phase != FREE)
        she.hunger = fmax(BASE, she.hunger) * exp(she.hunger_growth * dt);
    she.insist_limit = she.tolerance + she.hunger;

    switch (she.phase) {
    case CLIMB: {
        int i = (int)(pos / SEG_LEN);
        if (i >= NSEG) i = NSEG - 1;
        double slope = cos(blade.angle[i]);           /* 1 = vertical */
        blade.segment = i + 1;
        blade.incline = (int)lround(90.0 - fabs(blade.angle[i]) * 180.0 / PI);
        grow(&she.legs, she.legs.growth * (0.3 + slope), dt);
        ease(&she.wings, she.wings.decay, dt);
        pos += 26.0 * (1.35 - 0.85 * slope) * dt;
        if (she.legs.tiredness > she.insist_limit) {
            she.phase = REST;
            snprintf(msg, sizeof msg, "legs %.2f > tolerance + hunger %.2f: legs refuse, rest",
                     she.legs.tiredness, she.insist_limit);
            event(msg);
        } else if (she.legs.tiredness > she.tolerance && !insisted) {
            insisted = 1;
            snprintf(msg, sizeof msg, "legs past tolerance, she insists (hunger %.2f)", she.hunger);
            event(msg);
        }
        if (pos >= NSEG * SEG_LEN) {
            she.legs.tiredness = BASE;                 /* outcome relief: sudden */
            she.phase = FLY; flight = 0;
            event("outcome: reached tip -> legs relief (sudden), unlocks fly");
            event("handover: wings take the load");
        }
        break;
    }
    case REST:
        ease(&she.legs, she.legs.decay, dt);
        ease(&she.wings, she.wings.decay, dt);
        if (she.legs.tiredness < 0.4 * she.insist_limit) {
            she.phase = CLIMB; insisted = 0;
            event("legs eased (rest relief) -> climb again");
        }
        break;
    case FLY:
        grow(&she.wings, she.wings.growth, dt);
        ease(&she.legs, she.legs.decay, dt);
        flight += dt / 3.6;
        if (flight >= 1) { she.phase = EAT; wait_t = 0; event("landed on flower -> eating (food relief)"); }
        break;
    case EAT:
        she.hunger = fmax(BASE, she.hunger * exp(-2.5 * dt));
        ease(&she.legs, she.legs.decay, dt);
        ease(&she.wings, she.wings.decay, dt);
        wait_t += dt;
        if (she.hunger <= BASE + 0.005 && wait_t > 1.5) { she.phase = FREE; wait_t = 0; event("nothing needs relief -> pull is free"); }
        break;
    case FREE:
        ease(&she.legs, she.legs.decay, dt);
        ease(&she.wings, she.wings.decay, dt);
        wait_t += dt;
        if (wait_t > 4) {
            make_blade();
            snprintf(msg, sizeof msg, "new blade #%d, route starts again: climb", blade.number);
            event(msg);
        }
        break;
    }
}

static void print_mesh(void) {
    printf("$mesh = [\n");
    printf("  she => [\n");
    printf("    phase => '%s',\n", PHASE[she.phase]);
    printf("    tolerance => %.3f,\n", she.tolerance);
    printf("    insist_limit => %.3f,\n", she.insist_limit);
    printf("    pull => [route => [climb, tip, fly, food], mode => '%s'],\n",
           she.phase == FREE ? "pleasure" : "relief");
    printf("    felt => [hunger => %.3f, growth => %.3f],\n", she.hunger, she.hunger_growth);
    printf("    legs => [felt => [tiredness => %.3f, growth => %.3f, decay => %.3f]],\n",
           she.legs.tiredness, she.legs.growth, she.legs.decay);
    printf("    wings => [felt => [tiredness => %.3f, growth => %.3f, decay => %.3f]]\n",
           she.wings.tiredness, she.wings.growth, she.wings.decay);
    printf("  ],\n");
    printf("  blade => [number => %d, segment => %d, incline => %d]\n",
           blade.number, blade.segment, blade.incline);
    printf("];\n");
}

static void print_status(void) {
    printf("[%7.1fs] %-5s seg %d (%2d deg)  legs %6.2f  wings %5.2f  hunger %5.2f  limit %5.2f\n",
           t, PHASE[she.phase], blade.segment, blade.incline,
           she.legs.tiredness, she.wings.tiredness, she.hunger, she.insist_limit);
}

static void usage(const char *me) {
    fprintf(stderr,
        "usage: %s [-k leg_growth] [-t tolerance] [-g hunger_growth] [-s max_angle_deg]\n"
        "          [-x time_speed] [-d sim_seconds] [-f] [-q]\n"
        "  -d  stop after this much simulated time (default: run forever, Ctrl-C to stop)\n"
        "  -f  fast: fixed 0.02s steps, no sleeping\n"
        "  -q  quiet: no events or status lines, only the final mesh\n", me);
}

int main(int argc, char **argv) {
    int c;
    while ((c = getopt(argc, argv, "k:t:g:s:x:d:fqh")) != -1) {
        switch (c) {
        case 'k': P.k = atof(optarg); break;
        case 't': P.tol = atof(optarg); break;
        case 'g': P.hg = atof(optarg); break;
        case 's': P.steep = atof(optarg); break;
        case 'x': P.speed = atof(optarg); break;
        case 'd': P.duration = atof(optarg); break;
        case 'f': P.fast = 1; break;
        case 'q': P.quiet = 1; break;
        default: usage(argv[0]); return c == 'h' ? 0 : 1;
        }
    }
    srand((unsigned)time(NULL));
    signal(SIGINT, on_sigint);
    setvbuf(stdout, NULL, _IOLBF, 0);

    she.hunger = 0.8;
    she.legs  = (Felt){ BASE, P.k, 0.5 };
    she.wings = (Felt){ BASE, 0.35, 0.6 };
    make_blade();
    event("while (1) started: feedback drives every update");

    double last = now_s(), last_print = 0;
    while (running) {
        double dt;
        if (P.fast) dt = 0.02;
        else {
            double n = now_s();
            dt = fmin(0.1, n - last) * P.speed;
            last = n;
        }
        step(dt);
        if (!P.quiet && t - last_print >= (P.fast ? 5.0 : 1.0)) { print_status(); last_print = t; }
        if (P.duration > 0 && t >= P.duration) break;
        if (!P.fast) usleep(20000);
    }
    printf("\n");
    print_mesh();
    return 0;
}
