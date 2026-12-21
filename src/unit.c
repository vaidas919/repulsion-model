#include <math.h>
#include "unit.h"

#define EPS 1e-6
#define NEAR_NULL 1.5   /* within 1.5x of base counts as null */

void unit_init(Unit *u, const Chem *c, double p) {
    u->p = p < c->base ? c->base : p;
    u->rate = 0;
    u->inflow = 0;
    u->alive = 1;
}

void unit_feel(Unit *u, const Chem *c, double contact, double inflow, double dt) {
    if (!u->alive) return;
    /* pressure rises on its own, exponentially: no ceiling */
    u->p = fmax(c->base, u->p) * exp(c->growth * dt);
    /* what contact here and touching units do to it */
    u->p = fmax(c->base, u->p + contact + inflow);
    /* feedback the unit can read: every movement of the one string, what happens
       here and what flows in from touching units, its parent included (premise 15) */
    u->rate = dt > 0 ? (contact + inflow) / dt : 0;
    u->inflow = inflow;
    if (u->p > c->escape) u->alive = 0;
}

Act unit_decide(const Unit *u, const Chem *c, int mobile) {
    if (!u->alive) return U_DEAD;
    /* null first: pressure rising here means get away, or shut the gate */
    if (u->rate > EPS) return mobile ? U_LEAVE : U_CLOSE;
    /* relief here: stay and keep taking */
    if (u->rate < -EPS) return U_TAKE;
    /* above null with nothing changing here */
    if (u->p > c->base * NEAR_NULL) return U_STAY;
    /* at null: whether pull may act depends on what flows in from others */
    if (u->inflow > EPS) return U_REST;
    return U_PULL;
}

int unit_pull(const Unit *u, const Chem *c) {
    return u->alive && u->p <= c->base * NEAR_NULL && u->inflow <= EPS;
}

void unit_spend(Unit *u, double amount) {
    if (u->alive) u->p += amount;
}

double unit_take_limit(const Unit *u, const Chem *c) {
    double room = u->p - c->base;
    return room > 0 ? room : 0;
}

const char *act_name(Act a) {
    static const char *n[] = { "rest", "pull", "take", "stay", "leave", "close", "dead" };
    return n[a];
}
