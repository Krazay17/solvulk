#include "move3/s_move3.h"
#include "world.h"
#include "sol_math.h"

void Move_Crouch_Update(World *world, int id, ScMove3 *move, float dt)
{
    MoveStateData *data = &move->stateData[move->state];
    ScCmd *cmd = Sol_Comp_Get(world, id, ScCmd);

    if (cmd)
    {
        float x                = cmd->wishdir.x;
        float z                = cmd->wishdir.z;
        vec3s rot              = glms_quat_rotatev(world->xform.rot[id], WORLD_FWD);
        data->as.crouch.strafe = Sol_GetStrafedir(x, z, rot.x, rot.z);
    }
}

void Move_Crouch_Enter(World *world, int id, ScMove3 *move)
{
    MoveStateData *data = &move->stateData[move->state];
    move->targetHeight  = move->baseHeight * 0.7f;
}

void Move_Crouch_Exit(World *world, int id, ScMove3 *move)
{
    MoveStateData *data = &move->stateData[move->state];

    move->targetHeight = move->baseHeight;
}

bool Move_Crouch_CanExit(World *world, int id, ScMove3 *move, u32 next)
{
    ScCmd *cmd = Sol_Comp_Get(world, id, ScCmd);
    bool hit = Sol_Raycast1(
        world,
        (SolRay){.start = world->xform.pos[id], .dir = WORLD_UP, .dist = move->baseHeight * 0.6f, .ignoreEnt = id},
        &(SolRayResult){0});

    if (hit)
        return false;

    if (!(cmd->actionState & BITC(ACTION_CROUCH)))
        return true;

    return true;
}

bool Move_Crouch_CanEnter(World *world, int id, ScMove3 *move, u32 last)
{
    ScCmd *cmd = Sol_Comp_Get(world, id, ScCmd);
    if (move->groundtime > 0 && cmd->actionState & BITC(ACTION_CROUCH))
        return true;
    return false;
}

const MoveStateFuncs move_crouch_funcs = {
    .update   = Move_Crouch_Update,
    .enter    = Move_Crouch_Enter,
    .exit     = Move_Crouch_Exit,
    .canExit  = Move_Crouch_CanExit,
    .canEnter = Move_Crouch_CanEnter,
};
