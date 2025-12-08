#include <iostream>
#include "main.h"

int main()
{
    std::cout << "Hello, World!" << std::endl;
    return 0;
}

Main::Main(QWidget *parent)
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

void Main::finish() {
    killTimer(m_timer);
    this->makeCurrent();

    // glDeleteBuffers(1, &cylinder_vbo);
    // glDeleteVertexArrays(1, &cylinder_vao);
    // glDeleteBuffers(1, &cone_vbo);
    // glDeleteVertexArrays(1, &cone_vao);
    // glDeleteBuffers(1, &sphere_vbo);
    // glDeleteVertexArrays(1, &sphere_vao);
    // glDeleteBuffers(1, &cube_vbo);
    // glDeleteVertexArrays(1, &cube_vao);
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

    this->doneCurrent();
}

void Main::initializeGL() {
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
    m_phong_shader = ShaderLoader::createShaderProgram(":/resources/shaders/phong.vert", ":/resources/shaders/phong.frag");
    m_texture_shader = ShaderLoader::createShaderProgram(":/resources/shaders/texture.vert", ":/resources/shaders/texture.frag");
    m_particle_shader = ShaderLoader::createShaderProgram(":resources/shaders/particles.vert", ":/resources/shaders/particles.frag");

    // ================== Generate VBOs and VAOs
    initShapeBuffers();
    makeFullscreenQuad();
    makeFBO();
    initParticleVBO();

    loadIdLUT(identity_cube);
    setupLUT(m_idLUT, GL_TEXTURE1, identity_cube);

    m_particle_position_data.resize(max_particles * 4);
    m_particle_color_data.resize(max_particles * 4);
}

void Main::paintGL() {
    // draw to framebuffer
    glBindFramebuffer(GL_FRAMEBUFFER, m_fbo);
    glViewport(0, 0, m_screen_width, m_screen_height);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    // phong illumination, draw particles
    renderScene();
    if (m_particles) {
        // allows transparency
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        drawParticles();
    }

    glBindFramebuffer(GL_FRAMEBUFFER, m_defaultFBO);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    // post, draw to fullscreen quad
    paintTexture();
}

void Main::resizeGL(int w, int h) {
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

void Main::sceneChanged() {
    // when a scene is loaded in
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

void Main::settingsChanged() {
    m_proj = m_camera.getProjectionMatrix(settings.farPlane, settings.nearPlane, cam_width, cam_height);

    if (settings.shapeParameter1 != m_param1 || settings.shapeParameter2 != m_param2) {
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
    }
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

    update(); // asks for a PaintGL() call to occur
}


// ================== Camera Movement!

void Main::keyPressEvent(QKeyEvent *event) {
    m_keyMap[Qt::Key(event->key())] = true;
}

void Main::keyReleaseEvent(QKeyEvent *event) {
    m_keyMap[Qt::Key(event->key())] = false;
}

void Main::mousePressEvent(QMouseEvent *event) {
    if (event->buttons().testFlag(Qt::LeftButton)) {
        m_mouseDown = true;
        m_prev_mouse_pos = glm::vec2(event->position().x(), event->position().y());
    }
}

void Main::mouseReleaseEvent(QMouseEvent *event) {
    if (!event->buttons().testFlag(Qt::LeftButton)) {
        m_mouseDown = false;
    }
}

void Main::mouseMoveEvent(QMouseEvent *event) {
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

void Main::timerEvent(QTimerEvent *event) {
    int elapsedms   = m_elapsedTimer.elapsed();
    float deltaTime = elapsedms * 0.001f;
    m_elapsedTimer.restart();

    if (m_orbit) {
        // update the camera location, direction, etc.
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
        generateConfetti(newParticles);
        simulateParticles(deltaTime);
    }
    update(); // asks for a PaintGL() call to occur
}

// save image
void Main::saveViewportImage(std::string filePath) {
    // Make sure we have the right context and everything has been drawn
    makeCurrent();

    GLint viewport[4];
    glGetIntegerv(GL_VIEWPORT, viewport);
    int fixedWidth = viewport[2];
    int fixedHeight = viewport[3];

    // Create Frame Buffer
    GLuint fbo;
    glGenFramebuffers(1, &fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);

    // Create a color attachment texture
    GLuint texture;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, fixedWidth, fixedHeight, 0, GL_RGB, GL_UNSIGNED_BYTE, NULL);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, texture, 0);

    // Optional: Create a depth buffer if your rendering uses depth testing
    GLuint rbo;
    glGenRenderbuffers(1, &rbo);
    glBindRenderbuffer(GL_RENDERBUFFER, rbo);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT, fixedWidth, fixedHeight);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, rbo);

    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        std::cerr << "Error: Framebuffer is not complete!" << std::endl;
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        return;
    }

    // Render to the FBO
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glViewport(0, 0, fixedWidth, fixedHeight);

    // Clear and render your scene here
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    paintGL();

    // Read pixels from framebuffer
    std::vector<unsigned char> pixels(fixedWidth * fixedHeight * 3);
    glReadPixels(0, 0, fixedWidth, fixedHeight, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());

    // Unbind the framebuffer to return to default rendering to the screen
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    // Convert to QImage
    QImage image(pixels.data(), fixedWidth, fixedHeight, QImage::Format_RGB888);
    QImage flippedImage = image.mirrored(); // Flip the image vertically

    // Save to file using Qt
    QString qFilePath = QString::fromStdString(filePath);
    if (!flippedImage.save(qFilePath)) {
        std::cerr << "Failed to save image to " << filePath << std::endl;
    }

    // Clean up
    glDeleteTextures(1, &texture);
    glDeleteRenderbuffers(1, &rbo);
    glDeleteFramebuffers(1, &fbo);
}
