#ifndef AC_MAP_ROTATION_H
#define AC_MAP_ROTATION_H
#ifdef __cplusplus
extern "C" {
#endif
typedef struct { const char *name; int size, revision; } MapIdentity;
extern unsigned active_map;
extern const MapIdentity bundled_maps[];
int bundled_map_index(const char *name);
int platform_select_map(unsigned index);
#ifdef __cplusplus
}
#endif
#endif
