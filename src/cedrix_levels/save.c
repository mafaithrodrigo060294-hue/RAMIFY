// Assigned member: Cedrix  |  Task: Level reset / next level - saved progress
#include <stdio.h>
#include <string.h>
#include "save.h"

#define SAVE_VERSION 1

void save_read(SaveData *data)
{
    FILE *file = fopen(SAVE_FILE, "rb");
    SaveData loaded;

    memset(data, 0, sizeof(*data));
    data->version = SAVE_VERSION;

    if (file == NULL)
        return;                          /* no saves yet */

    if (fread(&loaded, sizeof(loaded), 1, file) == 1 &&
        loaded.version == SAVE_VERSION)
        *data = loaded;

    fclose(file);
}

/* Keeps the best level if the slot already holds the same character. */
int save_store(int slot, int level_passed, int character)
{
    SaveData data;
    FILE *file;

    if (slot < 0 || slot >= SAVE_SLOTS)
        return -1;

    save_read(&data);

    if (data.slot[slot].used && data.slot[slot].character == character &&
        data.slot[slot].level_passed > level_passed)
        level_passed = data.slot[slot].level_passed;

    data.slot[slot].used = 1;
    data.slot[slot].level_passed = level_passed;
    data.slot[slot].character = character;

    file = fopen(SAVE_FILE, "wb");
    if (file == NULL)
        return -1;

    if (fwrite(&data, sizeof(data), 1, file) != 1)
        level_passed = -1;

    fclose(file);
    return level_passed;
}
