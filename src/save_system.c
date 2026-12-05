#include "save_system.h"

#include <stdio.h>
#include <string.h>

#ifdef _WIN32
    #include <direct.h>
    #define RAMIFY_MKDIR(path) _mkdir(path)
#else
    #include <sys/stat.h>
    #include <sys/types.h>
    #define RAMIFY_MKDIR(path) mkdir((path), 0755)
#endif

static bool valid_slot(int slot) {
    return slot >= 0 && slot < SAVE_SLOT_COUNT;
}

static void slot_path(int slot, char *buffer, size_t buffer_size) {
    if (buffer == NULL || buffer_size == 0) return;
    snprintf(buffer, buffer_size, "saves/slot_%d.sav", slot + 1);
}

void save_system_initialize(void) {
    /* It is safe if the directory already exists. */
    (void)RAMIFY_MKDIR("saves");
}

bool save_system_slot_exists(int slot) {
    if (!valid_slot(slot)) return false;
    char path[64];
    slot_path(slot, path, sizeof(path));
    FILE *file = fopen(path, "r");
    if (file == NULL) return false;

    char magic[32] = { 0 };
    bool valid = fgets(magic, sizeof(magic), file) != NULL &&
                 strcmp(magic, "RAMIFY_SAVE_V1\n") == 0;
    fclose(file);
    return valid;
}

bool save_system_load_slot(int slot, SaveData *data) {
    if (!valid_slot(slot) || data == NULL) return false;
    memset(data, 0, sizeof(*data));

    char path[64];
    slot_path(slot, path, sizeof(path));
    FILE *file = fopen(path, "r");
    if (file == NULL) return false;

    char magic[32] = { 0 };
    int highest = 0;
    int character = 0;
    bool ok = fgets(magic, sizeof(magic), file) != NULL &&
              strcmp(magic, "RAMIFY_SAVE_V1\n") == 0 &&
              fscanf(file, "%d\n%d", &highest, &character) == 2;
    fclose(file);

    if (!ok || highest < 0 || highest > 1000000 ||
        (character != CHARACTER_LANCELOT && character != CHARACTER_ARCHIVIST)) {
        return false;
    }

    data->occupied = true;
    data->highest_cleared_level = highest;
    data->character = (CharacterType)character;
    return true;
}

bool save_system_save_slot(int slot, int highest_cleared_level,
                           CharacterType character) {
    if (!valid_slot(slot) || highest_cleared_level < 0 ||
        (character != CHARACTER_LANCELOT && character != CHARACTER_ARCHIVIST)) {
        return false;
    }

    SaveData previous = { 0 };
    if (save_system_load_slot(slot, &previous) &&
        previous.highest_cleared_level > highest_cleared_level) {
        /* Saving an older session must never erase a better record. */
        highest_cleared_level = previous.highest_cleared_level;
    }

    char path[64];
    char temp_path[72];
    slot_path(slot, path, sizeof(path));
    snprintf(temp_path, sizeof(temp_path), "%s.tmp", path);

    FILE *file = fopen(temp_path, "w");
    if (file == NULL) return false;
    bool written = fprintf(file, "RAMIFY_SAVE_V1\n%d\n%d\n",
                           highest_cleared_level, (int)character) > 0;
    if (fclose(file) != 0) written = false;
    if (!written) {
        remove(temp_path);
        return false;
    }

    /* Replace the prior slot only after the temporary file was written. */
    (void)remove(path);
    if (rename(temp_path, path) != 0) {
        remove(temp_path);
        return false;
    }
    return true;
}
