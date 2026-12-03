#ifndef CAMERA_H
#define CAMERA_H

#include "utils/scenedata.h"

class camera
{
public:
    camera();
    void setCameraData(const SceneCameraData &cameraData);
    glm::mat4 getViewProjectionMatrix(float nearPlane, float farPlane, int sceneWidth, int sceneHeight);
    glm::vec3 getCameraPos();
    glm::vec4 getCameraLook();
    glm::vec4 getCameraUp();

    glm::mat4 getViewMatrix();
    glm::mat4 getPerspectiveMatrix(float nearPlane, float farPlane, int sceneWidth, int sceneHeight);
private:
    SceneCameraData m_cameraData;
};

#endif // CAMERA_H
