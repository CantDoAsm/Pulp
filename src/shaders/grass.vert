#version 330

// raylib vertex attributes
in vec3 vertexPosition;
in vec2 vertexTexCoord;
in vec4 vertexColor;

// raylib uniforms
uniform mat4 mvp;

// Custom uniforms
uniform float time;
uniform float wind_strength;
uniform float wind_speed;
uniform float wind_frequency;

// Outputs to fragment shader
out vec2 fragTexCoord;
out vec4 fragColor;

void main()
{
    vec3 position = vertexPosition;

    // UV.y is usually:
    // 0.0 = top of texture
    // 1.0 = bottom of texture
    //
    // Convert it so that:
    // 0.0 = base
    // 1.0 = top
    float height = 1.0 - vertexTexCoord.y;

    // Make the wind vary across the grass texture.
    // vertexPosition.x creates horizontal variation.
    float wave = sin(
        time * wind_speed +
        vertexPosition.x * wind_frequency
    );

    // Add a second, faster and weaker motion for natural variation.
    float flutter = sin(
        time * wind_speed * 1.73 +
        vertexPosition.x * wind_frequency * 2.4
    ) * 0.25;

    float wind = wave + flutter;

    // Keep the bottom planted.
    // The upper vertices move more than the lower vertices.
    float bend = height * height;

    position.x += wind * wind_strength * bend;

    gl_Position = mvp * vec4(position, 1.0);

    fragTexCoord = vertexTexCoord;
    fragColor = vertexColor;
}
