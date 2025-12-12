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
#include <QDir>
#include <random>
#include <unordered_map>

#include "utils/sceneparser.h"
#include "camera/camera.h"
#include "shapes/cone.h"
#include "shapes/cube.h"
#include "shapes/cylinder.h"
#include "shapes/sphere.h"
#include "shapes/meshloader.h"
#include "utils/lutloader.h"

class Realtime : public QOpenGLWidget
{
public:
    Realtime(QWidget *parent = nullptr);
    void finish();                                      // Called on program exit
    void setupLUT(GLuint &texID, GLenum activeUnit, const CubeLUT &cube);
    void uploadScene();
    void settingsChanged();

public slots:
    void tick(QTimerEvent* event);                      // Called once per tick of m_timer

protected:
    void initializeGL() override;                       // Called once at the start of the program
    void paintGL() override;                            // Called whenever the OpenGL context changes or by an update() request
    void resizeGL(int width, int height) override;      // Called when window size changes
    void initShapeBuffers();
    void initMeshBuffers();
    void initParticleVBO();
    void updateParticleVBO();
    void sortParticles();
    void bindParticleVBO();
    void bindShapeVBO(PrimitiveType shape);
    void makeFullscreenQuad();
    void makeFBO();
    void loadSkybox();
    void renderSkybox();

    void renderScene();
    void drawParticles();
    void generateParticles(int count);
    int findUnusedParticle();
    void simulateParticles(float delta);
    void paintTexture();

private:
    int cam_width;
    int cam_height;
    int m_screen_width;
    int m_screen_height;
    int m_fbo_width;
    int m_fbo_height;
    int m_param1 = 5;
    int m_param2 = 5;

    std::mt19937 gen;

    bool m_inverse = false;
    bool m_grade = false;
    CubeLUT identity_cube;
    CubeLUT grade_cube;
    GLuint m_texLUT;
    GLuint m_idLUT;

    bool m_rain;
    bool m_mist;
    bool m_snow;
    bool m_conf;

    struct Particle{
        glm::vec3 pos, velocity;
        float r,g,b,a; // Color
        float size; // angle, weight;
        float life;

        double camera_distance;
    };
    GLuint m_particle_shader;
    bool m_particles = false;
    const int max_particles = 1000;
    int particle_count = 0;
    int last_used_particle = 0;
    Particle particles_container[1000];

    bool m_orbit;
    float cam_azimuth = 0;

    GLuint m_billboard_vbo;
    GLuint m_particle_positions_vbo;
    std::vector<float> m_particle_position_data;
    std::vector<float> m_particle_color_data;
    GLuint m_particle_colors_vbo;
    GLuint m_particles_vao;

    GLuint m_texture_shader;
    GLuint m_fullscreen_vbo;
    GLuint m_fullscreen_vao;
    GLuint m_fbo;
    GLuint m_defaultFBO;
    GLuint m_fbo_texture;
    GLuint m_fbo_renderbuffer;

    Cube* m_skybox;
    GLuint m_sbUnit;
    GLuint m_skybox_shader;
    GLuint m_skyTexture;
    GLuint m_skyboxVAO;
    GLuint m_skyboxVBO;

    GLuint m_phong_shader;
    GLuint cylinder_vbo;
    GLuint cone_vbo;
    GLuint cube_vbo;
    GLuint sphere_vbo;
    GLuint cylinder_vao;
    GLuint cone_vao;
    GLuint cube_vao;
    GLuint sphere_vao;
    // data structure? with meshfiles to vbo, vaos
    std::unordered_map<std::string, MeshLoader::MeshData> m_meshes;

    Cylinder* m_cylinder;
    Cone* m_cone;
    Sphere* m_sphere;
    Cube* m_cube;

    RenderData m_metaData;
    Camera m_camera;
    std::vector<RenderShapeData> m_shapes;
    std::vector<SceneLightData> m_lights;
    std::vector<std::string> m_meshFiles;

    glm::mat4 m_view  = glm::mat4(1);
    glm::mat4 m_proj  = glm::mat4(1);

    void keyPressEvent(QKeyEvent *event) override;
    void keyReleaseEvent(QKeyEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void timerEvent(QTimerEvent *event) override;

    // Tick Related Variables
    int m_timer;                                        // Stores timer which attempts to run ~60 times per second
    QElapsedTimer m_elapsedTimer;                       // Stores timer which keeps track of actual time between frames

    // Input Related Variables
    bool m_mouseDown = false;                           // Stores state of left mouse button
    glm::vec2 m_prev_mouse_pos;                         // Stores mouse position
    std::unordered_map<Qt::Key, bool> m_keyMap;         // Stores whether keys are pressed or not

    // Device Correction Variables
    double m_devicePixelRatio;
};
