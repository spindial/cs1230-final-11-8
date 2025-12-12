#pragma once

#include <glm/glm.hpp>

// A class representing a virtual camera.

class Camera
{
public:
    glm::vec4 position;
    glm::vec4 look;
    glm::vec4 up;
    float heightAngle;

    glm::mat4 getViewMatrix() const;
    glm::vec4 getPosition() const;
    void updatePosition(float increment, int dimension);
    void rotateCamera(float deltaX, float deltaY);
    glm::mat4 getProjectionMatrix(float far, float near, float width, float height) const;

    glm::mat4 updateOrbitCamera(float dt,
                                float radius,
                                float speed,
                                float elevation,
                                const glm::vec3& target);
};
