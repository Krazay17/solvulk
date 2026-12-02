/*
 * File: types.h
 * Author: Josh Massarella
 * GitHub: https://github.com/Krazay17
 * Created: 2026-09-16
 *
 */
#pragma once

#include "sol/base.h"

#ifdef SOL_VULK_SHARED
#ifdef SOL_BUILD_DLL
#define SOLAPI __declspec(dllexport)
#else
#define SOLAPI __declspec(dllimport)
#endif
#else
#define SOLAPI
#endif

#define WORLD_FWD (vec3s){0.0f, 0.0f, 1.0f}
#define WORLD_BWD (vec3s){0.0f, 0.0f, -1.0f}
#define WORLD_UP (vec3s){0.0f, 1.0f, 0.0f}
#define WORLD_DOWN (vec3s){0.0f, -1.0f, 0.0f}
#define WORLD_LEFT (vec3s){1.0f, 0.0f, 0.0f}
#define WORLD_RIGHT (vec3s){-1.0f, 0.0f, 0.0f}

#define WINDOW_WIDTH 1280
#define WINDOW_HEIGHT 720
#define TARGET_ASPECT 16.0f / 9.0f

#define SOL_TIMESTEP (1.0 / 60.0)
#define MAX_PLAYERS 32
#define MAX_ENTS 0x4fff
#define MAX_BONES 128
#define PHYSXMASK(g, m) ((g << 16) | m)
#define PHYSX_GET_LAYER(packed) (((u32)(packed) >> 16) & 0xFFFF)
#define PHYSX_GET_FILTER(packed) ((u32)(packed) & 0xFFFF)
#define ABILITY_SLOTS 8
#define MAX_TOOLTIP_ALPHA 0.9f
#define MAX_TOOLTIP_LINES 10

#define SOL_GRAVITY {0.0f, -9.81f, 0.0f}

typedef struct World World;

typedef void (*UpdateFn)(World *, double);
typedef void (*EntUpdate)(World *, int);
typedef void (*Hook)(World *, int id, int target);

typedef enum
{
    HITKIND_NORMAL,
    HITKIND_LIGHTNING,
    HITKIND_MELEE_HIT,
    HITKIND_BULLET,
    HITKIND_FIRE,
    HITKIND_FIREBALL,
    HITKIND_FIREBALL_EXPLODE,
    HITKIND_ICE,
    HITKIND_SHIELD_PULSE,
    HITKIND_COUNT,
} HitKind;

typedef struct SolDamage
{
    float amount;
    u32 buffMask;
    u32 effectMask;
    bool isHeal;
} SolDamage;
typedef struct SolHit
{
    HitKind kind;
    SolDamage damage;
    float power;

    int dealer;
    int target;

    vec3s pos;
    vec3s normal;
    vec3s vel;
    Hook hook;
} SolHit;

typedef enum
{
    ABILITY_STATE_IDLE,
    ABILITY_STATE_HEAL,

    ABILITY_STATE_CLAW,
    ABILITY_STATE_CLAW_CHARGE,
    ABILITY_STATE_CLAW_DASH,

    ABILITY_STATE_FIREBALL,
    ABILITY_STATE_FIREBALL_CHARGE,
    ABILITY_STATE_FIREBALL_DASH,

    ABILITY_STATE_SHIELD,
    ABILITY_STATE_SHIELD_CHARGE,
    ABILITY_STATE_SHIELD_DASH,

    ABILITY_STATE_BOLT_CHARGE,

    ABILITY_STATE_SCYTHE,
    ABILITY_STATE_SCYTHE_CHARGE,
    ABILITY_STATE_SCYTHE_DASH,

    ABILITY_STATE_COUNT,
} AbilityState;

typedef enum
{
    WEAPONKIND_CLAW = 1,
    WEAPONKIND_SCYTHE,
    WEAPONKIND_STAFF,
    WEAPONKIND_COUNT,
} WeaponKind;
typedef struct
{
    SolDamage damage;
    float cooldown;
    float maxpower;
    float speed;
    float duration;
} AbilityConfig;

typedef enum
{
    USERACTION_MOUSEINTERACT = 1,
    USERACTION_MOUSEGRAB,
    USERACTION_MOUSEMENU,
    USERACTION_ESCAPE,
    USERACTION_INVENTORY,
    USERACTION_COUNT,
} UserActions;
typedef struct UserInput
{
    vec2s mouse;
    bool mouse_locked;
    bool was_locked;
    u64 user_actions;
    u64 just_actions;
    u64 prev_actions;
} UserInput;

typedef struct
{
    mat4 bones[MAX_BONES];
} SolPose;

typedef struct
{
    vec3s poseT[MAX_BONES];
    vec3s poseS[MAX_BONES];
    versors poseR[MAX_BONES];
} SolPoseE;

typedef enum
{
    EKIND_DUDE = 1,
    EKIND_WIZARD,
    EKIND_ZORGON,
    EKIND_FIREBALL,
    EKIND_BULLET,
    EKIND_FLOOR,
    EKIND_BOX,
    EKIND_BUTTON,
    EKIND_COUNT,
} EKind;

// Enums

typedef enum
{
    COLLAYER_NONE,
    COLLAYER_WORLD      = (1 << 0),
    COLLAYER_PAWN       = (1 << 1),
    COLLAYER_PROJECTILE = (1 << 2),
    COLLAYER_ALL        = 0xffff,
} ColLayer;

typedef enum
{
    ANIM_LAYER_BASE,  // full body, always active
    ANIM_LAYER_LOWER, // overrides legs
    ANIM_LAYER_UPPER, // overrides torso/arms
    ANIM_LAYER_OVERRIDE,
    ANIM_LAYER_COUNT
} AnimLayerId;

typedef enum
{
    MOVEMENTKIND_DUDE,
    MOVEMENTKIND_SPECTATE,
    MOVEMENTKIND_WIZARD,
    MOVEMENTKIND_COUNT,
} MovementKind;

typedef enum
{
    PARTICLE_SPHERE,
    PARTICLE_SPARK,
    PARTICLE_FIRE,
    PARTICLE_BLOOD,
    PARTICLE_SPHERE_INOUT,
    PARTICLE_SMOKE,
    PARTICLE_COUNT,
} ParticleKind;
typedef struct
{
    ParticleKind kind; // 4
    vec3s pos;         // 16
    vec3s vel;         // 28
    vec4s color;       // 44
    float elapsed;     // 48
    float lifespan;    // 52
    float scale;       // 56
    u32 alpha_curve;   // 60
    u32 scale_curve;   // 64
} Particle;

typedef enum
{
    EMITTERKIND_BURST,
    EMITTERKIND_SPHERE,
    EMITTERKIND_BURST_FIRE,
    EMITTERKIND_SHOCK_PULSE,
    EMITTERKIND_SMOKE_BURST,
    EMITTERKIND_COUNT,
} EmitterKind;

typedef enum
{
    EMITKIND_STILL = 0,
    EMITKIND_SPHERE,
    EMITKIND_CONE,
    EMITKIND_COUNT,
} EmitKind;

typedef struct
{
    EmitKind kind;
    vec3s pos, vel, dir;
    u32 burst, inf;
    float ttl;
    float rate;
    float accum;
    float cone;
    float speed;

    ParticleKind p_kind;
    float p_lifespan;
    float p_scale;
    vec4s p_color;
    u32 alpha_curve;
    u32 scale_curve;
} Emitter;

typedef enum
{
    VIEW2KIND_RECT,
    VIEW2KIND_TEXT,
    VIEW2KIND_CIRCLE,
    VIEW2KIND_SLIDER,
    VIEW2KIND_SLIDER_FILL,
    VIEW2KIND_POWERBAR,
    VIEW2KIND_INVENTORY,
    VIEW2KIND_RULESWINDOW,
    VIEW2KIND_RULES_TEXT,
    VIEW2KIND_ABILITYBAR,
    VIEW2KIND_COUNT,
} View2Kind;

typedef enum
{
    VIEW3KIND_SPHERE,
    VIEW3KIND_FIREBALL,
    VIEW3KIND_POWERBAR,
    VIEW3KIND_BOLT,
    VIEW3KIND_COUNT,
} View3Kind;

typedef enum Shape3
{
    SHAPE3_SPH,
    SHAPE3_CAP,
    SHAPE3_BOX,
    SHAPE3_CYL,
    SHAPE3_CNT,
} Shape3;

typedef enum Shape2
{
    SHAPE2_CIR,
    SHAPE2_REC,
    SHAPE2_TRI,
    SHAPE2_CNT,
} Shape2;

typedef enum
{
    WALLTOUCH_FRONT,
    WALLTOUCH_LEFT,
    WALLTOUCH_BACK,
    WALLTOUCH_RIGHT,
    WALLTOUCH_COUNT,
} WallTouch;

typedef enum
{
    AISTATE_IDLE,
    AISTATE_PATROL,
    AISTATE_GOHOME,
    AISTATE_SEARCH,
    AISTATE_AGGRO,
    AISTATE_CRYSTAL_PUSH,
    AISTATE_RETREAT,
    AISTATE_DEAD,
    AISTATE_COUNT,
} AiState;
typedef enum
{
    AIKIND_WIZARD,
    AIKIND_BOZZER,
    AIKIND_COUNT,
} AiKind;

typedef enum
{
    MOVE_IDLE,
    MOVE_WALK,
    MOVE_RUN,
    MOVE_STUN,
    MOVE_CROUCH,
    MOVE_SLIDE,
    MOVE_FALL,
    MOVE_JUMP,
    MOVE_WALLRUN,
    MOVE_WALLJUMP,
    MOVE_MANTLE,
    MOVE_LANDING,
    MOVE_FLY,
    MOVE_DASH,
    MOVE_DEAD,
    MOVE_STATE_COUNT
} MoveState;

typedef enum
{
    REFKIND_ITEM,
    REFKIND_INVENTORY,
    REFKIND_HEALTHBAR,
    REFKIND_MONEYBAR,
    REFKIND_RULESWINDOW,
    REFKIND_ENERGYBAR,
    REFKIND_ABILITYBAR,
    REFKIND_ABILITY,
} RefKind;

typedef enum
{
    FRAMEBUFFER_VERT,
    FRAMEBUFFER_COUNT,
} FrameBufferId;

typedef enum
{
    SOL_AUDIO_BEEP1,
    SOL_AUDIO_BEEP2,
    SOL_AUDIO_DIGILOAD,
    SOL_AUDIO_HIT,
    SOL_AUDIO_GOTHIT,
    SOL_AUDIO_SWORDSWING,
    SOL_AUDIO_PARRY,
    SOL_AUDIO_WOODCOCK,
    SOL_AUDIO_LIGHTNINGHIT,
    SOL_AUDIO_LASER,
    SOL_AUDIO_FUZZHIT,
    SOL_AUDIO_PHASENOISE,
    SOL_AUDIO_HEAVYSWORD,
    SOL_AUDIO_SCYTHEATTACK,
    SOL_AUDIO_SWORDHIT,
    SOL_AUDIO_MENUMUSIC,
    SOL_AUDIO_SPACEGUN,
    SOL_AUDIO_WOONG,
    SOL_AUDIO_FIREBALL,
    SOL_AUDIO_DASH,
    SOL_AUDIO_FIREBALLIMPACT,
    SOL_AUDIO_COUNT,
} SoundKind;

typedef enum
{
    TOOLTIPKIND_CARD,
    TOOLTIPKIND_PLAYER_INTERACT,
    TOOLTIPKIND_COUNT,
} TooltipKind;

typedef enum
{
    PROJECTILEKIND_BULLET,
    PROJECTILEKIND_FIREBALL,
    PROJECTILEKIND_PLASMAORB,
    PROJECTILEKIND_LIGHTNINGBOLT,
    PROJECTILEKIND_COUNT,
} ProjectileKind;

typedef enum
{
    STRAFE_FWD,
    STRAFE_FWD_LEFT,
    STRAFE_LEFT,
    STRAFE_BWD_LEFT,
    STRAFE_BWD,
    STRAFE_BWD_RIGHT,
    STRAFE_RIGHT,
    STRAFE_FWD_RIGHT,
    STRAFE_COUNT,
} StrafeDir;

typedef enum
{
    SECTOR_FWD,
    SECTOR_FWD_LEFT,
    SECTOR_LEFT,
    SECTOR_BWD_LEFT,
    SECTOR_BWD,
    SECTOR_BWD_RIGHT,
    SECTOR_RIGHT,
    SECTOR_FWD_RIGHT,
    SECTOR_COUNT,
} AngleSector;

typedef enum
{
    SOL_QUAD_GFLAME,
    SOL_QUAD_COUNT,
} SolQuadId;

typedef enum
{
    EFLAG_PICKUPABLE = (1 << 0),
    EFLAG_PICKEDUP   = (1 << 1),
    EFLAG_PROJECTILE = (1 << 2),
    EFLAG_HEALTHBAR  = (1 << 3),
} EFlag;

typedef void (*CallbackFunc)(int, void *);
typedef struct
{
    CallbackFunc callbackFunc;
    void *callbackData;
    int flag;
} SolCallback;

typedef struct
{
    versors rot;
    vec3s pos;
    vec3s sca;
} Xform;

typedef struct
{
    vec3s *pos;
    versors *rot;
    vec3s *sca;
} XformP;

typedef struct SolLine
{
    vec3s a, b;
    vec4s aColor, bColor;
} SolLine;

typedef struct SolSphere
{
    vec3s pos;
    vec4s color;
    float radius;
} SolSphere;

// TEXTURE---------------

typedef enum
{
    ANIM_NONE,
    ANIM_IDLE,
    ANIM_WALK_FWD,
    ANIM_WALK_BWD,
    ANIM_WALK_LEFT,
    ANIM_WALK_RIGHT,
    ANIM_CROUCHWALK_FWD,
    ANIM_CROUCHWALK_BWD,
    ANIM_CROUCHWALK_LEFT,
    ANIM_CROUCHWALK_RIGHT,
    ANIM_SLIDE_FWD,
    ANIM_SLIDE_BWD,
    ANIM_SLIDE_LEFT,
    ANIM_SLIDE_RIGHT,
    ANIM_JUMP,
    ANIM_FLIPJUMP,
    ANIM_FALL,
    ANIM_DASH_FWD,
    ANIM_DASH_BWD,
    ANIM_DASH_LEFT,
    ANIM_DASH_RIGHT,
    ANIM_CHARGE_LEFT,
    ANIM_CHARGE_RIGHT,
    ANIM_CHANNEL_LEFT,
    ANIM_CHANNEL_RIGHT,
    ANIM_WALLJUMP_LEFT,
    ANIM_WALLJUMP_RIGHT,
    ANIM_WALLRUN_FWD,
    ANIM_WALLRUN_LEFT,
    ANIM_WALLRUN_RIGHT,
    ANIM_BACKFLIP,
    ANIM_HARDLAND,
    ANIM_2HANDCASTUP,
    ANIM_2HANDCASTFWD,
    ANIM_LEFTUPPERCUT,
    ANIM_RIGHTUPPERCUT,
    ANIM_MANTLE,
    ANIM_MANTLE_ROLL,
    ANIM_ATTACK_LEFT,
    ANIM_ATTACK_RIGHT,
    ANIM_ATTACK_RIGHT_SCYTHE,
    ANIM_ATTACK_LEFT_SCYTHE,
    ANIM_ATTACK_2HSCYTHE,
    ANIM_ATTACK_2HSTAFF,
    ANIM_ATTACK_2HSCYTHE_JUMP,
    ANIM_ATTACK_2HSCYTHE_SLAM,
    ANIM_2HHEAL,
    ANIM_DEATH,
    ANIM_STUN,
    ANIM_ABILITY0,
    ANIM_ABILITY1,
    ANIM_ABILITY2,
    ANIM_ABILITY3,
    ANIM_ABILITY4,
    ANIM_ABILITY5,
    ANIM_ABILITY6,
    ANIM_ABILITY7,
    ANIM_ABILITY8,
    ANIM_ABILITY9,
    ANIM_SPINSLASH,
    ANIM_COUNT,
} AnimId;

typedef enum
{
    MODELKIND_WIZARD,
    MODELKIND_DUDE,
    MODELKIND_ZORGON,
    MODELKIND_WEAPONBLADE,
    MODELKIND_CYLINDER,
    MODELKIND_GATE,
    MODELKIND_BOZZER,
    MODELKIND_STAFF,
    MODELKIND_CRYSTAL,
    MODELKIND_BOLT,
    MODELKIND_SCYTHE,
    MODELKIND_WALL,
    MODELKIND_FLOOR,
    MODELKIND_SHIELD,
    MODELKIND_FROSTSWORD,
    MODELKIND_EVAN,
    MODELKIND_EVANRIGGED,
    MODELKIND_JUMPPAD,
    MODELKIND_WORLD4,
    MODELKIND_BOX,
    MODELKIND_CONE,
    MODELKIND_WORLD0,
    MODELKIND_WORLD1,
    MODELKIND_WORLD2,
    MODELKIND_WORLD6,
    MODELKIND_WORLD7,
    MODELKIND_WORLD8,
    MODELKIND_WORLD9,
    MODELKIND_WORLD10,
    MODELKIND_WORLD11,
    MODELKIND_COUNT,
} ModelKind;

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
#define MAX_RIBBON_SEGMENTS 64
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

typedef struct
{
    u32 kind;
    float last_hit_time;
} SolModel;

typedef struct ModelPrefab
{
    char  name[32];
    vec3s pos;
} ModelPrefab;

typedef struct SolVertex
{
    vec3 position;
    vec3 normal;
    vec2 uv;

    ivec4 boneIndices; // up to 4 bones per vertex (glTF default)
    vec4 boneWeights;  // weights, sum = 1.0
} SolVertex;

typedef struct SolTri
{
    union {
        struct
        {
            vec3s a, b, c;
        };
        struct
        {
            vec3s v0, v1, v2;
        };
        vec3s v[3];
    };
    int entId;
    vec3s normal, center;
    float bounds;
} SolTri;

typedef enum
{
    INTERACT_HOVERED = 1,
    INTERACT_FOCUSED,
    INTERACT_DOWN,
    INTERACT_DRAGGING,
    INTERACT_ACTIVE,
    INTERACT_COUNT,
} InteractState;

typedef enum
{
    INTERACTFLAG_DRAGGABLE     = (1 << 0),
    INTERACTFLAG_ONLYDRAGGABLE = (1 << 1),
    INTERACTFLAG_TOGGLEABLE    = (1 << 2),
} InteractFlags;

typedef enum
{
    SOL_TEXTURE_ICEFONT,
    SOL_TEXTURE_REDSKY,
    SOL_TEXTURE_BORDER,
    SOL_TEXTURE_SWIRLFRAME,
    SOL_TEXTURE_CROSSHAIR,
    SOL_TEXTURE_BLADE_CARD,
    SOL_TEXTURE_FIREPARTICLE,
    SOL_TEXTURE_SHOCKPARTICLE,
    SOL_TEXTURE_SHOCKSPRITE4,
    SOL_TEXTURE_GREENFRAME,
    SOL_TEXTURE_WEAPONTRAIL,
    SOL_TEXTURE_SQUARERING,
    SOL_TEXTURE_CLOUDPARTICLE,
    SOL_TEXTURE_BLOODPARTICLE,
    SOL_TEXTURE_MONEYBAR,
    SOL_TEXTURE_FIREBALL_CARD,
    SOL_TEXTURE_PISTOL_CARD,
    SOL_TEXTURE_SCYTHE_CARD,
    SOL_TEXTURE_SPIN_CARD,
    SOL_TEXTURE_LIGHTNING,
    SOL_TEXTURE_CRYSTAL_CARD,
    SOL_TEXTURE_DASH_CARD,
    SOL_TEXTURE_CLOUD1,
    SOL_TEXTURE_HEALTH,
    SOL_TEXTURE_SPIKEFRAMEFILLED,
    SOL_TEXTURE_STAFFICON,
    SOL_TEXTURE_CLOUD2,
    SOL_TEXTURE_BEAM,
    SOL_TEXTURE_IMPACT,
    SOL_TEXTURE_LASER_CARD,
    SOL_TEXTURE_FOGSTRIP,
    SOL_TEXTURE_SHIELD,
    SOL_TEXTURE_TRIBOOKEND,
    Sol_TEXTURE_HEALTHVIAL,
    Sol_TEXTURE_HEALTHVIALFILL,
    SOL_TEXTURE_COUNT,
} SolTextureId;

typedef enum
{
    UILAYER_0,
    UILAYER_1,
    UILAYER_2,
    UILAYER_3,
    UILAYER_4,
    UILAYER_5,
    UILAYER_COUNT,
} UiLayer;

typedef struct AnimDesc
{
    u8 playKind, force;
    float blendIn, blendOut, seek, speed;
    AnimLayerId layerId;
    int anim;
} AnimDesc;

typedef struct SolContact
{
    u32 idA, idB;
    vec3s pos, normal;
    float penetration;
} SolContact;

typedef struct
{
    bool hit;
    float penetration;
    vec3s normal;
    vec3s contactA;
    vec3s contactB;
    float tA;
    float tB;
} CapHit;

typedef struct
{
    SolContact *contacts;
} ThreadContactBuffer;

typedef struct
{
    u32 *ids;
} IdBuffer;

typedef struct SolInteractor
{
    int id;
    bool pressing, hovering;
    bool just_pressed, just_released;
} SolInteractor;

typedef struct SolRay
{
    vec3s start, dir;
    float dist, radius;
    u16 mask;
    int ignoreEnt;
    bool debug;
} SolRay;

typedef struct SolRayResult
{
    bool hit;
    vec3s norm;
    vec3s pos;
    float t;
    int entId;
} SolRayResult;

typedef struct AnimLayer
{
    u8 playKind;
    int currentAnim, lastAnim, animId, last_frame_played;
    vec3s cachedT[MAX_BONES];
    vec3s cachedS[MAX_BONES];
    versors cachedR[MAX_BONES];
    float currentSeek, lastSeek;
    float blendFactor, blendInSpeed; // Internal crossfade between lastAnim -> currentAnim
    float playRate;
    float weight;        // Active layer weight [0.0f - 1.0f]
    float blendOutSpeed; // Rate at which weight decays during fade-out
    bool isBlendingOut;  // Flag indicating layer weight is decaying
    bool force, hasSnapshot;
} AnimLayer;

typedef struct UserHit
{
    int target;
    int focus;
    int grab;
    World *target_world;
    World *focus_world;
    World *grab_world;
    vec2s down_pos;
} UserHit;

typedef enum
{
    EFFECTMASK_KNOCKBACK         = (1 << 0),
    EFFECTMASK_KNOCKUP           = (1 << 2),
    EFFECTMASK_REFLECTPROJECTILE = (1 << 3),
    EFFECTMASK_CHAINLIGHTNING    = (1 << 4),
    EFFECTMASK_LIFESTEAL         = (1 << 5),
    EFFECTMASK_INTERRUPT         = (1 << 6),
    EFFECTMASK_SHORTSTUN         = (1 << 7),
    EFFECTMASK_LONGSTUN          = (1 << 8),
    EFFECTMASK_PULL              = (1 << 9),
} EffectMask;

typedef struct
{
    u32 ability, rarity, newAbility, newRarity;
} AbilityBind;

typedef enum
{
    ACTION_ABILITY1 = 1,
    ACTION_ABILITY2,
    ACTION_ABILITY3,
    ACTION_ABILITY4,
    ACTION_ABILITY5,
    ACTION_ABILITY6,
    ACTION_ABILITY7,
    ACTION_ABILITY8,
    ACTION_FWD,
    ACTION_BWD,
    ACTION_LEFT,
    ACTION_RIGHT,
    ACTION_JUMP,
    ACTION_CROUCH,

    ACTION_INTERACT,
    ACTION_ZOOMIN,
    ACTION_ZOOMOUT,
    ACTION_BUILD,
    ACTION_SCORE,
    ACTION_DEBUGTELE,
    ACTION_COUNT,
} SolActions;

typedef enum
{
    SOL_KEY_0,
    SOL_KEY_1,
    SOL_KEY_2,
    SOL_KEY_3,
    SOL_KEY_4,
    SOL_KEY_5,
    SOL_KEY_6,
    SOL_KEY_7,
    SOL_KEY_8,
    SOL_KEY_9,

    SOL_KEY_W,
    SOL_KEY_A,
    SOL_KEY_S,
    SOL_KEY_D,
    SOL_KEY_F,
    SOL_KEY_C,
    SOL_KEY_G,
    SOL_KEY_Q,
    SOL_KEY_E,
    SOL_KEY_R,
    SOL_KEY_TAB,
    SOL_KEY_SPACE,
    SOL_KEY_ESCAPE,
    SOL_KEY_SHIFT,
    SOL_KEY_ALT,
    SOL_KEY_CTRL,
    SOL_KEY_COUNT
} SolKey;

typedef enum
{
    SOL_MOUSE_LEFT,
    SOL_MOUSE_RIGHT,
    SOL_MOUSE_MIDDLE,
    SOL_MOUSE_COUNT
} SolMouseButton;

typedef struct
{
    vec3s pos;
    vec3s dir;
} SolShoot;

typedef enum
{
    BUFFKIND_FIRE,
    BUFFKIND_STUN,
    BUFFKIND_SPEED,
    BUFFKIND_HEAL,
    BUFFKIND_INVULN,
    BUFFKIND_COUNT,
} BuffKind;

typedef enum ItemRarity
{
    ITEMRARITY_NORMAL,
    ITEMRARITY_DECENT,
    ITEMRARITY_GOOD,
    ITEMRARITY_EPIC,
    ITEMRARITY_LEGENDARY,
    ITEMRARITY_COUNT,
} ItemRarity;
typedef enum
{
    ABILITYSLOT_CHARGE,
    ABILITYSLOT_SPELL,
    ABILITYSLOT_DASH,
} AbilitySlotKind;
typedef enum ItemKind
{
    ITEMKIND_NONE,
    ITEMKIND_CLAW,
    ITEMKIND_SCYTHE,
    ITEMKIND_FIREBALL,
    ITEMKIND_BOLT,
    ITEMKIND_STAFF,
    ITEMKIND_CRYSTAL,
    ITEMKIND_COUNT,
} ItemKind;
typedef struct SolItem
{
    ItemKind item_kind;
    ItemRarity rarity;
    u32 buffMask;
    u32 effectMask;
    u32 uid;
} SolItem;

typedef enum
{
    DEFENDKIND_NONE,
    DEFENDKIND_CONSUMED,
} DefendResult;

typedef enum
{
    EVENTKIND_HIT,
    EVENTKIND_HEAL,
    EVENTKIND_RULES_WIN,
    EVENTKIND_DEATH,
    EVENTKIND_FX,
    EVENTKIND_RESPAWN,
    EVENTKIND_SOUND,
    EVENTKIND_SCORE,
    EVENTKIND_DESTROY,
    EVENTKIND_COUNT,
} EventKind;

typedef enum
{
    FXKIND_INVULNHIT,
    FXKIND_PARRY,
    FXKIND_SHOOT,
    FXKIND_SWORDSWING,
    FXKIND_SCYTHEATTACK,
    FXKIND_TEST,
} FxKind;

typedef enum
{
    DEATHKIND_FALL,
    DEATHKIND_PLAYERKILL,
    DEATHKIND_SELFKILL,
} DeathKind;

typedef struct SolEvent
{
    EventKind kind;
    u32 dealer;
    u32 target;
    vec3s pos;
    union {
        struct
        {
            HitKind kind;
            float amount;
            float power;
        } hit;
        struct
        {
            float amount;
        } heal;
        struct
        {
            DeathKind kind;
            float damage;
        } death;
        struct
        {
            FxKind kind;
            vec4s color;
            float scale, duration;
        } fx;
        struct
        {
            SoundKind kind;
            float volume;
        } sound;
        struct
        {
            float damageDealt;
        } score;
    } as;
} SolEvent;

typedef enum
{
    ZONEKIND_FIREBALL,
} ZoneKind;

typedef enum AiActions
{
    AIACTION_NONE,
    AIACTION_FWD,
    AIACTION_BWD,
    AIACTION_LEFT,
    AIACTION_RIGHT,
    AIACTION_JUMPFWD,
    AIACTION_JUMPBWD,
    AIACTION_JUMPLEFT,
    AIACTION_JUMPRIGHT,
    AIACTION_CROUCHFWD,
    AIACTION_CROUCHBWD,
    AIACTION_CROUCHLEFT,
    AIACTION_CROUCHRIGHT,
    // AIACTION_DODGEFWD,
    // AIACTION_DODGEBWD,
    // AIACTION_DODGELEFT,
    // AIACTION_DODGERIGHT,

    AIACTION_COUNT,
} AiActions;
#define AIKNOW_MOVEMENTSTATE_COUNT (1 << (6 + 6 + 4 + 1))
typedef union {
    struct
    {
        u32 attack : 2;      // READY, CANDODGE, CHARGING CHARGINGLONG
        u32 surrounding : 2; // FREE, LEDGEFRONT, LEDGEBACK, STUCK
        u32 moveState : 2;   // GROUNDED, FALL, WALLRUN, SLIDING

        u32 targetDist : 2;  // 4 Distances
        u32 targetState : 4; // AWAY, TOWARDS, LEFT, RIGHT, ABOVE, FIRING, CHARGING, DODGING

        u32 wallFront : 1;
        u32 wallLeft : 1;
        u32 wallBack : 1;
        u32 wallRight : 1;

        u32 danger : 1;
    };
    u32 raw;
} AiKnowStateM;
typedef enum
{
    AIACTIONC_NONE,
    AIACTIONC_CHARGE,
    AIACTIONC_RELEASE,
    AIACTIONC_ABILITY_MELEE,
    AIACTIONC_ABILITY_SHIFT,
    AIACTIONC_ABILITY_RANGED,
    AIACTIONC_ABILITY_HEAL,
    AIACTIONC_COUNT,
} AiActionsC;
#define AIKNOW_COMBATSTATE_COUNT (1 << (3 + 6 + 4))
typedef union {
    struct
    {
        u32 danger : 1;
        u32 attack : 2; // READY, ATTACKING, CHARGING, CHARGINGLONG

        u32 targetDist : 2; // 4 Distances
        u32 targetState : 4; // AWAY, TOWARDS, LEFT, RIGHT, ABOVE, FIRING, CHARGING, DODGING

        u32 winning : 1;
        u32 energy : 1; // High, Low
        u32 health : 2; // High, Low
    };
    u32 raw;
} AiKnowStateC;

typedef struct
{
    u32 attack;      // READY, ATTACKING, CHARGING, CHARGINGLONG
    u32 surrounding; // FREE, LEDGEFRONT, LEDGEBACK, STUCK
    u32 moveState;   // GROUNDED, FALL, WALLRUN, SLIDING
    u32 energy;      // High, Low
    u32 health;      // Full, 0.66, 0.33, 0.0

    u32 targetDist;  // 4 Distances
    u32 targetState; // AWAY, TOWARDS, LEFT, RIGHT, ABOVE, CHARGING, FIRING, DODGING, 16 = NOLOS
    bool winning;    // Combat health lead

    u32 wallMask; // Bitmask for walls: Front(1), Back(2), Right(4), Left(8)
    u32 danger;  // Nearby projectile threat
} AiKnows;

typedef struct QTable
{
    float q[AIKNOW_MOVEMENTSTATE_COUNT][AIACTION_COUNT];
    float q_path[AIKNOW_MOVEMENTSTATE_COUNT][AIACTION_COUNT];
    float qc[AIKNOW_COMBATSTATE_COUNT][AIACTIONC_COUNT];
} QTable;
