#include "world.h"
#include "estate.h"

static void Ability_Idle_Update(World *world, int id, ScAbility *ability, int slot, float dt)
{
}
static void Ability_Idle_Enter(World *world, int id, ScAbility *ability, int slot)
{
}
static void Ability_Idle_Exit(World *world, int id, ScAbility *ability, int slot)
{
}
static bool Ability_Idle_CanExit(World *world, int id, ScAbility *ability, int slot)
{
    return true;
}
static bool Ability_Idle_CanEnter(World *world, int id, ScAbility *ability, int slot)
{
    return true;
}

const AbilityStateFunc ability_idle_state = {
    .update   = Ability_Idle_Update,
    .enter    = Ability_Idle_Enter,
    .exit     = Ability_Idle_Exit,
    .canExit  = Ability_Idle_CanExit,
    .canEnter = Ability_Idle_CanEnter,
};
