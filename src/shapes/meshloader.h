#pragma once

#include <vector>
#include <glm/glm.hpp>
#include <GL/glew.h>

class MeshLoader
{
public:
    struct Vertex {
        glm::vec3 position;
        glm::vec3 normal;
        glm::vec2 texcoord;
    };

    struct MeshData {
        std::vector<Vertex> vertices;
        std::vector<unsigned int> indices;
        std::vector<float> posNormData;
        GLuint vao;
    };
    static MeshData loadOBJ(const std::string& path);
    static std::vector<float> arrangeData(MeshLoader::MeshData data);

private:
    static void insertVec3(std::vector<float> &data, glm::vec3 v);
};

