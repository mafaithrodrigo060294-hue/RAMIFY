// Assigned member: Faith  |  Task: Maze generation (binary tree) - letter shapes
#include <math.h>
#include <string.h>
#include "maze.h"

/*
 * Each letter is described on a box 50 wide x 56 tall.
 * (x, y) is the centre of a cell. Return true if the cell is part of
 * the letter. CUSTOMIZE: change the numbers to reshape a letter, and
 * keep every stroke at least 5 cells thick.
 */

static float sq(float v) { return v * v; }

/* a rounded outline: halfway between an oval and a squarish oval */
static float roundness(float u, float v)
{
    u = fabsf(u);
    v = fabsf(v);
    return 0.5f * (u * u + v * v) + 0.5f * (u * u * u + v * v * v);
}

static bool letter_cell(char letter, float x, float y)
{
    switch (letter) {
    case 'H':
        return x < 15 || x >= 35 || (y >= 21 && y < 35);

    case 'E':
        return x < 15 || y < 12 || (y >= 22 && y < 34 && x < 42) || y >= 44;

    case 'L':
        return x < 17 || y >= 41;

    case 'O':
        return roundness((x - 25) / 25.0f, (y - 28) / 28.0f) <= 1.0f &&
               roundness((x - 25) / 11.0f, (y - 28) / 15.0f) > 1.0f;

    case 'W': {
        float s1 = 6.0f + 7.0f * (y / 56.0f);          /* outer left stroke  */
        float s2 = 25.0f - 12.0f * (y - 14) / 42.0f;   /* inner left stroke  */
        if (fabsf(x - s1) < 6.5f || fabsf(x - (50 - s1)) < 6.5f)
            return true;
        return y >= 14 && (fabsf(x - s2) < 6.5f || fabsf(x - (50 - s2)) < 6.5f);
    }

    case 'R': {
        if (x < 15)
            return true;
        if (y < 32) {                                  /* the bowl */
            bool outer = x <= 33 || sq((x - 33) / 17) + sq((y - 16) / 16) <= 1.05f;
            bool hole = y >= 11 && y < 22 &&
                        (x <= 31 || sq((x - 31) / 6) + sq((y - 16.5f) / 5.5f) <= 1.0f);
            if (outer && !hole)
                return true;
        }
        /* the slanted leg */
        return y >= 29 && fabsf(x - (25.0f + (y - 30) * 0.66f)) < 8.0f;
    }

    case 'D': {
        bool outer = x <= 20 || roundness((x - 20) / 30.0f, (y - 28) / 28.0f) <= 1.0f;
        bool hole = x >= 15 && fabsf(y - 28) < 15 &&
                    (x <= 22 || sq((x - 22) / 13) + sq((y - 28) / 15) <= 1.0f);
        return outer && !hole;
    }

    default:
        return true;   /* unknown letters become a solid block */
    }
}

char level_letter(int level)
{
    const char *word = LEVEL_WORD;
    int length = (int)strlen(word);

    if (level >= 1 && level <= length)
        return word[level - 1];
    return 0;                                   /* square level */
}

void level_shape(int level, Shape *shape)
{
    char letter = level_letter(level);
    int r, c;

    memset(shape, 0, sizeof(*shape));

    if (letter != 0) {
        shape->rows = LETTER_ROWS;
        shape->cols = LETTER_COLS;
    } else {
        int extra = level - (int)strlen(LEVEL_WORD) - 1;
        int size = SQUARE_START_SIZE + extra * SQUARE_GROWTH;

        if (size > SQUARE_MAX_SIZE || size < SQUARE_START_SIZE)
            size = SQUARE_MAX_SIZE;
        shape->rows = size;
        shape->cols = size;
    }

    for (r = 0; r < shape->rows; r++)
        for (c = 0; c < shape->cols; c++)
            shape->inside[r][c] = letter == 0 ||
                                  letter_cell(letter, c + 0.5f, r + 0.5f);
}
