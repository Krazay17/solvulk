/*
 * File: s_ability.h
 * Author: Josh Massarella
 * GitHub: https://github.com/Krazay17
 * Created: 2026-10-07
 *
 */
#include "sol/types.h"
#include "world.h"
#include "component.h"
#include "estate.h"
#include "sol_math.h"

extern const u32 slot_kind_map[7];

extern const AbilityStateFunc ability_idle_state;
extern const AbilityStateFunc ability_heal_state;

extern const AbilityStateFunc ability_claw_state;
extern const AbilityStateFunc ability_claw_charge_state;
extern const AbilityStateFunc ability_claw_dash_state;

extern const AbilityStateFunc ability_fireball_state;
extern const AbilityStateFunc ability_fireball_charge_state;
extern const AbilityStateFunc ability_fireball_dash_state;

extern const AbilityStateFunc ability_shield_charge_state;
extern const AbilityStateFunc ability_shield_state;

extern const AbilityStateFunc ability_bolt_charge;

extern const AbilityStateFunc ability_dash_state;

extern const AbilityStateFunc ability_scythe_charge_state;
extern const AbilityStateFunc ability_scythe_spell_state;
extern const AbilityStateFunc ability_scythe_dash_state;


static inline void HitPause(AbilityStateData *data)
{
    if (data->hitPauseDr < 4)
    {
        data->hitPause = data->hitPauseDr > 0 ? 1.0f / data->hitPauseDr : 1.0f;
        data->hitPauseDr++;
    }
}

typedef struct
{
    int stage;
    bool advanced;
    bool finished;
} StageProgress;
static inline StageProgress Progress_Stage(AbilityStateData *data, float dt, const float *stage_time, int stage_count, float add_stage_time)
{
    float final_stage_time = stage_time[data->stage] + add_stage_time;
    StageProgress prog = {0};
    data->elapsed += dt;
    if (data->hitPause > 0)
        data->hitPause = fmaxf(0, data->hitPause - dt * 8.0f);
    else
        data->accum += dt;
    while (data->stage < stage_count && data->accum >= final_stage_time)
    {
        data->accum -= final_stage_time;
        data->stage++;

        prog.advanced = true;
    }
    prog.stage    = data->stage;
    prog.finished = prog.stage >= stage_count;

    return prog;
}

AbilityConfig Sol_Ability_GetSlotConf(World *world, int id, int slot);
