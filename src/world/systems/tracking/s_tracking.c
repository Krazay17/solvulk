#include "s_tracking.h"
#include "world.h"
#include "sol_math.h"

void Tracking_Update(World *world, double dt)
{
    for_set(world, ScTracking)
    {
        int id = set->dense[i];

        u32 target       = c->target;
        float range      = c->range;
        float range2     = range * range;
        float orbit_stop = c->orbit_stop;
        // float orbit_stop2 = orbit_stop * orbit_stop;
        float accel     = c->accel;
        float max_speed = c->max_speed;
        Xform xform     = Xform_Get(world, id);
        Xform xformB    = Xform_Get(world, target);

        vec3s delta = vecSub(xformB.pos, xform.pos);
        float d2    = vecDot(delta, delta);
        if (d2 > range2 || d2 <= 1e-12f)
            continue;

        forc(world, id, ScBody3)
        {
            float dist       = sqrtf(d2);
            float inv_dist   = 1.0f / dist;
            vec3s dir        = vecSca(delta, inv_dist);
            float pull_speed = vecDot(c->vel, dir);

            if (pull_speed < max_speed)
            {
                float accel_step   = (float)(accel * dt);
                float allowed_gain = max_speed - pull_speed;
                float applied_gain = (accel_step < allowed_gain) ? accel_step : allowed_gain;
                c->vel             = vecAdd(c->vel, vecSca(dir, applied_gain));
            }
            float speed = sqrtf(vecDot(c->vel, c->vel));
            if (dist < orbit_stop)
            {
                float closeness   = 1.0f - (dist / orbit_stop);
                float blend       = fmaxf(1.0f, (float)(closeness * dt));
                vec3s current_dir = vecSca(c->vel, 1.0f / speed);
                vec3s blended_dir = vecNorm(vecAdd(current_dir, vecSca(vecSub(dir, current_dir), blend)));
                c->vel = vecSca(blended_dir, speed);
            }
        }
    }
}