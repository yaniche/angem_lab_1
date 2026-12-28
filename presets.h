#ifndef GEOMETRY_PRESETS_H
#define GEOMETRY_PRESETS_H

#include "fill.h"

struct Preset {
    const char *name;
    int vertex_count;
    struct Point vertices[MAX_VERTEX_COUNT];
    struct Point seed;
};

extern const struct Preset presets[];
extern const int preset_count;

#endif
