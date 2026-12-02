#include "cone.h"

#include <numbers>

void Cone::makeCapTile(glm::vec3 topLeft,
                       glm::vec3 topRight,
                       glm::vec3 bottomLeft,
                       glm::vec3 bottomRight) {
    glm::vec3 normal = glm::vec3(0.0f, -1.0f, 0.0f);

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

void Cone::makeCapSlice(float currentTheta, float nextTheta){
    float radius = 0.5f;

    for (int row = 0; row < m_param1; ++row) {
        //radially getting larger (increasingly large rings)
        float currentRadius = radius * static_cast<float>(row) / m_param1;
        float nextRadius = radius * static_cast<float>(row + 1) / m_param1;

        float topLeftx = nextRadius * glm::cos(currentTheta);
        float topLeftz = nextRadius * glm::sin(currentTheta);

        float topRightx = nextRadius * glm::cos(nextTheta);
        float topRightz = nextRadius * glm::sin(nextTheta);

        float bottomLeftx = currentRadius * glm::cos(currentTheta);
        float bottomLeftz = currentRadius * glm::sin(currentTheta);

        float bottomRightx = currentRadius * glm::cos(nextTheta);
        float bottomRightz = currentRadius * glm::sin(nextTheta);

        //all corners at the bottom base height
        glm::vec3 topLeft = glm::vec3(topLeftx, -0.5f, topLeftz);
        glm::vec3 topRight = glm::vec3(topRightx, -0.5f, topRightz);
        glm::vec3 bottomLeft = glm::vec3(bottomLeftx, -0.5f, bottomLeftz);
        glm::vec3 bottomRight = glm::vec3(bottomRightx, -0.5f, bottomRightz);

        //reversed to stop backface culling
        makeCapTile(topRight, topLeft, bottomRight, bottomLeft);
    }
}

glm::vec3 Cone::calcNorm(glm::vec3& pt) {
    float xNorm = (2 * pt.x);
    float yNorm = -(1.f/4.f) * (2.f * pt.y - 1.f);
    float zNorm = (2 * pt.z);

    return glm::normalize(glm::vec3{ xNorm, yNorm, zNorm });
}

void Cone::makeSlopeTile(glm::vec3 topLeft,
                         glm::vec3 topRight,
                         glm::vec3 bottomLeft,
                         glm::vec3 bottomRight) {

    glm::vec3 topLeftNormal = calcNorm(topLeft);
    glm::vec3 topRightNormal = calcNorm(topRight);
    glm::vec3 bottomLeftNormal = calcNorm(bottomLeft);
    glm::vec3 bottomRightNormal = calcNorm(bottomRight);

    //handle tip of cone case:
    //if we are at the cone tip
    if (std::abs(topLeft[1] - 0.5f) < 0.00001f) {
        //normal is the average of the base normals
        topLeftNormal = glm::normalize((bottomRightNormal + bottomLeftNormal) / 2.0f);
    }

    //if we are at the cone tip
    if (std::abs(topRight[1] - 0.5f) < 0.00001f) {
        //normal is the average of the base normals
        topRightNormal = glm::normalize((bottomRightNormal + bottomLeftNormal) / 2.0f);
    }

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

void Cone::makeSlopeSlice(float currentTheta, float nextTheta){
    float radius = 0.5f;

    for (int row = 0; row < m_param1; ++row) {
        //start at -0.5 and increase until row = param 1 so we get to 0.5
        float currentTop = -0.5f + static_cast<float>(row) / m_param1;
        float nextTop = -0.5f + (static_cast<float>(row) + 1) / m_param1;

        //want the radius we use for calculations to decrease as y increases
        float currentRadius = 0.5f * (0.5f - currentTop);
        float nextRadius = 0.5f * (0.5f - nextTop);

        float topLeftx = nextRadius * glm::cos(currentTheta);
        float topLeftz = nextRadius * glm::sin(currentTheta);

        glm::vec3 topLeft = glm::vec3(topLeftx, nextTop, topLeftz);

        float topRightx = nextRadius * glm::cos(nextTheta);
        float topRightz = nextRadius * glm::sin(nextTheta);

        glm::vec3 topRight = glm::vec3(topRightx, nextTop, topRightz);

        float bottomLeftx = currentRadius * glm::cos(currentTheta);
        float bottomLeftz = currentRadius * glm::sin(currentTheta);

        glm::vec3 bottomLeft = glm::vec3(bottomLeftx, currentTop, bottomLeftz);

        float bottomRightx = currentRadius * glm::cos(nextTheta);
        float bottomRightz = currentRadius * glm::sin(nextTheta);

        glm::vec3 bottomRight = glm::vec3(bottomRightx, currentTop, bottomRightz);

        //reversed to stop backface culling
        makeSlopeTile(topRight, topLeft, bottomRight, bottomLeft);
    }

}

void Cone::makeWedge(float currentTheta, float nextTheta) {
    makeSlopeSlice(currentTheta, nextTheta);
    makeCapSlice(currentTheta, nextTheta);
}

void Cone::setVertexData() {
    for (int wedge = 0; wedge < m_param2; ++wedge) {
        float currentTheta = (wedge * 2 * std::numbers::pi) / m_param2;
        float nextTheta = ((wedge + 1) * 2 * std::numbers::pi) / m_param2;

        makeWedge(currentTheta, nextTheta);
    }
}

std::vector<float> Cone::getVertexData(int tessellationParam1, int tessellationParam2) {
    if (tessellationParam1 < 1) {
        m_param1 = 1;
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