#include "GlfwWindow.hpp"
#include <GLFW/glfw3.h>
namespace GLFW {

void framebufferResizeCallback(GLFWwindow *window, int width, int height) {
  GLFW::framebufferResized = true;
}
void initGLFW(string context, int width, int height) {

  WIDTH = width;
  HEIGHT = height;
  CONTEXT_NAME = context;

  if (!glfwInit())
    println("glfw couldn't init");
  glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
  glfwWindowHint(GLFW_RESIZABLE, GLFW_TRUE);
  GLFW_WINDOW = glfwCreateWindow(WIDTH, HEIGHT, CONTEXT_NAME.c_str(), NULL, NULL);

  if (!GLFW_WINDOW)
    println("glfw window couldnt init");

  glfwShowWindow(GLFW_WINDOW);
  glfwFocusWindow(GLFW_WINDOW);

  println("platform {}", glfwGetPlatform());
  glfwSetFramebufferSizeCallback(GLFW_WINDOW, GLFW::framebufferResizeCallback);
  glfwSetInputMode(GLFW_WINDOW, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
}
void pollEvents() {
  glfwPollEvents();
}
bool shouldClose() {
  return glfwWindowShouldClose(GLFW_WINDOW);
}

}; // namespace GLFW
