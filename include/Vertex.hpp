#pragma once
//clang-format off
#include "vulkan/vulkan.hpp"
#include <array>
#include <cstdint>

#include <vulkan/vulkan.hpp>
#if defined(__INTELLIISENSE__) || !defined(USE_CPP2O_MODULES)
#include <vulkan/vulkan_raii.hpp>
#else
import vulkan_hpp
#endif
#include <glm/glm.hpp>

namespace Blackframe::Vertex {
/// gonna move the structs to Blackframe::reasorces::structVertext
typedef struct {
  glm::vec3 color;
  glm::vec3 pos;
} Vertex;

static_assert(sizeof(Vertex) == 6 * sizeof(float));

inline constexpr std::array<Vertex, 24> cubeVertices = [] {
  std::array<Vertex, 24> vertices{};
  unsigned next = 0;
  auto face = [&](glm::vec3 color, glm::vec3 a, glm::vec3 b, glm::vec3 c, glm::vec3 d) {
    for (auto pos : {a, b, c, d})
      vertices[next++] = {color, pos};
  };

  constexpr float h = 0.5f;
  // Each face winds counterclockwise when viewed from outside.
  face({1, 1, 1}, {h, -h, -h}, {h, h, -h}, {h, h, h}, {h, -h, h});           // +X
  face({0.9, 0.9, 0.9}, {-h, -h, h}, {-h, h, h}, {-h, h, -h}, {-h, -h, -h}); // -X
  face({0.8, 0.8, 0.8}, {-h, h, h}, {h, h, h}, {h, h, -h}, {-h, h, -h});     // +Y
  face({0.7, 0.7, 0.7}, {-h, -h, -h}, {h, -h, -h}, {h, -h, h}, {-h, -h, h}); // -Y
  face({0.6, 0.6, 0.6}, {-h, -h, h}, {h, -h, h}, {h, h, h}, {-h, h, h});     // +Z
  face({0.5, 0.5, 0.5}, {h, -h, -h}, {-h, -h, -h}, {-h, h, -h}, {h, h, -h}); // -Z
  return vertices;
}();

inline uint32_t VerteciesSize = cubeVertices.size() * sizeof(Vertex);
static_assert(sizeof(std::uint16_t) == sizeof(uint16_t));
inline constexpr std::array<std::uint16_t, 36> cubeIndices = {
    0,
    1,
    2,
    0,
    2,
    3,
    4,
    5,
    6,
    4,
    6,
    7,
    8,
    9,
    10,
    8,
    10,
    11,
    12,
    13,
    14,
    12,
    14,
    15,
    16,
    17,
    18,
    16,
    18,
    19,
    20,
    21,
    22,
    20,
    22,
    23,
};
inline uint32_t IndicesSize = cubeIndices.size() * sizeof(std::uint16_t);

vk::VertexInputBindingDescription getBindingDescription();
std::array<vk::VertexInputAttributeDescription, 2> getAttributeDescription();
inline vk::PipelineVertexInputStateCreateInfo classicTest;
inline vk::VertexInputBindingDescription classicDescripton = getBindingDescription();
inline std::array classicAttributeDescription = getAttributeDescription();
void getVertexInfo(vk::PipelineVertexInputStateCreateInfo &info);

}; // namespace Blackframe::Vertex
