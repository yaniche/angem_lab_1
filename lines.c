#include <math.h>
#include <stdlib.h>
#include "fill.h"

int draw_line(struct PixelGrid *pixel_grid, struct Point start, struct Point end) {
    int delta_x = abs(end.x - start.x);
    int delta_y = abs(end.y - start.y);
    int step_x = start.x < end.x ? 1 : -1;
    int step_y = start.y < end.y ? 1 : -1;
    int steep = delta_y > delta_x;
    int major_delta = steep ? delta_y : delta_x;
    int minor_delta = steep ? delta_x : delta_y;
    int error = 2 * minor_delta - major_delta;
    struct Point current_pixel = start;

    for (int step = 0; step < major_delta; step++) {
        pixel_grid->pixels[current_pixel.y][current_pixel.x] = BORDER_PIXEL;

        if (error >= 0) {
            if (steep) {
                current_pixel.x += step_x;
            } else {
                current_pixel.y += step_y;
            }
            error -= 2 * major_delta;
        }
        if (steep) {
            current_pixel.y += step_y;
        } else {
            current_pixel.x += step_x;
        }
        error += 2 * minor_delta;
    }

    pixel_grid->pixels[current_pixel.y][current_pixel.x] = BORDER_PIXEL;
    return major_delta + 1;
}

int draw_line_dda(struct PixelGrid *pixel_grid, struct Point start, struct Point end) {
    int delta_x = end.x - start.x;
    int delta_y = end.y - start.y;
    int steps = abs(delta_x) > abs(delta_y) ? abs(delta_x) : abs(delta_y);

    if (steps == 0) {
        pixel_grid->pixels[start.y][start.x] = BORDER_PIXEL;
        return 1;
    }

    double increment_x = (double)delta_x / steps;
    double increment_y = (double)delta_y / steps;
    double x = start.x;
    double y = start.y;

    for (int step = 0; step <= steps; step++) {
        int column = (int)lround(x);
        int row = (int)lround(y);
        pixel_grid->pixels[row][column] = BORDER_PIXEL;
        x += increment_x;
        y += increment_y;
    }
    return steps + 1;
}

void clear_grid(struct PixelGrid *pixel_grid) {
    for (int row = 0; row < GRID_HEIGHT; row++) {
        for (int column = 0; column < GRID_WIDTH; column++) {
            pixel_grid->pixels[row][column] = EMPTY_PIXEL;
        }
    }
}

int is_convex_polygon(const struct Point *vertex_list, int vertex_count) {
    if (vertex_count < MIN_VERTEX_COUNT || vertex_count > MAX_VERTEX_COUNT) {
        return 0;
    }

    int direction = 0;
    for (int edge_index = 0; edge_index < vertex_count; edge_index++) {
        struct Point start = vertex_list[edge_index];
        struct Point end = vertex_list[(edge_index + 1) % vertex_count];

        for (int vertex_index = 0; vertex_index < vertex_count; vertex_index++) {
            struct Point vertex = vertex_list[vertex_index];
            if (vertex_index > edge_index && vertex.x == start.x && vertex.y == start.y) {
                return 0;
            }

            int cross = (end.x - start.x) * (vertex.y - start.y) -
                        (end.y - start.y) * (vertex.x - start.x);
            if (cross != 0) {
                int side = cross > 0 ? 1 : -1;
                if (direction != 0 && side != direction) {
                    return 0;
                }
                direction = side;
            }
        }
    }
    return direction != 0;
}

void draw_polygon(struct PixelGrid *pixel_grid, const struct Point *vertex_list,
                  int vertex_count) {
    for (int vertex_index = 0; vertex_index < vertex_count; vertex_index++) {
        int next_index = (vertex_index + 1) % vertex_count;
        draw_line(pixel_grid, vertex_list[vertex_index], vertex_list[next_index]);
    }
}

