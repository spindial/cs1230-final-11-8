#pragma once

// Defined before including GLEW to suppress deprecation messages on macOS
#ifdef __APPLE__
#define GL_SILENCE_DEPRECATION
#endif
#include <GL/glew.h>
#include <glm/glm.hpp>

#include <unordered_map>
#include <QElapsedTimer>
#include <QOpenGLWidget>
#include <QTime>
#include <QTimer>
#include <random>

#include "camera.h"
#include "lutloader.h"
#include "meshloader.h"

class Realtime : public QOpenGLWidget
{
public:
    void setupLUT(GLuint &texID, GLenum activeUnit, const CubeLUT &cube);
    
protected:
    void initShapeBuffers();
    void initMeshBuffers();
    void bindShapeVBO(PrimitiveType shape);
    void renderScene();

    void makeFullscreenQuad();
    void makeFBO();

    void paintTexture();

private:
    bool m_inverse = false;
    bool m_grade = false;
    CubeLUT identity_cube;
    CubeLUT grade_cube;
    GLuint m_texLUT;
    GLuint m_idLUT;

    // bool m_orbit;
    // float cam_azimuth = 0;

    GLuint m_texture_shader;
    GLuint m_fullscreen_vbo;
    GLuint m_fullscreen_vao;
    GLuint m_fbo;
    GLuint m_defaultFBO;
    GLuint m_fbo_texture;
    GLuint m_fbo_renderbuffer;

    GLuint m_phong_shader;

    std::unordered_map<std::string, MeshLoader::MeshData> m_meshes;

    // Cylinder* m_cylinder;
    // Cone* m_cone;
    // Sphere* m_sphere;
    // Cube* m_cube;

    // RenderData m_metaData;
    // Camera m_camera;
    // std::vector<RenderShapeData> m_shapes;
    // std::vector<SceneLightData> m_lights;
    std::vector<std::string> m_meshFiles;

    glm::mat4 m_view  = glm::mat4(1);
    glm::mat4 m_proj  = glm::mat4(1);

    // Device Correction Variables
    double m_devicePixelRatio;
};
