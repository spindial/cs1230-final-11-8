#version 330 core

// Task 4: declare a vec3 object-space position variable, using
//         the `layout` and `in` keywords.
layout(location = 0) in vec3 objPos;
layout(location = 1) in vec3 objNorm;

// passed to fragment shader
out vec3 worldPos;
out vec3 worldNorm;

uniform mat3 invTrans;
uniform mat4 modelMat;
uniform mat4 transMat;

void main() {
    // worldPos = mat3(modelMat) * objPos;
    vec4 worldPos4 = modelMat * vec4(objPos, 1.0);
    worldPos = worldPos4.xyz;

    // worldNorm = normalize(invTrans * objNorm);
    mat3 normalMatrix = transpose(inverse(mat3(modelMat)));
    worldNorm = normalize(normalMatrix * objNorm);

    gl_Position = transMat * vec4(objPos, 1.0);
}
