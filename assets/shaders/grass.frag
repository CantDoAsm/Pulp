#version 330

in vec2 fragTexCoord;
in vec4 fragColor;

uniform sampler2D texture0;
uniform vec4 colDiffuse;

out vec4 finalColor;

void main()
{
    vec4 color = texture(texture0, fragTexCoord)
               * fragColor
               * colDiffuse;

    // Useful for PNG grass with transparent background
    if (color.a < 0.1)
        discard;

    finalColor = color;
}
