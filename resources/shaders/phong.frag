#version 330 core

// received from vertex shader
in vec3 worldPos;
in vec3 worldNorm;

out vec4 fragColor;

uniform vec3 cameraPos;

uniform float g_amb;
uniform float g_diff;
uniform float g_spec;

uniform vec3 mat_amb;
uniform vec3 mat_diff;
uniform vec3 mat_spec;
uniform float shininess;

#define LIGHT_DIRECTIONAL 0
#define LIGHT_POINT 1
#define LIGHT_SPOT 2

struct Light {
    int type;
    vec3 color;
    vec3 function;
    vec3 pos;
    vec3 dir;
    float angle;
    float penumbra;
};

uniform int lightCount;
uniform Light lights[8];
const float PI = 3.14159265;

void main() {
    vec3 N = normalize(worldNorm);
    vec3 V = normalize(cameraPos - worldPos);
    vec3 result = g_amb * mat_amb; // global ambient

    for (int i = 0; i < lightCount; i++) {
        Light light = lights[i];
        vec3 L;
        float attenuation = 1.0;

        // Light Direction
        if (light.type == 0) {
            L = normalize(-light.dir);
        }
        else if (light.type == 1) {
            L = normalize(light.pos - worldPos);

            float dist = length(light.pos - worldPos);
            attenuation = min(1.0, 1.0 / (light.function[0] + light.function[1] * dist + light.function[2] * dist * dist));
        }
        else if (light.type == 2) {
            L = normalize(light.pos - worldPos);
            float theta = acos(dot(normalize(light.dir), -L)) * (180.0 / PI);
            float cosOuter = light.angle * (180.0 / PI);
            float cosInner = (light.angle - light.penumbra) * (180.0 / PI);

            if (theta <= cosOuter) {
                float dist = length(light.pos - worldPos);
                attenuation = min(1.0, 1.0 / (light.function[0] + light.function[1] * dist + light.function[2] * dist * dist));
                float falloff = 0;
                if (theta > cosInner) {
                    falloff = -2 * pow((theta - cosInner)/(cosOuter - cosInner), 3) + 3 * pow((theta - cosInner)/(cosOuter - cosInner), 2);
                    attenuation *= (1 - falloff);
                }
            } else attenuation = 0;
        }

        // Diffuse
        float diff = max(dot(N, L), 0.0);
        vec3 diffuse = g_diff * mat_diff * diff;

        // Specular
        float spec = dot(2 * dot(L, N) * N - L, V);
        vec3 specular = vec3(0, 0, 0);
        if (spec > 0) specular = g_spec * mat_spec * pow(spec, shininess);

        // accumulate
        result += attenuation * light.color * (diffuse + specular);
    }

    fragColor = vec4(clamp(result, 0.0, 1.0), 1.0);
}
