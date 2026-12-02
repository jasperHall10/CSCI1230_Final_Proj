#pragma once

#include "shape.h"

class Cone : public Shape {
public:
    std::vector<float> getVertexData(int tessellationParam1, int tesselationParam2) override;
private:
    void setVertexData();
    void makeCapSlice(float currentTheta, float nextTheta);
    void makeCapTile(glm::vec3 topLeft,
                     glm::vec3 topRight,
                     glm::vec3 bottomLeft,
                     glm::vec3 bottomRight);
    void makeSlopeSlice(float currentTheta, float nextTheta);
    void makeSlopeTile(glm::vec3 topLeft,
                       glm::vec3 topRight,
                       glm::vec3 bottomLeft,
                       glm::vec3 bottomRight);
    glm::vec3 calcNorm(glm::vec3& pt);
    void makeWedge(float currentTheta, float nextTheta);

    std::vector<float> m_vertexData;
    int m_param1;
    int m_param2;
    float m_radius = 0.5;
};
