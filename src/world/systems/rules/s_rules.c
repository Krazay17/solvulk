/*
 * File: s_rules.c
 * Author: Josh Massarella
 * GitHub: https://github.com/Krazay17
 * Created: 2026-10-22
 *
 */
#include "s_rules.h"
#include "world.h"

const RulesFuncs *rulesFuncs[RULESKIND_COUNT] = {
    [RULESKIND_FFA]         = &FFA_Funcs,
    [RULESKIND_CRYSTALPUSH] = &Crystal_Funcs,
};

void Rules_Update(World *world, double dt)
{
    SlRules *rules = Sol_Comp_Get(world, 0, SlRules);
    if (rules && rulesFuncs[rules->kind] && rulesFuncs[rules->kind])
        rulesFuncs[rules->kind]->update(world, dt, rules);
}

void Sol_Rules_Start(World *world, RulesKind kind)
{
    forc(world, 0, SlRules)
    {
        if (c->phase == RULESPHASE_ACTIVE)
            Sol_Rules_End(world, true);
    }
    if (rulesFuncs[kind] && rulesFuncs[kind]->start)
        rulesFuncs[kind]->start(world);
}

void Sol_Rules_End(World *world, bool force)
{
    forc(world, 0, SlRules)
    {
        if (c->phase == RULESPHASE_END)
            return;
        c->phase = RULESPHASE_END;

        if (rulesFuncs[c->kind] && rulesFuncs[c->kind]->end)
            rulesFuncs[c->kind]->end(world, force);
        if (c->on_end)
            c->on_end(world, c);
    }
}