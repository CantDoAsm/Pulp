#include "asset.h"
#include "shader.h"

#include <raylib.h>
void init_grass_shader(GrassShader *shader) {
  shader->shader = LoadShader(ASSET("/shaders/grass.vert"),
                              ASSET("shaders/grass.frag"));

  shader->time_loc = GetShaderLocation(shader->shader, "time");
  shader->str_loc =
    GetShaderLocation(shader->shader, "wind_strength");
  shader->speed_loc = GetShaderLocation(shader->shader, "wind_speed");
  shader->freq_loc =
    GetShaderLocation(shader->shader, "wind_frequency");
  shader->frequency = 0.08f;
  shader->strength = 1.5f;
  shader->speed = 2.0f;
  shader->time = 0;
}
void update_grass_shader(GrassShader *shader, float dt) {
  shader->time += dt;
  SetShaderValue(shader->shader,
                 shader->time_loc,
                 &shader->time,
                 SHADER_UNIFORM_FLOAT);
  SetShaderValue(shader->shader,
                 shader->str_loc,
                 &shader->strength,
                 SHADER_UNIFORM_FLOAT);
  SetShaderValue(shader->shader,
                 shader->speed_loc,
                 &shader->speed,
                 SHADER_UNIFORM_FLOAT);
  SetShaderValue(shader->shader,
                 shader->freq_loc,
                 &shader->frequency,
                 SHADER_UNIFORM_FLOAT);
}
