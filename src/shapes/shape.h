#pragma once

#include <glm/glm.hpp>
#include <tuple>
#include <vector>

// Abstract base class
class Shape {
public:
    void insertVec3(std::vector<float> &data, glm::vec3 v);
    virtual std::vector<float> getVertexData(int tessellationParam1, int tesselationParam2) = 0;

    virtual ~Shape() = default;
};
