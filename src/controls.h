#ifndef CONTROLS_H
#define CONTROLS_H

#include "xport.h"

enum
{
    CONTROL_PLAYERS = 5,
    CONTROL_SAVED_BUTTONS = 13,
    CONTROL_BUTTONS = 14
};

typedef struct
{
    uint32 button[CONTROL_BUTTONS];
} CONTROL_MAPPING;

typedef struct
{
    uint32 (*read)(uint32 index);
    void (*write)(uint32 index, uint32 input);
    uint32 object, flags;
    uint32 packet_count, previous_input, input;
    sint32 selection;
    sint16 controller;
    uint8 packet;
} PLAYER_INPUT;

extern PLAYER_INPUT player_inputs[CONTROL_PLAYERS];
void init_player_inputs(void);
uint32 tick_player_inputs(void);

extern CONTROL_MAPPING control_mappings[CONTROL_PLAYERS];
extern const CONTROL_MAPPING *active_controls;

extern const CONTROL_MAPPING default_controls;

void controllers_start(void);
uint32 controllers_stop(void);
uint32 controller_multitap(uint32 port);
uint32 controller_button_held(uint32 index);

uint32 controller_slot_ready(uint32 index);
uint32 snapshot_controller_flags(void);
uint32 consume_button_edge(uint32 index);
uint32 clear_button_edges(void);
#endif
