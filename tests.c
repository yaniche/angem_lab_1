#include <math.h>
#include <stdio.h>
#include "tests.h"

void compare_lines(struct Point start, struct Point end) {
    struct PixelGrid bresenham_grid;
    struct PixelGrid dda_grid;
    clear_grid(&bresenham_grid);
    clear_grid(&dda_grid);
    int bresenham_count = draw_line(&bresenham_grid, start, end);
    int dda_count = draw_line_dda(&dda_grid, start, end);

    printf("Bresenham:\n");
    print_grid(&bresenham_grid);
    printf("DDA:\n");
    print_grid(&dda_grid);

    double length = hypot(end.x - start.x, end.y - start.y);
    printf("Line length: %.3f pixels.\n", length);
    printf("Bresenham: %d pixels, %d steps.\n", bresenham_count, bresenham_count - 1);
    printf("DDA: %d pixels, %d steps.\n", dda_count, dda_count - 1);
    printf("Different pixels: %d.\n", count_grid_differences(&bresenham_grid, &dda_grid));
    printf("DDA rounds floating-point coordinates; Bresenham uses an integer error.\n"
         "Their choices can differ at half-pixel ties and due to rounding.\n");
}

void compare_scanline(const struct PixelGrid *contour_grid,
                      const struct Point *vertex_list, int vertex_count, struct Point seed) {
    struct PixelGrid flood_grid = *contour_grid;
    struct PixelGrid scanline_grid = *contour_grid;
    int touches_edge;
    int flood_count = fill_area(&flood_grid, seed, FOUR_CONNECTED, &touches_edge);
    int scanline_count = fill_scanline(&scanline_grid, vertex_list, vertex_count);

    printf("4-connected flood fill:\n");
    int flood_valid = show_fill_result(&flood_grid, flood_count, touches_edge);
    printf("Scanline fill:\n");
    print_grid(&scanline_grid);
    printf("Pixels filled: %d.\n", scanline_count);
    if (flood_valid) {
        printf("Different pixels: %d.\n", count_grid_differences(&flood_grid, &scanline_grid));
        printf("Flood fill visits a connected region of raster pixels.\n"
             "Scanline fill covers intervals between geometric edge intersections.\n");
    } else {
        printf("Choose an enclosed seed for a valid comparison.\n");
    }
}

void demonstrate_connectivity(void) {
    /* The diamond has one-pixel diagonal edges, forming the staircase in the task. */
    const struct Point vertices[] = {{10, 4}, {15, 9}, {10, 14}, {5, 9}};
    const int vertex_count = sizeof vertices / sizeof vertices[0];
    const struct Point seed = {10, 9};
    struct PixelGrid four_grid;
    clear_grid(&four_grid);
    draw_polygon(&four_grid, vertices, vertex_count);
    struct PixelGrid eight_grid = four_grid;

    int four_touches_edge;
    int eight_touches_edge;
    int four_count = fill_area(&four_grid, seed, FOUR_CONNECTED, &four_touches_edge);
    int eight_count = fill_area(&eight_grid, seed, EIGHT_CONNECTED, &eight_touches_edge);

    printf("Staircase demo, seed (10, 9).\n4-connected fill:\n");
    show_fill_result(&four_grid, four_count, four_touches_edge);
    printf("8-connected fill:\n");
    show_fill_result(&eight_grid, eight_count, eight_touches_edge);
    if (four_count >= 0 && eight_count >= 0) {
        printf("Different pixels: %d.\n", count_grid_differences(&four_grid, &eight_grid));
        printf("Diagonal movement lets the 8-connected fill pass between diagonally touching border pixels.\n");
    }
}

static int count_pixels(const struct PixelGrid *grid, char pixel) {
    int count = 0;
    for (int row = 0; row < GRID_HEIGHT; row++) {
        for (int column = 0; column < GRID_WIDTH; column++) {
            if (grid->pixels[row][column] == pixel) {
                count++;
            }
        }
    }
    return count;
}

static int check_test(const char *name, int passed) {
    printf("%s: %s\n", name, passed ? "PASS" : "FAIL");
    return passed;
}

void run_tests(void) {
    const struct Point start = {10, 10};
    const struct Point ends[] = {
        {15, 12}, {12, 15}, {8, 15}, {5, 12},
        {5, 8}, {8, 5}, {12, 5}, {15, 8},
        {15, 10}, {10, 5}, {5, 5}, {10, 10}
    };
    struct PixelGrid first;
    struct PixelGrid second;
    int passed = 0;
    int total = 0;
    for (size_t index = 0; index < sizeof ends / sizeof ends[0]; index++) {
        clear_grid(&first);
        clear_grid(&second);
        int expected = index == sizeof ends / sizeof ends[0] - 1 ? 1 : 6;
        int bresenham_count = draw_line(&first, start, ends[index]);
        int dda_count = draw_line_dda(&second, start, ends[index]);
        int correct = bresenham_count == expected && dda_count == expected &&
                      count_pixels(&first, BORDER_PIXEL) == expected &&
                      count_pixels(&second, BORDER_PIXEL) == expected &&
                      first.pixels[start.y][start.x] == BORDER_PIXEL &&
                      second.pixels[start.y][start.x] == BORDER_PIXEL &&
                      first.pixels[ends[index].y][ends[index].x] == BORDER_PIXEL &&
                      second.pixels[ends[index].y][ends[index].x] == BORDER_PIXEL;
        printf("Line (%d,%d) -> (%d,%d): %s\n", start.x, start.y,
               ends[index].x, ends[index].y, correct ? "PASS" : "FAIL");
        passed += correct;
        total++;
    }

    const struct Point square[] = {{2, 2}, {6, 2}, {6, 6}, {2, 6}};
    const struct Point square_seed = {4, 4};
    clear_grid(&first);
    draw_polygon(&first, square, 4);
    second = first;
    int touches_edge;
    int count = fill_area(&first, square_seed, FOUR_CONNECTED, &touches_edge);
    passed += check_test("Four-connected square", count == 9 && !touches_edge);
    total++;
    count = fill_scanline(&second, square, 4);
    passed += check_test("Scanline square", count == 9 && count_grid_differences(&first, &second) == 0);
    total++;
    clear_grid(&second);
    draw_polygon(&second, square, 4);
    count = fill_area(&second, square_seed, EIGHT_CONNECTED, &touches_edge);
    passed += check_test("Eight-connected square", count == 9 && !touches_edge &&
                         count_grid_differences(&first, &second) == 0);
    total++;

    const struct Point diamond[] = {{10, 4}, {15, 9}, {10, 14}, {5, 9}};
    const struct Point diamond_seed = {10, 9};
    clear_grid(&first);
    draw_polygon(&first, diamond, 4);
    second = first;
    count = fill_area(&first, diamond_seed, FOUR_CONNECTED, &touches_edge);
    passed += check_test("Four-connected diagonal contour", count == 41 && !touches_edge);
    total++;
    count = fill_area(&second, diamond_seed, EIGHT_CONNECTED, &touches_edge);
    passed += check_test("Eight-connected diagonal leak", count == GRID_WIDTH * GRID_HEIGHT - 20 && touches_edge);
    total++;
    printf("Tests passed: %d / %d.\n", passed, total);
}
