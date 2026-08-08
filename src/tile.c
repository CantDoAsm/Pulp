#include "tile.h"
#include <raylib.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define TILE_EMPTY -1
Map *load_map_from_file(const char *path) {
  Map *map = calloc(1, sizeof(Map));
  FILE *in_file = NULL;
  size_t tile_count = 0;

  if (!map) {
    fprintf(stderr, "%s:%d: calloc failed\n", __FILE__, __LINE__);
    return NULL;
  }

  if (!path) {
    fprintf(stderr, "load_map_from_file: path is NULL\n");
    free(map);
    return NULL;
  }

  in_file = fopen(path, "r");
  if (!in_file) {
    perror(path);
    free(map);
    return NULL;
  }

  char magic_number[16] = {0};
  /* Read magic number and version */
  if (fscanf(in_file, "%15s %d", magic_number, &map->ver) != 2) {
    fprintf(stderr, "error: failed to read map header from %s\n", path);
    goto error;
  }
  if (strncmp(magic_number, MAG_NUM, 6) != 0) {
    fprintf(stderr, "error: invalid map file format: %s\n", path);
    goto error;
  }

  /* Read metadata */
  if (fscanf(in_file, "%zu %zu %zu %zu", &map->width, &map->height,
             &map->layer_count, &map->tiles_per_row) != 4) {
    fprintf(stderr, "error: failed to read map metadata from %s\n", path);
    goto error;
  }

  /* Validate metadata */
  if (map->width == 0 || map->height == 0 || map->layer_count == 0 ||
      map->tiles_per_row == 0) {
    fprintf(stderr, "error: invalid map metadata in %s\n", path);
    goto error;
  }

  /* Check overflow when computing tile_count = width * height * layer_count */
  size_t w = map->width;
  size_t h = map->height;
  size_t l = map->layer_count;
  if (w > SIZE_MAX / h) {
    fprintf(stderr, "error: map dimensions overflow in %s\n", path);
    goto error;
  }
  tile_count = w * h;
  if (tile_count > SIZE_MAX / l) {
    fprintf(stderr, "error: map dimensions overflow in %s\n", path);
    goto error;
  }
  tile_count *= l;

  map->tiles = calloc(tile_count, sizeof(Tile));
  if (!map->tiles) {
    fprintf(stderr, "%s:%d: allocation failure\n", __FILE__, __LINE__);
    goto error;
  }

  for (size_t i = 0; i < map->layer_count; ++i) {
    for (size_t j = 0; j < map->width * map->height; ++j) {
      int current_tile;
      if (fscanf(in_file, "%d", &current_tile) != 1) {
        fprintf(
            stderr,
            "error: failed to read tile data at layer %zu index %zu in %s\n", i,
            j, path);
        goto error_with_tiles;
      }
      if (current_tile == TILE_EMPTY) {
        map->tiles[i * map->width * map->height + j].layer = LR_EMPTY;
        continue;
      }

      int tiles_per_row = (int)map->tiles_per_row;
      map->tiles[i * map->width * map->height + j] = (Tile){
          .dest = (Rectangle){.x = (float)(j % map->width) * SPR_SIZE,
                              .y = (float)(j / map->width) * SPR_SIZE,
                              .width = SPR_SIZE,
                              .height = SPR_SIZE},
          .src =
              (Rectangle){
                  .x = (float)((current_tile % tiles_per_row) * SPR_SIZE),
                  .y = (float)((current_tile / tiles_per_row) * SPR_SIZE),
                  .width = SPR_SIZE,
                  .height = SPR_SIZE},
          .layer = i};
    }
  }

  fclose(in_file);
  return map;

error_with_tiles:
  free(map->tiles);
error:
  if (in_file)
    fclose(in_file);
  free(map);
  return NULL;
}
size_t count_layer_instances(layer_t layer, Map *m) {
  size_t instances = 0;
  for (size_t i = 0; i < (m->width * m->height) * m->layer_count; ++i) {
    if (m->tiles[i].layer == layer) {
      instances++;
    }
  }
  return 0;
}
size_t get_instance_index(layer_t layer, Map *m, size_t instance_index){
  size_t instances = 0;
    for (size_t i = 0; i < (m->width * m->height) * m->layer_count; ++i) {
    if (m->tiles[i].layer == layer) {
      ++instances;
      if (i == instance_index){
        return instances;
      }
    }
  }
  return 0;//zero means no instance found
}
void free_map(Map *map) {
  free(map->tiles);
  free(map);
}
void draw_all_tiles(Map *map, Texture2D texture) {
  for (size_t i = 0; i < (map->width * map->height) * map->layer_count; ++i) {
    Tile current_tile = map->tiles[i];
    if (current_tile.layer != LR_EMPTY)
      DrawTexturePro(texture, current_tile.src, current_tile.dest,
                     (Vector2){0, 0}, 0, WHITE);
  }
}
