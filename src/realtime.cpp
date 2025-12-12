#include "realtime.h"
#include "utils/debug.h"

#include <QCoreApplication>
#include <QMouseEvent>
#include <QKeyEvent>
#include <iostream>
#include <random>
#include "settings.h"

#include "utils/shaderloader.h"

#include "glm/gtc/matrix_transform.hpp"

// ================== Rendering the Scene!

Realtime::Realtime(QWidget *parent)
    : QOpenGLWidget(parent)
{
    m_prev_mouse_pos = glm::vec2(size().width()/2, size().height()/2);
    setMouseTracking(true);
    setFocusPolicy(Qt::StrongFocus);

    m_keyMap[Qt::Key_W]       = false;
    m_keyMap[Qt::Key_A]       = false;
    m_keyMap[Qt::Key_S]       = false;
    m_keyMap[Qt::Key_D]       = false;
    m_keyMap[Qt::Key_Control] = false;
    m_keyMap[Qt::Key_Space]   = false;

    // If you must use this function, do not edit anything above this
}

void Realtime::finish() {
    killTimer(m_timer);
    this->makeCurrent();

    glDeleteBuffers(1, &cylinder_vbo);
    glDeleteVertexArrays(1, &cylinder_vao);
    glDeleteBuffers(1, &cone_vbo);
    glDeleteVertexArrays(1, &cone_vao);
    glDeleteBuffers(1, &sphere_vbo);
    glDeleteVertexArrays(1, &sphere_vao);
    glDeleteBuffers(1, &cube_vbo);
    glDeleteVertexArrays(1, &cube_vao);
    glDeleteProgram(m_phong_shader);

    glDeleteTextures(1, &m_fbo_texture);
    glDeleteTextures(1, &m_texLUT);
    glDeleteTextures(1, &m_idLUT);
    glDeleteRenderbuffers(1, &m_fbo_renderbuffer);
    glDeleteFramebuffers(1, &m_fbo);
    glDeleteProgram(m_texture_shader);

    glDeleteBuffers(1, &m_billboard_vbo);
    glDeleteBuffers(1, &m_particle_positions_vbo);
    glDeleteBuffers(1, &m_particle_colors_vbo);
    glDeleteVertexArrays(1, &m_particles_vao);
    glDeleteProgram(m_particle_shader);

    glDeleteTextures(1, &m_skyTexture);
    glDeleteBuffers(1, &m_skyboxVBO);
    glDeleteVertexArrays(1, &m_skyboxVAO);
    glDeleteProgram(m_skybox_shader);

    this->doneCurrent();
}

void Realtime::initializeGL() {
    m_devicePixelRatio = this->devicePixelRatio();

    m_timer = startTimer(1000/60);
    m_elapsedTimer.start();

    m_defaultFBO = 2;
    m_screen_width = size().width() * m_devicePixelRatio;
    m_screen_height = size().height() * m_devicePixelRatio;
    m_fbo_width = m_screen_width;
    m_fbo_height = m_screen_height;

    // Initializing GL.
    // GLEW (GL Extension Wrangler) provides access to OpenGL functions.
    glewExperimental = GL_TRUE;
    GLenum err = glewInit();
    if (err != GLEW_OK) {
        std::cerr << "Error while initializing GL: " << glewGetErrorString(err) << std::endl;
    }
    std::cout << "Initialized GL: Version " << glewGetString(GLEW_VERSION) << std::endl;

    // Allows OpenGL to draw objects appropriately on top of one another
    glEnable(GL_DEPTH_TEST);
    // Tells OpenGL to only draw the front face
    glEnable(GL_CULL_FACE);
    // Tells OpenGL how big the screen is
    glViewport(0, 0, size().width() * m_devicePixelRatio, size().height() * m_devicePixelRatio);

    // Students: anything requiring OpenGL calls when the program starts should be done here
    m_phong_shader = ShaderLoader::createShaderProgram(
        ":/resources/shaders/phong/phong.vert", ":/resources/shaders/phong/phong.frag");
    m_texture_shader = ShaderLoader::createShaderProgram(
        ":/resources/shaders/texture/texture.vert", ":/resources/shaders/texture/texture.frag");
    m_particle_shader = ShaderLoader::createShaderProgram(
        ":resources/shaders/particles/particles.vert", ":/resources/shaders/particles/particles.frag");
    m_skybox_shader = ShaderLoader::createShaderProgram(
        ":/resources/shaders/skybox/skybox.vert", ":/resources/shaders/skybox/skybox.frag");

    // ================== Generate VBOs and VAOs
    initShapeBuffers();
    makeFullscreenQuad();
    makeFBO();
    initParticleVBO();

    loadIdLUT(identity_cube);
    setupLUT(m_idLUT, GL_TEXTURE1, identity_cube);
    m_particle_position_data.resize(max_particles * 4);
    m_particle_color_data.resize(max_particles * 4);
    loadSkybox();
}

void Realtime::initShapeBuffers() {
    m_param1 = settings.shapeParameter1;
    m_param2 = settings.shapeParameter2;

    m_cube = new Cube();
    m_sphere = new Sphere();
    m_cylinder = new Cylinder();
    m_cone = new Cone();

    m_cube->updateParams(m_param1);
    m_sphere->updateParams(m_param1, m_param2);
    m_cylinder->updateParams(m_param1, m_param2);
    m_cone->updateParams(m_param1, m_param2);

    if (cube_vao != 0) {
        bindShapeVBO(PrimitiveType::PRIMITIVE_CONE);
        bindShapeVBO(PrimitiveType::PRIMITIVE_CUBE);
        bindShapeVBO(PrimitiveType::PRIMITIVE_CYLINDER);
        bindShapeVBO(PrimitiveType::PRIMITIVE_SPHERE);
    }

    glGenBuffers(1, &cylinder_vbo);
    glGenBuffers(1, &cone_vbo);
    glGenBuffers(1, &cube_vbo);
    glGenBuffers(1, &sphere_vbo);

    glGenVertexArrays(1, &cylinder_vao);
    glGenVertexArrays(1, &cone_vao);
    glGenVertexArrays(1, &cube_vao);
    glGenVertexArrays(1, &sphere_vao);

    m_cube->updateParams(m_param1);
    m_sphere->updateParams(m_param1, m_param2);
    m_cylinder->updateParams(m_param1, m_param2);
    m_cone->updateParams(m_param1, m_param2);

    bindShapeVBO(PrimitiveType::PRIMITIVE_CONE);
    bindShapeVBO(PrimitiveType::PRIMITIVE_CUBE);
    bindShapeVBO(PrimitiveType::PRIMITIVE_CYLINDER);
    bindShapeVBO(PrimitiveType::PRIMITIVE_SPHERE);
}

void Realtime::initMeshBuffers() {
    for (std::string filename : m_meshFiles) {
        GLuint mesh_vbo, mesh_vao;
        glGenBuffers(1, &mesh_vbo);
        glBindBuffer(GL_ARRAY_BUFFER, mesh_vbo);
        glGenVertexArrays(1, &mesh_vao);
        glBindVertexArray(mesh_vao);

        MeshLoader::MeshData meshData = MeshLoader::loadOBJ(filename);
        meshData.vao = mesh_vao;

        std::vector<GLfloat> vertices = MeshLoader::arrangeData(meshData);
        meshData.posNormData = vertices;

        glBufferData(GL_ARRAY_BUFFER, sizeof(GLfloat) * vertices.size(), vertices.data(), GL_STATIC_DRAW);
        glEnableVertexAttribArray(0);
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(GLfloat) * 6, reinterpret_cast<void*>(0));
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(GLfloat) * 6, reinterpret_cast<void*>(sizeof(GLfloat) * 3));
        glBindBuffer(GL_ARRAY_BUFFER, 0);
        glBindVertexArray(0);

        m_meshes.insert({filename, meshData});
    }
}

void Realtime::bindShapeVBO(PrimitiveType shape) {
    makeCurrent();
    // bind corresponding vao/vbo
    std::vector<GLfloat> vertices;
    switch (shape) {
    case PrimitiveType::PRIMITIVE_CONE:
        glBindVertexArray(cone_vao);
        glBindBuffer(GL_ARRAY_BUFFER, cone_vbo);
        vertices = m_cone->getData();
        break;
    case PrimitiveType::PRIMITIVE_CUBE:
        glBindVertexArray(cube_vao);
        glBindBuffer(GL_ARRAY_BUFFER, cube_vbo);
        vertices = m_cube->getData();
        break;
    case PrimitiveType::PRIMITIVE_CYLINDER:
        glBindVertexArray(cylinder_vao);
        glBindBuffer(GL_ARRAY_BUFFER, cylinder_vbo);
        vertices = m_cylinder->getData();
        break;
    case PrimitiveType::PRIMITIVE_SPHERE:
        glBindVertexArray(sphere_vao);
        glBindBuffer(GL_ARRAY_BUFFER, sphere_vbo);
        vertices = m_sphere->getData();
        break;
    case PrimitiveType::PRIMITIVE_MESH:
        break;
    }
    glBufferData(GL_ARRAY_BUFFER, sizeof(GLfloat) * vertices.size(), vertices.data(), GL_STATIC_DRAW);

    // points and normals
    glEnableVertexAttribArray(0);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(GLfloat) * 6, reinterpret_cast<void*>(0));
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(GLfloat) * 6, reinterpret_cast<void*>(sizeof(GLfloat) * 3));

    // unbind
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
}

void Realtime::setupLUT(GLuint &texID, GLenum activeUnit, const CubeLUT &cube) {
    glGenTextures(1, &texID);
    glActiveTexture(activeUnit);
    glBindTexture(GL_TEXTURE_3D, texID);
    glTexImage3D(GL_TEXTURE_3D,
                0,
                GL_RGB32F,
                cube.size, cube.size, cube.size,
                0,
                GL_RGB,
                GL_FLOAT,
                cube.data.data());
    glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
    glBindTexture(GL_TEXTURE_3D, 0);
}

void Realtime::initParticleVBO() {
    // refer to the opengl-tutorial pages
    // https://www.opengl-tutorial.org/intermediate-tutorials/billboards-particles/particles-instancing/
    static const GLfloat billboard_data[] = {
        -0.5f, -0.5f, 0.0f,
         0.5f, -0.5f, 0.0f,
        -0.5f,  0.5f, 0.0f,
         0.5f,  0.5f, 0.0f,
    };
    glGenBuffers(1, &m_billboard_vbo);
    glBindBuffer(GL_ARRAY_BUFFER, m_billboard_vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(billboard_data), billboard_data, GL_STATIC_DRAW);

    // VBO containing the positions and sizes of the particles (initialize empty, update later)
    glGenBuffers(1, &m_particle_positions_vbo);
    glBindBuffer(GL_ARRAY_BUFFER, m_particle_positions_vbo);
    glBufferData(GL_ARRAY_BUFFER, max_particles * 4 * sizeof(GLfloat), NULL, GL_STREAM_DRAW);

    // VBO containing the colors of the particles (initialize empty, update later)
    glGenBuffers(1, &m_particle_colors_vbo);
    glBindBuffer(GL_ARRAY_BUFFER, m_particle_colors_vbo);
    glBufferData(GL_ARRAY_BUFFER, max_particles * 4 * sizeof(GLubyte), NULL, GL_STREAM_DRAW);

    glGenVertexArrays(1, &m_particles_vao);
    bindParticleVBO();
}

void Realtime::bindParticleVBO() {
    glBindVertexArray(m_particles_vao);

    // 1st attribute buffer : vertices
    glEnableVertexAttribArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, m_billboard_vbo);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, (void*)0);

    // 2nd attribute buffer : positions of particles' centers
    glEnableVertexAttribArray(1);
    glBindBuffer(GL_ARRAY_BUFFER, m_particle_positions_vbo);
    glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, 0, (void*)0);

    // 3rd attribute buffer : particles' colors
    glEnableVertexAttribArray(2);
    glBindBuffer(GL_ARRAY_BUFFER, m_particle_colors_vbo);
    glVertexAttribPointer(2, 4, GL_FLOAT, GL_FALSE, 0, (void*)0);

    glVertexAttribDivisor(0, 0); // vertices
    glVertexAttribDivisor(1, 1); // position
    glVertexAttribDivisor(2, 1); // color

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
}

void Realtime::makeFullscreenQuad() {
    std::vector<GLfloat> fullscreen_quad_data =
        { //   POSITIONS    // UV COORDS //
         -1.0f,  1.0f, 0.0f,  0.0f, 1.0f,
         -1.0f, -1.0f, 0.0f,  0.0f, 0.0f,
          1.0f, -1.0f, 0.0f,  1.0f, 0.0f,
          1.0f,  1.0f, 0.0f,  1.0f, 1.0f,
         -1.0f,  1.0f, 0.0f,  0.0f, 1.0f,
          1.0f, -1.0f, 0.0f,  1.0f, 0.0f,
        };

    // Generate and bind a VBO and a VAO for a fullscreen quad
    glGenBuffers(1, &m_fullscreen_vbo);
    glBindBuffer(GL_ARRAY_BUFFER, m_fullscreen_vbo);
    glBufferData(GL_ARRAY_BUFFER, fullscreen_quad_data.size()*sizeof(GLfloat), fullscreen_quad_data.data(), GL_STATIC_DRAW);
    glGenVertexArrays(1, &m_fullscreen_vao);
    glBindVertexArray(m_fullscreen_vao);

    // modify the code below to add a second attribute to the vertex attribute array
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(GLfloat), (void*)0);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(GLfloat), reinterpret_cast<void*>(sizeof(GLfloat) * 3));

    // Unbind the fullscreen quad's VBO and VAO
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
}

void Realtime::makeFBO(){
    // Generate and bind an empty texture, set its min/mag filter interpolation, then unbind
    glGenTextures(1, &m_fbo_texture);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, m_fbo_texture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, m_fbo_width, m_fbo_height, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glBindTexture(GL_TEXTURE_2D, 0);

    // Generate and bind a renderbuffer of the right size, set its format, then unbind
    glGenRenderbuffers(1, &m_fbo_renderbuffer);
    glBindRenderbuffer(GL_RENDERBUFFER, m_fbo_renderbuffer);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, m_fbo_width, m_fbo_height);
    glBindRenderbuffer(GL_RENDERBUFFER, 0);

    // Generate and bind an FBO
    glGenFramebuffers(1, &m_fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, m_fbo);

    // Add our texture as a color attachment, and our renderbuffer as a depth+stencil attachment, to our FBO
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, m_fbo_texture, 0);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, m_fbo_renderbuffer);

    // Unbind the FBO
    glBindFramebuffer(GL_FRAMEBUFFER, m_defaultFBO);
}

void Realtime::loadSkybox() {
    std::vector<QImage> skyboxFaces
        {
            QImage(QString(":/resources/images/sh_lf.png")),
            QImage(QString(":/resources/images/sh_rt.png")),
            QImage(QString(":/resources/images/sh_up.png")),
            QImage(QString(":/resources/images/sh_dn.png")),
            QImage(QString(":/resources/images/sh_ft.png")),
            QImage(QString(":/resources/images/sh_bk.png"))
        };

    // std::vector<QImage> skyboxFaces
    //     {
    //         QImage(QString(":/resources/images/negx.jpg")),
    //         QImage(QString(":/resources/images/posx.jpg")),
    //         QImage(QString(":/resources/images/posy.jpg")),
    //         QImage(QString(":/resources/images/negy.jpg")),
    //         QImage(QString(":/resources/images/posz.jpg")),
    //         QImage(QString(":/resources/images/negz.jpg"))
    //     };

    glGenTextures(1, &m_skyTexture);
    glActiveTexture(GL_TEXTURE3);
    glBindTexture(GL_TEXTURE_CUBE_MAP, m_skyTexture);

    for (unsigned int i = 0; i < skyboxFaces.size(); i++) {
        QImage imgGL = skyboxFaces[i].convertToFormat(QImage::Format_RGBA8888).mirrored(true, false);

        glTexImage2D(
            GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, 0, GL_RGBA, imgGL.width(), imgGL.height(), 0, GL_RGBA, GL_UNSIGNED_BYTE, imgGL.bits());
    }

    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
    glBindTexture(GL_TEXTURE_CUBE_MAP, 0);

    m_skybox = new Cube();
    m_skybox->updateParams(1);
    std::vector<float> skyboxVertices = m_skybox->getData();

    glGenVertexArrays(1, &m_skyboxVAO);
    glGenBuffers(1, &m_skyboxVBO);
    glBindVertexArray(m_skyboxVAO);
    glBindBuffer(GL_ARRAY_BUFFER, m_skyboxVBO);
    glBufferData(GL_ARRAY_BUFFER, skyboxVertices.size() * sizeof(float), skyboxVertices.data(), GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), reinterpret_cast<void*>(sizeof(GLfloat) * 3));

    glBindVertexArray(0);
    glUseProgram(0);
}

void Realtime::renderSkybox() {
    glDisable(GL_CULL_FACE);
    glDepthMask(GL_FALSE);
    glDepthFunc(GL_LEQUAL);

    glUseProgram(m_skybox_shader);
    glm::mat4 noTLview = glm::mat4(glm::mat3(m_view)); // no translation
    glUniformMatrix4fv(glGetUniformLocation(m_skybox_shader, "noTLview"), 1, GL_FALSE, &noTLview[0][0]);
    glUniformMatrix4fv(glGetUniformLocation(m_skybox_shader, "projMat"), 1, GL_FALSE, &m_proj[0][0]);
    glUniform1i(glGetUniformLocation(m_skybox_shader, "skybox"), 3);

    // draw cube
    glBindVertexArray(m_skyboxVAO);
    glActiveTexture(GL_TEXTURE3);
    glBindTexture(GL_TEXTURE_CUBE_MAP, m_skyTexture);
    glDrawArrays(GL_TRIANGLES, 0, 36);

    glBindTexture(GL_TEXTURE_CUBE_MAP, 0);
    glBindVertexArray(0);
    glUseProgram(0);
    glEnable(GL_CULL_FACE);
    glDepthMask(GL_TRUE);
    glDepthFunc(GL_LESS); // reset
}

void Realtime::paintGL() {
    // draw to framebuffer
    glBindFramebuffer(GL_FRAMEBUFFER, m_fbo);
    glViewport(0, 0, m_screen_width, m_screen_height);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    renderSkybox();
    renderScene();
    if (m_particles) {
        // allows transparency
        glEnable(GL_BLEND);
        glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
        drawParticles();
    }

    glBindFramebuffer(GL_FRAMEBUFFER, m_defaultFBO);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    // post, draw to fullscreen quad
    paintTexture();
}

void Realtime::renderScene() {
    glUseProgram(m_phong_shader);
    // global ka, kd, ks
    glUniform1f(glGetUniformLocation(m_phong_shader, "g_amb"), m_metaData.globalData.ka);
    glUniform1f(glGetUniformLocation(m_phong_shader, "g_diff"), m_metaData.globalData.kd);
    glUniform1f(glGetUniformLocation(m_phong_shader, "g_spec"), m_metaData.globalData.ks);

    // camera position
    glm::vec3 cameraPosition = glm::vec3(glm::inverse(m_view) * glm::vec4(0, 0, 0, 1));
    glUniform3f(glGetUniformLocation(m_phong_shader, "cameraPos"), cameraPosition[0], cameraPosition[1], cameraPosition[2]);

    for (RenderShapeData& shape : m_shapes) {
        // bind vao and find vert array size
        std::vector<GLfloat> vertices;
        switch(shape.primitive.type) {
        case PrimitiveType::PRIMITIVE_CONE:
            glBindVertexArray(cone_vao);
            vertices = m_cone->getData();
            break;
        case PrimitiveType::PRIMITIVE_CUBE:
            glBindVertexArray(cube_vao);
            vertices = m_cube->getData();
            break;
        case PrimitiveType::PRIMITIVE_CYLINDER:
            glBindVertexArray(cylinder_vao);
            vertices = m_cylinder->getData();
            break;
        case PrimitiveType::PRIMITIVE_SPHERE:
            glBindVertexArray(sphere_vao);
            vertices = m_sphere->getData();
            break;
        case PrimitiveType::PRIMITIVE_MESH:
            MeshLoader::MeshData mesh_data = m_meshes.at(shape.primitive.meshfile);
            glBindVertexArray(mesh_data.vao);
            vertices = mesh_data.posNormData;
            break;
        }

        // model matrix and inverse
        glm::mat3 invTrans = glm::transpose(glm::inverse(glm::mat3(shape.ctm)));
        glUniformMatrix3fv(glGetUniformLocation(m_phong_shader, "invTrans"), 1, GL_FALSE, &invTrans[0][0]);
        glUniformMatrix4fv(glGetUniformLocation(m_phong_shader, "modelMat"), 1, GL_FALSE, &shape.ctm[0][0]);

        glm::mat4 mvp = m_proj * m_view * shape.ctm;
        glUniformMatrix4fv(glGetUniformLocation(m_phong_shader, "transMat"), 1, GL_FALSE, &mvp[0][0]);

        // shape material coefficients
        SceneMaterial mat = shape.primitive.material;

        glUniform3f(glGetUniformLocation(m_phong_shader, "mat_amb"), mat.cAmbient[0], mat.cAmbient[1], mat.cAmbient[2]);
        glUniform3f(glGetUniformLocation(m_phong_shader, "mat_diff"), mat.cDiffuse[0], mat.cDiffuse[1], mat.cDiffuse[2]);
        glUniform3f(glGetUniformLocation(m_phong_shader, "mat_spec"), mat.cSpecular[0], mat.cSpecular[1], mat.cSpecular[2]);
        glUniform1f(glGetUniformLocation(m_phong_shader, "shininess"), mat.shininess);

        glUniform1i(glGetUniformLocation(m_phong_shader, "lightCount"), m_lights.size());

        for (int i = 0; i < m_lights.size(); i++) {
            const SceneLightData& L = m_lights[i];

            std::string base = "lights[" + std::to_string(i) + "].";
            int type;
            switch (L.type) {
            case LightType::LIGHT_DIRECTIONAL:
                type = 0;
                break;
            case LightType::LIGHT_POINT:
                type = 1;
                break;
            case LightType::LIGHT_SPOT:
                type = 2;
                break;
            }
            glUniform1i(glGetUniformLocation(m_phong_shader, (base + "type").c_str()), type);

            glUniform3f(glGetUniformLocation(m_phong_shader, (base + "color").c_str()), L.color[0], L.color[1], L.color[2]);
            glUniform3f(glGetUniformLocation(m_phong_shader, (base + "function").c_str()), L.function[0], L.function[1], L.function[2]);
            glUniform3f(glGetUniformLocation(m_phong_shader, (base + "pos").c_str()), L.pos[0], L.pos[1], L.pos[2]);
            glUniform3f(glGetUniformLocation(m_phong_shader, (base + "dir").c_str()), L.dir[0], L.dir[1], L.dir[2]);

            glUniform1f(glGetUniformLocation(m_phong_shader, (base + "angle").c_str()), L.angle);
            glUniform1f(glGetUniformLocation(m_phong_shader, (base + "penumbra").c_str()), L.penumbra);
        }

        // Draw Command
        glDrawArrays(GL_TRIANGLES, 0, int(vertices.size()) / 6);

        // unbind vao
        glBindVertexArray(0);
    }
    glUseProgram(0);
}

void Realtime::drawParticles() {
    // Bind VAO with particle attributes
    updateParticleVBO();

    glDepthMask(GL_FALSE);

    glUseProgram(m_particle_shader);
    glUniformMatrix4fv(glGetUniformLocation(m_particle_shader, "viewMat"), 1, GL_FALSE, &m_view[0][0]);
    glUniformMatrix4fv(glGetUniformLocation(m_particle_shader, "projMat"), 1, GL_FALSE, &m_proj[0][0]);
    glUniform1i(glGetUniformLocation(m_particle_shader, "rain"), m_rain);
    glUniform1i(glGetUniformLocation(m_particle_shader, "mist"), m_mist);
    glUniform1i(glGetUniformLocation(m_particle_shader, "confetti"), m_conf);
    glUniform1i(glGetUniformLocation(m_particle_shader, "snow"), m_snow);

    glBindVertexArray(m_particles_vao);
    glDrawArraysInstanced(GL_TRIANGLE_STRIP, 0, 4, particle_count);
    glBindVertexArray(0);

    glDepthMask(GL_TRUE);
}

void Realtime::sortParticles() {
    std::sort(&particles_container[0], &particles_container[0] + max_particles,
        [](const Particle& a, const Particle& b) {
        return a.camera_distance > b.camera_distance;});
}

void Realtime::generateParticles(int count) {
    for (int i = 0; i < count; i++) {
        Particle p;
        if (m_snow || m_conf) {
        // colorful snow
            std::uniform_real_distribution<float> pos(-10.0f, 10.0f);
            std::uniform_real_distribution<float> color(0.0f, 1.0f);
            std::uniform_real_distribution<float> vel(-1.0f, 1.0f);
            std::uniform_real_distribution<float> size(0.1f, 0.3f);
            std::uniform_real_distribution<float> life(2.0f, 5.0f);

            p.r = color(gen);
            p.g = color(gen);
            p.b = color(gen);
            p.pos   = glm::vec3(pos(gen), pos(gen), pos(gen));
            p.velocity = glm::vec3(vel(gen), vel(gen), vel(gen));
            p.size = size(gen);
            p.life = life(gen);
        } else if (m_rain) {
            // rain
            float color = 1.0f;
            std::uniform_real_distribution<float> pos(-10.0f, 10.0f);
            std::uniform_real_distribution<float> vel(0.8f, 1.0f);
            std::uniform_real_distribution<float> size(0.1f, 0.3f);
            std::uniform_real_distribution<float> life(1.0f, 2.0f);

            p.r = color; p.g = color; p.b = color;
            p.pos   = glm::vec3(pos(gen), pos(gen), pos(gen));
            p.velocity = glm::vec3(vel(gen), vel(gen), vel(gen));
            p.size = size(gen);
            p.life = life(gen);
        } else if (m_mist) {
            // fog
            std::uniform_real_distribution<float> posx(-10.0f, 10.0f);
            std::uniform_real_distribution<float> posy(-5.0f, 0.0f);
            std::uniform_real_distribution<float> posz(-10.0f, 10.0f);
            std::uniform_real_distribution<float> intensity(0.9f, 1.0f);
            std::uniform_real_distribution<float> vel(-0.5f, 0.5f);
            std::uniform_real_distribution<float> size(5.0f, 6.0f);
            std::uniform_real_distribution<float> life(5.0f, 2.0f);

            float color = intensity(gen);
            p.r = color; p.g = color; p.b = color;
            p.pos = glm::vec3(posx(gen), posy(gen), posz(gen));
            p.velocity = glm::vec3(vel(gen), vel(gen), vel(gen));
            p.size = size(gen);
            p.life = life(gen);
        }
        p.a = 1.0;

        int index = findUnusedParticle();
        particles_container[index] = p;
    }
}

int Realtime::findUnusedParticle(){
    for(int i = last_used_particle; i < max_particles; i++){
        if (particles_container[i].life <= 0){
            last_used_particle = i;
            return i;
        }
    }
    for(int i = 0; i < last_used_particle; i++){
        if (particles_container[i].life <= 0){
            last_used_particle = i;
            return i;
        }
    }

    return 0; // All particles are taken, override the first one
}

void Realtime::simulateParticles(float delta) {
    particle_count = 0;
    for(int i = 0; i < max_particles; i++){
        Particle& p = particles_container[i];
        if (p.life > 0.0f){
            // Decrease life
            p.life -= delta;
            if (p.life > 0.0f){
                // Simulate simple physics : gravity only
                if (m_rain) p.velocity += glm::vec3(0.0f, -5.0f, 0.0f);
                else p.velocity += glm::vec3(0.0f,-0.981f, 0.0f) * (float)delta * 0.5f;

                p.pos += p.velocity * (float)delta;
                p.camera_distance = glm::length(p.pos - glm::vec3(m_camera.getPosition()));

                if (particle_count < max_particles) {
                    // Fill the GPU buffer
                    m_particle_position_data[4 * particle_count + 0] = p.pos.x;
                    m_particle_position_data[4 * particle_count + 1] = p.pos.y;
                    m_particle_position_data[4 * particle_count + 2] = p.pos.z;
                    m_particle_position_data[4 * particle_count + 3] = p.size;

                    m_particle_color_data[4 * particle_count + 0] = p.r;
                    m_particle_color_data[4 * particle_count + 1] = p.g;
                    m_particle_color_data[4 * particle_count + 2] = p.b;
                    m_particle_color_data[4 * particle_count + 3] = p.a;

                    particle_count++;
                }
            } else {
                // Particles that just died will be put at the end of the buffer in SortParticles();
                p.camera_distance = -1.0f;
                p.life = 0.0f;
            }
        }
    }
    sortParticles();
}

void Realtime::updateParticleVBO() {
    glBindBuffer(GL_ARRAY_BUFFER, m_particle_positions_vbo);
    glBufferData(GL_ARRAY_BUFFER, max_particles * 4 * sizeof(GLfloat), NULL, GL_STREAM_DRAW);
    glBufferSubData(GL_ARRAY_BUFFER, 0, particle_count * sizeof(GLfloat) * 4, m_particle_position_data.data());

    glBindBuffer(GL_ARRAY_BUFFER, m_particle_colors_vbo);
    glBufferData(GL_ARRAY_BUFFER, max_particles * 4 * sizeof(GLfloat), NULL, GL_STREAM_DRAW);
    glBufferSubData(GL_ARRAY_BUFFER, 0, particle_count * sizeof(GLfloat) * 4, m_particle_color_data.data());
}

void Realtime::paintTexture() {
    glUseProgram(m_texture_shader);

    // colour inversion
    glUniform1i(glGetUniformLocation(m_texture_shader, "invert"), m_inverse);
    // colour grading
    glUniform1i(glGetUniformLocation(m_texture_shader, "grade"), m_grade);
    int lutUnit = m_grade ? 2 : 1;
    glUniform1i(glGetUniformLocation(m_texture_shader, "lut"), lutUnit);
    float size = m_grade ? grade_cube.size : identity_cube.size;
    float scale = (size - 1.0f) / size;
    float offset = 1.0f / (2.0f * size);
    glUniform3f(glGetUniformLocation(m_texture_shader, "scale"), scale, scale, scale);
    glUniform3f(glGetUniformLocation(m_texture_shader, "offset"), offset, offset, offset);

    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_3D, m_idLUT);

    glActiveTexture(GL_TEXTURE2);
    glBindTexture(GL_TEXTURE_3D, m_texLUT);

    //fullscreen quad
    glBindVertexArray(m_fullscreen_vao);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, m_fbo_texture);

    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindTexture(GL_TEXTURE_2D, 0);
    glBindVertexArray(0);
    glUseProgram(0);
}

void Realtime::resizeGL(int w, int h) {
    glDeleteTextures(1, &m_fbo_texture);
    glDeleteRenderbuffers(1, &m_fbo_renderbuffer);
    glDeleteFramebuffers(1, &m_fbo);

    // Tells OpenGL how big the screen is
    glViewport(0, 0, size().width() * m_devicePixelRatio, size().height() * m_devicePixelRatio);

    // Students: anything requiring OpenGL calls when the program starts should be done here
    m_screen_width = size().width() * m_devicePixelRatio;
    m_screen_height = size().height() * m_devicePixelRatio;
    m_fbo_width = m_screen_width;
    m_fbo_height = m_screen_height;
    cam_width = w;
    cam_height = h;

    makeFBO();
}

void Realtime::uploadScene() {
    // makeCurrent();
    // QDir dir("/Users/cathyrong/Desktop/cs1230/cs1230-final-11-8/scenefile/particle-zoo.json");
    // QString configFilePath = dir.path();

    makeCurrent();
    std::string currFile = settings.sceneFilePath;
    bool success = SceneParser::parse(currFile, m_metaData);
    if (!success) {
        std::cerr << "Error loading scene: \"" << currFile << "\"" << std::endl;
    }
    SceneCameraData* cData = &m_metaData.cameraData;
    m_camera = Camera{cData->pos, cData->look, cData->up, cData->heightAngle};
    m_view = m_camera.getViewMatrix();
    m_proj = m_camera.getProjectionMatrix(settings.farPlane, settings.nearPlane, cam_width, cam_height);

    m_lights = m_metaData.lights;
    m_shapes = m_metaData.shapes;
    m_meshFiles = m_metaData.meshes;
    initMeshBuffers();

    update(); // asks for a PaintGL() call to occur
}

void Realtime::settingsChanged() {
    if (settings.inverse) m_inverse = true;
    else m_inverse = false;

    if (settings.grade) {
        m_grade = true;
        if (!settings.colorFilter.empty()) {
            if (!loadCubeLUT(settings.colorFilter, grade_cube)) {
                throw std::runtime_error("Failed to load LUT");
            }
            setupLUT(m_texLUT, GL_TEXTURE2, grade_cube);
        } else m_grade = false;
    }
    else m_grade = false;

    if (settings.particles) m_particles = true;
    else m_particles = false;

    if (settings.orbit) m_orbit = true;
    else {
        cam_azimuth = 0;
        m_orbit = false;
    }

    if (settings.rain) m_rain = true;
    else m_rain = false;
    if (settings.mist) m_mist = true;
    else m_mist = false;
    if (settings.snow) m_snow = true;
    else m_snow = false;
    if (settings.conf) m_conf = true;
    else m_conf = false;

    update(); // asks for a PaintGL() call to occur
}

// ================== Camera Movement!

void Realtime::keyPressEvent(QKeyEvent *event) {
    m_keyMap[Qt::Key(event->key())] = true;
}

void Realtime::keyReleaseEvent(QKeyEvent *event) {
    m_keyMap[Qt::Key(event->key())] = false;
}

void Realtime::mousePressEvent(QMouseEvent *event) {
    if (event->buttons().testFlag(Qt::LeftButton) && !m_orbit) {
        m_mouseDown = true;
        m_prev_mouse_pos = glm::vec2(event->position().x(), event->position().y());
    }
}

void Realtime::mouseReleaseEvent(QMouseEvent *event) {
    if (!event->buttons().testFlag(Qt::LeftButton)) {
        m_mouseDown = false;
    }
}

void Realtime::mouseMoveEvent(QMouseEvent *event) {
    if (m_mouseDown) {
        float posX = event->position().x();
        float posY = event->position().y();

        float sensitivity = 0.005f;
        float deltaX = (posX - m_prev_mouse_pos.x) * sensitivity;
        float deltaY = (posY - m_prev_mouse_pos.y) * sensitivity;
        m_prev_mouse_pos = glm::vec2(posX , posY);

        // Use deltaX and deltaY here to rotate
        m_camera.rotateCamera(deltaX, deltaY);
        m_view = m_camera.getViewMatrix();

        update(); // asks for a PaintGL() call to occur
    }
}

void Realtime::timerEvent(QTimerEvent *event) {
    int elapsedms   = m_elapsedTimer.elapsed();
    float deltaTime = elapsedms * 0.001f;
    m_elapsedTimer.restart();

    if (m_orbit) {
        glm::vec3 target(0.0f, -0.5f, 0.0f);
        // update the camera location, direction, etc.
        m_camera.updateOrbitCamera(deltaTime, 13.0f, 0.3f, 5.0f, target);
    } else {
        // Use deltaTime and m_keyMap here to move around
        // move at 5 world-space units per second
        if (m_keyMap.at(Qt::Key_W) == true) {
            // down look
            m_camera.updatePosition(deltaTime, 0);
        } if (m_keyMap.at(Qt::Key_S) == true) {
            // opposite look
            m_camera.updatePosition(-deltaTime, 0);
        } if (m_keyMap.at(Qt::Key_D) == true) {
            // perp look, up
            m_camera.updatePosition(deltaTime, 1);
        } if (m_keyMap.at(Qt::Key_A) == true) {
            // opposite perp look, up
            m_camera.updatePosition(-deltaTime, 1);
        } if (m_keyMap.at(Qt::Key_Space) == true) {
            // up world space y
            m_camera.updatePosition(deltaTime, 2);
        } if (m_keyMap.at(Qt::Key_Control) == true) {
            // down world space y
            m_camera.updatePosition(-deltaTime, 2);
        }
    }
    m_view = m_camera.getViewMatrix();

    // generate new particles
    if (m_particles) {
        int newParticles = (int)(deltaTime * 1000.0);
        if (newParticles > (int)(0.016f * 1000.0))
            newParticles = (int)(0.016f * 1000.0);
        generateParticles(newParticles);
        simulateParticles(deltaTime);
    }
    update(); // asks for a PaintGL() call to occur
}
