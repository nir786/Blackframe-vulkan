#pragma once
#include <glm/matrix.hpp>

namespace Blackframe::Resources::Uniforms {
typedef struct {
  glm::mat4 realityDistortionField; // projection * view
} CameraUniformObject;

} // namespace Blackframe::Resources::Uniforms
