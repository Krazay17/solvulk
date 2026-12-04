#pragma once
#include "sol/types.h"
#include "component.h"

#define MAX_USER_ITEMS 512

typedef struct
{
    bool open;
    vec3s pos;
    u32 id;
} UserInventory;
typedef struct UserCore
{
    int view_ent;
    int view_world;
    int menu_world, game_world, hud_world;
    float yaw, pitch;
    UserInventory inventory;
    SolActions actions;
    UserInput user_input;
    UserHit user_hit;
} UserCore;

typedef struct UserConfig
{
    float look_sens;
    float volume;
    SolActions key_binds[SOL_KEY_COUNT];
    SolActions mouse_binds[SOL_MOUSE_COUNT];
} UserConfig;

typedef struct UserData
{
    UserConfig user_config;
    ScInventory inventory;
    SolItem loose_items[MAX_USER_ITEMS];
    int loose_item_count;
    bool unlocked_items[ITEMKIND_COUNT];
} UserData;

typedef struct
{
    int id;
    World *world;
} GameEnt;

extern UserData user_data;
extern UserCore sol_user;

int Sol_User_Init(void);

void Sol_User_Tick(double dt);
void Sol_User_PostTick(double dt);
void Sol_User_Draw(double dt);

void Ui_Update(World *world, double dt);

void Sol_User_SaveUserSettings();
void Sol_User_LoadUserSettings();
void Sol_User_ClearUserSettings();
World *Sol_User_GetGameWorld();
World *Sol_User_GetHudWorld();
World *Sol_User_GetMenuWorld();
void Sol_User_EnterGameWorld(u32 idx, bool sim_last, vec3s pos);
void Sol_User_AddItem(SolItem *item);
void Sol_User_AddItemLoose(SolItem *item);
GameEnt Sol_User_GetGameEnt();

void Sol_Ui_User_Update(World *hud, World *game, int user_ent);
void Sol_Ui_Sync_AbilityItems(World *hud, World *game, int user_ent);
void Sol_Ui_CloseInv(World *hud, vec3s *inv_pos);
void Sol_Ui_Sync_Rules(World *hud, World *game, double dt);
void Sol_Ui_Sync_Inventory(World *hud, World *game, int user_ent, vec3s pos);
