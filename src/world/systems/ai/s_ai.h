#include "sol/types.h"
#include "estate.h"

#define AI_ALPHA 0.166f   // 0.166f
#define AI_GAMMA 0.966f    // 0.966f
#define AI_EXPLORE 0.166f // 0.166f

typedef enum
{
    AIREWARD_MOVETABLE   = (1u << 0),
    AIREWARD_COMBATTABLE = (1u << 1),
} AiRewardTableMask;

// extern const AiStateFuncs search_state;
// extern const AiStateFuncs retreat_state;
extern const AiStateFuncs ai_idle_state;
extern const AiStateFuncs ai_patrol_state;
extern const AiStateFuncs ai_aggro_state;
extern const AiStateFuncs ai_dead;
extern const AiStateFuncs ai_crystal_push;

int Find_Target(World *world, int id, ScAi *ai, ScCmd *cmd, int team);
void Fill_Brain(World *world, int id, ScAi *ai, ScCmd *cmd, float fdt);
void Fill_Reward(World *world, int id, ScAi *ai, int target, float fdt);
void Submit_Learn(World *world, int id, ScAi *ai, ScCmd *cmd, int target, float *move_table, float *combat_table);
void Convert_AiActionsM(ScAi *ai, ScCmd *cmd, AiKnowStateM next_knows_move);
void Convert_AiActionsC(ScAi *ai, ScCmd *cmd, AiKnowStateC next_knows_combat);
void Learn_Table(float *table, u32 num_actions, u32 next_knows, u32 action, u32 knows, float reward, float alpha,
                 float gamma);
void Sol_Ai_Reward(World *world, int id, float value, AiRewardTableMask table_mask);
