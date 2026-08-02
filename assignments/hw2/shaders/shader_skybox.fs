#version 330 core
// TODO: define in/out and uniform variables.
out vec4 FragColor;

in vec3 TexCoords;

uniform samplerCube day_texture;
uniform samplerCube night_texture;

uniform float dayFactor;

void main()
{   
    // mix two texture
    FragColor = mix(texture(day_texture, TexCoords), texture(night_texture, TexCoords), dayFactor);
}
