#version 330 core

in vec2 uvcoord;

uniform sampler2D tex;
uniform sampler3D lut;

uniform vec3 scale;
uniform vec3 offset;

uniform bool invert;
uniform bool grade;

out vec4 fragColor;

void main()
{
    fragColor = texture(tex, uvcoord);
    if (grade) {
        fragColor = texture(lut, scale * fragColor.rgb + offset);
    }

    if (invert) {
        fragColor.r = 1.0 - fragColor.r;
        fragColor.g = 1.0 - fragColor.g;
        fragColor.b = 1.0 - fragColor.b;
    }
}
