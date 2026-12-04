#include "s_rules.h"
#include "world.h"
#include "sol_math.h"
#include "prefabs.h"

void TDM_Start(World *world)
{
    forc(world, 0, SlRules)
    {
        c->kind  = RULESKIND_TDM;
        c->phase = RULESPHASE_ACTIVE;
    }
}

void TDM_Update(World *world, double dt, SlRules *rules)
{
    int team_kills[2]            = {0};
    SparseSet_ScScore *score_set = Sol_Comp_Set(world, ScScore);
    for (int i = 0; i < score_set->cnt; i++)
    {
        int id         = score_set->dense[i];
        ScScore *score = &score_set->data[i];
        ScTeam *team   = Sol_Comp_Get(world, id, ScTeam);
        for (int j = 0; j < 2; j++)
        {
            if (team->team == j)
                team_kills[j] += score->kills;
        }
    }
    for (int j = 0; j < 2; j++)
        if (team_kills[j] >= rules->as.tdm.winning_kills)
        {
            rules->winner = j;
            rules->phase  = RULESPHASE_END;
            break;
        }
}
