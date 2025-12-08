#include "particles.h"

particles::particles() {}

void particles::initParticleVBO() {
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

void particles::bindParticleVBO() {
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

void particles::drawParticles() {
    // Bind VAO with particle attributes
    updateParticleVBO();

    glUseProgram(m_particle_shader);
    glUniformMatrix4fv(glGetUniformLocation(m_particle_shader, "viewMat"), 1, GL_FALSE, &m_view[0][0]);
    glUniformMatrix4fv(glGetUniformLocation(m_particle_shader, "projMat"), 1, GL_FALSE, &m_proj[0][0]);
    glBindVertexArray(m_particles_vao);
    glDrawArraysInstanced(GL_TRIANGLE_STRIP, 0, 4, particle_count);
    glBindVertexArray(0);
}

void particles::sortParticles() {
    std::sort(&particles_container[0], &particles_container[0] + max_particles,
              [](const Particle& a, const Particle& b) {
                  return a.camera_distance > b.camera_distance;});
}

void particles::generateConfetti(int count) {
    for (int i = 0; i < count; i++) {
        Particle p;
        std::uniform_real_distribution<float> color(0.0f, 1.0f);
        std::uniform_real_distribution<float> pos(-3.0f, 3.0f);
        std::uniform_real_distribution<float> speed(-1.0f, 1.0f);
        std::uniform_real_distribution<float> size(0.1f, 0.3f);
        std::uniform_real_distribution<float> life(2.0f, 5.0f);

        p.pos   = glm::vec3(pos(gen), pos(gen), pos(gen));
        p.speed = glm::vec3(speed(gen), speed(gen), speed(gen));
        p.r = color(gen);
        p.g = color(gen);
        p.b = color(gen);
        p.a = 1.0;
        p.size = size(gen);
        p.life = life(gen);

        int index = findUnusedParticle();
        particles_container[index] = p;
    }
}

int particles::findUnusedParticle(){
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

void particles::simulateParticles(float delta) {
    particle_count = 0;
    for(int i = 0; i < max_particles; i++){
        Particle& p = particles_container[i];
        if (p.life > 0.0f){
            // Decrease life
            p.life -= delta;
            if (p.life > 0.0f){
                // Simulate simple physics : gravity only, no collisions
                p.speed += glm::vec3(0.0f,-0.981f, 0.0f) * (float)delta * 0.5f;
                p.pos += p.speed * (float)delta;

                p.camera_distance = glm::length(p.pos - glm::vec3(m_camera.getPosition()));
                // particle_container[i].pos += glm::vec3(0.0f, 10.0f, 0.0f) * (float)delta;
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

void particles::updateParticleVBO() {
    glBindBuffer(GL_ARRAY_BUFFER, m_particle_positions_vbo);
    glBufferData(GL_ARRAY_BUFFER, max_particles * 4 * sizeof(GLfloat), NULL, GL_STREAM_DRAW);
    glBufferSubData(GL_ARRAY_BUFFER, 0, particle_count * sizeof(GLfloat) * 4, m_particle_position_data.data());

    glBindBuffer(GL_ARRAY_BUFFER, m_particle_colors_vbo);
    glBufferData(GL_ARRAY_BUFFER, max_particles * 4 * sizeof(GLfloat), NULL, GL_STREAM_DRAW);
    glBufferSubData(GL_ARRAY_BUFFER, 0, particle_count * sizeof(GLfloat) * 4, m_particle_color_data.data());
}
