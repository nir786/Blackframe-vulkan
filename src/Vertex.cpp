#include "Vertex.hpp"

namespace Blackframe::Vertex {
vk::VertexInputBindingDescription getBindingDescription() {
  return {.binding = 0, .stride = sizeof(Vertex), .inputRate = vk::VertexInputRate::eVertex};
}
std::array<vk::VertexInputAttributeDescription, 2> getAttributeDescription() {
  return {{{.location = 0, .binding = 0, .format = vk::Format::eR32G32B32Sfloat, .offset = 0},
           {.location = 1, .binding = 0, .format = vk::Format::eR32G32B32Sfloat, .offset = sizeof(glm::vec3)}}};
}
void getVertexInfo(vk::PipelineVertexInputStateCreateInfo &info) {
  info = vk::PipelineVertexInputStateCreateInfo{
      .vertexBindingDescriptionCount = 1,
      .pVertexBindingDescriptions = &classicDescripton,
      .vertexAttributeDescriptionCount = static_cast<uint32_t>(classicAttributeDescription.size()),
      .pVertexAttributeDescriptions = classicAttributeDescription.data()};
}

}; // namespace Blackframe::Vertex
