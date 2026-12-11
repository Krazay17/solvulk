/*
 * File: ffa.c
 * Author: Josh Massarella
 * GitHub: https://github.com/Krazay17
 * Created: 2026-12-04
 * 
 */
#include "s_rules.h"
#include "world.h"

static void Start(World *world)
{
    forc(world, 0, SlRules)
    {
        c->kind  = RULESKIND_FFA;
        c->phase = RULESPHASE_ACTIVE;
    }
}

static void End(World *world, bool force)
{
}

static void Update(World *world, double dt, SlRules *rules)
{
    if (rules->as.ffa.winning_kills == 0)
        return;
    switch (rules->phase)
    {
    case RULESPHASE_ACTIVE: {
        SparseSet_ScScore *score_set = Sol_Comp_Set(world, ScScore);
        for (int i = 0; i < score_set->cnt; i++)
        {
            int id         = score_set->dense[i];
            ScScore *score = &score_set->data[i];
            if (score->kills >= rules->as.ffa.winning_kills)
            {
                rules->winner = id;
                Sol_Rules_End(world, false);
                break;
            }
        }
    }
    break;
    case RULESPHASE_END: {
    }
    break;
    }
}

const RulesFuncs FFA_Funcs = {.start = Start, .update = Update, .end = End};