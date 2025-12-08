#version 330 core

layout (location = 0) in vec3 billboard_vert; // e.g., corners of a quad (-0.5 -> 0.5)
layout (location = 1) in vec4 particle_pos; // xyz = world center, w = size
layout (location = 2) in vec4 particle_color; // normalized from UBYTE

uniform mat4 viewMat;
uniform mat4 projMat;

out vec4 color;
out vec3 uvattr;
out vec3 localpos;

void main()
{
    vec3 worldCenter = particle_pos.xyz;
    float size = particle_pos.w;

    // Billboard direction basis from view matrix (camera)
    vec3 right = vec3(viewMat[0][0], viewMat[1][0], viewMat[2][0]);
    vec3 up    = vec3(viewMat[0][1], viewMat[1][1], viewMat[2][1]);

    // shift is in object space of billboard
    vec3 billboardOffset =
        right * (billboard_vert.x * size) +
        up    * (billboard_vert.y * size);

    vec3 worldPos = worldCenter + billboardOffset;

    gl_Position = projMat * viewMat * vec4(worldPos, 1.0);

    localpos = billboard_vert;
    color = particle_color;
}
