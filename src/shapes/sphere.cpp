#include "sphere.h"

#include <numbers>

void Sphere::makeTile(glm::vec3 topLeft,
                      glm::vec3 topRight,
                      glm::vec3 bottomLeft,
                      glm::vec3 bottomRight) {
    glm::vec3 topLeftNormal = glm::normalize(topLeft - glm::vec3(0.0f, 0.0f, 0.0f));
    glm::vec3 topRightNormal = glm::normalize(topRight - glm::vec3(0.0f, 0.0f, 0.0f));
    glm::vec3 bottomLeftNormal = glm::normalize(bottomLeft - glm::vec3(0.0f, 0.0f, 0.0f));
    glm::vec3 bottomRightNormal = glm::normalize(bottomRight - glm::vec3(0.0f, 0.0f, 0.0f));

    //first triangle
    insertVec3(m_vertexData, topLeft);
    insertVec3(m_vertexData, topLeftNormal);
    insertVec3(m_vertexData, bottomLeft);
    insertVec3(m_vertexData, bottomLeftNormal);
    insertVec3(m_vertexData, bottomRight);
    insertVec3(m_vertexData, bottomRightNormal);

    //second triangle
    insertVec3(m_vertexData, topLeft);
    insertVec3(m_vertexData, topLeftNormal);
    insertVec3(m_vertexData, bottomRight);
    insertVec3(m_vertexData, bottomRightNormal);
    insertVec3(m_vertexData, topRight);
    insertVec3(m_vertexData, topRightNormal);
}

void Sphere::makeWedge(float currentTheta, float nextTheta) {
    float radius = 0.5f;

    for (int segment = 0; segment < m_param1; ++segment) {
        //get the vertical bounds for each segment
        float currentPhi = (segment * std::numbers::pi) / m_param1;
        float nextPhi = ((segment + 1) * std::numbers::pi) / m_param1;

        float topLeftx = radius * glm::sin(currentPhi) * glm::cos(currentTheta);
        float topLefty = radius * glm::cos(currentPhi);
        float topLeftz = -radius * glm::sin(currentPhi) * glm::sin(currentTheta);

        glm::vec3 topLeft = glm::vec3(topLeftx, topLefty, topLeftz);

        float topRightx = radius * glm::sin(currentPhi) * glm::cos(nextTheta);
        float topRighty = radius * glm::cos(currentPhi);
        float topRightz = -radius * glm::sin(currentPhi) * glm::sin(nextTheta);

        glm::vec3 topRight = glm::vec3(topRightx, topRighty, topRightz);

        float bottomLeftx = radius * glm::sin(nextPhi) * glm::cos(currentTheta);
        float bottomLefty = radius * glm::cos(nextPhi);
        float bottomLeftz = -radius * glm::sin(nextPhi) * glm::sin(currentTheta);

        glm::vec3 bottomLeft = glm::vec3(bottomLeftx, bottomLefty, bottomLeftz);

        float bottomRightx = radius * glm::sin(nextPhi) * glm::cos(nextTheta);
        float bottomRighty = radius * glm::cos(nextPhi);
        float bottomRightz = -radius * glm::sin(nextPhi) * glm::sin(nextTheta);

        glm::vec3 bottomRight = glm::vec3(bottomRightx, bottomRighty, bottomRightz);

        makeTile(topLeft, topRight, bottomLeft, bottomRight);
    }
}

void Sphere::makeSphere() {
    for (int wedge = 0; wedge < m_param2; ++wedge) {
        float currentTheta = (wedge * 2 * std::numbers::pi) / m_param2;
        float nextTheta = ((wedge + 1) * 2 * std::numbers::pi) / m_param2;

        makeWedge(currentTheta, nextTheta);
    }
}

void Sphere::setVertexData() {
    makeSphere();
}

std::vector<float> Sphere::getVertexData(int tessellationParam1, int tessellationParam2) {
    if (tessellationParam1 < 2) {
        m_param1 = 2;
    } else {
        m_param1 = tessellationParam1;
    }

    if (tessellationParam2 < 3) {
        m_param2 = 3;
    } else {
        m_param2 = tessellationParam2;
    }

    m_vertexData.clear();
    setVertexData();

    return m_vertexData;
}