/*
 * Checks for the unit, named with human test markers.
 *
 * The unit never sees "good" or "bad". These names are how a human
 * observer recognises whether the behaviour makes sense. Each check
 * only feeds the unit pressure changes and reads its deliberation.
 */
#include <stdio.h>
#include "../src/unit.h"

static const Chem CHEM = { 0.08, 0.05, 5.0 };   /* given, not fitted */
static int fails = 0;

static void check(const char *marker, Act got, Act want) {
    int ok = got == want;
    if (!ok) fails++;
    printf("%s  %-44s %-6s%s%s\n", ok ? "ok  " : "FAIL", marker, act_name(got),
           ok ? "" : "  expected ", ok ? "" : act_name(want));
}

static Unit fresh(double p) { Unit u; unit_init(&u, &CHEM, p); return u; }

int main(void) {
    Unit u;

    /* bad thing here: pressure rises while staying */
    u = fresh(1.0); unit_feel(&u, &CHEM, +0.3, 0, 0.1);
    check("bad thing here, can move", unit_decide(&u, &CHEM, 1), U_LEAVE);
    check("bad thing here, cannot move", unit_decide(&u, &CHEM, 0), U_CLOSE);

    /* good thing here: pressure falls while taking */
    u = fresh(1.0); unit_feel(&u, &CHEM, -0.3, 0, 0.1);
    check("good thing here", unit_decide(&u, &CHEM, 1), U_TAKE);

    /* good and bad together: only the net change is felt */
    u = fresh(1.0); unit_feel(&u, &CHEM, -0.3 + 0.1, 0, 0.1);
    check("food beside a weak toxin", unit_decide(&u, &CHEM, 1), U_TAKE);
    u = fresh(1.0); unit_feel(&u, &CHEM, -0.3 + 0.5, 0, 0.1);
    check("food beside a strong toxin", unit_decide(&u, &CHEM, 1), U_LEAVE);

    /* take only what relieves: never more than pressure above null */
    u = fresh(0.45);
    double lim = unit_take_limit(&u, &CHEM);
    int ok = lim > 0.399 && lim < 0.401;
    if (!ok) fails++;
    printf("%s  %-44s %.3f\n", ok ? "ok  " : "FAIL", "takes only what relieves (no hoarding)", lim);

    /* one string: a neighbour's or owner's suffering flowing in is felt as rising */
    u = fresh(CHEM.base); unit_feel(&u, &CHEM, 0, 0.004, 0.1);
    check("neighbours suffering, can move", unit_decide(&u, &CHEM, 1), U_LEAVE);
    check("neighbours suffering, cannot move", unit_decide(&u, &CHEM, 0), U_CLOSE);

    /* one string: relief flowing in from others counts like relief here */
    u = fresh(1.0); unit_feel(&u, &CHEM, 0, -0.2, 0.1);
    check("relief flowing in from others", unit_decide(&u, &CHEM, 1), U_TAKE);

    /* nothing needed: pressure at null, nothing flowing in */
    u = fresh(CHEM.base); unit_feel(&u, &CHEM, 0, 0, 0.1);
    check("nothing needed", unit_decide(&u, &CHEM, 1), U_PULL);

    /* null is never null: near null and still taking, pull may act alongside */
    u = fresh(CHEM.base * 1.2); unit_feel(&u, &CHEM, -0.0005, 0, 0.1);
    check("near null and still taking: null's action", unit_decide(&u, &CHEM, 1), U_TAKE);
    ok = unit_pull(&u, &CHEM) == 1;
    if (!ok) fails++;
    printf("%s  %-44s %s\n", ok ? "ok  " : "FAIL", "near null and still taking: pull may act", ok ? "yes" : "no");

    /* null's tension drives: under pressure, pull stays out */
    u = fresh(1.0); unit_feel(&u, &CHEM, -0.3, 0, 0.1);
    ok = unit_pull(&u, &CHEM) == 0;
    if (!ok) fails++;
    printf("%s  %-44s %s\n", ok ? "ok  " : "FAIL", "under pressure: no pull", ok ? "none" : "pull");

    /* neighbours suffering: pull holds back even near null */
    u = fresh(CHEM.base); unit_feel(&u, &CHEM, 0, 0.004, 0.1);
    ok = unit_pull(&u, &CHEM) == 0;
    if (!ok) fails++;
    printf("%s  %-44s %s\n", ok ? "ok  " : "FAIL", "near null, neighbours suffering: no pull", ok ? "none" : "pull");

    /* pressure present, nothing here changes it */
    u = fresh(1.0); unit_feel(&u, &CHEM, 0, 0, 0.1);
    check("hungry, nothing here", unit_decide(&u, &CHEM, 1), U_STAY);

    /* left alone, exponential pressure always escapes in the end */
    u = fresh(CHEM.base);
    int steps = 0;
    while (u.alive && steps < 100000) { unit_feel(&u, &CHEM, 0, 0, 0.1); steps++; }
    check("left alone long enough, it dies", unit_decide(&u, &CHEM, 1), U_DEAD);

    printf("\n%s: %d failed\n", fails ? "FAILED" : "all checks pass", fails);
    return fails ? 1 : 0;
}
