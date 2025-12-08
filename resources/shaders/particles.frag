#version 330 core

in vec4 color;
in vec3 uvattr;
in vec3 localpos;

out vec4 fragColor;

void main()
{
    // fragColor = color;

    float dist = length(localpos.xy);
    float radius = 0.5;
    float fade = 0.5;
    float alpha = 1.0 - smoothstep(radius - fade, radius, dist);
    fragColor = vec4(color.rgb, color.a * alpha);
}
