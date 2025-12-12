#include "cylinder.h"

void Cylinder::updateParams(int param1, int param2) {
    m_vertexData = std::vector<float>();
    if (param2 < 3) m_param2 = 3;
    else m_param2 = param2;
    m_param1 = param1;
    setVertexData();
}

void Cylinder::makeCapTile(glm::vec3 vert1,
                           glm::vec3 vert2,
                           glm::vec3 vert3,
                           bool topCap) {
    glm::vec3 normal(0, -1, 0);
    if (topCap) {
        normal = glm::vec3(0, 1, 0);
        insertVec3(m_vertexData, vert3);
        insertVec3(m_vertexData, normal);
        insertVec3(m_vertexData, vert2);
        insertVec3(m_vertexData, normal);
        insertVec3(m_vertexData, vert1);
        insertVec3(m_vertexData, normal);
    } else {
        // reverse vertex order for backface culling
        insertVec3(m_vertexData, vert1);
        insertVec3(m_vertexData, normal);
        insertVec3(m_vertexData, vert2);
        insertVec3(m_vertexData, normal);
        insertVec3(m_vertexData, vert3);
        insertVec3(m_vertexData, normal);
    }
}

void Cylinder::makeCapSlice(float currentTheta, float nextTheta, bool topCap) {
    float r = 0.5f;
    float y = -0.5f;
    if (topCap) y = 0.5f;

    for (int i = 0; i < m_param1; i++) {
        float innerR = r * (float(i) / m_param1);
        float outerR = r * (float(i + 1) / m_param1);

        // Compute the four corners of each ring tile
        glm::vec3 innerCurr(innerR * glm::cos(currentTheta), y, innerR * glm::sin(currentTheta));
        glm::vec3 innerNext(innerR * glm::cos(nextTheta), y, innerR * glm::sin(nextTheta));
        glm::vec3 outerCurr(outerR * glm::cos(currentTheta), y, outerR * glm::sin(currentTheta));
        glm::vec3 outerNext(outerR * glm::cos(nextTheta), y, outerR * glm::sin(nextTheta));

        // Each ring section becomes a tile
        makeCapTile(innerCurr, outerCurr, outerNext, topCap);
        makeCapTile(innerCurr, outerNext, innerNext, topCap);
    }
}

void Cylinder::makeHeightTile(glm::vec3 vert1,
                             glm::vec3 vert2,
                             glm::vec3 vert3) {

    insertVec3(m_vertexData, vert1);
    insertVec3(m_vertexData, glm::normalize(glm::vec3(vert1[0], 0, vert1[2])));
    insertVec3(m_vertexData, vert2);
    insertVec3(m_vertexData, glm::normalize(glm::vec3(vert2[0], 0, vert2[2])));
    insertVec3(m_vertexData, vert3);
    insertVec3(m_vertexData, glm::normalize(glm::vec3(vert3[0], 0, vert3[2])));
}

void Cylinder::makeHeightSlice(float currentTheta, float nextTheta) {
    float r = 0.5f;
    float yBottom = -0.5f;
    float yTop = 0.5f;

    for (int i = 0; i < m_param1; i++) {
        // Fraction of height for each vertical step
        float y0 = yBottom + (yTop - yBottom) * (float(i) / m_param1);
        float y1 = yBottom + (yTop - yBottom) * (float(i + 1) / m_param1);

        // Compute 4 corners of the tile
        glm::vec3 v0(r * glm::cos(currentTheta), y0, r * glm::sin(currentTheta));
        glm::vec3 v1(r * glm::cos(currentTheta), y1, r * glm::sin(currentTheta));
        glm::vec3 v2(r * glm::cos(nextTheta),    y1, r * glm::sin(nextTheta));
        glm::vec3 v3(r * glm::cos(nextTheta),    y0, r * glm::sin(nextTheta));

        // Two triangles per tile
        makeHeightTile(v0, v1, v2);
        makeHeightTile(v0, v2, v3);
    }
}

void Cylinder::makeWedge(float currentTheta, float nextTheta) {
    makeCapSlice(currentTheta, nextTheta, true);
    makeCapSlice(currentTheta, nextTheta, false);
    makeHeightSlice(currentTheta, nextTheta);
}

void Cylinder::setVertexData() {
    // TODO for Project 5: Lights, Camera

    for (int i = 0; i < m_param2; i++) {
        float currTheta = 2 * M_PI * float(i) / float(m_param2);
        float nextTheta = 2 * M_PI * float(i + 1) / float(m_param2);

        makeWedge(currTheta, nextTheta);
    }
}

// Inserts a glm::vec3 into a vector of floats.
// This will come in handy if you want to take advantage of vectors to build your shape!
void Cylinder::insertVec3(std::vector<float> &data, glm::vec3 v) {
    data.push_back(v.x);
    data.push_back(v.y);
    data.push_back(v.z);
}
