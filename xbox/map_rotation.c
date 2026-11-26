#include "map_rotation.h"
#include <string.h>

unsigned active_map;
const MapIdentity bundled_maps[] = {
#include "generated/rotation/identities.inc"
};

int bundled_map_index(const char *name) {
    for (unsigned i=0;i<sizeof(bundled_maps)/sizeof(bundled_maps[0]);++i)
        if (!strcmp(name,bundled_maps[i].name)) return (int)i;
    return -1;
}
