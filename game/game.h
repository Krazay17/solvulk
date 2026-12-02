/*
 * File: game.h
 * Author: Josh Massarella
 * GitHub: https://github.com/Krazay17
 * Created: 2026-09-04
 *
 */
#pragma once

#include "sol/sol.h"
#include "prefabs.h"

void QuitApp(int flags);
void W_Set_Ontop(int flags);
void W_Set_Fullscreen(int flags);

void Create_Menu();
void Create_Hud();
void Create_Game();
void Create_Game2();
void Create_Game3();

extern const ScCamera player_camera;

static inline void Hook_SpawnPlayer(World *w, int a, int b)
{
    World *game = Sol_User_GetGameWorld();

    // SparseSet_ScPlayer *player_set = Sol_Comp_Set(game, ScPlayer);
    // player_set->cnt                = 0;
    int id = Sol_Prefab_Dude(game, (vec3s){0, 5, 0}, 1.0f);
    Sol_Comp_Add(game, id, ScPlayer);
    sol_user.view_ent = id;
    ScMeta *meta      = Sol_Comp_Add(game, id, ScMeta);
    snprintf(meta->name, sizeof(meta->name), "Player");
    Sol_Debug_Add("Player Ent", (float)id);
}

static inline void Hook_SwitchWorld(World *w, int a, int b)
{
    Sol_User_EnterGameWorld(2, true, (vec3s){0, 5, 0});
}

static inline void Hook_SwitchWorld2(World *w, int a, int b)
{
    Sol_User_EnterGameWorld(3, true, (vec3s){0, 5, 0});
}
static inline void Hook_SwitchWorld3(World *w, int a, int b)
{
    Sol_User_EnterGameWorld(4, true, (vec3s){0, 5, 0});
}

static inline void Hook_Possess(World *w, int a, int b)
{
    Sol_Comp_Rem(w, sol_user.view_ent, ScPlayer);

    *Sol_Comp_Add(w, a, ScCamera) = player_camera;
    sol_user.view_ent             = a;
    Sol_Comp_Add(w, a, ScPlayer);
    Sol_Comp_Rem(w, a, ScAi);

    Sol_Debug_Add("Player Ent", (float)a);
}

static inline void Hook_SpawnWizard(World *w, int a, int b)
{
    World *world = Sol_User_GetGameWorld();
    float fdt    = world->fdt;

    int wizard = Sol_Prefab_Wizard(world, (vec3s){sinf(fdt), 20.f, cosf(fdt)}, 1.0f);

    Sol_Comp_Add(world, wizard, ScHook)->clicked = Hook_Possess;
}
static inline void Hook_SpawnDude(World *w, int a, int b)
{
    World *game = Sol_User_GetGameWorld();
    float time  = game->tickTime;

    vec3s spawn_pos      = {sinf(time) * 2, 5.0f, cosf(time) * 2.0f};
    int id               = Sol_Prefab_Dude(game, spawn_pos, 1.0f);
    ScAi *ai             = Sol_Comp_Add(game, id, ScAi);
    ai->aggroRange       = 100.0f;
    ai->available_states_mask = (1u << AISTATE_AGGRO) | (1u << AISTATE_PATROL);

    ScCombat *combat    = Sol_Comp_Add(game, id, ScCombat);
    combat->respawnTime = 3.0f;

    ScMeta *meta = Sol_Comp_Add(game, id, ScMeta);
    Sol_Ai_RandomName(meta->name, sizeof(meta->name));
}
static inline void Hook_SpawnDudes(World *w, int a, int b)
{
    World *game = Sol_User_GetGameWorld();
    for (int i = 0; i < 200; i++)
    {
        vec3s spawn_pos      = {sinf((float)i) * 80.0f, 100.f, cosf((float)i) * 80.0f};
        int id               = Sol_Prefab_Dude(game, spawn_pos, 1.0f);
        ScAi *ai             = Sol_Comp_Add(game, id, ScAi);
        ai->aggroRange       = 100.0f;
        ai->available_states_mask = (1u << AISTATE_AGGRO) | (1u << AISTATE_PATROL);

        ScCombat *combat     = Sol_Comp_Add(game, id, ScCombat);
        combat->respawnTime  = 3.0f;
        combat->random_spawn = true;

        ScMeta *meta = Sol_Comp_Add(game, id, ScMeta);
        Sol_Ai_RandomName(meta->name, sizeof(meta->name));
    }
}
static inline void Hook_DebugToggle(World *w, int a, int b)
{
    solState.debug = (Sol_Comp_Get(w, a, ScInteract)->state & (1u << INTERACT_ACTIVE)) != 0;
}
static inline void Hook_CrystalDrain(World *w, int a, int b)
{
}
static inline void Hook_Quit(World *w, int a, int b)
{
    solState.destroy_qued = true;
}
static inline void Hook_Fullscreen(World *w, int a, int b)
{
    W_Set_Fullscreen(Sol_Comp_Get(w, a, ScInteract)->state & (1u << INTERACT_ACTIVE));
}
static inline void Hook_Healthbar(World *w, int a, int b)
{
    World *game_world = Sol_User_GetGameWorld();
    ScView2 *view2    = Sol_Comp_Get(w, a, ScView2);
    if (!game_world || !view2)
        return;

    float totalMaxHealth = 0.0f;
    float totalHealth    = 0.0f;

    SparseSet_ScPlayer *player_set = Sol_Comp_Set(game_world, ScPlayer);

    for (int i = 0; i < player_set->cnt; i++)
    {
        int id           = player_set->dense[i];
        ScCombat *combat = Sol_Comp_Get(game_world, id, ScCombat);
        if (!combat)
            continue;
        totalHealth += combat->health;
        totalMaxHealth += combat->healthMax;
    }

    if (totalMaxHealth > 0.0f)
    {
        view2->views[2].targetFill = clamp(totalHealth / totalMaxHealth, 0.0f, 1.0f);
        view2->views[3].targetFill = clamp(totalHealth / totalMaxHealth, 0.0f, 1.0f);
    }
    else
    {
        view2->views[2].targetFill = 0.0f;
        view2->views[3].targetFill = 0.0f;
    }
}

static inline void Hook_TeamChange(World *w, int a, int b)
{
    GameEnt game = Sol_User_GetGameEnt();
    ScTeam *team = Sol_Comp_Get(game.world, game.id, ScTeam);
    if (!team)
        return;
    forc(w, a, ScSlider)
    {
        sollog(c->value);
        if (c->value == 0.0f)
        {
            team->team                                  = -1;
            forc(game.world, game.id, ScModel) c->color = VEC4_WHITE;
        }
        else if (c->value <= 0.5f)
        {
            team->team                                  = 0;
            forc(game.world, game.id, ScModel) c->color = VEC4_RED;
        }
        else if (c->value <= 1.0f)
        {
            team->team                                  = 1;
            forc(game.world, game.id, ScModel) c->color = VEC4_GREEN;
        }
    }
}

static inline void Hook_SetVolume(World *w, int a, int b)
{
    ScSlider *slider = Sol_Comp_Get(w, a, ScSlider);
    if (slider)
        Sol_Audio_SetVolume(slider->value);
}

static inline void Hook_SunAngle(World *w, int a, int b)
{
}

static inline void Hook_Clone(World *w, int a, int b)
{
    World *world = Sol_User_GetGameWorld();
    vec3s pos    = Xform_Get(world, sol_user.view_ent).pos;
    int id       = Sol_Prefab_Dude(world, pos, 1.0f);
    Sol_Comp_Add(world, id, ScPlayer);
}

static inline void Hook_AddItem(World *w, int a, int b)
{
    World *game = Sol_User_GetGameWorld();
    int id      = sol_user.view_ent;

    forc(game, id, ScInventory)
    {
        Sol_Inv_AddItem(game, id, &(SolItem){.item_kind = ITEMKIND_FIREBALL}, 0);
        Sol_Inv_AddItem(game, id, &(SolItem){.item_kind = ITEMKIND_BOLT}, 0);
        Sol_Inv_AddItem(game, id, &(SolItem){.item_kind = ITEMKIND_CRYSTAL}, 0);
        Sol_Inv_AddItem(game, id, &(SolItem){.item_kind = ITEMKIND_STAFF}, 0);
    }
}

static inline void Hook_SaveUser(World *w, int a, int b)
{
    Sol_User_SaveUserSettings();
}
static inline void Hook_SaveClear(World *w, int a, int b)
{
    Sol_User_ClearUserSettings();
}
static inline void Hook_SpawnEmitter(World *w, int a, int b)
{
    World *world = Sol_User_GetGameWorld();
    vec3s pos    = Xform_Get(world, sol_user.view_ent).pos;
}
static inline void Hook_SetPlayerFov(World *w, int a, int b)
{
    World *game = Sol_User_GetGameWorld();
    int id      = sol_user.view_ent;

    ScSlider *slider = Sol_Comp_Get(w, a, ScSlider);
    ScCamera *camera = Sol_Comp_Get(game, id, ScCamera);
    if (camera && slider)
        camera->fov = Sol_Math_Remap(slider->value, 0, 1.0f, 60.0f, 90.f);
}
static inline void Hook_ClearEnts(World *w, int a, int b)
{
    World *game = Sol_User_GetGameWorld();
    int i       = 1;
    while (i < game->entCount)
    {
        int id         = game->dense[i];
        ScOwner *owner = Sol_Comp_Get(game, id, ScOwner);
        if (Sol_Comp_Has(game, id, ScPlayer) || Sol_Comp_Has(game, id, ScStage) ||
            (owner && Sol_Comp_Has(game, owner->ownerId, ScPlayer)))
        {
            i++;
        }
        else
        {
            Sol_Destroy_Ent(game, id);
        }
    }
}
static inline void Hook_SetTimescale(World *w, int a, int b)
{
    World *game      = Sol_User_GetGameWorld();
    ScSlider *slider = Sol_Comp_Get(w, a, ScSlider);
    if (game && slider)
    {
        game->timescale = Sol_Math_Remap(slider->value, 0, 1.0f, 0.0f, 5.0f);
    }
}

static inline void Hook_TestReflect(World *w, int a, int b)
{
    World *game = Sol_User_GetGameWorld();
    int id      = sol_user.view_ent;
    vec3s pos   = {0, 0, 0};
    SolHit hit  = {.pos = pos};
    Sol_Ability_TryDefend(game, id, &hit);
}

static inline void Hook_TakeDamage(World *w, int a, int b)
{
    World *game = Sol_User_GetGameWorld();
    int id      = sol_user.view_ent;
    Sol_Combat_Damage(game, id, 0, 10.0f);
}

static inline void Hook_Chill(World *w, int a, int b)
{
    ScInteract *interact = Sol_Comp_Get(w, a, ScInteract);

    World *game         = Sol_User_GetGameWorld();
    SparseSet_ScAi *set = Sol_Comp_Set(game, ScAi);
    for (int i = 0; i < set->cnt; i++)
    {
        int id       = set->dense[i];
        ScAi *ai     = &set->data[i];
        ai->inactive = interact->state & (1u << INTERACT_ACTIVE);
        Sol_Cmd_Clear(game, id);
    }
}

static void OnRulesWin(World *w, SlRules *rules)
{
    for_set(w, ScCrystalPush)
    {
        int id = set->dense[i];
        Sol_Destroy_Ent(w, id);
    }
    for_set(w, ScCombat)
    {
        int id = set->dense[i];
        forc(w, id, ScScore)
        {
            c->kills  = 0;
            c->deaths = 0;
        }
        Sol_Combat_Respawn(w, id, c);
        Sol_Ability_SetAllIdle(w, id);
        Sol_Comp_Rem(w, id, ScBuff);
    }
    for_set(w, ScProjectile)
    {
        int id = set->dense[i];
        Sol_Destroy_Ent(w, id);
    }

    Sol_Rules_Start(w, rules->kind);
}

static inline void Hook_ForceRulesRestart(World *w, int a, int b)
{
    World *game    = Sol_User_GetGameWorld();
    SlRules *rules = Sol_Comp_Get(game, 0, SlRules);
    if (rules)
        OnRulesWin(game, rules);
}

static inline void Hook_Test(World *w, int a, int b)
{
    World *game   = Sol_User_GetGameWorld();
    int id        = sol_user.view_ent;
    vec3s pos     = game->xform.pos[id];
    ScCmd *cmd    = Sol_Comp_Get(game, id, ScCmd);
    vec3s fwd_pos = vecAdd(pos, vecSca(cmd->aimdir, 15.0f));

    int pickup = Sol_Prefab_Pickup(game, fwd_pos);
    ScTracking *tracker = Sol_Comp_Add(game, pickup, ScTracking);
    tracker->target = id;
    tracker->range = 999.0f;
    tracker->max_speed = 100.0f;
    tracker->accel = 20.0f;
    tracker->orbit_stop = 5.0f;

    // Sol_Prefab_GravPad(game, fwd_pos, (versors){0, 0, 0, 1});
    // int ent = Sol_Create_Ent(game, fwd_pos);

    // solState.debug_ent.id        = ent;
    // solState.debug_ent.world_idx = game->index;

    // ScModel *model = Sol_Comp_Add(game, ent, ScModel);
    // // ScBody3 *body3 = Sol_Comp_Add(game, ent, ScBody3);
    // // body3->dims    = (vec3s){1, 2, 1};
    // // body3->shape   = SHAPE3;
    // model->kind = MODELKIND_JUMPPAD;
    // Sol_Comp_Add(game, ent, ScAnim);
}
