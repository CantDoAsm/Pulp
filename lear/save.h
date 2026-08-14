#ifndef SAVE_H
#define SAVE_H
#include <stdbool.h>
typedef struct {
  int coins;
  int current_level;
  int slot;
} Save;
bool load_save_from_file(Save *s, const char *path);
bool save_progress(Save s);
#endif
