#include <vector>
#include <string>
#include <fstream>
#include <sstream>
#include <iostream>
#include <unordered_map>

#include "meshloader.h"

MeshLoader::MeshData MeshLoader::loadOBJ(const std::string& path) {
    MeshData mesh;
    std::vector<glm::vec3> tempVerts;
    std::vector<glm::vec3> tempNorms;
    std::vector<glm::vec2> tempUVs;

    std::ifstream file(path);
    if (!file) {
        std::cerr << "Could not open OBJ: " << path << "\n";
        return mesh;
    }

    std::string line;
    while (std::getline(file, line)) {
        if (line.rfind("v ", 0) == 0) {
            std::stringstream ss(line.substr(2));
            glm::vec3 v; ss >> v.x >> v.y >> v.z;
            tempVerts.push_back(v);
        }
        else if (line.rfind("vn ", 0) == 0) {
            std::stringstream ss(line.substr(3));
            glm::vec3 n; ss >> n.x >> n.y >> n.z;
            tempNorms.push_back(n);
        }
        else if (line.rfind("vt ", 0) == 0) {
            std::stringstream ss(line.substr(3));
            glm::vec2 t; ss >> t.x >> t.y;
            tempUVs.push_back(t);
        }
        else if (line.starts_with("f ")) {
            std::stringstream ss(line.substr(2));
            std::string token;

            while (ss >> token) {
                int v = 0, vt = 0, vn = 0;

                std::vector<std::string> parts;
                {
                    std::stringstream ts(token);
                    std::string p;
                    while (std::getline(ts, p, '/')) parts.push_back(p);
                }

                // Parse v
                if (!parts[0].empty())
                    v = std::stoi(parts[0]);

                // Parse vt
                if (parts.size() > 1 && !parts[1].empty())
                    vt = std::stoi(parts[1]);

                // Parse vn
                if (parts.size() > 2 && !parts[2].empty())
                    vn = std::stoi(parts[2]);

                // ---- Build vertex ----
                Vertex vert{};
                vert.position = tempVerts[v - 1];

                // Texture coordinates
                if (vt > 0)
                    vert.texcoord = tempUVs[vt - 1];
                else
                    vert.texcoord = glm::vec2(0.0f);

                // Normals
                if (vn > 0)
                    vert.normal = tempNorms[vn - 1];
                else
                    vert.normal = glm::vec3(0.0f);

                mesh.vertices.push_back(vert);
                mesh.indices.push_back(mesh.vertices.size() - 1);
            }
        }
    }

    bool missingNormals = true;
    for (Vertex& v : mesh.vertices) {
        if (glm::length(v.normal) != 0.0f) {
            missingNormals = false;
            break;
        }
    }

    if (missingNormals) {
        // Clear normals first
        for (Vertex& v : mesh.vertices)
            v.normal = glm::vec3(0);

        // For every triangle (every 3 indices)
        for (size_t i = 0; i < mesh.indices.size(); i += 3) {
            Vertex& v0 = mesh.vertices[mesh.indices[i]];
            Vertex& v1 = mesh.vertices[mesh.indices[i + 1]];
            Vertex& v2 = mesh.vertices[mesh.indices[i + 2]];

            glm::vec3 e1 = v1.position - v0.position;
            glm::vec3 e2 = v2.position - v0.position;

            glm::vec3 faceNormal = glm::normalize(glm::cross(e1, e2));

            // Add face normal to each vertex normal
            v0.normal += faceNormal;
            v1.normal += faceNormal;
            v2.normal += faceNormal;
        }

        // Normalize all normals
        for (Vertex& v : mesh.vertices) {
            v.normal = glm::normalize(v.normal);
        }
    }

    return mesh;
}

std::vector<float> MeshLoader::arrangeData(MeshLoader::MeshData data) {
    std::vector<float> outData;
    for (Vertex vert : data.vertices) {
        insertVec3(outData, vert.position);
        insertVec3(outData, vert.normal);
    }
    return outData;
}

void MeshLoader::insertVec3(std::vector<float> &data, glm::vec3 v) {
    data.push_back(v.x);
    data.push_back(v.y);
    data.push_back(v.z);
}
