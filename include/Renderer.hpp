
// TODO TO FINISH INDECIES RENDERING/TODO TO FINISH INDECIES RENDERING/TODO TO FINISH INDECIES RENDERING/TODO TO FINISH INDECIES RENDERING/TODO TO FINISH INDECIES RENDERING/TODO TO FINISH INDECIES RENDERING/TODO TO FINISH INDECIES RENDERING/TODO TO FINISH INDECIES RENDERING/TODO TO FINISH INDECIES RENDERING/TODO TO FINISH INDECIES RENDERING/TODO TO FINISH INDECIES RENDERING/TODO TO FINISH INDECIES RENDERING/TODO TO FINISH INDECIES RENDERING/TODO TO FINISH INDECIES RENDERING/TODO TO FINISH INDECIES RENDERING/TODO TO FINISH INDECIES RENDERING/TODO TO FINISH INDECIES RENDERING/TODO TO FINISH INDECIES RENDERING/TODO TO FINISH INDECIES RENDERING/TODO TO FINISH INDECIES RENDERING/TODO TO FINISH INDECIES RENDERING/TODO TO FINISH INDECIES RENDERING/TODO TO FINISH INDECIES RENDERING/TODO TO FINISH INDECIES RENDERING/TODO TO FINISH INDECIES RENDERING/TODO TO FINISH INDECIES RENDERING                          /TODO TO FINISH INDECIES RENDERING

#pragma once
//clang-format off
#include "vulkan/vulkan.hpp"
#include <cstdint>
#include <map>

#include <vulkan/vulkan.hpp>
#if defined(__INTELLIISENSE__) || !defined(USE_CPP2O_MODULES)
#include <vulkan/vulkan_raii.hpp>
#else
import vulkan_hpp
#endif
#include <glm/glm.hpp>

// clang-format on
using namespace std;
static_assert(VK_HEADER_VERSION_COMPLETE >= VK_MAKE_API_VERSION(0, 1, 4, 0), "vulkan header is older then 1.4");

namespace Blackframe::Renderer {

inline constexpr uint32_t WIDTH = 1920;
inline constexpr uint32_t HEIGHT = 1080;
inline const std::vector<char const *> validationLayers = {"VK_LAYER_KHRONOS_validation"};

#ifdef NDEBUG
inline constexpr bool enableValidationlayers = false;
#else
inline constexpr bool enableValidationlayers = true;
#endif

inline constexpr vk::ApplicationInfo appInfo{.pApplicationName = "blackframe",
                                             .applicationVersion = VK_MAKE_VERSION(1, 0, 0),
                                             .pEngineName = "blackframe",
                                             .engineVersion = VK_MAKE_VERSION(1, 0, 0),
                                             .apiVersion = vk::ApiVersion14};
inline constexpr uint32_t MAX_FRAMES_IN_FLIGHT = 2;

inline std::vector<char const *> requiredDeviceExtension = {vk::KHRSwapchainExtensionName};
inline uint32_t glfwExtentionCount = 0;
inline vk::raii::Context context{};
inline vk::InstanceCreateInfo createInfo;
inline vk::raii::Instance instance{nullptr};
inline uint32_t graphicsQueueIndex = ~0;
inline uint32_t transferQueueIndex = ~0;
inline float graphicsQueuePriority = 0.5f;
inline float transferQueuePriority = 0.5f;
inline uint32_t currentFrame = 0;
inline uint32_t dataInTransit = 0;
inline uint64_t graphicsCounter = 0;
inline uint64_t transferCounter = 0;
inline vk::raii::PhysicalDevice physicalDevice{nullptr};
inline vk::raii::Device device{nullptr};
inline vk::raii::Queue graphicsQueue{nullptr};
inline vk::raii::Queue transferQueue{nullptr};
inline vk::raii::Buffer buffer{nullptr};
inline vk::raii::SurfaceKHR surface{nullptr};
inline vk::raii::SwapchainKHR swapChain{nullptr};
inline vk::raii::PipelineLayout pipelineLayout{nullptr};
inline vk::raii::Pipeline graphicsPipeline{nullptr};
inline std::vector<vk::raii::CommandBuffer> graphicsCommandBuffers;
inline vk::raii::CommandPool graphicsCommandPool{nullptr};
inline vk::raii::CommandBuffer transferCommandBuffer{nullptr};
inline vk::raii::CommandPool transferCommandPool{nullptr};
inline std::vector<vk::raii::Semaphore> presentCompleteSemaphores;
inline std::vector<vk::raii::Semaphore> rendererFinishedSemaphores;
inline vk::raii::Semaphore graphicsComplitionSemaphore{nullptr};
inline vk::raii::Semaphore transferComplitionSemaphore{nullptr};

inline std::vector<vk::raii::Fence> inFlightFences;
inline std::vector<vk::Image> swapChainImages;
inline std::vector<vk::raii::ImageView> swapChainImageViews;
inline vk::SurfaceFormatKHR swapChainFormat;
inline vk::Extent2D swapChainExtent;
inline vk::raii::Buffer vertexBuffer{nullptr};
inline vk::raii::Buffer stagingBuffer{nullptr};
inline vk::raii::Buffer indeciesBuffer{nullptr};
inline vk::raii::DeviceMemory vertexBufferMemory{nullptr};
inline vk::raii::DeviceMemory stagingBufferMemory{nullptr};
inline vk::raii::DeviceMemory indeciesBufferMemory{nullptr};

inline vk::raii::DescriptorSetLayout cameraDescriptorSetLayout = nullptr;
inline vk::raii::PipelineLayout cameraPipelineLayout = nullptr;

inline std::vector<vk::raii::Buffer> vertexUniformBuffers;
inline std::vector<vk::raii::DeviceMemory> vertexUniformBufferMemory;
inline std::vector<void *> vertexUnifomBufferMappedMemory;
inline vk::raii::DescriptorPool cameraDescriptorPool = nullptr;
inline std::vector<vk::raii::DescriptorSet> cameraDescriptorSets;

void initVulkan();
std::vector<char const *> vk_createValidationLayers();

vk::DeviceQueueCreateInfo vk_createGraphicsQueue(vector<vk::QueueFamilyProperties>);
vk::DeviceQueueCreateInfo vk_createTransferQueue(vector<vk::QueueFamilyProperties>);
void vk_recordTransferCommandBuffer();
void vk_createGraphicsCommandPool();
void vk_createTransferCommandPool();
void vk_createGraphicsCommandBuffer();
void vk_createTransferCommandBuffer();

////////////////////////////////////////////////////////wip
void vk_pickPhysicalDevice();
void vk_createLogicalDevice();
void vk_createSurface();
void vk_createSwapChain();
void vk_createImageViews();
void vk_createGraphicsPipeline();
void vk_createDescriptorSetLayout();
void vk_createCommandBuffer();
void vk_createCommandPool();
void vk_createSyncObjects();
void vk_createBuffer();
////////////////////////uniforms//////////////////////
void vk_createUniformBuffers();
void vk_createDescriptorSets();
void vk_createDescriptorPool();
//
//
//
//
//

void vk_recordCommandBuffer(uint32_t);
void vk_createGlfwContext();
void vk_createInfo();
void vk_createInstance();
void vk_cleanupSwapChain();
void vk_cleanup();
void vk_recreateSwapChain();
//////////////////asset bullshit should defo not be here but whatevers
}; // namespace Blackframe::Renderer
