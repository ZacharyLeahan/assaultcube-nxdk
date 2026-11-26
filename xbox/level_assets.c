#include "level_assets.h"
#include "map_data.h"
#include "map_rotation.h"
#include <stdlib.h>

typedef struct { unsigned offset, length; } Span;
static const struct { Span cells, heights, lighting, props, geometry; } levels[] = {
#include "generated/rotation/levels.inc"
};
Cube world[MAP][MAP];
uint8_t deltas[MAP*MAP], cell_light[MAP][MAP][3];
MatchPoint *prop_triangles;

static int read_span(Span span, void *buffer, unsigned size) {
    return span.length==size && map_data_read(span.offset,buffer,size);
}

int level_assets_load(void) {
    if (active_map>=sizeof(levels)/sizeof(levels[0])) return 0;
    Span props=levels[active_map].props;
    free(prop_triangles);
    prop_triangles=NULL;
    if (props.length) {
        prop_triangles=malloc(props.length);
        if (!prop_triangles || !read_span(props,prop_triangles,props.length)) return 0;
    }
    return read_span(levels[active_map].cells,world,sizeof(world)) &&
           read_span(levels[active_map].heights,deltas,sizeof(deltas)) &&
           read_span(levels[active_map].lighting,cell_light,sizeof(cell_light));
}

void *level_geometry_read(unsigned *length) {
    Span span=levels[active_map].geometry;
    void *packed=malloc(span.length);
    if (!packed || !read_span(span,packed,span.length)) {
        free(packed);
        return NULL;
    }
    *length=span.length;
    return packed;
}
