#pragma once
#include <glm/ext/matrix_float4x4.hpp>
#define GLM_FORCE_DEPTH_ZERO_TO_ONE
#define GLM_ENABLE_EXPERIMENTAL

#include "GlfwWindow.hpp"
#include <glm/ext.hpp>

namespace Blackframe::EngineUtils::Camera {

inline glm::mat4 projection = glm::mat4(1.0f);
inline glm::mat4 view = glm::mat4(1.0f);
inline glm::vec3 position = glm::vec3{0.0f, 0.0f, 2.0f};
inline glm::vec3 right{1.0f, 0.0f, 0.0f};
inline glm::vec3 up{0.0f, 1.0f, 0.0f};
inline glm::vec3 forward{0.0f, 0.0f, -1.0f};

inline double mousePosXold = 0.0, mousePosYold = 0.0; // their delta is our tetha for quantiorion rotation
std::pair<double, double> thetaRotation();
glm::quat screenPosToQuat(std::pair<double, double>);
glm::mat4 rotationToQuaterion();
glm::mat4 cameraUpdate();

} // namespace Blackframe::EngineUtils::Camera
