#include "texture.h"

#include <vector>


void Texture::glInit() {
    std::vector<GLfloat> fullscreen_quad_data =
        {
            -1.f,  1.f, 0.0f, 0.f, 1.f,
            -1.f, -1.f, 0.0f, 0.f, 0.f,
            1.f, -1.f, 0.0f, 1.f, 0.f,
            1.f,  1.f, 0.0f, 1.f, 1.f,
            -1.f,  1.f, 0.0f, 0.f, 1.f,
            1.f, -1.f, 0.0f, 1.f, 0.f
        };
    glGenBuffers(1, &this->m_fullscreen_vbo);
    glBindBuffer(GL_ARRAY_BUFFER, this->m_fullscreen_vbo);
    glBufferData(GL_ARRAY_BUFFER, fullscreen_quad_data.size()*sizeof(GLfloat), fullscreen_quad_data.data(), GL_STATIC_DRAW);
    glGenVertexArrays(1, &this->m_fullscreen_vao);
    glBindVertexArray(this->m_fullscreen_vao);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(GLfloat),
                          reinterpret_cast<void*>(0));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(GLfloat),
                          reinterpret_cast<void*>(3 * sizeof(GLfloat)));

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
}

void Texture::draw() const {
    glBindVertexArray(this->m_fullscreen_vao);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0);
}

void Texture::destroyGL() {
    glDeleteBuffers(1, &this->m_fullscreen_vbo);
    glDeleteVertexArrays(1, &this->m_fullscreen_vao);
    this->m_fullscreen_vbo = this->m_fullscreen_vao = 0;
}
