/*
 * File: state_wallrun.c
 * Author: Josh Massarella
 * GitHub: https://github.com/Krazay17
 * Created: 2026-08-17
 *
 */

#include "move3/s_move3.h"
#include "sol_core.h"
#include "world.h"
#include "sol_math.h"

#define MIN_WALL_ANGLE -0.7f
#define MAX_WALL_ANGLE 0.7f
#define COYOTE_TIMER 0.15f
#define BOOST_TIMEOUT 2.0f
#define BOOST_AMOUNT 9.0f

static bool CheckEnergy(World *world, int id)
{
    if (!Sol_Comp_Has(world, id, ScCombat))
        return true;
    ScCombat *combat = Sol_Comp_Get(world, id, ScCombat);
    if (combat->energy < 5.0f)
        return false;
    return true;
}

static bool CheckWall(World *world, int id, ScMove3 *move, SolRayResult *result, float addRadius)
{
    MoveStateData *data = &move->stateData[MOVE_WALLRUN];

    vec3s dims   = Sol_Comp_Get(world, id, ScBody3)->dims;
    float radius = dims.x + WALLTRACE_ADDDIST;
    Xform xform  = Xform_Get(world, id);
    vec3s lookdir = glms_quat_rotatev(xform.rot, WORLD_FWD);
    for (int i = -1; i < 2; i++)
    {
        for (int j = 1; j < 9; j++)
        {
            vec3s finalPos = xform.pos;
            finalPos.y += (float)i * (dims.y * 0.4f);
            vec3s rotated_offset = glms_quat_rotatev(xform.rot, VECTOR_RADIAL_DIRECTIONS[j]);
            SolRay ray = {.start = finalPos, .dist = radius + 0.1f, .dir = rotated_offset, .ignoreEnt = id, .mask = 1};
            bool hit   = Sol_Raycast1(world, ray, result);
            float dot  = glms_vec3_dot(result->norm, WORLD_UP);
            float lookDot = vecDot(lookdir, result->norm);
            if (hit && dot > MIN_WALL_ANGLE && dot < MAX_WALL_ANGLE && lookDot < 0.5f)
            {
                MoveStateData *data         = &move->stateData[MOVE_WALLRUN];
                move->lastTouch             = Sol_AddScaledDir(ray.start, ray.dir, result->t);
                data->as.wallrun.wallNormal = result->norm;
                return true;
            }
        }
    }

    return false;
}

void RunVel(World *world, int id, float boost, ScMove3 *move)
{
    ScBody3 *body       = Sol_Comp_Get(world, id, ScBody3);
    MoveStateData *data = &move->stateData[MOVE_WALLRUN];
    ScCmd *cmd = Sol_Comp_Get(world, id, ScCmd);

    vec3s prevvel     = body->vel;
    vec3s prevLatVel  = prevvel;
    prevLatVel.y      = 0;
    float targetSpeed = fmaxf(glms_vec3_norm(prevLatVel), boost);

    vec3s project;
    vec3s targetVel;
    vec3s lookdir      = glms_quat_rotatev(world->xform.rot[id], WORLD_FWD);
    vec3s wishdir      = cmd->wishdir;
    // lookdir.y          = 0;
    // lookdir            = vecNorm(lookdir);
    float lookIntoWall = glms_vec3_dot(lookdir, data->as.wallrun.wallNormal);

    if (lookIntoWall < -0.8f)
    {
        project   = glms_vec3_sub(lookdir, glms_vec3_scale(data->as.wallrun.wallNormal, lookIntoWall));
        
        project.y = -lookIntoWall;
        project   = glms_vec3_normalize(project);
        targetVel = glms_vec3_scale(project, targetSpeed);
        if (move_mantle_funcs.canEnter(world, id, move, MOVE_WALLRUN))
            Sol_Move3_SetState(world, id, MOVE_MANTLE);
    }
    else
    {
        float push_into_wall = glms_vec3_dot(prevLatVel, data->as.wallrun.wallNormal);
        project              = glms_vec3_sub(prevLatVel, glms_vec3_scale(data->as.wallrun.wallNormal, push_into_wall));
        project              = glms_vec3_normalize(project);
        targetVel            = glms_vec3_scale(project, targetSpeed);
        targetVel.y          = prevvel.y;
    }
    

    body->vel = glms_vec3_add(glms_vec3_scale(data->as.wallrun.wallNormal, -1.2f), targetVel);
}

void Move_Wallrun_Update(World *world, int id, ScMove3 *move, float dt)
{
    MoveStateData *data = &move->stateData[MOVE_WALLRUN];
    ScCmd *cmd = Sol_Comp_Get(world, id, ScCmd);
    Xform xform         = Xform_Get(world, id);
    data->accum += dt;

    SolRayResult result = {0};
    bool goodWall       = CheckWall(world, id, move, &result, WALLTRACE_ADDDIST + 0.1f);
    if (goodWall)
    {
        data->accum = 0;
    }

    RunVel(world, id, Sol_Math_Lerp(BOOST_AMOUNT, 0.0f, data->elapsed / BOOST_TIMEOUT), move);

    vec3s dirToWall            = glms_vec3_sub(xform.pos, move->lastTouch);
    dirToWall                  = glms_vec3_normalize(dirToWall);
    data->as.wallrun.wallTouch = CalcTouch(data->as.wallrun.wallNormal, cmd->yaw);
}

void Move_Wallrun_Enter(World *world, int id, ScMove3 *move)
{
    ScBody3 *body       = Sol_Comp_Get(world, id, ScBody3);
    ScCmd *cmd = Sol_Comp_Get(world, id, ScCmd);
    MoveStateData *data = &move->stateData[MOVE_WALLRUN];
    move->wantsJump = false;

    if (body->vel.y < 0.0f)
        body->vel.y = 0.0f;
    RunVel(world, id, BOOST_AMOUNT, move);
    data->accum = 0;
}

void Move_Wallrun_Exit(World *world, int id, ScMove3 *move)
{
    MoveStateData *data = &move->stateData[MOVE_WALLRUN];
    data->lastExited    = world->tickTime;
}

bool Move_Wallrun_CanExit(World *world, int id, ScMove3 *move, u32 next)
{
    return true;
}

bool Move_Wallrun_CanEnter(World *world, int id, ScMove3 *move, u32 last)
{
    ScCmd *cmd = Sol_Comp_Get(world, id, ScCmd);
    if (cmd->actionState & BITC(ACTION_CROUCH))
        return false;
    MoveStateData *data = &move->stateData[MOVE_WALLRUN];

    if (move->airtime > 0 && (cmd->actionState & BITC(ACTION_JUMP)))
    {
        SolRayResult result = {0};
        if (CheckWall(world, id, move, &result, WALLTRACE_ADDDIST))
            data->coyote = COYOTE_TIMER;
        return data->coyote;
    }
    return false;
}

const MoveStateFuncs move_wallrun_funcs = {
    .update   = Move_Wallrun_Update,
    .enter    = Move_Wallrun_Enter,
    .exit     = Move_Wallrun_Exit,
    .canExit  = Move_Wallrun_CanExit,
    .canEnter = Move_Wallrun_CanEnter,
};
