/*
 * File: s_combat.c
 * Author: Josh Massarella
 * GitHub: https://github.com/Krazay17
 * Created: 2026-09-11
 *
 */
#include "world.h"
#include "sol_math.h"
#include "sol_core.h"
#include "ribbon/s_ribbon.h"
#include "ai/s_ai.h"

#define DESTROY_TIMER 3.0f

struct Chainhit
{
    u32 owner;
    u32 target;
    int remaining;
    float radius;
    float rate;
    SolHit hit;
    int _hitgen;
    float _accum;
};

void SlChainhit_Init(World *world, SlChainhit *self)
{
    solb_init(self->chainhits, 64);
}

void SlChainhit_Deinit(SlChainhit *self)
{
    solb_free(self->chainhits);
}

static vec3s RandomSpawn(World *world, int id)
{
    vec3s pos           = world->xform.home_pos[id];
    bool found          = false;
    float start_y       = 200.0f;
    const int MAX_TRIES = 20;
    for (int attempt = 0; attempt < MAX_TRIES && !found; attempt++)
    {
        pos.x = Sol_Math_RandRange2(-300.0f, 300.0f);
        pos.z = Sol_Math_RandRange2(-300.0f, 300.0f);
        pos.y = start_y;

        SolRayResult result;
        SolRay ray = {
            .start = pos, .dir = WORLD_DOWN, .dist = start_y + 100.0f, .mask = COLLAYER_WORLD, .ignoreEnt = id};

        if (Sol_Raycast1D(world, ray, &result, 0.5f))
        {
            pos = result.pos;
            pos.y += 0.5f;
            found = true;
        }
    }

    if (!found)
    {
        return world->xform.home_pos[id];
    }
    return pos;
}

void Sol_Combat_Respawn(World *world, int id, ScCombat *combat)
{
    vec3s spawn_pos = combat->random_spawn ? RandomSpawn(world, id) : world->xform.home_pos[id];
    Sol_Xform_Teleport(world, id, spawn_pos);
    combat->health = combat->healthMax;
    combat->energy = combat->energyMax;
    combat->mana   = combat->manaMax;

    if (combat->is_dead)
    {
        forc(world, id, ScBody3)
        {
            c->vel  = GLMS_VEC3_ZERO;
            c->mask = c->base_mask;
        }
        combat->is_dead = false;
    }

    Sol_Event_Push(world, EVENTKIND_RESPAWN, (SolEvent){.dealer = id});
}

static void OnDeath(World *world, int id, ScCombat *combat, u32 kind)
{
    if (!combat->is_dead)
    {
        combat->is_dead   = true;
        combat->deathTime = world->tickTime;
        Sol_Ability_SetAllIdle(world, id);
        Sol_Comp_Rem(world, id, ScBuff);
        forc(world, id, ScBody3)
        {
            c->vel       = GLMS_VEC3_ZERO;
            c->base_mask = c->mask;
            c->mask      = 0;
        }
        if (combat->respawnTime == 0.0f && world->tickTime >= (combat->deathTime + DESTROY_TIMER))
            Sol_Destroy_Ent(world, id);

        Sol_Event_Push(world, EVENTKIND_DEATH, (SolEvent){.dealer = combat->lastHitBy, .target = id});
    }
}

void Chain_Update(World *world, double dt)
{
    SlChainhit *sl = Sol_Comp_Get(world, 0, SlChainhit);
    int write      = 0;
    for (int i = 0; i < solb_count(sl->chainhits); i++)
    {
        Chainhit *s = &sl->chainhits[i];
        if (s->remaining <= 0)
            continue;
        s->_accum += dt;
        if (s->_accum >= s->rate)
        {
            s->_accum -= s->rate;
            u32 next_target = Sol_Combat_ClosestTargetLos(
                world, s->owner,
                (SolRay){.start = world->xform.pos[s->target], .radius = s->radius, .ignoreEnt = s->target},
                s->_hitgen);
            if (next_target)
            {
                Sol_Ribbon_SpawnE(world, RIBBONKIND_LIGHTNING, s->target, next_target);

                s->hit.dealer = s->owner;
                s->hit.target = next_target;
                s->hit.pos    = world->xform.pos[next_target];
                Sol_Combat_Hit(world, s->hit);
                s->target = next_target;
                s->remaining--;
            }
            else
                s->remaining = 0;
        }

        sl->chainhits[write++] = *s;
    }
    solb_set_count(sl->chainhits, write);
}

void Sol_Combat_Chain(World *world, ChainhitKind kind, SolHit hit, float radius, float rate, int chain_count)
{
    SlChainhit *sl     = Sol_Comp_Get(world, 0, SlChainhit);
    Chainhit *chainhit = solb_next(sl->chainhits);
    chainhit->_accum   = 0;
    chainhit->_hitgen  = Sol_Hitgen_Start(world);
    Sol_Hitgen_Try(world, hit.dealer, hit.target, chainhit->_hitgen);

    chainhit->hit       = hit;
    chainhit->owner     = hit.dealer;
    chainhit->target    = hit.target;
    chainhit->radius    = radius;
    chainhit->rate      = rate;
    chainhit->remaining = chain_count;
}

float Apply_Damage(ScCombat *combat, float amount)
{
    if (!combat || combat->health <= 0.0f || amount <= 0.0f)
        return 0.0f;

    float damage_done = (amount > combat->health) ? combat->health : amount;
    combat->health -= damage_done;
    combat->damageTaken += damage_done;
    return damage_done;
}

float Apply_Heal(ScCombat *combat, float amount)
{
    if (!combat || combat->health <= 0.0f || amount <= 0.0f)
        return 0.0f;

    float missing_health = combat->healthMax - combat->health;
    float healing_done   = (amount > missing_health) ? missing_health : amount;
    combat->health += healing_done;
    combat->healingTaken += healing_done;
    return healing_done;
}


void Combat_Update(World *world, double dt)
{
    Chain_Update(world, dt);

    SparseSet_ScCombat *set = Sol_Comp_Set(world, ScCombat);
    for (int i = 0; i < set->cnt; i++)
    {
        int id           = set->dense[i];
        ScCombat *combat = &set->data[i];

        if (combat->health <= 0)
        {
            OnDeath(world, id, combat, 0);
            if (combat->respawnTime)
            {
                if (world->tickTime >= (combat->deathTime + combat->respawnTime))
                    Sol_Combat_Respawn(world, id, combat);
            }
            else if (world->tickTime >= (combat->deathTime + 100.0f))
                Sol_Destroy_Ent(world, id);
        }
        vec3s pos = world->xform.pos[id];
        if (pos.y < -80.0f)
        {
            combat->health = 0;
        }

        if (combat->energyRegenDelay <= 0.0f)
            combat->energy = minf(combat->energy + (dt * (10.0f + combat->energyRegen)), combat->energyMax);
        else
            combat->energyRegenDelay -= dt;
        if (combat->healthRegen)
            Apply_Heal(combat, combat->healthRegen * dt);
    }
}

bool Sol_Combat_UseEnergy(World *world, int id, float amount)
{
    forc(world, id, ScCombat)
    {
        if (c->energy >= amount)
        {
            c->energyRegenDelay = 1.0f;
            c->energy -= amount;
            // Sol_Ai_Reward(world, id, -amount, AIREWARD_COMBATTABLE);
            return true;
        }
    }
    return false;
}

void Sol_Combat_AddEnergy(World *world, int id, float amount)
{
    forc(world, id, ScCombat) c->energy = fmin(c->energy + amount, c->energyMax);
}

bool Sol_Combat_Hostile(World *world, int idA, int idB)
{
    if (idA == idB)
        return false;
    ScCombat *combat = Sol_Comp_Get(world, idB, ScCombat);
    if (combat && combat->is_dead)
        return false;
    ScOwner *ownerA = Sol_Comp_Get(world, idA, ScOwner);
    ScOwner *ownerB = Sol_Comp_Get(world, idB, ScOwner);
    int final_A     = ownerA ? ownerA->ownerId : idA;
    int final_B     = ownerB ? ownerB->ownerId : idB;
    if (final_A == final_B)
        return false;
    ScTeam *teamA = Sol_Comp_Get(world, final_A, ScTeam);
    ScTeam *teamB = Sol_Comp_Get(world, final_B, ScTeam);
    if (teamA && teamB && teamA->team >= 0 && teamB->team >= 0 && teamA->team == teamB->team)
        return false;

    return true;
}

void Sol_Combat_Reflect(World *world, int projectile, int reflector, vec3s pos)
{
    ScOwner *owner = Sol_Comp_Get(world, projectile, ScOwner);
    ScTeam *team   = Sol_Comp_Get(world, projectile, ScTeam);
    ScBody3 *body3 = Sol_Comp_Get(world, projectile, ScBody3);

    ScTeam *reflector_team = Sol_Comp_Get(world, reflector, ScTeam);
    ScCmd *cmd             = Sol_Comp_Get(world, reflector, ScCmd);

    if (owner)
    {
        owner->ownerId = reflector;
    }
    if (team)
        team->team = reflector_team->team;

    if (body3 && cmd)
    {
        body3->vel       = Sol_RedirectVel(body3->vel, cmd->aimdir);
        body3->ignoreEnt = reflector;
    }

    Sol_Event_Push(world, EVENTKIND_FX, (SolEvent){.as.fx.kind = FXKIND_PARRY, .pos = pos});
}

float Sol_Combat_Hit(World *world, SolHit hit)
{
    int dealer                           = hit.dealer;
    int target                           = hit.target;
    int ownerId                          = dealer;
    forc(world, dealer, ScOwner) ownerId = c->ownerId;

    if (Sol_Comp_Has(world, target, ScStage))
        return 0.0f;
    if (hit.damage.effectMask & EFFECTMASK_REFLECTPROJECTILE && Sol_Comp_Has(world, target, ScProjectile))
    {
        Sol_Combat_Reflect(world, target, ownerId, hit.pos);
        return 0.0f;
    }
    ScCombat *combat = Sol_Comp_Get(world, target, ScCombat);
    if (!combat)
        return 0.0f;

    float damage_done = 0;
    float damage      = hit.damage.amount * hit.power;
    if (hit.damage.isHeal)
    {
        Sol_Combat_AddEnergy(world, dealer, damage * 0.25f);
        damage_done = Apply_Heal(combat, damage);
    }
    else if (Sol_Combat_Hostile(world, ownerId, target))
    {
        if (Sol_Ability_TryDefend(world, target, &hit) == DEFENDKIND_CONSUMED)
            return 0.0f;
        if (Sol_Buff_HasBuff(world, target, BUFFKIND_INVULN))
        {
            Sol_Event_Push(world, EVENTKIND_FX, (SolEvent){.as.fx.kind = FXKIND_INVULNHIT, .pos = hit.pos});
            return 0.0f;
        }
        Sol_Combat_AddEnergy(world, dealer, damage * 0.25f);

        if (hit.hook)
        {
            hit.hook(world, dealer, target);
        }
        if (hit.damage.buffMask > 0)
        {
            Sol_Buff_AddMask(world, target, hit.damage.buffMask, dealer, hit.power);
        }
        if (hit.damage.effectMask & EFFECTMASK_CHAINLIGHTNING)
        {
            hit.damage.effectMask &= ~EFFECTMASK_CHAINLIGHTNING;
            SolHit chain_hit = {.damage.amount   = 10.0f,
                                .damage.buffMask = hit.damage.buffMask,
                                .power           = hit.power,
                                .dealer          = dealer,
                                .target          = target,
                                .kind            = HITKIND_LIGHTNING};
            Sol_Combat_Chain(world, CHAINHITKIND_LIGHTNING, chain_hit, 5.0f, 0.1f, 50);
        }
        ScMove3 *move3 = Sol_Comp_Get(world, target, ScMove3);
        if (move3)
        {
            if (hit.damage.effectMask & EFFECTMASK_KNOCKBACK)
            {
                move3->knockVel    = vecSca(vecNorm(hit.vel), 7.0f);
                move3->knockDur    = 0.3f;
                move3->frictionMod = 0.0f;
            }
            if (hit.damage.effectMask & EFFECTMASK_KNOCKUP)
            {
                move3->knockVel    = vecSca(WORLD_UP, 7.0f);
                move3->knockDur    = 0.4f;
                move3->frictionMod = 0.0f;
            }
            if (hit.damage.effectMask & EFFECTMASK_PULL)
            {
                move3->knockVel    = vecSca(vecNorm(hit.vel), -7.0f);
                move3->knockDur    = 0.4f;
                move3->frictionMod = 0.0f;
            }
        }
        if (hit.damage.effectMask & EFFECTMASK_LIFESTEAL)
        {
            Sol_Combat_Heal(world, dealer, dealer, damage * 0.2f);
        }
        if (hit.damage.effectMask & EFFECTMASK_INTERRUPT)
        {
            Sol_Ability_SetAllIdle(world, target);
        }

        combat->lastHitBy = dealer;
        damage_done       = Apply_Damage(combat, damage);

        Sol_Event_Push(world, EVENTKIND_HIT,
                       (SolEvent){
                           .dealer        = dealer,
                           .target        = target,
                           .pos           = hit.pos,
                           .as.hit.amount = damage_done,
                           .as.hit.kind   = hit.kind,
                           .as.hit.power  = hit.power,
                       });
    }

    return damage_done;
}

float Sol_Combat_Damage(World *world, int id, int source, float amount)
{
    ScCombat *combat = Sol_Comp_Get(world, id, ScCombat);
    if (!combat || combat->health <= 0.0f || amount <= 0.0f)
        return 0.0f;

    float damage_done = (amount > combat->health) ? combat->health : amount;
    combat->health -= damage_done;
    combat->damageTaken += damage_done;
    combat->lastHitTime = world->tickTime;

    forc(world, source, ScCombat) c->damageDone += damage_done;

    return damage_done;
}

float Sol_Combat_Heal(World *world, int id, int source, float amount)
{
    ScCombat *combat = Sol_Comp_Get(world, id, ScCombat);
    if (!combat || combat->health <= 0.0f || amount <= 0.0f)
        return 0.0f;

    float missing_health = combat->healthMax - combat->health;
    float healing_done   = (amount > missing_health) ? missing_health : amount;
    combat->health += healing_done;
    combat->healingTaken += healing_done;

    forc(world, source, ScCombat) c->healingDone += healing_done;
    Sol_Event_Push(world, EVENTKIND_HEAL, (SolEvent){.dealer = source, .target = id, .as.heal.amount = healing_done});

    return healing_done;
}

void Sol_Combat_DamageSphere(World *world, int id, SolRay ray, SolHit hit, u32 hitgen)
{
    SolRayResult results[64];
    int max_hits = 64;
    vec3s pos    = ray.start;
    int hits     = Sol_SphereOverlap(world, ray, results, max_hits);

    for (int i = 0; i < hits; i++)
    {
        int hit_id = results[i].entId;
        if ((!hit.damage.isHeal && !Sol_Combat_Hostile(world, id, hit_id)) || Sol_Comp_Has(world, hit_id, ScStage))
            continue;
        if (hitgen && Sol_Hitgen_Has(world, id, hit_id, hitgen))
            continue;

        vec3s hit_pos = world->xform.pos[hit_id];
        vec3s delta   = vecSub(hit_pos, pos);
        float d2      = glms_vec3_norm2(delta);

        // Only run LoS raycast if entity isn't sitting directly on the explosion origin
        if (d2 >= 0.000001f)
        {
            float dist = sqrtf(d2);
            vec3s dir  = vecSca(delta, 1.0f / dist);

            SolRayResult los_result = {0};
            bool is_blocked =
                Sol_Raycast1(world,
                             (SolRay){.start     = pos,
                                      .dir       = dir,
                                      .dist      = dist - 0.01f, // Stop slightly short to avoid self-intersection
                                      .mask      = COLLAYER_WORLD,
                                      .ignoreEnt = id},
                             &los_result);

            if (is_blocked)
                continue;
        }
        hit.target = hit_id;
        hit.pos    = hit_pos;
        Sol_Hitgen_Try(world, id, hit_id, hitgen);
        Sol_Combat_Hit(world, hit);
    }
}

u32 Sol_Combat_ClosestTargetLos(World *world, int id, SolRay ray, int hitgen)
{
    SolRayResult results[64];
    int max_hits = 64;
    vec3s pos    = ray.start;
    int hits     = Sol_SphereOverlap(world, ray, results, max_hits);

    u32 best_id      = 0;
    float closest_d2 = FLT_MAX;

    for (int i = 0; i < hits; i++)
    {
        int hit_id = results[i].entId;
        if (!Sol_Combat_Hostile(world, id, hit_id) || Sol_Comp_Has(world, hit_id, ScStage))
            continue;
        if (hitgen && Sol_Hitgen_Has(world, id, hit_id, hitgen))
            continue;

        vec3s hit_pos = results[i].pos;
        vec3s delta   = vecSub(hit_pos, pos);
        float d2      = glms_vec3_norm2(delta);

        // Only run LoS raycast if entity isn't sitting directly on the explosion origin
        if (d2 >= 0.000001f)
        {
            float dist = sqrtf(d2);
            vec3s dir  = vecSca(delta, 1.0f / dist);

            SolRayResult los_result = {0};
            bool is_blocked =
                Sol_Raycast1(world,
                             (SolRay){.start     = pos,
                                      .dir       = dir,
                                      .dist      = dist - 0.01f, // Stop slightly short to avoid self-intersection
                                      .mask      = COLLAYER_WORLD,
                                      .ignoreEnt = id},
                             &los_result);

            if (is_blocked)
                continue;
        }
        if (d2 < closest_d2)
        {
            closest_d2 = d2;
            best_id    = hit_id;
        }
    }
    Sol_Hitgen_Try(world, id, best_id, hitgen);
    return best_id;
}

int Sol_Combat_DamageCast(World *world, int id, SolRay ray, SolHit hit, u32 hitgen)
{
    SolRayResult results[64];
    int max_hits = 64;
    int damaged  = 0;
    int hits     = solState.debug ? Sol_SpherecastD(world, ray, results, max_hits, 0.1f)
                                  : Sol_Spherecast(world, ray, results, max_hits);
    for (int i = 0; i < hits; i++)
    {
        int hit_id = results[i].entId;
        if ((!hit.damage.isHeal && !Sol_Combat_Hostile(world, id, hit_id)) || Sol_Comp_Has(world, hit_id, ScStage))
            continue;
        if (hitgen && Sol_Hitgen_Has(world, id, hit_id, hitgen))
            continue;

        vec3s hit_pos = world->xform.pos[hit_id];
        vec3s delta   = vecSub(hit_pos, ray.start);
        float d2      = glms_vec3_norm2(delta);

        if (d2 >= 0.000001f)
        {
            float dist = sqrtf(d2);
            vec3s dir  = vecSca(delta, 1.0f / dist);

            SolRayResult los_result = {0};
            bool is_blocked =
                Sol_Raycast1(world,
                             (SolRay){.start     = ray.start,
                                      .dir       = dir,
                                      .dist      = dist - 0.01f, // Stop slightly short to avoid self-intersection
                                      .mask      = COLLAYER_WORLD,
                                      .ignoreEnt = id},
                             &los_result);
            if (is_blocked)
                continue;
        }
        hit.target = hit_id;
        hit.pos    = hit_pos;
        Sol_Hitgen_Try(world, id, hit_id, hitgen);
        Sol_Combat_Hit(world, hit);
        damaged++;
    }
    return damaged;
}

SolShoot Sol_Combat_GetShoot(World *world, int id, float fwd_offset)
{
    SolShoot shoot = {0};
    ScBody3 *body3 = Sol_Comp_Get(world, id, ScBody3);
    Xform xform    = Xform_Get(world, id);
    shoot.dir      = Sol_DirFromQuat(xform.rot, WORLD_UP);
    ScCmd *cmd     = Sol_Comp_Get(world, id, ScCmd);
    if (cmd)
        shoot.dir = vecNorm(cmd->aimdir);
    shoot.pos = xform.pos;
    if (body3)
        shoot.pos.y += body3->dims.y * 0.75f;
    shoot.pos = vecAdd(shoot.pos, vecSca(shoot.dir, fwd_offset));

    return shoot;
}
