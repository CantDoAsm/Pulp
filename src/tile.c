#include "tile.h"
#include <raylib.h>
#include <stdlib.h>
#include <string.h>
#define TILE_EMPTY -1
#define READ_FAILURE                                                           \
  do {                                                                         \
    perror("unable to read file");                                             \
    free(map);                                                                 \
    return NULL;                                                               \
  } while (0)
Map *load_map_from_file(const char *path) {
  // Initalise
  Map *map = calloc(1, sizeof(Map));
  if (!map) {
    fprintf(stderr, "%s:%d: calloc failed\n", __FILE__, __LINE__);
    return NULL;
  }
  FILE *in_file = fopen(path, "r");
  if(!in_file){
    READ_FAILURE;
  }
  char magic_number[16] = {0};
  // Read magic number, version and metadata
  if (fscanf(in_file, "%6s %d", magic_number, &map->ver) != 2) {
    READ_FAILURE;
  }
  if (strncmp(magic_number, MAG_NUM, 6) != 0) {
    fprintf(stderr, "error: invalid map file format\n");
    free(map);
    return NULL;
  }
  if (fscanf(in_file, "%zu %zu %zu %zu", &map->width, &map->height,
             &map->layer_count, &map->tiles_per_row) != 4) {
    READ_FAILURE;
  }
  // Load tiles
  size_t tile_count = (map->width * map->height) * map->layer_count;
  map->tiles = calloc(tile_count, sizeof(Tile));
  if (!map->tiles) {
    fprintf(stderr, "%s:%d: allocation failure", __FILE__, __LINE__);
    free(map);
    return NULL;
  }
  for (size_t i = 0; i < map->layer_count; ++i) {
    for (size_t j = 0; j < map->width * map->height; ++j) {
      int current_tile;
      if (!fscanf(in_file, "%d", &current_tile)) {
        free(map->tiles);
        READ_FAILURE;
      }
      if (current_tile == TILE_EMPTY) {
        map->tiles[i * map->width * map->height + j].layer = LR_EMPTY;
        continue;
      }
      map->tiles[i * map->width * map->height + j] = (Tile){
          .dest =
              (Rectangle){
                  .x = (float)(j % map->width) * SPR_SIZE,
                  .y = (float)(j / map->width) * SPR_SIZE,
                  .width = SPR_SIZE,
                  .height = SPR_SIZE,
              },
          .src =
              (Rectangle){
                  .x = (float)(current_tile % (int)map->tiles_per_row
                  * SPR_SIZE),
                  .y = (float)(current_tile / (int)map->tiles_per_row
                  * SPR_SIZE),
                  .width = SPR_SIZE,
                  .height = SPR_SIZE,

              },
          .layer = i};
    }
  }
  fclose(in_file);
  return map;
}
size_t count_layer_instances(layer_t layer, Map *m){
  size_t instances = 0;
  for(size_t i = 0; i < (m->width * m->height) * m->layer_count; ++i){
    if(m->tiles[i].layer == layer){
      instances++;
    }
  }
  return instances;
}
inline void free_map(Map *map) {
  free(map->tiles);
  free(map);
}
void draw_all_tiles(Map *map, Texture2D texture) {
  for (size_t i = 0; i < (map->width * map->height) * map->layer_count; ++i) {
    Tile current_tile = map->tiles[i];
    if (current_tile.layer != LR_EMPTY)DrawTexturePro(texture, current_tile.src, current_tile.dest,
                   (Vector2){0, 0}, 0, WHITE);
  }
}
