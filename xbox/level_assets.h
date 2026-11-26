#pragma once
#include "match.h"
#ifdef __cplusplus
extern "C" {
#endif
extern Cube world[MAP][MAP];
extern uint8_t deltas[MAP*MAP], cell_light[MAP][MAP][3];
extern MatchPoint *prop_triangles;
int level_assets_load(void);
void *level_geometry_read(unsigned *length);
#ifdef __cplusplus
}
#endif
