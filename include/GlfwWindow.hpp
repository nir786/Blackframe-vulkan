#pragma once
#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>

#include <print>
#include <string>

using namespace std;
namespace GLFW {
enum class GLFWErrors { GlfwInit };
inline int WIDTH;
inline int HEIGHT;
inline string CONTEXT_NAME;
inline GLFWwindow *GLFW_WINDOW;
inline bool framebufferResized = true;

void pollEvents();
bool shouldClose();
void resize(int width, int height);
void buffered();
void initGLFW(string context, int width, int height);
void glfwSetFramebufferSizeCallback(GLFWwindow *window, int width, int height);
}; // namespace GLFW
