#pragma once

#include <vector>
#include <glm/glm.hpp>
#include <GL/glew.h>

class Cylinder
{
public:
    void updateParams(int param1, int param2);
    std::vector<GLfloat> getData() { return m_vertexData; }

private:
    void insertVec3(std::vector<float> &data, glm::vec3 v);
    void makeCapTile(glm::vec3 vert1,
                     glm::vec3 vert2,
                     glm::vec3 vert3,
                     bool topCap);
    void makeCapSlice(float currentTheta, float nextTheta, bool topCap);
    void makeHeightTile(glm::vec3 vert1,
                       glm::vec3 vert2,
                       glm::vec3 vert3);
    void makeHeightSlice(float currentTheta, float nextTheta);
    void makeWedge(float currentTheta, float nextTheta);
    void setVertexData();

    std::vector<GLfloat> m_vertexData;
    int m_param1;
    int m_param2;
    float m_radius = 0.5;
};
