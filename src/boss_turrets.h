#ifndef BOSS_TURRETS_H
#define BOSS_TURRETS_H

#include "xport.h"

void boss_turrets_reset(void);
uint32 boss_turrets_alive(void);
uint32 boss_turrets_init(uint32 unused, uint32 object, uint32 time);
uint32 boss_turrets_tick(uint32 object, uint32 context, uint32 time);
uint32 boss_turret_hit(uint32 object, uint32 record, uint32 time);
uint32 boss_turrets_fire(uint32 object, uint32 side, uint32 angle, uint32 time);

#endif
