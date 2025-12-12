#include "cone.h"

void Cone::updateParams(int param1, int param2) {
    m_vertexData = std::vector<GLfloat>();
    if (param2 < 3) m_param2 = 3;
    else m_param2 = param2;
    m_param1 = param1;
    setVertexData();
}

void Cone::makeCapTile(glm::vec3 vert1,
                    glm::vec3 vert2,
                    glm::vec3 vert3) {
    insertVec3(m_vertexData, vert1);
    insertVec3(m_vertexData, glm::vec3(0, -1, 0));
    insertVec3(m_vertexData, vert2);
    insertVec3(m_vertexData, glm::vec3(0, -1, 0));
    insertVec3(m_vertexData, vert3);
    insertVec3(m_vertexData, glm::vec3(0, -1, 0));
}

void Cone::makeCapSlice(float currentTheta, float nextTheta){
    float r = 0.5f;
    for (int i = 0; i < m_param1; i++) {
        float innerR = r * (float(i) / m_param1);
        float outerR = r * (float(i + 1) / m_param1);

        // Compute the four corners of each ring tile
        glm::vec3 innerCurr(innerR * glm::cos(currentTheta), -0.5f, innerR * glm::sin(currentTheta));
        glm::vec3 innerNext(innerR * glm::cos(nextTheta),  -0.5f, innerR * glm::sin(nextTheta));
        glm::vec3 outerCurr(outerR * glm::cos(currentTheta), -0.5f, outerR * glm::sin(currentTheta));
        glm::vec3 outerNext(outerR * glm::cos(nextTheta),  -0.5f, outerR * glm::sin(nextTheta));

        // Each ring section becomes a tile
        makeCapTile(innerCurr, outerCurr, outerNext);
        makeCapTile(innerCurr, outerNext, innerNext);
    }
}

void Cone::makeSlopeTile(glm::vec3 vert1,
                         glm::vec3 vert2,
                         glm::vec3 vert3) {
    insertVec3(m_vertexData, vert1);
    insertVec3(m_vertexData, calcNorm(vert1));
    insertVec3(m_vertexData, vert2);

    if (vert2[1] == 0.5) {
        insertVec3(m_vertexData, glm::normalize(calcNorm(vert1) + calcNorm(vert3)));
    } else insertVec3(m_vertexData, calcNorm(vert2));

    insertVec3(m_vertexData, vert3);
    insertVec3(m_vertexData, calcNorm(vert3));
}

glm::vec3 Cone::calcNorm(glm::vec3& pt) {
    float xNorm = (2 * pt[0]);
    float yNorm = -(1.f/4.f) * (2.f * pt[1] - 1.f);
    float zNorm = (2 * pt[2]);

    return glm::normalize(glm::vec3{ xNorm, yNorm, zNorm });
}

void Cone::makeSlopeSlice(float currentTheta, float nextTheta){
    // Task 9: create a single sloped face using your make
    //         tile function(s)
    // Note: think about how param 1 comes into play here!
    float r = 0.5f;
    float yBottom = -0.5f;
    float yTop = 0.5f;

    for (int i = 0; i < m_param1; i++) {
        // Fraction of height for each vertical step
        float y0 = yBottom + (yTop - yBottom) * (float(i) / m_param1);
        float y1 = yBottom + (yTop - yBottom) * (float(i + 1) / m_param1);

        // Linearly shrink radius as we go up (cone shape)
        float r0 = r * (1.0f - (float(i) / m_param1));
        float r1 = r * (1.0f - (float(i + 1) / m_param1));

        // Compute 4 corners of the tile
        glm::vec3 v0(r0 * glm::cos(currentTheta), y0, r0 * glm::sin(currentTheta));
        glm::vec3 v1(r1 * glm::cos(currentTheta), y1, r1 * glm::sin(currentTheta));
        glm::vec3 v2(r1 * glm::cos(nextTheta),    y1, r1 * glm::sin(nextTheta));
        glm::vec3 v3(r0 * glm::cos(nextTheta),    y0, r0 * glm::sin(nextTheta));

        // Two triangles per tile
        makeSlopeTile(v0, v1, v2);
        makeSlopeTile(v0, v2, v3);
    }
}

void Cone::makeWedge(float currentTheta, float nextTheta) {
    makeSlopeSlice(currentTheta, nextTheta);
    makeCapSlice(currentTheta, nextTheta);
}

void Cone::setVertexData() {
    for (int i = 0; i < m_param2; i++) {
        float currTheta = 2 * M_PI * float(i) / float(m_param2);
        float nextTheta = 2 * M_PI * float(i + 1) / float(m_param2);

        makeWedge(currTheta, nextTheta);
    }
}

// Inserts a glm::vec3 into a vector of floats.
void Cone::insertVec3(std::vector<float> &data, glm::vec3 v) {
    data.push_back(v.x);
    data.push_back(v.y);
    data.push_back(v.z);
}
