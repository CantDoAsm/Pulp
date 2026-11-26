#ifndef SAVE_H
#define SAVE_H
#include "config.h"

#include <stdbool.h>
// The settings are stored in a single file that is shared by every
// save slot
#define SETTINGS_SAVE_PATH "saves/settings.sav"
typedef struct {
  int coins;
  int current_level;
  int slot;
  int ending_x;
  int ending_y;
  bool double_jump_unlocked;
  bool finished;
} Save;
bool load_save_from_file(Save *s, const char *path);
bool save_progress(Save s);
bool load_settings(Config *c, const char *path);
bool save_settings(Config c, const char *path);
#endif
