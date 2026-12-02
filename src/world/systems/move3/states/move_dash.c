#include "move3/s_move3.h"
#include "world.h"

void Move_Dash_Update(World *world, int id, ScMove3 *move, float dt)
{
}
void Move_Dash_Enter(World *world, int id, ScMove3 *move)
{
}
void Move_Dash_Exit(World *world, int id, ScMove3 *move)
{
}
bool Move_Dash_CanExit(World *world, int id, ScMove3 *move, u32 next)
{
    return true;
}
bool Move_Dash_CanEnter(World *world, int id, ScMove3 *move, u32 last)
{
    ScAbility *ability = Sol_Comp_Get(world, id, ScAbility);
    if (ability)
    {
        return Sol_Ability_GetIsDashing(ability);
    }
    return false;
}
const MoveStateFuncs move_dash_funcs = {
    .update   = Move_Dash_Update,
    .enter    = Move_Dash_Enter,
    .exit     = Move_Dash_Exit,
    .canExit  = Move_Dash_CanExit,
    .canEnter = Move_Dash_CanEnter,
};
