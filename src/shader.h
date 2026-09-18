#ifndef SHADER_H
#define SHADER_H
#include <raylib.h>
typedef struct {
  // shader program
  Shader shader;
  // uniform locations
  int speed_loc;
  int time_loc;
  int freq_loc;
  int str_loc;
  // uniform values
  float time;
  float strength;
  float frequency;
  float speed;
} GrassShader;
void init_grass_shader(GrassShader *shader);
void update_grass_shader(GrassShader *shader, float dt);
#endif
