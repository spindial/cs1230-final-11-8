#ifndef PARTICLES_H
#define PARTICLES_H

#include <random>
#include <GL/glew.h>
#include <glm/glm.hpp>

class particles
{
public:
    particles();

    void initParticleVBO();
    void updateParticleVBO();
    void sortParticles();
    void bindParticleVBO();
    void drawParticles();
    void generateConfetti(int count);
    int findUnusedParticle();
    void simulateParticles(float delta);

private:
    std::mt19937 gen;

    struct Particle{
        glm::vec3 pos, speed;
        float r,g,b,a; // Color
        float size; // angle, weight;
        float life;

        float camera_distance;
    };

    GLuint m_particle_shader;
    bool m_particles = false;
    const int max_particles = 100;
    int particle_count = 0;
    int last_used_particle = 0;
    Particle particles_container[100];

    GLuint m_billboard_vbo;
    GLuint m_particle_positions_vbo;
    std::vector<float> m_particle_position_data;
    std::vector<float> m_particle_color_data;
    GLuint m_particle_colors_vbo;
    GLuint m_particles_vao;
};

#endif // PARTICLES_H
