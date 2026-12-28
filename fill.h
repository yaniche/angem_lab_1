#ifndef IIP_GEOMETRY_H
#define IIP_GEOMETRY_H

#define GRID_WIDTH 40
#define GRID_HEIGHT 20
#define MIN_VERTEX_COUNT 3
#define MAX_VERTEX_COUNT 8

#define EMPTY_PIXEL '.'
#define BORDER_PIXEL '#'
#define FILL_PIXEL '+'

struct Point {
    int x;
    int y;
};

struct PixelGrid {
    char pixels[GRID_HEIGHT][GRID_WIDTH];
};

enum FillResult {
    FILL_NO_MEMORY = -3,
    FILL_OUTSIDE = -2,
    FILL_ON_BORDER = -1,
    FILL_UNCHANGED = 0
};

enum Connectivity {
    FOUR_CONNECTED = 4,
    EIGHT_CONNECTED = 8
};

void clear_grid(struct PixelGrid *pixel_grid);
int draw_line(struct PixelGrid *pixel_grid, struct Point start, struct Point end);
 int draw_line_dda(struct PixelGrid *pixel_grid, struct Point start, struct Point end);
int is_convex_polygon(const struct Point *vertex_list, int vertex_count);
void draw_polygon(struct PixelGrid *pixel_grid, const struct Point *vertex_list,
                  int vertex_count);
int fill_area(struct PixelGrid *pixel_grid, struct Point seed,
              enum Connectivity connectivity, int *touches_edge);
 int fill_scanline(struct PixelGrid *pixel_grid, const struct Point *vertex_list,
                  int vertex_count);
void print_grid(const struct PixelGrid *pixel_grid);
int show_fill_result(const struct PixelGrid *pixel_grid, int filled_count, int touches_edge);
int save_grid_pgm(const struct PixelGrid *pixel_grid, const char *path);
int count_grid_differences(const struct PixelGrid *first, const struct PixelGrid *second);

#endif
