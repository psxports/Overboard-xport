#ifndef GRID_EFFECTS_H
#define GRID_EFFECTS_H

#include "xport.h"

void clear_effect_workspace(void);
uint32 draw_cell_effects(uint32 cell_index, uint32 options);
void update_effect_cells(void);
void draw_surface_effects(void);
void collect_sector_effects(uint32 sector);

#endif
