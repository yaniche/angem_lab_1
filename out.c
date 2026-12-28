#include <stdio.h>
#include "fill.h"

#define AXIS_DECIMAL_BASE 10
#define PGM_MAX_VALUE 255
#define PGM_FILL_VALUE 128

void print_grid(const struct PixelGrid *pixel_grid) {
    printf("\n    ");
    for (int column = 0; column < GRID_WIDTH; column++) {
        if (column % AXIS_DECIMAL_BASE == 0) {
            printf("%d", column / AXIS_DECIMAL_BASE);
        } else {
            putchar(' ');
        }
    }
    printf("\n    ");
    for (int column = 0; column < GRID_WIDTH; column++) {
        printf("%d", column % AXIS_DECIMAL_BASE);
    }
    putchar('\n');

    for (int row = 0; row < GRID_HEIGHT; row++) {
        printf("%2d  ", row);
        for (int column = 0; column < GRID_WIDTH; column++) {
            putchar(pixel_grid->pixels[row][column]);
        }
        putchar('\n');
    }
}

int save_grid_pgm(const struct PixelGrid *pixel_grid, const char *path) {
    FILE *file = fopen(path, "w");
    if (file == NULL) {
        return 0;
    }

    fprintf(file, "P2\n%d %d\n%d\n", GRID_WIDTH, GRID_HEIGHT, PGM_MAX_VALUE);
    for (int row = 0; row < GRID_HEIGHT; row++) {
        for (int column = 0; column < GRID_WIDTH; column++) {
            char pixel = pixel_grid->pixels[row][column];
            int intensity = PGM_MAX_VALUE;
            if (pixel == BORDER_PIXEL) {
                intensity = 0;
            } else if (pixel == FILL_PIXEL) {
                intensity = PGM_FILL_VALUE;
            }
            fprintf(file, "%d ", intensity);
        }
        fputc('\n', file);
    }

    int success = !ferror(file);
    if (fclose(file) != 0) {
        success = 0;
    }
    return success;
}

int count_grid_differences(const struct PixelGrid *first, const struct PixelGrid *second) {
    int count = 0;
    for (int row = 0; row < GRID_HEIGHT; row++) {
        for (int column = 0; column < GRID_WIDTH; column++) {
            if (first->pixels[row][column] != second->pixels[row][column]) {
                count++;
            }
        }
    }
    return count;
}

int show_fill_result(const struct PixelGrid *pixel_grid, int filled_count,
                            int touches_edge) {
    switch (filled_count) {
        case FILL_OUTSIDE:
            printf("Error: the seed point is outside the grid.\n");
            return 0;
        case FILL_ON_BORDER:
            printf("Error: the seed point is on the contour.\n");
            return 0;
        case FILL_UNCHANGED:
            printf("This area is already filled.\n");
            return 1;
        case FILL_NO_MEMORY:
            fprintf(stderr, "Error: could not allocate memory for the stack.\n");
            return 0;
        default:
            print_grid(pixel_grid);
            printf("Pixels filled: %d.\n", filled_count);
            if (touches_edge) {
                printf("Fill reached the edge of the grid: outside seed or contour leak.\n");
            }
            return !touches_edge;
    }
}

