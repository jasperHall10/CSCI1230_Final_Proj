#include "camerapath.h"

#include <algorithm>
#include <cmath>

void CameraPath::setControlPoints(const std::vector<glm::vec3> &points){
    m_controlPoints = points;
}

// calculate a point on a catmull rom spline, interpolation equation found online
glm::vec3 CameraPath::catmullRom(const glm::vec3 &p0, const glm::vec3 &p1, const glm::vec3 &p2, const glm::vec3 &p3, float t) const{
    float t2 = t * t;
    float t3 = t2 * t;

    return 0.5f * (2.0f * p1
                   + (-p0 + p2) * t
                   + (2.0f*p0 - 5.0f*p1 + 4.0f*p2 - p3) * t2
                   + (-p0 + 3.0f*p1 - 3.0f*p2 + p3) * t3);
}

// find pos of camera along path
glm::vec3 CameraPath::getPosition(float t) const{
    if (m_controlPoints.empty()){
        return glm::vec3(0.0f);
    }

    if (m_controlPoints.size() == 1){
        return m_controlPoints[0];
    }

    t = std::clamp(t, 0.0f, 1.0f); // keep betw 0 and 1
    int numSegments = static_cast<int>(m_controlPoints.size()) - 1;

    // which segment its traveling thru
    float scaledT = t * numSegments;
    int segment = std::min(static_cast<int>(scaledT), numSegments - 1);

    // how far along within segment
    float localT = scaledT - segment;

    if (t >= 1.0f){
        localT = 1.0f;
    }

    // 4 pts needed for catmull rom
    const glm::vec3& p0 = m_controlPoints[std::max(0, segment - 1)];
    const glm::vec3& p1 = m_controlPoints[segment];
    const glm::vec3& p2 = m_controlPoints[segment + 1];
    const glm::vec3& p3 = m_controlPoints[std::min(segment + 2, numSegments)];

    return catmullRom(p0, p1, p2, p3, localT);

}