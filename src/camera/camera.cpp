#include "camera.h"
#include <glm/gtx/transform.hpp>

glm::mat4 Camera::getViewMatrix() const {
    glm::vec3 upNorm = glm::normalize(glm::vec3(up));
    glm::mat4 t = glm::translate(glm::vec3(-position[0], -position[1], -position[2]));
    glm::vec3 w = -glm::normalize(glm::vec3(look[0], look[1], look[2]));
    glm::vec3 v = glm::normalize(upNorm - glm::dot(upNorm, w) * w);
    glm::vec3 u = glm::cross(v, w);
    glm::mat4 r = glm::mat4(
        glm::vec4(u[0], v[0], w[0], 0),
        glm::vec4(u[1], v[1], w[1], 0),
        glm::vec4(u[2], v[2], w[2], 0),
        glm::vec4(0, 0, 0, 1));
    return r * t;
}

glm::vec4 Camera::getPosition() const {
    return glm::vec4(position[0], position[1], position[2], 1);
}

void Camera::updatePosition(float increment, int dimension) {
    look = glm::normalize(look);
    glm::vec3 perp = glm::normalize(glm::cross(glm::vec3(look), glm::vec3(up)));
    switch (dimension) {
    case 0: // direction of look
        for (int i = 0; i < 3; i++) {
            position[i] += look[i] * increment;
        }
        break;
    case 1: // perpendicular to look and up
        for (int i = 0; i < 3; i++) {
            position[i] += perp[i] * increment;
        }
        break;
    case 2: // world y
        position.y += increment;
        break;
    }
}


glm::mat4 Camera::updateOrbitCamera(float deltaTime,
                                    float radius,
                                    float orbitSpeed,
                                    float elevation,
                                    const glm::vec3& target)
{
    static float theta = 0.0f;
    theta += orbitSpeed * deltaTime;
    float phi = glm::radians(elevation);

    // compute orbit coordinates (XZ plane, Y fixed)
    float camX = target.x + radius * cos(theta) * cos(phi);
    float camY = target.y + radius * sin(phi);
    float camZ = target.z + radius * sin(theta) * cos(phi);

    position = glm::vec4(camX, camY, camZ, 1);
    look = glm::vec4(glm::normalize(target - glm::vec3(position)),0);

    // return the view matrix
    return glm::lookAt(glm::vec3(position), target, glm::vec3(0.0f, 1.0f, 0.0f));
}


void Camera::rotateCamera(float deltaX, float deltaY) {
    glm::vec3 xAxis = glm::vec3(0,1,0);
    float cosX = cos(deltaX);
    float sinX = sin(deltaX);

    glm::mat4 rotateX(1.0f);
    rotateX[0][0] = cosX + xAxis.x * xAxis.x * (1-cosX);
    rotateX[1][0] = xAxis.x * xAxis.y * (1-cosX) + xAxis.z * sinX;
    rotateX[2][0] = xAxis.x * xAxis.z * (1-cosX) - xAxis.y * sinX;

    rotateX[0][1] = xAxis.x * xAxis.y * (1-cosX) - xAxis.z * sinX;
    rotateX[1][1] = cosX + xAxis.y * xAxis.y * (1-cosX);
    rotateX[2][1] = xAxis.y * xAxis.z * (1-cosX) + xAxis.x * sinX;

    rotateX[0][2] = xAxis.x * xAxis.z * (1-cosX) + xAxis.y * sinX;
    rotateX[1][2] = xAxis.y * xAxis.z * (1-cosX) - xAxis.x * sinX;
    rotateX[2][2] = cosX + xAxis.z * xAxis.z * (1-cosX);

    glm::vec3 yAxis = glm::normalize(glm::cross(glm::vec3(look), glm::vec3(up)));
    float cosY = cos(deltaY);
    float sinY = sin(deltaY);

    glm::mat4 rotateY(1.0f);
    rotateY[0][0] = cosY + yAxis.x * yAxis.x * (1-cosY);
    rotateY[1][0] = yAxis.x * yAxis.y * (1-cosY) + yAxis.z * sinY;
    rotateY[2][0] = yAxis.x * yAxis.z * (1-cosY) - yAxis.y * sinY;

    rotateY[0][1] = yAxis.x * yAxis.y * (1-cosY) - yAxis.z * sinY;
    rotateY[1][1] = cosY + yAxis.y * yAxis.y * (1-cosY);
    rotateY[2][1] = yAxis.y * yAxis.z * (1-cosY) + yAxis.x * sinY;

    rotateY[0][2] = yAxis.x * yAxis.z * (1-cosY) + yAxis.y * sinY;
    rotateY[1][2] = yAxis.y * yAxis.z * (1-cosY) - yAxis.x * sinY;
    rotateY[2][2] = cosY + yAxis.z * yAxis.z * (1-cosY);

    glm::mat4 rotation = rotateY * rotateX;
    look = glm::normalize(rotation * look);

    // to prevent drifting
    glm::vec3 right = glm::normalize(glm::cross(glm::vec3(look), xAxis));
    up = glm::normalize(glm::vec4(glm::cross(right, glm::vec3(look)), 0.0));
}

glm::mat4 Camera::getProjectionMatrix(float far, float near, float width, float height) const {
    float yScale = 1.f / (far * tan(heightAngle / 2.0));
    float widthAngle = 2.0 * atan(width / height * tan(heightAngle / 2.0));
    float xScale = 1.f / (far * tan(widthAngle / 2.0));
    glm::mat4 scale = glm::mat4(
        glm::vec4(xScale, 0, 0, 0),
        glm::vec4(0, yScale, 0, 0),
        glm::vec4(0, 0, 1.f/far, 0),
        glm::vec4(0, 0, 0, 1));

    float c = -(near / far);
    glm::mat4 unhinge = glm::mat4(
        glm::vec4(1, 0, 0, 0),
        glm::vec4(0, 1, 0, 0),
        glm::vec4(0, 0, 1/(1 + c), -1),
        glm::vec4(0, 0, (-c)/(1 + c), 0));

    glm::mat4 openGLSpace = glm::mat4(
        glm::vec4(1, 0, 0, 0),
        glm::vec4(0, 1, 0, 0),
        glm::vec4(0, 0, -2, 0),
        glm::vec4(0, 0, -1, 1));

    return openGLSpace * unhinge * scale;
}


