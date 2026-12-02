/*
 * File: s_ai.c
 * Author: Josh Massarella
 * GitHub: https://github.com/Krazay17
 * Created: 2026-09-17
 *
 */
#include "s_ai.h"
#include "world.h"
#include "sol_math.h"
#include "sol_core.h"

#include "profiler.h"

const u32 AI_STATE_PRIORITY[AISTATE_COUNT] = {
    AISTATE_DEAD,         //
    AISTATE_AGGRO,        //
    AISTATE_CRYSTAL_PUSH, //
    AISTATE_GOHOME,
    // AISTATE_RETREAT, //
    // AISTATE_SEARCH,  //
    AISTATE_PATROL, //
    AISTATE_IDLE,   //
};

const AiStateFuncs *ai_funcs_base[AISTATE_COUNT] = {
    [AISTATE_IDLE]         = &ai_idle_state,   //
    [AISTATE_PATROL]       = &ai_patrol_state, //
    [AISTATE_AGGRO]        = &ai_aggro_state,  //
    [AISTATE_CRYSTAL_PUSH] = &ai_crystal_push, //
    [AISTATE_DEAD]         = &ai_dead,         //
    // [AISTATE_SEARCH]  = &search_state,  //
    // [AISTATE_RETREAT] = &retreat_state, //
};

extern const AiStateFuncs wizard_aggro_state;
const AiStateFuncs *ai_kind_funcs[AIKIND_COUNT][AISTATE_COUNT] = {
    [AIKIND_WIZARD][AISTATE_AGGRO] = &wizard_aggro_state,
};

static inline AiStateFuncs Ai_Get_Funcs(AiKind kind, AiState state)
{
    const AiStateFuncs *override = ai_kind_funcs[kind][state];
    const AiStateFuncs *base     = ai_funcs_base[state];

    AiStateFuncs f = base ? *base : (AiStateFuncs){0};

    if (override)
    {
        if (override->update)
            f.update = override->update;
        if (override->enter)
            f.enter = override->enter;
        if (override->exit)
            f.exit = override->exit;
        if (override->canEnter)
            f.canEnter = override->canEnter;
        if (override->canExit)
            f.canExit = override->canExit;
    }

    return f;
}

static void Evaluate_State(World *world, int id, ScAi *ai)
{
    u32 current_state                      = ai->state;
    const AiStateFuncs current_state_funcs = Ai_Get_Funcs(ai->kind, current_state);

    for (int i = 0; i < AISTATE_COUNT; i++)
    {
        u32 target_state = AI_STATE_PRIORITY[i];
        if (target_state != AISTATE_DEAD && target_state != AISTATE_IDLE &&
            !(ai->available_states_mask & (1u << target_state)))
            continue;
        const AiStateFuncs target_state_funcs = Ai_Get_Funcs(ai->kind, target_state);

        if (current_state_funcs.canExit && !current_state_funcs.canExit(world, id, ai, target_state))
            continue;
        if (target_state_funcs.canEnter && !target_state_funcs.canEnter(world, id, ai, current_state))
            continue;
        if (current_state == target_state)
            break;

        if (current_state_funcs.exit)
            current_state_funcs.exit(world, id, ai);
        ai->state = target_state;
        if (target_state_funcs.enter)
            target_state_funcs.enter(world, id, ai);
        break;
    }
}
SolProfiler ai_prof = {.name = "AiStep"};
void Ai_Step(World *world, double dt)
{
    Prof_Begin(&ai_prof);
    float fdt = (float)dt;
    // SlEvent *events = Sol_Comp_Get(world, 0, SlEvent);
    // for (int i = 0; i < solb_count(events->events); i++)
    // {
    //     SolEvent *event = &events->events[i];
    //     if (event->kind == EVENTKIND_DEATH)
    //     {
    //         ScAi *ai = Sol_Comp_Get(world, event->dealer, ScAi);
    //         if (ai && ai->brain.target == event->target)
    //             ai->brain.target = 0;
    //     }
    // }

    SparseSet_ScAi *set = Sol_Comp_Set(world, ScAi);
    int count           = set->cnt;
    for (int i = 0; i < count; i++)
    {
        int id     = set->dense[i];
        ScAi *ai   = &set->data[i];
        ScCmd *cmd = Sol_Comp_Get(world, id, ScCmd);
        if (!cmd || ai->inactive)
            continue;
        Xform xform = Xform_Get(world, id);
        Fill_Brain(world, id, ai, cmd, fdt);
        Evaluate_State(world, id, ai);
        AiStateFuncs funcs = Ai_Get_Funcs(ai->kind, ai->state);
        if (funcs.update)
            funcs.update(world, id, ai, fdt);
    }

    Prof_EndEz(&ai_prof, true, dt);
}

void Sol_Ai_Reward(World *world, int id, float value, AiRewardTableMask table_mask)
{
    forc(world, id, ScAi)
    {
        if (table_mask & AIREWARD_MOVETABLE)
            c->learning.reward_move += value;
        if (table_mask & AIREWARD_COMBATTABLE)
            c->learning.reward_combat += value;
    }
}