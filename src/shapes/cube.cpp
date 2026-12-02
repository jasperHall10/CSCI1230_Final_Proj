#include "cube.h"

void Cube::makeTile(glm::vec3 topLeft,
                    glm::vec3 topRight,
                    glm::vec3 bottomLeft,
                    glm::vec3 bottomRight) {
    //getting normal vectors
    glm::vec3 vec1 = topLeft - bottomLeft;
    glm::vec3 vec2 = bottomLeft - bottomRight;

    glm::vec3 normal = glm::normalize(glm::cross(vec1, vec2));

    //first triangle
    insertVec3(m_vertexData, topLeft);
    insertVec3(m_vertexData, normal);
    insertVec3(m_vertexData, bottomLeft);
    insertVec3(m_vertexData, normal);
    insertVec3(m_vertexData, bottomRight);
    insertVec3(m_vertexData, normal);


    //second triangle
    insertVec3(m_vertexData, topLeft);
    insertVec3(m_vertexData, normal);
    insertVec3(m_vertexData, bottomRight);
    insertVec3(m_vertexData, normal);
    insertVec3(m_vertexData, topRight);
    insertVec3(m_vertexData, normal);
}

void Cube::makeFace(glm::vec3 topLeft,
                    glm::vec3 topRight,
                    glm::vec3 bottomLeft,
                    glm::vec3 bottomRight) {
    glm::vec3 horizontalOffset = (topRight - topLeft) / static_cast<float>(m_param1);
    glm::vec3 verticallOffset = (bottomLeft - topLeft) / static_cast<float>(m_param1);


    for (int row = 0; row < m_param1; ++row) {
        for (int col = 0; col < m_param1; ++col) {

            glm::vec3 newTopLeft = topLeft + static_cast<float>(row) * verticallOffset + static_cast<float>(col) * horizontalOffset;
            glm::vec3 newTopRight = newTopLeft + horizontalOffset;
            glm::vec3 newBottomLeft = newTopLeft + verticallOffset;
            glm::vec3 newBottomRight = newTopLeft + horizontalOffset + verticallOffset;

            makeTile(newTopLeft, newTopRight, newBottomLeft, newBottomRight);
        }
    }

}

void Cube::setVertexData() {
    //front z face
    makeFace(glm::vec3(-0.5f,  0.5f, 0.5f),
             glm::vec3( 0.5f,  0.5f, 0.5f),
             glm::vec3(-0.5f, -0.5f, 0.5f),
             glm::vec3( 0.5f, -0.5f, 0.5f));
    //back z face
    makeFace(glm::vec3( 0.5f,  0.5f, -0.5f),
             glm::vec3(-0.5f,  0.5f, -0.5f),
             glm::vec3( 0.5f, -0.5f, -0.5f),
             glm::vec3(-0.5f, -0.5f, -0.5f));

    //top y face
    makeFace(glm::vec3( 0.5f,  0.5f, 0.5f),
             glm::vec3(-0.5f,  0.5f, 0.5f),
             glm::vec3( 0.5f,  0.5f, -0.5f),
             glm::vec3(-0.5f,  0.5f, -0.5f));

    //bottom y face
    makeFace(glm::vec3(-0.5f,  -0.5f, 0.5f),
             glm::vec3( 0.5f,  -0.5f, 0.5f),
             glm::vec3(-0.5f,  -0.5f, -0.5f),
             glm::vec3( 0.5f,  -0.5f, -0.5f));

    //front x face
    makeFace(glm::vec3(0.5f,  0.5f, 0.5f),
             glm::vec3(0.5f,  0.5f, -0.5f),
             glm::vec3(0.5f,  -0.5f, 0.5f),
             glm::vec3(0.5f,  -0.5f, -0.5f));

    //back x face
    makeFace(glm::vec3(-0.5f,  0.5f, -0.5f),
             glm::vec3(-0.5f,  0.5f, 0.5f),
             glm::vec3(-0.5f,  -0.5f, -0.5f),
             glm::vec3(-0.5f,  -0.5f, 0.5f));
}

std::vector<float> Cube::getVertexData(int tessellationParam1, int tessellationParam2) {
    if (tessellationParam1 < 1) {
        m_param1 = 1;
    } else {
        m_param1 = tessellationParam1;
    }

    m_vertexData.clear();
    setVertexData();

    return m_vertexData;
}

