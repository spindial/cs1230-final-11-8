#version 330 core

in vec4 color;
in vec3 uvattr;
in vec3 localpos;

out vec4 fragColor;

uniform bool mist;
uniform bool snow;
uniform bool confetti;

void main() {
    float alpha = 1.0;
    if (!confetti) {
        float dist = length(localpos.xy);
        float radius = 0.5;
        float fade = 0.5;
        alpha = 1.0 - smoothstep(radius - fade, radius, dist);
        // for mist
        if (mist) alpha = min(alpha, 0.05);
    }

    // premultiply for blending
    if (snow) fragColor = vec4(alpha);
    else fragColor = vec4(color.rgb * alpha, alpha);
}
