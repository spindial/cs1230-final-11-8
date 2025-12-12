#pragma once

#include <vector>
#include <glm/glm.hpp>
#include <GL/glew.h>

class Cone
{
public:
    void updateParams(int param1, int param2);
    std::vector<GLfloat> getData() { return m_vertexData; }

private:
    void insertVec3(std::vector<float> &data, glm::vec3 v);
    void setVertexData();
    void makeCapSlice(float currentTheta, float nextTheta);
    void makeCapTile(glm::vec3 vert1,
                     glm::vec3 vert2,
                     glm::vec3 vert3);
    void makeSlopeSlice(float currentTheta, float nextTheta);
    void makeSlopeTile(glm::vec3 vert1,
                       glm::vec3 vert2,
                       glm::vec3 vert3);
    glm::vec3 calcNorm(glm::vec3& pt);
    void makeWedge(float currentTheta, float nextTheta);

    std::vector<GLfloat> m_vertexData;
    int m_param1;
    int m_param2;
    float m_radius = 0.5;
};
