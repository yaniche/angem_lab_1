#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "fill.h"
#include "presets.h"
#include "tests.h"

#define INPUT_SIZE 128
#define DECIMAL_BASE 10

enum MenuChoice {
    MENU_EXIT,
    MENU_LINE,
    MENU_POLYGON,
    MENU_FILL,
    MENU_FILL_EIGHT,
    MENU_SCANLINE,
    MENU_DDA,
    MENU_PRESETS,
    MENU_TESTS,
    MENU_COMPARE_LINES,
    MENU_COMPARE_FILLS,
    MENU_CONNECTIVITY_DEMO,
    MENU_SAVE
};

static int read_line(const char *prompt, char *line) {
    size_t length = 0;
    int invalid = 0;
    int character;

    printf("%s", prompt);
    fflush(stdout);

    while ((character = getchar()) != '\n' && character != EOF) {
        if (character == '\0' || length == INPUT_SIZE - 1) {
            invalid = 1;
        } else {
            line[length++] = (char)character;
        }
    }
    if (character == EOF && (ferror(stdin) || (length == 0 && !invalid))) {
        return -1;
    }
    line[length] = '\0';
    return !invalid;
}

static int parse_int(const char **line, int minimum, int maximum, int *value) {
    char *end;
    errno = 0;
    long number = strtol(*line, &end, DECIMAL_BASE);
    if (end == *line || errno != 0 || number < minimum || number > maximum) {
        return 0;
    }
    if (*end != '\0' && !isspace((unsigned char)*end)) {
        return 0;
    }

    while (isspace((unsigned char)*end)) {
        end++;
    }
    *line = end;
    *value = (int)number;
    return 1;
}

static int read_int(const char *prompt, int minimum, int maximum, int *value) {
    while (1) {
        char line[INPUT_SIZE];
        int read = read_line(prompt, line);
        if (read < 0) {
            return 0;
        }

        const char *position = line;
        if (read && parse_int(&position, minimum, maximum, value) && *position == '\0') {
            return 1;
        }
        printf("Enter an integer from %d to %d.\n", minimum, maximum);
    }
}

static int read_point(const char *prompt, struct Point *point) {
    while (1) {
        char line[INPUT_SIZE];
        int read = read_line(prompt, line);
        if (read < 0) {
            return 0;
        }

        const char *position = line;
        if (read && parse_int(&position, 0, GRID_WIDTH - 1, &point->x) &&
            parse_int(&position, 0, GRID_HEIGHT - 1, &point->y) && *position == '\0') {
            return 1;
        }
        printf("Enter two integers separated by a space. x must be 0 to %d, y 0 to %d.\n",
               GRID_WIDTH - 1, GRID_HEIGHT - 1);
    }
}

static int read_vertices(struct Point *vertex_list, int *vertex_count) {
    if (!read_int("Number of vertices: ", MIN_VERTEX_COUNT, MAX_VERTEX_COUNT, vertex_count)) {
        return 0;
    }

    printf("Enter the vertices of a convex polygon in boundary order.\n");
    for (int vertex_index = 0; vertex_index < *vertex_count; vertex_index++) {
        printf("Vertex %d. ", vertex_index + 1);
        if (!read_point("Enter x y: ", &vertex_list[vertex_index])) {
            return 0;
        }
    }
    return 1;
}

static int fill_contour(struct PixelGrid *pixel_grid, const struct PixelGrid *contour_grid,
                        enum Connectivity connectivity) {
    struct Point seed;
    if (!read_point("Seed point inside the contour (x y): ", &seed)) {
        return 0;
    }

    /* Try each fill on the original contour so previous fills cannot affect it. */
    struct PixelGrid filled_grid = *contour_grid;
    int touches_edge;
    int filled_count = fill_area(&filled_grid, seed, connectivity, &touches_edge);
    if (show_fill_result(&filled_grid, filled_count, touches_edge)) {
        *pixel_grid = filled_grid;
    }
    return 1;
}

static int save_current_grid(const struct PixelGrid *pixel_grid) {
    char path[INPUT_SIZE];
    while (1) {
        int read = read_line("PGM file path (e.g. drawing.pgm): ", path);
        if (read < 0) {
            return 0;
        }
        if (read && path[0] != '\0') {
            break;
        }
        printf("Enter a non-empty file path.\n");
    }
    if (save_grid_pgm(pixel_grid, path)) {
        printf("Saved image: %s\n", path);
    } else {
        fprintf(stderr, "Error: could not write the image file.\n");
    }
    return 1;
}

static int read_preset(struct Point *vertex_list, int *vertex_count) {
    printf("Presets:\n");
    for (int index = 0; index < preset_count; index++) {
        printf("%d. %s\n", index + 1, presets[index].name);
    }
    printf("0. Back\n");

    int choice;
    if (!read_int("Preset: ", 0, preset_count, &choice)) {
        return 0;
    }
    if (choice == 0) {
        *vertex_count = 0;
        return 1;
    }

    const struct Preset *preset = &presets[choice - 1];
    *vertex_count = preset->vertex_count;
    memcpy(vertex_list, preset->vertices, *vertex_count * sizeof vertex_list[0]);
    printf("%s. Suggested seed: (%d, %d).\n", preset->name, preset->seed.x, preset->seed.y);
    return 1;
}

static int read_segment(struct Point *start, struct Point *end) {
    return read_point("Start point (x y): ", start) &&
           read_point("End point (x y): ", end);
}

static void print_menu(void) {
    printf("Line rasterization and area filling\n"
           "%d x %d grid. x increases to the right, y increases downward.\n"
           "%c background, %c line or contour, %c fill.\n\n"
           "Drawing and filling\n"
           "%d. Draw a line (Bresenham)\n"
           "%d. Draw a contour\n"
           "%d. Fill contour (4-connected)\n"
           "%d. Fill contour (8-connected)\n"
           "%d. Scanline fill\n"
           "%d. Draw a line (DDA)\n"
           "%d. Drawing presets\n\n\n"
           "Tests, comparisons and saving\n"
           "%d. Run tests\n"
           "%d. Compare Bresenham and DDA\n"
           "%d. Compare flood fill and scanline fill\n"
           "%d. Demonstrate 4- and 8-connected fills\n"
           "%d. Save current grid as PGM\n\n"
           "%d. Exit\n",
           GRID_WIDTH, GRID_HEIGHT, EMPTY_PIXEL, BORDER_PIXEL, FILL_PIXEL,
           MENU_LINE, MENU_POLYGON, MENU_FILL, MENU_FILL_EIGHT, MENU_SCANLINE,
           MENU_DDA, MENU_PRESETS, MENU_TESTS, MENU_COMPARE_LINES, MENU_COMPARE_FILLS,
           MENU_CONNECTIVITY_DEMO, MENU_SAVE, MENU_EXIT);
}

int main(void) {
    struct PixelGrid pixel_grid;
    struct PixelGrid contour_grid;
    struct Point vertex_list[MAX_VERTEX_COUNT];
    int vertex_count = 0;
    int has_grid = 0;
    int read = 1;
    int choice;

    print_menu();
    while (read && read_int("Choice: ", MENU_EXIT, MENU_SAVE, &choice) &&
           choice != MENU_EXIT) {
        switch (choice) {
            case MENU_LINE:
            case MENU_DDA:
            case MENU_COMPARE_LINES: {
                struct Point start;
                struct Point end;
                read = read_segment(&start, &end);
                if (!read) {
                    break;
                }
                if (choice == MENU_COMPARE_LINES) {
                    compare_lines(start, end);
                    break;
                }
                clear_grid(&pixel_grid);
                int count;
                if (choice == MENU_LINE) {
                    count = draw_line(&pixel_grid, start, end);
                } else {
                    count = draw_line_dda(&pixel_grid, start, end);
                }
                print_grid(&pixel_grid);
                printf("Line pixels: %d. Steps: %d.\n", count, count - 1);
                vertex_count = 0;
                has_grid = 1;
                break;
            }
            case MENU_POLYGON:
            case MENU_PRESETS: {
                struct Point new_vertices[MAX_VERTEX_COUNT];
                int new_vertex_count;
                if (choice == MENU_PRESETS) {
                    read = read_preset(new_vertices, &new_vertex_count);
                } else {
                    read = read_vertices(new_vertices, &new_vertex_count);
                }
                if (!read || new_vertex_count == 0) {
                    break;
                }
                if (!is_convex_polygon(new_vertices, new_vertex_count)) {
                    printf("Error: enter a convex polygon with distinct vertices.\n");
                    break;
                }
                vertex_count = new_vertex_count;
                memcpy(vertex_list, new_vertices, vertex_count * sizeof vertex_list[0]);
                clear_grid(&contour_grid);
                draw_polygon(&contour_grid, vertex_list, vertex_count);
                pixel_grid = contour_grid;
                print_grid(&pixel_grid);
                has_grid = 1;
                break;
            }
            case MENU_FILL:
            case MENU_FILL_EIGHT:
            case MENU_SCANLINE:
            case MENU_COMPARE_FILLS:
                if (vertex_count == 0) {
                    printf("Draw a contour first using option %d or %d.\n", MENU_POLYGON, MENU_PRESETS);
                } else if (choice == MENU_SCANLINE) {
                    pixel_grid = contour_grid;
                    int count = fill_scanline(&pixel_grid, vertex_list, vertex_count);
                    print_grid(&pixel_grid);
                    printf("Pixels filled: %d.\n", count);
                } else if (choice == MENU_COMPARE_FILLS) {
                    struct Point seed;
                    read = read_point("Seed point for the flood fill comparison (x y): ", &seed);
                    if (read) {
                        compare_scanline(&contour_grid, vertex_list, vertex_count, seed);
                    }
                } else {
                    enum Connectivity connectivity = choice == MENU_FILL ?
                                                     FOUR_CONNECTED : EIGHT_CONNECTED;
                    read = fill_contour(&pixel_grid, &contour_grid, connectivity);
                }
                break;
            case MENU_TESTS:
                run_tests();
                break;
            case MENU_CONNECTIVITY_DEMO:
                demonstrate_connectivity();
                break;
            case MENU_SAVE:
                if (has_grid) {
                    read = save_current_grid(&pixel_grid);
                } else {
                    printf("Draw a line or contour first.\n");
                }
                break;
        }
    }

    printf("\nProgram finished.\n");
    return EXIT_SUCCESS;
}
