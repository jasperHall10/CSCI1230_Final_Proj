#pragma once

#include <glm/glm.hpp>
#include <vector>

class CameraPath {
public:
    void setControlPoints(const std::vector<glm::vec3>& points);

    // t goes from 0 to 1, gets pos of where camera should be along route
    glm::vec3 getPosition(float t) const;


private:
    std::vector<glm::vec3> m_controlPoints;

    // using catmull rom spline to create smooth curve that passes thru ctrl points
    glm::vec3 catmullRom(
        const glm::vec3& p0, const glm::vec3& p1,
        const glm::vec3& p2, const glm::vec3& p3,
        float t) const ;
};