#include <math.h>
#include <stdlib.h>
#include "fill.h"

int fill_area(struct PixelGrid *pixel_grid, struct Point seed,
              enum Connectivity connectivity, int *touches_edge) {
    static const struct Point neighbors[] = {
        {1, 0}, {-1, 0}, {0, 1}, {0, -1},
        {1, 1}, {1, -1}, {-1, 1}, {-1, -1}
    };
    int neighbor_count = connectivity == EIGHT_CONNECTED ? EIGHT_CONNECTED : FOUR_CONNECTED;

    *touches_edge = 0;
    if (seed.x < 0 || seed.x >= GRID_WIDTH || seed.y < 0 || seed.y >= GRID_HEIGHT) {
        return FILL_OUTSIDE;
    }

    char seed_pixel = pixel_grid->pixels[seed.y][seed.x];
    if (seed_pixel == BORDER_PIXEL) {
        return FILL_ON_BORDER;
    }
    if (seed_pixel == FILL_PIXEL) {
        return FILL_UNCHANGED;
    }

    /* Each pixel is pushed at most once, so the grid size is a safe stack capacity. */
    struct Point *stack = malloc(GRID_WIDTH * GRID_HEIGHT * sizeof *stack);
    if (stack == NULL) {
        return FILL_NO_MEMORY;
    }

    int stack_size = 0;
    int filled_count = 1;
    pixel_grid->pixels[seed.y][seed.x] = FILL_PIXEL;
    stack[stack_size++] = seed;

    while (stack_size > 0) {
        struct Point current_pixel = stack[--stack_size];
        if (current_pixel.x == 0 || current_pixel.x == GRID_WIDTH - 1 ||
            current_pixel.y == 0 || current_pixel.y == GRID_HEIGHT - 1) {
            *touches_edge = 1;
        }

        for (int index = 0; index < neighbor_count; index++) {
            struct Point next_pixel = {current_pixel.x + neighbors[index].x,
                                       current_pixel.y + neighbors[index].y};
            if (next_pixel.x < 0 || next_pixel.x >= GRID_WIDTH ||
                next_pixel.y < 0 || next_pixel.y >= GRID_HEIGHT) {
                continue;
            }
            if (pixel_grid->pixels[next_pixel.y][next_pixel.x] == seed_pixel) {
                pixel_grid->pixels[next_pixel.y][next_pixel.x] = FILL_PIXEL;
                stack[stack_size++] = next_pixel;
                filled_count++;
            }
        }
    }

    free(stack);
    return filled_count;
}

int fill_scanline(struct PixelGrid *pixel_grid, const struct Point *vertex_list,
                  int vertex_count) {
    int filled_count = 0;

    for (int row = 0; row < GRID_HEIGHT; row++) {
        double intersections[MAX_VERTEX_COUNT];
        int intersection_count = 0;

        for (int index = 0; index < vertex_count; index++) {
            struct Point start = vertex_list[index];
            struct Point end = vertex_list[(index + 1) % vertex_count];

            /* Half-open y intervals count a shared vertex only as required by parity. */
            if ((start.y <= row && row < end.y) || (end.y <= row && row < start.y)) {
                double x = start.x + (double)(row - start.y) *
                           (end.x - start.x) / (end.y - start.y);
                intersections[intersection_count++] = x;
            }
        }

        /* Sort the intersections of this row from left to right. */
        for (int index = 1; index < intersection_count; index++) {
            double x = intersections[index];
            int position = index;
            while (position > 0 && intersections[position - 1] > x) {
                intersections[position] = intersections[position - 1];
                position--;
            }
            intersections[position] = x;
        }
        
        for (int index = 0; index + 1 < intersection_count; index += 2) {
            int left = (int)ceil(intersections[index]);
            int right = (int)floor(intersections[index + 1]);
            for (int column = left; column <= right; column++) {
                if (pixel_grid->pixels[row][column] == EMPTY_PIXEL) {
                    pixel_grid->pixels[row][column] = FILL_PIXEL;
                    filled_count++;
                }
            }
        }
    }
    return filled_count;
}
