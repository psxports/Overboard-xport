#ifndef ACTOR_DEFINITIONS_H
#define ACTOR_DEFINITIONS_H

#include "xport.h"
#include "actors.h"

void reset_muzzle_angles(void);
const ACTOR_DEFINITION *actor_definition(uint32 object_type, uint32 variant);

#endif
