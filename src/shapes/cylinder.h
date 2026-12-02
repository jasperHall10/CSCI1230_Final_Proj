#pragma once

#include "shape.h"

class Cylinder : public Shape {
public:
    std::vector<float> getVertexData(int tessellationParam1, int tesselationParam2) override;
private:
    void setVertexData();

    void makeBottomCapTile(glm::vec3 topLeft,
                           glm::vec3 topRight,
                           glm::vec3 bottomLeft,
                           glm::vec3 bottomRight);
    void makeTopCapTile(glm::vec3 topLeft,
                        glm::vec3 topRight,
                        glm::vec3 bottomLeft,
                        glm::vec3 bottomRight);
    void makeBottomCapSlice(float currentTheta, float nextTheta);
    void makeTopCapSlice(float currentTheta, float nextTheta);

    glm::vec3 calcNorm(glm::vec3& pt);
    void makeBodyTile(glm::vec3 topLeft,
                      glm::vec3 topRight,
                      glm::vec3 bottomLeft,
                      glm::vec3 bottomRight);
    void makeBodySlice(float currentTheta, float nextTheta);

    void makeWedge(float currentTheta, float nextTheta);


    std::vector<float> m_vertexData;
    int m_param1;
    int m_param2;
    float m_radius = 0.5;
};