#include "Camera.hpp"
#include "Globals.hpp"
#define GLM_FORCE_DEPTH_ZERO_TO_ONE
#define GLM_ENABLE_EXPERIMENTAL

#include "Blackframe.hpp"
#include "GlfwWindow.hpp"
#include "Renderer.hpp"
#include "Vertex.hpp"
#include "vulkan/vulkan.hpp"
#include <GLFW/glfw3.h>
#include <cassert>
#include <cstdint>
#include <glm/common.hpp>
#include <glm/ext.hpp>
#include <glm/ext/matrix_clip_space.hpp>
#include <glm/ext/matrix_float4x4.hpp>
#include <glm/geometric.hpp>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/trigonometric.hpp>
#include <stdexcept>

void BlackframeEngine::EngineRun() {
  EngineInitGLFW();
  EngineInitRenderer();
  GLFW::framebufferResized = false;
  Blackframe::Vertex::getVertexInfo(Blackframe::Vertex::classicTest);
  EngineLoop();
}

void BlackframeEngine::cameraDirty(int frame) {
  Blackframe::Resources::Globals::engineCamera.realityDistortionField = Blackframe::EngineUtils::Camera::cameraUpdate();
  memcpy(Blackframe::Renderer::vertexUnifomBufferMappedMemory[frame],
         &Blackframe::Resources::Globals::engineCamera, sizeof(Blackframe::Resources::Globals::engineCamera));

  if (glfwGetKey(GLFW::GLFW_WINDOW, GLFW_KEY_W) == GLFW_PRESS)
    Blackframe::EngineUtils::Camera::position += Blackframe::EngineUtils::Camera::forward * 0.01;

  if (glfwGetKey(GLFW::GLFW_WINDOW, GLFW_KEY_S) == GLFW_PRESS)
    Blackframe::EngineUtils::Camera::position -= Blackframe::EngineUtils::Camera::forward * 0.01;
}
void BlackframeEngine::EngineDrawFrame() {
  if (GLFW::framebufferResized) {
    static int i = 0;
    println("framebuffer resized resize number:{}", i++);
    GLFW::framebufferResized = false;
    Blackframe::Renderer::vk_recreateSwapChain();
  }

  if (!Blackframe::Renderer::dataInTransit) {
    vk::PipelineStageFlags waitPipelineTransfer(vk::PipelineStageFlagBits::eTransfer);
    Blackframe::Renderer::transferCommandBuffer.reset();
    Blackframe::Renderer::vk_recordTransferCommandBuffer();
    vk::TimelineSemaphoreSubmitInfo timelineSubmitInfo{
        .waitSemaphoreValueCount = 1,
        .pWaitSemaphoreValues = &Blackframe::Renderer::graphicsCounter,
        .signalSemaphoreValueCount = 1,
        .pSignalSemaphoreValues = &(++Blackframe::Renderer::transferCounter)};
    const vk::SubmitInfo transferSubmitInfo{
        .pNext = &timelineSubmitInfo,
        .waitSemaphoreCount = 1,
        .pWaitSemaphores = &*Blackframe::Renderer::graphicsComplitionSemaphore,
        .pWaitDstStageMask = &waitPipelineTransfer,
        .commandBufferCount = 1,
        .pCommandBuffers = &*Blackframe::Renderer::transferCommandBuffer,
        .signalSemaphoreCount = 1,
        .pSignalSemaphores = &*Blackframe::Renderer::transferComplitionSemaphore};
    Blackframe::Renderer::transferQueue.submit(transferSubmitInfo);
    Blackframe::Renderer::dataInTransit = 1;
  }

  auto fenceResult = Blackframe::Renderer::device.waitForFences(
      *Blackframe::Renderer::inFlightFences[Blackframe::Renderer::currentFrame], vk::True, UINT64_MAX);
  if (fenceResult != vk::Result::eSuccess) {
    throw runtime_error("failed to wait for fence");
  }
  auto [result, imageIndex] = Blackframe::Renderer::swapChain.acquireNextImage(
      UINT64_MAX, *Blackframe::Renderer::presentCompleteSemaphores[Blackframe::Renderer::currentFrame], nullptr);

  println("frame:{}\n imageIndex:{} semaphoreVecSize{}\n swapChainImageSize{}", Blackframe::Renderer::currentFrame, imageIndex, Blackframe::Renderer::rendererFinishedSemaphores.size(), Blackframe::Renderer::swapChainImageViews.size());
  if (result == vk::Result::eErrorOutOfDateKHR) {
    Blackframe::Renderer::vk_recreateSwapChain();
    assert(result == vk::Result::eTimeout || result == vk::Result::eNotReady);
    println("swapchain out of date due to image change");
    return;
  }

  Blackframe::Renderer::device.resetFences(*Blackframe::Renderer::inFlightFences[Blackframe::Renderer::currentFrame]);
  Blackframe::Renderer::graphicsCommandBuffers[Blackframe::Renderer::currentFrame].reset();
  Blackframe::Renderer::vk_recordCommandBuffer(imageIndex);

  std::array<uint64_t, 2> waitValues{
      0,
      Blackframe::Renderer::transferCounter};

  std::array<uint64_t, 2> signalValues{
      0,
      ++Blackframe::Renderer::graphicsCounter};

  vk::TimelineSemaphoreSubmitInfo timelineSemaphoreValues{
      .waitSemaphoreValueCount = 2,
      .pWaitSemaphoreValues = waitValues.data(),
      .signalSemaphoreValueCount = 2,
      .pSignalSemaphoreValues = signalValues.data()};
  std::array<vk::PipelineStageFlags, 2>
      stageFlags{
          vk::PipelineStageFlagBits::eColorAttachmentOutput,
          vk::PipelineStageFlagBits::eVertexInput};
  std::array<vk::Semaphore, 2>
      waitSemaphores{
          *Blackframe::Renderer::presentCompleteSemaphores[Blackframe::Renderer::currentFrame],
          *Blackframe::Renderer::transferComplitionSemaphore};
  std::array<vk::Semaphore, 2>
      signalSemaphores{
          *Blackframe::Renderer::rendererFinishedSemaphores[imageIndex],
          *Blackframe::Renderer::graphicsComplitionSemaphore};

  cameraDirty(Blackframe::Renderer::currentFrame);

  const vk::SubmitInfo submitInfo{
      .pNext = timelineSemaphoreValues,
      .waitSemaphoreCount = 2,
      .pWaitSemaphores = waitSemaphores.data(),
      .pWaitDstStageMask = stageFlags.data(),
      .commandBufferCount = 1,
      .pCommandBuffers = &*Blackframe::Renderer::graphicsCommandBuffers[Blackframe::Renderer::currentFrame],
      .signalSemaphoreCount = 2,
      .pSignalSemaphores = signalSemaphores.data()};

  Blackframe::Renderer::graphicsQueue.submit(submitInfo, *Blackframe::Renderer::inFlightFences[Blackframe::Renderer::currentFrame]);

  const vk::PresentInfoKHR presentInfoKHR{
      .waitSemaphoreCount = 1,
      .pWaitSemaphores = &*Blackframe::Renderer::rendererFinishedSemaphores[imageIndex],
      .swapchainCount = 1,
      .pSwapchains = &*Blackframe::Renderer::swapChain,
      .pImageIndices = &imageIndex};
  auto res = Blackframe::Renderer::graphicsQueue.presentKHR(presentInfoKHR);
  if (res == vk::Result::eErrorOutOfDateKHR || res == vk::Result::eSuboptimalKHR) {
    Blackframe::Renderer::vk_recreateSwapChain();
    println("swapchain out of date due to image change");
  }

  Blackframe::Renderer::currentFrame = (Blackframe::Renderer::currentFrame + 1) % Blackframe::Renderer::MAX_FRAMES_IN_FLIGHT;
  //  println("renderering");
}
void BlackframeEngine::EngineLoop() {
  while (!glfwWindowShouldClose(GLFW::GLFW_WINDOW)) {
    glfwPollEvents();
    BlackframeEngine::EngineDrawFrame();
  }
}
void BlackframeEngine::EnginePollEvents() {}
void BlackframeEngine::EngineInitGLFW() {
  GLFW::initGLFW("blackframe", 1920, 1080);
}
void BlackframeEngine::EngineInitRenderer() {
  Blackframe::Renderer::initVulkan();
}
void BlackframeEngine::EngineInitScene() {}
