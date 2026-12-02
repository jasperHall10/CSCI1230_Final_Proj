#include "camera.h"
#include "iostream"

camera::camera()
    : m_cameraData()
{
}

/**
 * @brief Setter method that resets the camera data
 */
void camera::setCameraData(const SceneCameraData &cameraData) {
    m_cameraData = cameraData;
}

/**
 * @brief Helper function that computes the view matrix given
 * the camera's data
 */
glm::mat4 camera::getViewMatrix() {
    glm::vec3 w = -glm::normalize(glm::vec3(m_cameraData.look));
    glm::vec3 v = (glm::normalize(glm::vec3(m_cameraData.up) - glm::dot(glm::vec3(m_cameraData.up) , w) * w));
    glm::vec3 u = glm::cross(v, w);

    glm::vec4 translateFirstCol = glm::vec4(1.0f, 0.0f, 0.0f, 0.0f);
    glm::vec4 translateSecondCol = glm::vec4(0.0f, 1.0f, 0.0f, 0.0f);
    glm::vec4 translateThirdCol = glm::vec4(0.0f, 0.0f, 1.0f, 0.0f);
    glm::vec4 translateFourthCol = glm::vec4(-m_cameraData.pos[0], -m_cameraData.pos[1], -m_cameraData.pos[2], 1.0f);

    glm::mat4 mTranslate = glm::mat4(translateFirstCol, translateSecondCol, translateThirdCol, translateFourthCol);

    glm::vec4 rotateFirstCol = glm::vec4(u[0], v[0], w[0], 0.0f);
    glm::vec4 rotateSecondCol = glm::vec4(u[1], v[1], w[1], 0.0f);
    glm::vec4 rotateThirdCol = glm::vec4(u[2], v[2], w[2], 0.0f);
    glm::vec4 rotateFourthCol = glm::vec4(0.0f, 0.0f, 0.0f, 1.0f);

    glm::mat4 mRotate = glm::mat4(rotateFirstCol, rotateSecondCol, rotateThirdCol, rotateFourthCol);

    return mRotate * mTranslate;
}


/**
 * @brief Helper method that computes the perspective projection matrix
 */
glm::mat4 camera::getPerspectiveMatrix(float nearPlane, float farPlane, int sceneWidth, int sceneHeight) {
    //creating depth remapping matrix
    glm::vec4 depthRemapFirstCol = glm::vec4(1.0f, 0.0f, 0.0f, 0.0f);
    glm::vec4 depthRemapSecondCol = glm::vec4(0.0f, 1.0f, 0.0f, 0.0f);
    glm::vec4 depthRemapThirdCol = glm::vec4(0.0f, 0.0f, -2.0f, 0.0f);
    glm::vec4 depthRemapFourthCol = glm::vec4(0.0f, 0.0f, -1.0f, 1.0f);

    glm::mat4 depthRemappingMatrix = glm::mat4(depthRemapFirstCol, depthRemapSecondCol, depthRemapThirdCol, depthRemapFourthCol);

    //creating unhinging matrix
    float c = -nearPlane/farPlane;

    glm::vec4 unhingingFirstCol = glm::vec4(1.0f, 0.0f, 0.0f, 0.0f);
    glm::vec4 unhingingSecondCol = glm::vec4(0.0f, 1.0f, 0.0f, 0.0f);
    glm::vec4 unhingingThirdCol = glm::vec4(0.0f, 0.0f, 1.0f/(1.0f + c), -1.0f);
    glm::vec4 unhingingFourthCol = glm::vec4(0.0f, 0.0f, -c/(1.0f + c), 0.0f);

    glm::mat4 unhingingMatrix = glm::mat4(unhingingFirstCol, unhingingSecondCol, unhingingThirdCol, unhingingFourthCol);

    //creating the view volume matrix
    auto heightAngle = m_cameraData.heightAngle;

    //solve for k first: tan(theta_height/2) = (height/2) / k
    //therefore k = (height/2) / tan(theta_height/2)
    float tempK = (sceneHeight / 2.0f) / std::tan(heightAngle / 2.0f);
    //tan(theta_width / 2) = (width/2) / k
    //theta_width /2 = arctan ((width/2) / k)
    float widthAngle = 2.0f * std::atan((sceneWidth / 2.0f) / tempK);

    glm::vec4 viewVolumeMatFirstCol = glm::vec4(1.0f/(farPlane * std::tan(widthAngle / 2.0f)), 0.0f, 0.0f, 0.0f);
    glm::vec4 viewVolumeMatSecondCol = glm::vec4(0.0f, 1.0f/(farPlane * std::tan(heightAngle / 2.0f)), 0.0f, 0.0f);
    glm::vec4 viewVolumeMatThirdCol = glm::vec4(0.0f, 0.0f, 1.0f/farPlane, 0.0f);
    glm::vec4 viewVolumeMatFourthCol = glm::vec4(0.0f, 0.0f, 0.0f, 1.0f);

    glm::mat4 viewVolumeMatrix = glm::mat4(viewVolumeMatFirstCol, viewVolumeMatSecondCol, viewVolumeMatThirdCol, viewVolumeMatFourthCol);

    return depthRemappingMatrix * unhingingMatrix * viewVolumeMatrix;
}

/**
 * @brief Helper method that multiplies the view and projection matrix and returns the result
 */
glm::mat4 camera::getViewProjectionMatrix(float nearPlane, float farPlane, int sceneWidth, int sceneHeight) {
    glm::mat4 perspectiveMatrix = getPerspectiveMatrix(nearPlane, farPlane, sceneWidth, sceneHeight);
    glm::mat4 viewMatrix = getViewMatrix();
    return perspectiveMatrix * viewMatrix;
}

/**
 * @brief Getter that returns the camera's position
 */
glm::vec3 camera::getCameraPos() {
    glm::mat4 viewMatrix = getViewMatrix();
    glm::vec4 cameraPos4 = glm::inverse(viewMatrix) * glm::vec4(0.0f, 0.0f, 0.0f, 1.0f);
    return glm::vec3(cameraPos4);
}

/**
 * @brief Getter that returns the camera's look vector
 */
glm::vec4 camera::getCameraLook() {
    return m_cameraData.look;
}

/**
 * @brief Getter that returns the camera's up vector
 */
glm::vec4 camera::getCameraUp() {
    return m_cameraData.up;
}


