#ifndef GEOMETRY_TESTS_H
#define GEOMETRY_TESTS_H

#include "fill.h"

void compare_lines(struct Point start, struct Point end);
void compare_scanline(const struct PixelGrid *contour_grid,
                      const struct Point *vertex_list, int vertex_count, struct Point seed);
void demonstrate_connectivity(void);
void run_tests(void);

#endif
