/*
 * The unit: the smallest deliberation in the model.
 *
 * It contains only three kinds of things:
 *   1. constants taken from chemistry (given, never simulated)
 *   2. pressure and its change
 *   3. the pull-null deliberation
 *
 * There is no good or bad in here. The unit only feels its pressure rise
 * or fall. "Good" and "bad" are human test markers and live in tests/ only.
 */
#ifndef UNIT_H
#define UNIT_H

/* Constants from chemistry: how fast pressure rises on its own,
   where null is, and where pressure escapes. */
typedef struct {
    double growth;   /* exponential rise per unit of time */
    double base;     /* null: the floor pressure returns to */
    double escape;   /* above this the unit dies */
} Chem;

typedef struct {
    double p;        /* pressure */
    double rate;     /* change from contact here, per unit of time (feedback) */
    double inflow;   /* pressure that flowed in from touching units */
    int    alive;
} Unit;

typedef enum {
    U_REST,    /* at null, but touching units push pressure in: hold back */
    U_PULL,    /* at null, nothing flows in: pull may act (e.g. grow) */
    U_TAKE,    /* pressure falls while here: stay and keep taking */
    U_STAY,    /* above null, nothing changing here */
    U_LEAVE,   /* pressure rises while here and the unit can move */
    U_CLOSE,   /* pressure rises while here and the unit cannot move */
    U_DEAD
} Act;

void   unit_init(Unit *u, const Chem *c, double p);

/* Feedback: dt of time passes, contact here changed pressure by `contact`
   (negative relieves, positive raises), touching units pushed `inflow`. */
void   unit_feel(Unit *u, const Chem *c, double contact, double inflow, double dt);

/* The deliberation. `mobile` says whether leaving is possible. */
Act    unit_decide(const Unit *u, const Chem *c, int mobile);

/* Spend pressure on an action, such as growing. Raises pressure directly. */
void   unit_spend(Unit *u, double amount);

/* Take only what relieves: never more than the pressure above null. */
double unit_take_limit(const Unit *u, const Chem *c);

const char *act_name(Act a);

#endif
