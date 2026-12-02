#include "world.h"
#include "model.h"
#include "sol_core.h"
#include "sol_math.h"
#include "sol_user.h"

// #include <omp.h>

const int strafe_map[STRAFE_COUNT] = {
    [STRAFE_FWD] = ANIM_WALK_FWD,       [STRAFE_FWD_LEFT] = ANIM_WALK_FWD,  [STRAFE_LEFT] = ANIM_WALK_LEFT,
    [STRAFE_BWD_LEFT] = ANIM_WALK_LEFT, [STRAFE_BWD] = ANIM_WALK_BWD,       [STRAFE_BWD_RIGHT] = ANIM_WALK_RIGHT,
    [STRAFE_RIGHT] = ANIM_WALK_RIGHT,   [STRAFE_FWD_RIGHT] = ANIM_WALK_FWD,
};
const int wallrun_map[WALLTOUCH_COUNT] = {
    [WALLTOUCH_FRONT] = ANIM_WALLRUN_FWD,
    [WALLTOUCH_LEFT]  = ANIM_WALLRUN_LEFT,
    [WALLTOUCH_BACK]  = ANIM_WALLRUN_LEFT,
    [WALLTOUCH_RIGHT] = ANIM_WALLRUN_RIGHT,
};
const int walljump_map[WALLTOUCH_COUNT] = {
    [WALLTOUCH_FRONT] = ANIM_BACKFLIP,
    [WALLTOUCH_LEFT]  = ANIM_WALLJUMP_LEFT,
    [WALLTOUCH_BACK]  = ANIM_FLIPJUMP,
    [WALLTOUCH_RIGHT] = ANIM_WALLJUMP_RIGHT,
};
const int crouch_map[STRAFE_COUNT] = {
    [STRAFE_FWD] = ANIM_CROUCHWALK_FWD,     [STRAFE_FWD_LEFT] = ANIM_CROUCHWALK_FWD,
    [STRAFE_LEFT] = ANIM_CROUCHWALK_LEFT,   [STRAFE_BWD_LEFT] = ANIM_CROUCHWALK_LEFT,
    [STRAFE_BWD] = ANIM_CROUCHWALK_BWD,     [STRAFE_BWD_RIGHT] = ANIM_CROUCHWALK_RIGHT,
    [STRAFE_RIGHT] = ANIM_CROUCHWALK_RIGHT, [STRAFE_FWD_RIGHT] = ANIM_CROUCHWALK_FWD,
};
const int dash_map[STRAFE_COUNT] = {
    [STRAFE_FWD] = ANIM_DASH_FWD,       [STRAFE_FWD_LEFT] = ANIM_DASH_LEFT,   [STRAFE_LEFT] = ANIM_DASH_LEFT,
    [STRAFE_BWD_LEFT] = ANIM_DASH_LEFT, [STRAFE_BWD] = ANIM_DASH_BWD,         [STRAFE_BWD_RIGHT] = ANIM_DASH_RIGHT,
    [STRAFE_RIGHT] = ANIM_DASH_RIGHT,   [STRAFE_FWD_RIGHT] = ANIM_DASH_RIGHT,
};

const u32 model_anim_map[MODELKIND_COUNT][ANIM_COUNT] = {
    [MODELKIND_WIZARD] =
        {
            [ANIM_IDLE] = 0,         [ANIM_WALK_FWD] = 1,  [ANIM_WALK_BWD] = 1,   [ANIM_WALK_LEFT] = 1,
            [ANIM_WALK_RIGHT] = 1,   [ANIM_JUMP] = 1,      [ANIM_FALL] = 1,       [ANIM_DASH_FWD] = 1,
            [ANIM_DASH_BWD] = 1,     [ANIM_DASH_LEFT] = 1, [ANIM_DASH_RIGHT] = 1, [ANIM_ABILITY0] = 2,
            [ANIM_ABILITY1] = 2,     [ANIM_ABILITY2] = 2,  [ANIM_ABILITY3] = 2,   [ANIM_ABILITY4] = 2,
            [ANIM_ABILITY5] = 2,     [ANIM_ABILITY6] = 2,  [ANIM_ABILITY7] = 2,   [ANIM_ABILITY8] = 2,
            [ANIM_ABILITY9] = 2,     [ANIM_DEATH] = 3,     [ANIM_STUN] = 4,       [ANIM_ATTACK_LEFT] = 2,
            [ANIM_ATTACK_RIGHT] = 2,
        },
    [MODELKIND_DUDE] =
        {
            [ANIM_IDLE]                 = 0,
            [ANIM_WALK_FWD]             = 1,
            [ANIM_WALK_LEFT]            = 2,
            [ANIM_WALK_BWD]             = 3,
            [ANIM_WALK_RIGHT]           = 4,
            [ANIM_JUMP]                 = 39,
            [ANIM_FLIPJUMP]             = 7,
            [ANIM_FALL]                 = 5,
            [ANIM_DASH_FWD]             = 8,
            [ANIM_DASH_LEFT]            = 9,
            [ANIM_DASH_BWD]             = 10,
            [ANIM_DASH_RIGHT]           = 11,
            [ANIM_CHARGE_LEFT]          = 25,
            [ANIM_CHARGE_RIGHT]         = 41,
            [ANIM_CHANNEL_LEFT]         = 29,
            [ANIM_CHANNEL_RIGHT]        = 30,
            [ANIM_ATTACK_LEFT]          = 16,
            [ANIM_ATTACK_RIGHT]         = 15,
            [ANIM_SPINSLASH]            = 24,
            [ANIM_ABILITY0]             = 24,
            [ANIM_ABILITY1]             = 15,
            [ANIM_ABILITY2]             = 15,
            [ANIM_ABILITY3]             = 15,
            [ANIM_ABILITY4]             = 25,
            [ANIM_ABILITY5]             = 15,
            [ANIM_ABILITY6]             = 15,
            [ANIM_ABILITY7]             = 15,
            [ANIM_ABILITY8]             = 15,
            [ANIM_ABILITY9]             = 15,
            [ANIM_CROUCHWALK_FWD]       = 26,
            [ANIM_CROUCHWALK_BWD]       = 26,
            [ANIM_CROUCHWALK_LEFT]      = 26,
            [ANIM_CROUCHWALK_RIGHT]     = 26,
            [ANIM_SLIDE_FWD]            = 27,
            [ANIM_SLIDE_BWD]            = 27,
            [ANIM_SLIDE_LEFT]           = 27,
            [ANIM_SLIDE_RIGHT]          = 27,
            [ANIM_DEATH]                = 23,
            [ANIM_STUN]                 = 28,
            [ANIM_WALLJUMP_LEFT]        = 31,
            [ANIM_WALLJUMP_RIGHT]       = 32,
            [ANIM_WALLRUN_FWD]          = 34,
            [ANIM_MANTLE]               = 33,
            [ANIM_MANTLE_ROLL]          = 37,
            [ANIM_WALLRUN_LEFT]         = 35,
            [ANIM_WALLRUN_RIGHT]        = 36,
            [ANIM_BACKFLIP]             = 38,
            [ANIM_HARDLAND]             = 40,
            [ANIM_2HANDCASTUP]          = 42,
            [ANIM_2HANDCASTFWD]         = 17,
            [ANIM_RIGHTUPPERCUT]        = 43,
            [ANIM_LEFTUPPERCUT]         = 44,
            [ANIM_ATTACK_LEFT_SCYTHE]   = 45,
            [ANIM_ATTACK_RIGHT_SCYTHE]  = 46,
            [ANIM_ATTACK_2HSCYTHE]      = 47,
            [ANIM_ATTACK_2HSCYTHE_JUMP] = 48,
            [ANIM_ATTACK_2HSCYTHE_SLAM] = 49,
            [ANIM_2HHEAL]               = 50,
        },
    [MODELKIND_ZORGON] =
        {
            [ANIM_IDLE]             = 0,
            [ANIM_WALK_FWD]         = 1,
            [ANIM_WALK_LEFT]        = 2,
            [ANIM_WALK_BWD]         = 3,
            [ANIM_WALK_RIGHT]       = 4,
            [ANIM_JUMP]             = 6,
            [ANIM_FALL]             = 5,
            [ANIM_DASH_FWD]         = 8,
            [ANIM_DASH_LEFT]        = 9,
            [ANIM_DASH_BWD]         = 10,
            [ANIM_DASH_RIGHT]       = 11,
            [ANIM_CHARGE_LEFT]      = 25,
            [ANIM_CHANNEL_LEFT]     = 29,
            [ANIM_CHANNEL_RIGHT]    = 30,
            [ANIM_ATTACK_LEFT]      = 16,
            [ANIM_ATTACK_RIGHT]     = 15,
            [ANIM_SPINSLASH]        = 24,
            [ANIM_ABILITY0]         = 24,
            [ANIM_ABILITY1]         = 15,
            [ANIM_ABILITY2]         = 15,
            [ANIM_ABILITY3]         = 15,
            [ANIM_ABILITY4]         = 25,
            [ANIM_ABILITY5]         = 15,
            [ANIM_ABILITY6]         = 15,
            [ANIM_ABILITY7]         = 15,
            [ANIM_ABILITY8]         = 15,
            [ANIM_ABILITY9]         = 15,
            [ANIM_CROUCHWALK_FWD]   = 26,
            [ANIM_CROUCHWALK_BWD]   = 26,
            [ANIM_CROUCHWALK_LEFT]  = 26,
            [ANIM_CROUCHWALK_RIGHT] = 26,
            [ANIM_SLIDE_FWD]        = 27,
            [ANIM_SLIDE_BWD]        = 27,
            [ANIM_SLIDE_LEFT]       = 27,
            [ANIM_SLIDE_RIGHT]      = 27,
            [ANIM_DEATH]            = 23,
            [ANIM_STUN]             = 28,
        },
    [MODELKIND_BOZZER] =
        {
            [ANIM_IDLE]           = 0,
            [ANIM_WALK_FWD]       = 1,
            [ANIM_WALK_BWD]       = 1,
            [ANIM_WALK_LEFT]      = 1,
            [ANIM_WALK_RIGHT]     = 1,
            [ANIM_ATTACK_2HSTAFF] = 3,
        },
};

static void Anim_Solver(SparseSet_ScAnim *set, World *world, float fdt)
{
    int i;
// #pragma omp parallel for schedule(dynamic)
    for (i = 0; i < set->cnt; i++)
    {
        int id       = set->dense[i];
        ScAnim *anim = &set->data[i];

        ScModel *model = Sol_Comp_Get(world, id, ScModel);
        if (!model)
            continue;

        SolModelData *m = &loaded_models[model->kind];

        for (int L = 0; L < ANIM_LAYER_COUNT; L++)
        {
            AnimLayer *layer = &anim->layers[L];

            if (layer->currentAnim < 0 || layer->currentAnim >= m->skeleton.animationCount)
            {
                layer->currentAnim = -1;
                continue;
            }

            float dur     = m->skeleton.animations[layer->currentAnim].duration;
            float speed   = layer->playRate * fdt;
            float newSeek = layer->currentSeek + speed;

            switch (layer->playKind)
            {
            case ANIMPLAYKIND_ONESHOT: {
                layer->currentSeek = (newSeek < dur) ? newSeek : (dur - 0.001f);
                // Convert speed back to duration in seconds
                float blendOutDuration = (layer->blendOutSpeed > 0.0f) ? (1.0f / layer->blendOutSpeed) : 0.0f;
                float fadeOutTime      = fminf(blendOutDuration, dur * 0.5f);

                if (newSeek >= (dur - fadeOutTime) && !layer->isBlendingOut)
                {
                    layer->isBlendingOut = true;
                }
                break;
            }

            case ANIMPLAYKIND_NOLOOP:
                layer->currentSeek = (newSeek < dur) ? newSeek : (dur - 0.001f);
                break;

            default: // LOOP
                layer->currentSeek = fmodf(fmodf(newSeek, dur) + dur, dur);
                if (world->index == solState.debug_ent.world_idx && id == solState.debug_ent.id)
                {
                    sollog(layer->currentSeek);
                }
                break;
            }

            if (layer->blendFactor < 1.0f)
            {
                layer->blendFactor += fdt * layer->blendInSpeed;
                if (layer->blendFactor > 1.0f)
                    layer->blendFactor = 1.0f;
            }

            // Layer Weight Fade-Out / Fade-In & Cleanup
            if (layer->isBlendingOut)
            {
                layer->weight -= fdt * layer->blendOutSpeed;

                if (layer->weight <= 0.0f)
                {
                    layer->weight        = 0.0f;
                    layer->currentAnim   = -1;
                    layer->animId        = -1;
                    layer->isBlendingOut = false;
                    layer->blendFactor   = 0.0f;
                }
            }
            else if (layer->weight < 1.0f)
            {
                float rampSpeed = (layer->blendInSpeed > 0.0f) ? layer->blendInSpeed : (1.0f / BLEND_SPEED_DEFAULT);
                layer->weight += fdt * rampSpeed;
                if (layer->weight > 1.0f)
                    layer->weight = 1.0f;
            }
        }
        ScCmd *cmd = Sol_Comp_Get(world, id, ScCmd);
        if (cmd)
            anim->target_pitch = Sol_Math_Remap(cmd->pitch, -GLM_PI_2f, GLM_PI_2f, -1.2f, 1.2f);
        anim->pitch += (anim->target_pitch - anim->pitch) * (1.0f - expf(-50.0f * fdt));
        Sol_Skeleton_Pose(model->kind, &anim->pose, anim->layers, &anim->lastPose, &anim->hasLastPose, anim->pitch);
    }
}

enum
{
    HAND_LEFT,
    HAND_RIGHT,
    HAND_BOTH,
};
struct AnimMap
{
    u32 hand_anim[3][5];
    u32 single_hand_anim[3];
    float speed;
    float seek;
} ability_anim_map[ABILITY_STATE_COUNT] = {
    [ABILITY_STATE_CLAW_DASH] =
        {
            .hand_anim[0][0] = ANIM_SPINSLASH,
            .hand_anim[0][1] = ANIM_SPINSLASH,
            .hand_anim[0][2] = ANIM_SPINSLASH,
            .seek            = 0.05f,
            .speed           = 1.0f,
        },
    [ABILITY_STATE_CLAW_CHARGE] =
        {
            .hand_anim[HAND_LEFT][0]  = ANIM_CHARGE_LEFT,
            .hand_anim[HAND_RIGHT][0] = ANIM_CHARGE_RIGHT,
            .hand_anim[HAND_LEFT][1]  = ANIM_ATTACK_LEFT,
            .hand_anim[HAND_RIGHT][1] = ANIM_ATTACK_RIGHT,
            .hand_anim[HAND_LEFT][2]  = ANIM_ATTACK_LEFT,
            .hand_anim[HAND_RIGHT][2] = ANIM_ATTACK_RIGHT,
            .hand_anim[HAND_LEFT][3]  = ANIM_ATTACK_LEFT,
            .hand_anim[HAND_RIGHT][3] = ANIM_ATTACK_RIGHT,

            .hand_anim[HAND_BOTH][0] = ANIM_ATTACK_2HSTAFF,
            .hand_anim[HAND_BOTH][1] = ANIM_ATTACK_2HSTAFF,
            .hand_anim[HAND_BOTH][2] = ANIM_ATTACK_2HSTAFF,
            .hand_anim[HAND_BOTH][3] = ANIM_ATTACK_2HSTAFF,
            .seek                    = 0.1f,
            .speed                   = 0.9f,
        },
    [ABILITY_STATE_FIREBALL] =
        {
            .hand_anim[0][0] = ANIM_ATTACK_LEFT,
            .hand_anim[1][0] = ANIM_ATTACK_RIGHT,
            .seek            = 0.1f,
        },
    [ABILITY_STATE_FIREBALL_CHARGE] =
        {
            .hand_anim[0][0] = ANIM_CHARGE_LEFT,
            .hand_anim[1][0] = ANIM_CHARGE_RIGHT,
            .hand_anim[0][1] = ANIM_ATTACK_LEFT,
            .hand_anim[1][1] = ANIM_ATTACK_RIGHT,
            .hand_anim[0][2] = ANIM_CHANNEL_LEFT,
            .hand_anim[1][2] = ANIM_CHANNEL_RIGHT,
            .seek            = 0.1f,
            .speed           = 0.7f,
        },
    [ABILITY_STATE_SHIELD_CHARGE] =
        {
            .hand_anim[0][0] = ANIM_CHARGE_LEFT,
            .hand_anim[1][0] = ANIM_CHARGE_RIGHT,
            .hand_anim[0][1] = ANIM_2HANDCASTUP,
            .hand_anim[1][1] = ANIM_2HANDCASTUP,
            .hand_anim[0][2] = ANIM_ATTACK_LEFT,
            .hand_anim[1][2] = ANIM_ATTACK_RIGHT,
            .hand_anim[0][3] = ANIM_ATTACK_LEFT,
            .hand_anim[1][3] = ANIM_ATTACK_RIGHT,
            .seek            = 0.2f,
            .speed           = 0.7f,
        },
    [ABILITY_STATE_BOLT_CHARGE] =
        {
            .hand_anim[0][0] = ANIM_CHARGE_LEFT,
            .hand_anim[1][0] = ANIM_CHARGE_RIGHT,
            .hand_anim[0][1] = ANIM_ATTACK_LEFT,
            .hand_anim[1][1] = ANIM_ATTACK_RIGHT,
            .hand_anim[0][2] = ANIM_ATTACK_LEFT,
            .hand_anim[1][2] = ANIM_ATTACK_RIGHT,
            .hand_anim[0][3] = ANIM_ATTACK_LEFT,
            .hand_anim[1][3] = ANIM_ATTACK_RIGHT,
            .seek            = 0.15f,
        },
    [ABILITY_STATE_SCYTHE_CHARGE] =
        {
            .hand_anim[0][0] = ANIM_CHARGE_LEFT,
            .hand_anim[1][0] = ANIM_CHARGE_RIGHT,
            .hand_anim[0][1] = ANIM_ATTACK_LEFT_SCYTHE,
            .hand_anim[1][1] = ANIM_ATTACK_RIGHT_SCYTHE,
            .hand_anim[0][2] = ANIM_ATTACK_LEFT_SCYTHE,
            .hand_anim[1][2] = ANIM_ATTACK_RIGHT_SCYTHE,
            .hand_anim[0][3] = ANIM_ATTACK_LEFT_SCYTHE,
            .hand_anim[1][3] = ANIM_ATTACK_RIGHT_SCYTHE,
            .hand_anim[0][4] = ANIM_ATTACK_LEFT_SCYTHE,
            .hand_anim[1][4] = ANIM_ATTACK_RIGHT_SCYTHE,
            .speed           = 1.0f,
        },
    [ABILITY_STATE_SCYTHE_DASH] =
        {
            .hand_anim[0][0] = ANIM_ATTACK_2HSCYTHE_JUMP,
            .hand_anim[0][1] = ANIM_ATTACK_2HSCYTHE_JUMP,
            .hand_anim[0][2] = ANIM_ATTACK_2HSCYTHE_SLAM,
            .hand_anim[0][3] = ANIM_ATTACK_2HSCYTHE_SLAM,
            .speed           = 1.0f,
        },
    [ABILITY_STATE_SHIELD] =
        {
            .hand_anim[0][0] = ANIM_2HANDCASTUP,
            .seek            = 0.01f,
            .speed           = 1.2f,
        },
};

void Anim_Tick(World *world, double dt)
{
    float fdt = (float)dt;
    int i;

    SparseSet_ScAnim *set = Sol_Comp_Set(world, ScAnim);
// #pragma omp parallel for schedule(dynamic)
    for (i = 0; i < set->cnt; i++)
    {
        int id       = set->dense[i];
        ScAnim *anim = &set->data[i];

        if (Sol_Comp_Has(world, id, ScAbility))
        {
            ScAbility *ability = Sol_Comp_Get(world, id, ScAbility);
            for (int j = 0; j < ABILITY_SLOTS; j++)
            {
                u32 ability_state = ability->state[j];
                if (ability_state == 0)
                    continue;
                ScEquip *equip = Sol_Comp_Get(world, id, ScEquip);
                u32 hand       = j == 1 ? HAND_RIGHT : HAND_LEFT;
                if (equip && !equip->right_weapon)
                    hand = HAND_BOTH;

                AbilityStateData *data = &ability->stateData[j];
                AnimDesc ability_anim  = {
                    .layerId = ANIM_LAYER_OVERRIDE, .speed = 1.0f, .blendIn = 0.1f, .blendOut = 0.1f};
                ability_anim.anim  = ability_anim_map[ability_state].hand_anim[hand][data->stage];
                ability_anim.seek  = ability_anim_map[ability_state].seek;
                ability_anim.speed = ability_anim_map[ability_state].speed;
                ability_anim.speed = ability_anim.speed > 0 ? ability_anim.speed : 1.0f;

                switch (ability_state)
                {
                case ABILITY_STATE_IDLE:
                    break;
                case ABILITY_STATE_HEAL: {
                    ability_anim.anim    = ANIM_2HHEAL;
                    ability_anim.layerId = ANIM_LAYER_UPPER;
                }
                break;
                case ABILITY_STATE_CLAW_CHARGE: {
                    ability_anim.layerId  = data->stage > 0 ? ANIM_LAYER_OVERRIDE : ANIM_LAYER_UPPER;
                    ability_anim.blendIn  = 0.0f;
                    ability_anim.blendOut = 0.0f;
                }
                break;
                case ABILITY_STATE_FIREBALL_CHARGE: {
                    ability_anim.layerId  = ANIM_LAYER_UPPER;
                    ability_anim.playKind = ANIMPLAYKIND_NOLOOP;
                }
                break;
                case ABILITY_STATE_SHIELD_CHARGE: {
                    ability_anim.layerId = ANIM_LAYER_UPPER;
                }
                break;
                case ABILITY_STATE_BOLT_CHARGE: {
                    ability_anim.layerId = ANIM_LAYER_UPPER;
                }
                break;
                case ABILITY_STATE_CLAW_DASH: {
                    ability_anim.speed = 1.1 + Sol_Ability_GetCurrentBaseDuration(world, id, j) - data->conf.duration;
                }
                break;
                case ABILITY_STATE_FIREBALL: {
                    ability_anim.anim = ANIM_2HANDCASTFWD;
                }
                break;
                case ABILITY_STATE_CLAW: {
                    ability_anim.anim  = ANIM_RIGHTUPPERCUT;
                    ability_anim.seek  = 0.2f;
                    ability_anim.speed = data->stage == 0 ? 0.7f : 0.8f;
                }
                break;
                case ABILITY_STATE_SHIELD: {
                    ability_anim.speed = 0.85f + Sol_Ability_GetCurrentBaseDuration(world, id, j) - data->conf.duration;
                    ability_anim.layerId = ANIM_LAYER_UPPER;
                }
                break;
                case ABILITY_STATE_SHIELD_DASH: {
                    ability_anim.anim  = dash_map[data->as.dash.strafe];
                    ability_anim.speed = 1.0f + Sol_Ability_GetCurrentBaseDuration(world, id, j) - data->conf.duration;
                }
                break;
                case ABILITY_STATE_SCYTHE_CHARGE: {
                    switch (data->stage)
                    {
                    case 0:
                        ability_anim.layerId = ANIM_LAYER_UPPER;
                        break;
                    case 1:
                        ability_anim.layerId = ANIM_LAYER_OVERRIDE;
                        ability_anim.seek    = 0.2f;
                        break;
                    }
                }
                break;
                case ABILITY_STATE_SCYTHE_DASH: {
                    ability_anim.playKind = ANIMPLAYKIND_NOLOOP;
                    switch (data->stage)
                    {
                    case 1:
                        ability_anim.speed = 1.2f;
                        break;
                    case 2:
                        ability_anim.speed = 0.9f;
                        break;
                    }
                }
                break;
                }

                if (j == ability->prio_slot)
                {
                    Sol_Anim_Play(world, id, ability_anim);
                    if (data->hitPause > 0)
                        Sol_Anim_SetSpeed(world, id, ability_anim.layerId, 0.001f);
                    else
                        Sol_Anim_SetSpeed(world, id, ability_anim.layerId, ability_anim.speed);
                }
            }
        }

        if (Sol_Comp_Has(world, id, ScMove3))
        {
            ScMove3 *movement   = Sol_Comp_Get(world, id, ScMove3);
            MoveStateData *data = &movement->stateData[movement->state];
            bool modify_speed   = false;
            AnimDesc move_anim  = {.anim = ANIM_IDLE, .layerId = ANIM_LAYER_BASE, .speed = 1.0f};
            switch (movement->state)
            {
            case MOVE_DASH: {
                move_anim.anim = ANIM_FALL;
            }
            break;
            case MOVE_LANDING: {
                move_anim.anim = ANIM_HARDLAND;
            }
            break;
            case MOVE_WALLRUN: {
                modify_speed   = true;
                move_anim.anim = wallrun_map[data->as.wallrun.wallTouch];
            }
            break;
            case MOVE_RUN:
            case MOVE_WALK: {
                modify_speed   = true;
                move_anim.anim = strafe_map[data->as.walk.strafe];
            }
            break;
            case MOVE_STUN: {
                move_anim.anim = ANIM_STUN;
            }
            break;
            case MOVE_FALL: {
                move_anim.anim = ANIM_FALL;
            }
            break;
            case MOVE_JUMP: {
                move_anim.anim = data->as.jump.airJump ? ANIM_FLIPJUMP : ANIM_JUMP;
            }
            break;
            case MOVE_CROUCH: {
                modify_speed   = true;
                move_anim.anim = crouch_map[data->as.crouch.strafe];
            }
            break;
            case MOVE_SLIDE: {
                move_anim.anim = ANIM_SLIDE_FWD;
            }
            break;
            case MOVE_WALLJUMP: {
                move_anim.anim = walljump_map[movement->stateData[MOVE_WALLRUN].as.wallrun.wallTouch];
            }
            break;
            case MOVE_MANTLE: {
                move_anim.playKind = ANIMPLAYKIND_NOLOOP;
                move_anim.anim     = data->as.mantle.doRoll ? ANIM_MANTLE_ROLL : ANIM_MANTLE;
                move_anim.speed    = 1.4f;
            }
            break;
            case MOVE_FLY: {
            }
            break;
            case MOVE_DEAD: {
                move_anim.anim     = ANIM_DEATH;
                move_anim.playKind = ANIMPLAYKIND_NOLOOP;
            }
            break;
            }

            Sol_Anim_Play(world, id, move_anim);

            float base_speed = Sol_Move3_GetBaseSpeed(world, id);
            if (modify_speed && base_speed > 0)
                Sol_Anim_SetSpeed(world, id, move_anim.layerId, Sol_Body3_GetSpeed(world, id) / base_speed);
        }
        else
        {
            Sol_Anim_Play(world, id, (AnimDesc){.anim = ANIM_IDLE, .layerId = ANIM_LAYER_BASE});
        }
        for (int i = 0; i < ANIM_LAYER_COUNT; i++)
        {
            if (anim->layers[i].last_frame_played != world->currentTick)
                Sol_Anim_Stop(world, id, i, BLEND_SPEED_DEFAULT);
        }
    }

    Anim_Solver(set, world, fdt);
}

void Sol_Anim_Play(World *world, int id, AnimDesc desc)
{
    ScModel *modelComp = Sol_Comp_Get(world, id, ScModel);
    ScAnim *anim       = Sol_Comp_Get(world, id, ScAnim);
    AnimLayer *layer   = &anim->layers[desc.layerId];

    AnimId animId  = desc.anim;
    float blendIn  = desc.blendIn > 0.0f ? desc.blendIn : BLEND_SPEED_DEFAULT;
    float blendOut = desc.blendOut > 0.0f ? desc.blendOut : BLEND_SPEED_DEFAULT;

    layer->last_frame_played = world->currentTick;

    if (layer->animId == animId && !desc.force)
        return;

    if (animId < 0)
    {
        if (layer->animId == animId || layer->isBlendingOut)
            return;
        layer->isBlendingOut = true;
        layer->blendOutSpeed = 1.0f / blendOut;
        return;
    }

    bool wasActive = (layer->currentAnim != -1);

    layer->animId      = animId;
    layer->currentAnim = model_anim_map[modelComp->kind][animId];
    layer->playRate    = desc.speed ? desc.speed : 1.0f;
    layer->currentSeek = desc.seek;
    layer->playKind    = desc.playKind;

    layer->blendInSpeed  = 1.0f / blendIn;
    layer->blendOutSpeed = 1.0f / blendOut;
    layer->isBlendingOut = false;

    // Snapshot the entire last-composited pose into the layer's transition cache
    if (anim->hasLastPose)
    {
        for (int i = 0; i < MAX_BONES; i++)
        {
            glm_vec3_copy(anim->lastPose.poseT[i].raw, layer->cachedT[i].raw);
            glm_vec4_copy(anim->lastPose.poseR[i].raw, layer->cachedR[i].raw);
            glm_vec3_copy(anim->lastPose.poseS[i].raw, layer->cachedS[i].raw);
        }
        layer->blendFactor = 0.0f;
    }
    else
    {
        layer->blendFactor = 1.0f;
    }

    if (!wasActive)
        layer->weight = 0.0f;
}

void Sol_Anim_Stop(World *world, int id, AnimLayerId layerId, float blendOut)
{
    AnimLayer *layer = &Sol_Comp_Get(world, id, ScAnim)->layers[layerId];
    if (layer->currentAnim == -1 || layer->isBlendingOut)
        return;

    float dur            = blendOut > 0.0f ? blendOut : 0.25f;
    layer->isBlendingOut = true;
    layer->blendOutSpeed = 1.0f / dur;
}

void Sol_Anim_SetSpeed(World *world, int id, AnimLayerId layerId, float rate)
{
    AnimLayer *layer = &Sol_Comp_Get(world, id, ScAnim)->layers[layerId];
    if (layer->currentAnim < 0)
        return;
    layer->playRate = rate;
}

void Sol_Anim_SetSeek(World *world, int id, AnimLayerId layerId, float seek)
{
    AnimLayer *layer = &Sol_Comp_Get(world, id, ScAnim)->layers[layerId];
    if (layer->currentAnim < 0)
        return;
    layer->currentSeek = seek;
}
