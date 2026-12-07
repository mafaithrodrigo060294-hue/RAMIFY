// Assigned member: Cedrix  |  Task: Level reset / next level - saved progress
#ifndef SAVE_H
#define SAVE_H

#include "config.h"

typedef struct {
    int used;
    int level_passed;      /* highest level completed */
    int character;
} SaveSlot;

typedef struct {
    int version;
    SaveSlot slot[SAVE_SLOTS];
} SaveData;

void save_read(SaveData *data);
int  save_store(int slot, int level_passed, int character); /* level kept, or -1 */

#endif
