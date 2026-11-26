#include "save.h"

#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

typedef enum {
  TK_IDENT = 0,
  TK_COL = 1,
  TK_INT = 2,
  TK_EOF = -1,
} token_t;

typedef struct {
  size_t r, c;
} Location;

typedef struct {
  token_t type;
  int val;
  char ident[256];
  Location loc;
} Token;

#define MAX_TOKENS 1024

static bool
tokenise_line(const char *line, Token *tokens, size_t row) {
  size_t i = 0;
  size_t ch = 0;

  while (line[ch] != '\0') {
    if (isspace((unsigned char)line[ch])) {
      ++ch;
      continue;
    }

    if (i >= MAX_TOKENS - 1) {
      fprintf(stderr, "Too many tokens on line %zu\n", row);
      return false;
    }

    if (isdigit((unsigned char)line[ch])) {
      tokens[i].type = TK_INT;
      tokens[i].val = 0;
      tokens[i].loc = (Location){.r = row, .c = ch + 1};
      while (isdigit((unsigned char)line[ch])) {
        tokens[i].val = tokens[i].val * 10 + (line[ch] - '0');
        ++ch;
      }
      ++i;
    } else if (isalpha((unsigned char)line[ch])
               || (unsigned char)line[ch] == '_') {
      tokens[i].type = TK_IDENT;
      tokens[i].loc = (Location){.r = row, .c = ch + 1};
      int offset = 0;
      while ((isalnum((unsigned char)line[ch])
              || (unsigned char)line[ch] == '_')
             && offset < 255) {
        tokens[i].ident[offset++] = line[ch++];
      }
      tokens[i].ident[offset] = '\0';
      ++i;
    } else if (line[ch] == ':') {
      tokens[i].type = TK_COL;
      tokens[i].val = 0;
      tokens[i].ident[0] = '\0';
      tokens[i].loc = (Location){.r = row, .c = ch + 1};
      ++ch;
      ++i;
    } else {
      fprintf(stderr,
              "%zu:%zuUnexpected character '%c'/%d\n",
              row,
              ch,
              line[ch],
              (int)line[ch]);
      return false;
    }
  }

  tokens[i].type = TK_EOF;
  tokens[i].val = 0;
  tokens[i].ident[0] = '\0';
  return true;
}

static bool parse_line(Token *tokens, Save *s, Config *c) {
  if (tokens[0].type == TK_EOF) {
    return false;
  }
  for (size_t i = 0; tokens[i].type != TK_EOF; ++i) {
    if (tokens[i].type == TK_IDENT) {
      if (tokens[i + 1].type != TK_COL) {
        fprintf(stderr,
                "%zu:%zu Expected colon after identifier\n",
                tokens[i].loc.r,
                tokens[i].loc.c);
        return false;
      }
      if (tokens[i + 2].type != TK_INT) {
        fprintf(stderr,
                "%zu:%zu Expected value after colon\n",
                tokens[i].loc.r,
                tokens[i].loc.c);
        return false;
      }
      if (strcmp(tokens[i].ident, "coins") == 0) {
        if (s) {
          s->coins = tokens[i + 2].val;
        }
      } else if (strcmp(tokens[i].ident, "current_level") == 0) {
        if (s) {
          s->current_level = tokens[i + 2].val;
        }
      } else if (strcmp(tokens[i].ident, "double_jump_unlocked") == 0) {
        if (s) {
          s->double_jump_unlocked = tokens[i + 2].val != 0;
        }
      } else if (strcmp(tokens[i].ident, "finished") == 0) {
        if (s) {
          s->finished = tokens[i + 2].val != 0;
        }
      } else if (strcmp(tokens[i].ident, "ending_x") == 0) {
        if (s) {
          s->ending_x = tokens[i + 2].val;
        }
      } else if (strcmp(tokens[i].ident, "ending_y") == 0) {
        if (s) {
          s->ending_y = tokens[i + 2].val;
        }
      } else if (strcmp(tokens[i].ident, "sfx_on") == 0) {
        if (c) {
          c->sfx_on = tokens[i + 2].val != 0;
        }
      } else if (strcmp(tokens[i].ident, "hud_on") == 0) {
        if (c) {
          c->hud_on = tokens[i + 2].val != 0;
        }
      } else if (strcmp(tokens[i].ident, "music_on") == 0) {
        if (c) {
          c->music_on = tokens[i + 2].val != 0;
        }
      } else if (strcmp(tokens[i].ident, "death_menu") == 0) {
        if (c) {
          c->death_menu = tokens[i + 2].val != 0;
        }
      } else {
        fprintf(stderr, "Unknown identifier '%s'\n", tokens[i].ident);
      }
      i += 2;
    }
  }
  return true;
}

// Reads a file of "identifier: value" lines, the values are either
// stored in the save or in the settings of the game
static bool parse_file(const char *path, Save *s, Config *c) {
  FILE *fp = fopen(path, "r");
  if (!fp) {
    fprintf(stderr, "Could not open file\n");
    return false;
  }

  char line_buf[4096];
  Token tokens[MAX_TOKENS] = {0};

  for (size_t i = 0; fgets(line_buf, sizeof(line_buf), fp); ++i) {
    if (!tokenise_line(line_buf, tokens, i)) {
      fclose(fp);
      return false;
    }
    if (!parse_line(tokens, s, c)) {
      fclose(fp);
      return false;
    }

    memset(tokens, 0, sizeof(Token) * MAX_TOKENS);
  }
  fclose(fp);
  return true;
}

bool load_save_from_file(Save *s, const char *path) {
  if (!s || !path) {
    fprintf(stderr, "load_save_from_file: save and path are required\n");
    return false;
  }
  s->coins = 0;
  s->current_level = 0;
  s->ending_x = 0;
  s->ending_y = 0;
  s->double_jump_unlocked = false;
  s->finished = false;
  return parse_file(path, s, NULL);
}

bool load_settings(Config *c, const char *path) {
  return parse_file(path, NULL, c);
}
bool save_progress(Save s) {
  char save_path[32];
  switch (s.slot) {
    case 1:
      strcpy(save_path, "saves/slot_one.sav");
      break;
    case 2:
      strcpy(save_path, "saves/slot_two.sav");
      break;
    case 3:
      strcpy(save_path, "saves/slot_three.sav");
      break;
    default:
      fprintf(stderr, "Bad value for save_slot\n");
      return false;
  }
  FILE *fp = fopen(save_path, "w");
  if (!fp) {
    fprintf(stderr, "Can't open file\n");
    return false;
  }
  bool write_ok =
    fprintf(fp, "coins: %d\n", s.coins) >= 0
    && fprintf(fp, "current_level: %d\n", s.current_level) >= 0
    && fprintf(fp,
               "double_jump_unlocked: %d\n",
               s.double_jump_unlocked ? 1 : 0)
         >= 0
    && fprintf(fp, "finished: %d\n", s.finished ? 1 : 0) >= 0
    && fprintf(fp, "ending_x: %d\n", s.ending_x) >= 0
    && fprintf(fp, "ending_y: %d\n", s.ending_y) >= 0;
  if (fclose(fp) != 0)
    write_ok = false;
  if (!write_ok) {
    fprintf(stderr, "Could not finish writing save file '%s'\n", save_path);
    return false;
  }
  return true;
}
bool save_settings(Config c, const char *path) {
  FILE *fp = fopen(path, "w");
  if (!fp) {
    fprintf(stderr, "Can't open file\n");
    return false;
  }
  fprintf(fp, "sfx_on: %d\n", c.sfx_on ? 1 : 0);
  fprintf(fp, "hud_on: %d\n", c.hud_on ? 1 : 0);
  fprintf(fp, "music_on: %d\n", c.music_on ? 1 : 0);
  fprintf(fp, "death_menu: %d\n", c.death_menu ? 1 : 0);
  fclose(fp);
  return true;
}
