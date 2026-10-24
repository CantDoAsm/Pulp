#ifndef CONFIG_H
#define CONFIG_H
#include <stdbool.h>

// The settings of the game, they can be changed inside the settings
// menu
typedef struct {
  // plays the sound effects of the player
  bool sfx_on : 1;
  // displays the hud with the amount of collected coins
  bool hud_on : 1;
  // plays the background music
  bool music_on : 1;
  // shows the menu that asks the player to restart or to exit the
  // game after dying, when it is disabled the game restarts
  // automatically
  bool death_menu : 1;
} Config;

#endif
