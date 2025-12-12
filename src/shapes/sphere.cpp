#include "sphere.h"
#include "math.h"

void Sphere::updateParams(int param1, int param2) {
    m_vertexData = std::vector<float>();
    if (param1 < 2) m_param1 = 2;
    else m_param1 = param1;
    if (param2 < 3) m_param2 = 3;
    else m_param2 = param2;

    setVertexData();
}

void Sphere::makeTile(glm::vec3 topLeft,
                      glm::vec3 topRight,
                      glm::vec3 bottomLeft,
                      glm::vec3 bottomRight) {
    insertVec3(m_vertexData, topLeft);
    insertVec3(m_vertexData, glm::normalize(topLeft));
    insertVec3(m_vertexData, bottomLeft);
    insertVec3(m_vertexData, glm::normalize(bottomLeft));
    insertVec3(m_vertexData, bottomRight);
    insertVec3(m_vertexData, glm::normalize(bottomRight));
    insertVec3(m_vertexData, topLeft);
    insertVec3(m_vertexData, glm::normalize(topLeft));
    insertVec3(m_vertexData, bottomRight);
    insertVec3(m_vertexData, glm::normalize(bottomRight));
    insertVec3(m_vertexData, topRight);
    insertVec3(m_vertexData, glm::normalize(topRight));
}

void Sphere::makeWedge(float currentTheta, float nextTheta) {
    float r = 0.5f;

    for (int i = 0; i < m_param1; i++) {
        float currentPhi = M_PI * float(i) / float(m_param1);
        float nextPhi    = M_PI * float(i + 1) / float(m_param1);

        makeTile(
            glm::vec3(r * glm::sin(currentPhi) * glm::cos(currentTheta),
                      r * glm::cos(currentPhi),
                      -r * glm::sin(currentPhi) * glm::sin(currentTheta)),
            glm::vec3(r * glm::sin(currentPhi) * glm::cos(nextTheta),
                      r * glm::cos(currentPhi),
                      -r * glm::sin(currentPhi) * glm::sin(nextTheta)),
            glm::vec3(r * glm::sin(nextPhi) * glm::cos(currentTheta),
                      r * glm::cos(nextPhi),
                      -r * glm::sin(nextPhi) * glm::sin(currentTheta)),
            glm::vec3(r * glm::sin(nextPhi) * glm::cos(nextTheta),
                      r * glm::cos(nextPhi),
                      -r * glm::sin(nextPhi) * glm::sin(nextTheta))
            );
    }
}

void Sphere::makeSphere() {
    for (int j = 0; j < m_param2; j++) {
        float currentTheta = 2.f * M_PI * float(j) / float(m_param2);
        float nextTheta    = 2.f * M_PI * float(j + 1) / float(m_param2);
        makeWedge(currentTheta, nextTheta);
    }
}

void Sphere::setVertexData() {
    makeSphere();
}

// Inserts a glm::vec3 into a vector of floats.
void Sphere::insertVec3(std::vector<float> &data, glm::vec3 v) {
    data.push_back(v.x);
    data.push_back(v.y);
    data.push_back(v.z);
}
