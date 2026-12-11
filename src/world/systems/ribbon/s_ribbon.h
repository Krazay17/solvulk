/*
 * File: s_ribbon.h
 * Author: Josh Massarella
 * GitHub: https://github.com/Krazay17
 * Created: 2026-10-19
 * 
*/
#pragma once
#include "base.h"

#define MAX_RIBBON_SEGMENTS 64

typedef struct ScRibbon ScRibbon;

typedef enum
{
    RIBBONKIND_BASIC,
    RIBBONKIND_FIRE,
    RIBBONKIND_LIGHTNING,
    RIBBONKIND_WEAPON_TRAIL,
    RIBBONKIND_COUNT,
} RibbonKind;

typedef enum
{
    RIBBONFLAG_NOFACECAM = (1u << 0),
} RibbonFlag;

typedef struct Ribbon
{
    RibbonKind kind;
    vec3s points[MAX_RIBBON_SEGMENTS];
    float thickness[MAX_RIBBON_SEGMENTS];
    bool nonuniform_thickness;
    vec3s side[MAX_RIBBON_SEGMENTS];
    
    vec4s color;
    u32 texture;
    float lifespan;
    u32 entA, entB;
    RibbonFlag flags;
    u32 sheets;
    float pan;
    float alpha_curve;
    float scale_curve;
    float rate;
    
    float _accum;
    int _point_count;
    float _point_elapsed[MAX_RIBBON_SEGMENTS];
    float _dist_origin;
    float _elapsed;
    float _update_timer;
} Ribbon;

extern void (*const ribbon_draw_kind[RIBBONKIND_COUNT])(World *world, double dt, Ribbon *r);

Ribbon Ribbon_Make(RibbonKind kind);

Ribbon *Sol_Ribbon_AddKind(World *world, int id, RibbonKind kind);
Ribbon *Sol_Ribbon_Next(World *world, RibbonKind kind);
int Sol_Ribbon_Find(ScRibbon *sc, RibbonKind kind, Ribbon *ribbon[], int max);
void Sol_Ribbon_Spawn(World *world, RibbonKind kind, vec3s posA, vec3s posB);
void Sol_Ribbon_SpawnE(World *world, RibbonKind kind, u32 entA, u32 entB);
bool Sol_Ribbon_Due(Ribbon *r, float dt, float interval);

int Sol_Ribbon_Addpoint(Ribbon *r, vec3s pos, vec3s side);
void Sol_Ribbon_Addpoint_Jitter(Ribbon *r, vec3s pos, vec3s side, float jitter_mag);
