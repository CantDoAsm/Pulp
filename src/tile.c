#include "tile.h"

#include <raylib.h>
#include <stdint.h>  // SIZE_MAX
#include <stdlib.h>
#include <string.h>
#define TILE_EMPTY -1
#define MIN_VER 1
#define CUR_VER 2
/*
 * rawmap versions
 * RAWMAP 1 added tiles and tile layers with vesrion & metadata
 * RAWMAP 2 added object support
 */
static bool
read_map_header(FILE *in_file, Map *map, const char *path) {
  char magic_number[16] = {0};

  if (fscanf(in_file, "%15s %d", magic_number, &map->ver) != 2) {
    fprintf(
      stderr, "error: failed to read map header from %s\n", path);
    return false;
  }
  if (map->ver < MIN_VER || map->ver > CUR_VER) {
    fprintf(stderr,
            "error: unsupported version %d (supported versions are "
            "%d-%d)\n",
            map->ver,
            MIN_VER,
            CUR_VER);
    return false;
  }
  if (strncmp(magic_number, MAG_NUM, 6) != 0) {
    fprintf(stderr, "error: invalid map file format: %s\n", path);
    return false;
  }
  if (fscanf(in_file,
             "%zu %zu %zu %zu",
             &map->width,
             &map->height,
             &map->layer_count,
             &map->tiles_per_row)
      != 4) {
    fprintf(
      stderr, "error: failed to read map metadata from %s\n", path);
    return false;
  }
  if (map->width == 0 || map->height == 0 || map->layer_count == 0
      || map->tiles_per_row == 0) {
    fprintf(stderr, "error: invalid map metadata in %s\n", path);
    return false;
  }
  return true;
}

static bool
read_map_tiles(FILE *in_file, Map *map, const char *path) {
  if (map->width > SIZE_MAX / map->height) {
    fprintf(stderr, "error: map dimensions overflow in %s\n", path);
    return false;
  }
  size_t tile_count = map->width * map->height;
  if (tile_count > SIZE_MAX / map->layer_count) {
    fprintf(stderr, "error: map dimensions overflow in %s\n", path);
    return false;
  }
  tile_count *= map->layer_count;

  map->tiles = calloc(tile_count, sizeof(Tile));
  if (!map->tiles) {
    fprintf(
      stderr, "%s:%d: allocation failure\n", __FILE__, __LINE__);
    return false;
  }

  for (size_t layer = 0; layer < map->layer_count; ++layer) {
    for (size_t index = 0; index < map->width * map->height;
         ++index) {
      int current_tile;
      if (fscanf(in_file, "%d", &current_tile) != 1) {
        fprintf(stderr,
                "error: failed to read tile data at layer %zu index "
                "%zu in %s\n",
                layer,
                index,
                path);
        return false;
      }
      size_t tile_index = layer * map->width * map->height + index;
      if (current_tile == TILE_EMPTY) {
        map->tiles[tile_index].layer = LR_EMPTY;
        continue;
      }

      int tiles_per_row = (int)map->tiles_per_row;
      map->tiles[tile_index] = (Tile){
        .dest =
          (Rectangle){.x = (float)(index % map->width) * SPR_SIZE,
                      .y = (float)(index / map->width) * SPR_SIZE,
                      .width = SPR_SIZE,
                      .height = SPR_SIZE},
        .src =
          (Rectangle){
            .x = (float)((current_tile % tiles_per_row) * SPR_SIZE),
            .y = (float)((current_tile / tiles_per_row) * SPR_SIZE),
            .width = SPR_SIZE,
            .height = SPR_SIZE},
        .layer = layer};
    }
  }
  return true;
}
static bool read_objects_metadata(
  FILE *in_file,
  mapobj_t *type,
  int *src,
  float *x,
  float *y,
  float *object_w,
  float *object_h,
  size_t *msg_len
) {
    if (fscanf(in_file,
               " %d %d %f %f %f %f %zu",
               type,
               src,
               x,
               y,
               object_w,
               object_h,
               msg_len)
        != 7) {
      return false;
    }
    return true;
}
static bool
read_map_objects(FILE *in_file, Map *map, const char *path) {
  if (fscanf(in_file, "%zu", &map->object_count) != 1) {
    fprintf(
      stderr, "error: failed to read object count in %s\n", path);
    return false;
  }
  map->objects = calloc(map->object_count, sizeof(MapObj));
  if (!map->objects && map->object_count > 0) {
    fprintf(stderr, "%s:%d allocation failure\n", __FILE__, __LINE__);
    return false;
  }

  for (size_t i = 0; i < map->object_count; ++i) {
    int src;
    mapobj_t type;
    float x, y, object_width, object_height;
    size_t msg_len;

    if (!read_objects_metadata(in_file, &type, &src, &x, &y, &object_width, &object_height, &msg_len)) {
      perror( "failed to read objects metadata");
      return false;
    }
    switch (type) {
      case MO_SIGN: {
        int c = fgetc(in_file);
        while (c != '\n' && c != EOF)
          c = fgetc(in_file);

        char *message = NULL;
        if (msg_len > 0) {
          message = malloc(msg_len + 1);
          if (!message) {
            fprintf(stderr,
                    "%s:%d allocation failure\n",
                    __FILE__,
                    __LINE__);
            return false;
          }
          if (fread(message, 1, msg_len, in_file) != msg_len) {
            fprintf(
              stderr,
              "error: failed to read object %zu message in %s\n",
              i,
              path);
            free(message);
            return false;
          }
          message[msg_len] = '\0';
        }

        c = fgetc(in_file);
        while (c != '\n' && c != EOF)
          c = fgetc(in_file);

        Rectangle src_rec = {0};
        if (src >= 0) {
          src_rec = (Rectangle){
            .x = (float)(src % (int)map->tiles_per_row) * SPR_SIZE,
            .y = (float)(src / (int)map->tiles_per_row) * SPR_SIZE,
            .width = SPR_SIZE,
            .height = SPR_SIZE};
        }
        map->objects[i] =
          (MapObj){.type = MO_SIGN,
                   .src = src,
                   .src_rec = src_rec,
                   .dest = (Rectangle){.x = x,
                                       .y = y,
                                       .width = object_width,
                                       .height = object_height},
                   .Sign.message = message};
      }
      case MO_PLATFORM: {
        // TODO: read platform object data
        Rectangle src_rec = {0};
        Vector2 point_a, point_b;
        float speed_a_b;
        float speed_b_a;
        // Booleans in C are ints with disguise
        int moving_a_b;
        if (src >= 0) {
          src_rec = (Rectangle){
            .x = (float)(src % (int)map->tiles_per_row) * SPR_SIZE,
            .y = (float)((float)src / (int)map->tiles_per_row) * SPR_SIZE,
            .width = SPR_SIZE,
            .height = SPR_SIZE
          };
        }
        if (fscanf(in_file, "(%f, %f) (%f, %f) %f %f %d",
        &point_a.x,
        &point_a.y,
        &point_b.x,
        &point_b.y,
        &speed_a_b,
        &speed_b_a,
        &moving_a_b
        ) != 7){
          perror("could not read moving platform data!");
          return false;
        }
        map->objects[i] = (MapObj){
          .type = MO_PLATFORM,
          .src = src,
          .src_rec = src_rec,
          .dest = (Rectangle){
            .x = x,
            .y = y,
            .width = object_width,
            .height = object_height
          },
          .Platform.point_a = point_a,
          .Platform.point_b = point_b,
          .Platform.moving_a_to_b = moving_a_b,
          .Platform.speed_a_to_b = speed_a_b,
          .Platform.speed_b_to_a = speed_b_a
        };
      }
    }
  }

  return true;
}

Map *load_map_from_file(const char *path) {
  Map *map = calloc(1, sizeof(Map));
  FILE *in_file = NULL;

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
  if (!read_map_header(in_file, map, path)
      || !read_map_tiles(in_file, map, path)
      || (map->ver >= 2 && !read_map_objects(in_file, map, path))) {
    fclose(in_file);
    free_map(map);
    return NULL;
  }
  fclose(in_file);
  return map;
}
void free_map(Map *map) {
  if (!map)
    return;
  for (size_t i = 0; i < map->object_count; ++i) {
    free(map->objects[i].Sign.message);
  }
  free(map->objects);
  free(map->tiles);
  free(map);
}
void draw_all_tiles(Map *map, Texture2D texture) {
  for (size_t i = 0;
       i < (map->width * map->height) * map->layer_count;
       ++i) {
    Tile current_tile = map->tiles[i];
    if (current_tile.layer != LR_EMPTY
        && current_tile.layer != LR_PLANTS)
      DrawTexturePro(texture,
                     current_tile.src,
                     current_tile.dest,
                     (Vector2){0, 0},
                     0,
                     WHITE);
  }
  for (size_t i = 0; i < map->object_count; ++i) {
    MapObj current_obj = map->objects[i];
    if (map->objects[i].dest.width > 0) {
      DrawTexturePro(texture,
                     current_obj.src_rec,
                     current_obj.dest,
                     (Vector2){0, 0},
                     0,
                     WHITE);
    }
  }
}
