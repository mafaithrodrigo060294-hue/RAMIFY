#ifndef RAMIFY_SAVE_SYSTEM_H
#define RAMIFY_SAVE_SYSTEM_H

#include "common.h"

/* Create the saves folder if needed and prepare three independent save slots. */
void save_system_initialize(void);

bool save_system_slot_exists(int slot);
bool save_system_load_slot(int slot, SaveData *data);

/* The stored level is the highest cleared level, never the in-progress level. */
bool save_system_save_slot(int slot, int highest_cleared_level,
                           CharacterType character);

#endif /* RAMIFY_SAVE_SYSTEM_H */
