#ifndef MENU_H
#define MENU_H

#include "controls.h"
#include "session.h"
#include "scene_matrices.h"
#include "sprite_packets.h"

typedef struct
{
    uint32 pool_charge, scene, node, shape;
    uint32 pivot, glow, pan, phase, angle, recoil;
} MENU_MODEL;

typedef struct
{
    uint32 pool_charge, scene, node, shape;
    SCENE_POSITION position;
    uint32 angle, spin, rebound, velocity;
    uint8 pan, displayed, requested;
} CODE_WHEEL;

typedef struct
{
    MENU_MODEL main[3];
    CODE_WHEEL wheels[LEVEL_CODE_LENGTH];
} FRONT_MODELS;

extern FRONT_MODELS front_models;

typedef struct FRONT_MENU FRONT_MENU;
typedef struct MENU_ITEM MENU_ITEM;
typedef uint32 (*ITEM_ACTION)(FRONT_MENU *, MENU_ITEM *);

struct FRONT_MENU
{
    uint32 flags;
    void (*draw)(FRONT_MENU *);
    void (*enter)(FRONT_MENU *);
    void (*leave)(void);
    FRONT_MENU *parent;
    MENU_ITEM *head, *selected;
    uint32 pool_charge;
};

struct MENU_ITEM
{
    uint32 id, flags, value, maximum;
    uint32 (*read_command)(void);
    ITEM_ACTION draw, focus, blur, increase, decrease, activate;
    MENU_ITEM *prev, *next;
    FRONT_MENU *submenu;
    uint32 pool_charge;
};

typedef struct
{
    uint32 interval, enabled;
} MENU_TIMEOUT;

extern MENU_TIMEOUT menu_timeout;
extern const FRONT_MENU main_menu_template;
extern const FRONT_MENU start_menu_template;
extern const FRONT_MENU options_menu_template;
extern const FRONT_MENU password_menu_template;
extern const FRONT_MENU controls_menu_template;
extern const MENU_ITEM campaign_entry;
extern const MENU_ITEM arena_entry;
extern const MENU_ITEM options_entry;
extern const MENU_ITEM new_game_entry;
extern const MENU_ITEM password_entry;
extern const MENU_ITEM card_entry;
extern const MENU_ITEM difficulty_entry;
extern const MENU_ITEM controls_entry;
extern const MENU_ITEM effects_entry;
extern const MENU_ITEM music_entry;
extern const MENU_ITEM mode_entry;
extern const MENU_ITEM wheel_entry;
extern const MENU_ITEM binding_entry;

enum
{
    JOIN_ABSENT,
    JOIN_SELECT,
    JOIN_READY
};

enum
{
    JOIN_START,
    JOIN_CONTROLS,
    JOIN_OPTIONS
};

enum
{
    BIND_NONE,
    BIND_SELECT,
    BIND_LOCKED,
    BIND_WAIT
};

typedef struct
{
    uint32 buttons[9];
    uint32 status, option, editing;
    sint32 row;
} ARENA_JOIN_PLAYER;

extern ARENA_JOIN_PLAYER arena_join[CONTROL_PLAYERS];

typedef enum
{
    HINT_NONE,
    HINT_MAIN,
    HINT_SELECT,
    HINT_ADJUST,
    HINT_OPTIONS,
    HINT_SPIN,
    HINT_CONTROLS,
    HINT_BINDINGS,
    HINT_RULES,
    HINT_RULE_SELECT,
    HINT_ARENA,
    HINT_WEAPONS,
    HINT_SET_COUNT
} HINT_SET;

extern HINT_SET active_hints;

extern const char *const control_labels[9];
extern const uint8 front_glyph_width[96];

#endif
