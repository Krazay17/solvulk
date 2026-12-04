#include "sol/types.h"

typedef struct SlRules SlRules;

typedef void (*RulesStart)(World *world);
typedef void (*RulesEnd)(World *world, bool force);
typedef void (*RulesUpdate)(World *world, double dt, SlRules *rules);

typedef struct
{
    RulesStart start;
    RulesUpdate update;
    RulesEnd end;
} RulesFuncs;

extern const RulesFuncs FFA_Funcs;
extern const RulesFuncs Crystal_Funcs;