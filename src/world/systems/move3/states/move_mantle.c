/*
 * File: state_mantle.c
 * Author: Josh Massarella
 * GitHub: https://github.com/Krazay17
 * Created: 2026-07-05
 *
 */

#include "move3/s_move3.h"
#include "world.h"
#include "sol_math.h"

#define RAY_COUNT 10
#define MANTLE_TIME 0.5f
#define MANTLE_SPEED 5.0f

static bool CheckWall(World *world, int id, ScMove3 *move)
{
    ScBody3 *body       = Sol_Comp_Get(world, id, ScBody3);
    Xform xform         = Xform_Get(world, id);
    vec3s fwd = glms_quat_rotatev(xform.rot, WORLD_FWD);
    MoveStateData *data = &move->stateData[MOVE_MANTLE];
    vec3s basePos       = vecAdd(xform.pos, vecSca(WORLD_UP, body->dims.y + 0.1f));

    if (Sol_Raycast1(world, (SolRay){.start = xform.pos, .dir = WORLD_UP, .dist = body->dims.y, .ignoreEnt = id},
                     &(SolRayResult){0}))
        return false;

    vec3s goodPos   = {0};
    u32 mantleSpace = 0;
    float radius    = body->dims.x * 2.0f + WALLTRACE_ADDDIST;
    // Trace top down to find ledge
    for (int i = 0; i < RAY_COUNT; i++)
    {
        float offset = (float)i * (body->dims.y / ((float)RAY_COUNT));
        vec3s pos    = basePos;
        pos.y -= offset;
        SolRay ray = {
            .start     = pos,
            .dist      = radius,
            .ignoreEnt = id,
            .dir       = fwd,
            .mask      = 1,
        };
        SolRayResult rayResult;
        bool hit = Sol_Raycast1(world, ray, &rayResult);
        // No hit indicates there is space above
        if (!hit)
        {
            goodPos = Sol_AddScaledDir(ray.start, ray.dir, ray.dist);
            goodPos.y += body->dims.y;
            mantleSpace++;
        }
        // Hit after no hit indicates there is floor to mantle
        else if (mantleSpace > 2)
        {
            data->as.mantle.ledge_pos = Sol_AddScaledDir(ray.start, ray.dir, rayResult.t);
            data->as.mantle.pos       = goodPos;
            return true;
        }
    }
    return false;
}

void Move_Mantle_Update(World *world, int id, ScMove3 *move, float dt)
{
    ScBody3 *body       = Sol_Comp_Get(world, id, ScBody3);
    ScCmd *cmd = Sol_Comp_Get(world, id, ScCmd);
    MoveStateData *data = &move->stateData[MOVE_MANTLE];

    vec3s pos       = world->xform.pos[id];
    vec3s targetPos = data->as.mantle.pos;
    float speed     = MANTLE_SPEED;
    if (data->as.mantle.doRoll)
    {
        targetPos = vecAdd(targetPos, vecSca(Sol_Vec3_FromYawPitch(cmd->yaw, 0), body->dims.x * 2.0f));
        speed += 3.0f;
    }
    if (pos.y < targetPos.y)
    {
        body->vel.y = speed;
    }
    else
    {
        vec3s dir            = vecSub(targetPos, pos);
        float dist           = glms_vec3_norm(dir);
        data->as.mantle.dist = dist;
        if (dist <= 0.2f && !CheckWall(world, id, move))
            data->as.mantle.closeEnough = 1;
        dir       = vecNorm(dir);
        body->vel = vecSca(dir, speed);
    }
}

void Move_Mantle_Enter(World *world, int id, ScMove3 *move)
{
    ScBody3 *body               = Sol_Comp_Get(world, id, ScBody3);
    MoveStateData *data         = &move->stateData[MOVE_MANTLE];
    move->wantsJump             = false;
    data->as.mantle.closeEnough = 0;
    data->as.mantle.doRoll      = (body->vel.y > 5.0f) && (world->xform.pos[id].y < data->as.mantle.ledge_pos.y);
}

void Move_Mantle_Exit(World *world, int id, ScMove3 *move)
{
}

bool Move_Mantle_CanExit(World *world, int id, ScMove3 *move, u32 next)
{
    ScCmd *cmd = Sol_Comp_Get(world, id, ScCmd);
    return move->stateData[move->state].as.mantle.closeEnough || !(cmd->actionState & BITC(ACTION_JUMP)) ||
           move->stateData[move->state].elapsed >= MANTLE_TIME;
}

bool Move_Mantle_CanEnter(World *world, int id, ScMove3 *move, u32 last)
{
    ScCmd *cmd = Sol_Comp_Get(world, id, ScCmd);
    if (cmd->actionState & BITC(ACTION_JUMP))
        return CheckWall(world, id, move);
    return false;
}

const MoveStateFuncs move_mantle_funcs = {
    .update   = Move_Mantle_Update,
    .enter    = Move_Mantle_Enter,
    .exit     = Move_Mantle_Exit,
    .canExit  = Move_Mantle_CanExit,
    .canEnter = Move_Mantle_CanEnter,
};
