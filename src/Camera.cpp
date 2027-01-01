#include "Camera.hpp"
#include "GlfwWindow.hpp"
#include "Renderer.hpp"
#include <GLFW/glfw3.h>
#include <glm/ext.hpp>
#include <glm/ext/matrix_transform.hpp>
#include <glm/trigonometric.hpp>

namespace Blackframe::EngineUtils::Camera {

std::pair<double, double> thetaRotation() {
  double mousePosXnew, mousePosYnew;
  glfwGetCursorPos(GLFW::GLFW_WINDOW, &mousePosXnew, &mousePosYnew);
  double deltaX = mousePosXnew - mousePosXold, deltaY = mousePosYnew - mousePosYold;
  mousePosXold = mousePosXnew;
  mousePosYold = mousePosYnew;
  return {glm::sign(deltaX) * 0.01, glm::sign(deltaY) * 0.01};
}
glm::mat4 rotationToQuaterion() {
  auto [deltax, deltay] = thetaRotation();
  glm::quat qx = glm::angleAxis((float)deltax, up);
  glm::quat qy = glm::angleAxis((float)deltay, right);
  glm::quat quat = qx * qy;
  forward = quat * forward;
  right = quat * right;
  return glm::lookAt(position, position + forward, up);
}
glm::mat4 cameraUpdate() {
  glm::mat4 projection = glm::perspective(glm::radians(120.0f), static_cast<float>(Blackframe::Renderer::swapChainExtent.width) / static_cast<float>(Blackframe::Renderer::swapChainExtent.height), 0.1f, 150.0f);

  view = rotationToQuaterion();
  return projection * view;
}

} // namespace Blackframe::EngineUtils::Camera
