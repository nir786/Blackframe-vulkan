#pragma once
#include "GlfwWindow.hpp"
#include "Renderer.hpp"
#include "Vertex.hpp"

class BlackframeEngine {
  glm::vec3 F{0.0f, 0.0f, -1.0f};
  glm::vec3 U{0.0f, 1.0f, 0.0f};
  glm::vec3 R{1.0f, 0.0f, 0.0f};
  glm::vec3 position{0.0f, 0.0f, 2.0f};

public:
  void EngineRun();

private:
  void cameraDirty(int frame);
  void EngineLoop();
  void EnginePollEvents();
  void EngineInitRenderer();
  void EngineInitScene();
  void EngineInitGLFW();
  void EngineDrawFrame();
};
