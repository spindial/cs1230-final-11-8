#include "effects.h"

#include <QCoreApplication>
#include <QMouseEvent>
#include <QKeyEvent>
#include <iostream>
#include <random>
#include "settings.h"

#include "utils/shaderloader.h"

#include "glm/gtc/matrix_transform.hpp"

// ================== Rendering the Scene!


void Realtime::initShapeBuffers() {
    m_param1 = settings.shapeParameter1;
    m_param2 = settings.shapeParameter2;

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



