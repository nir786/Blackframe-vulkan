
#include "Renderer.hpp"
#include "GlfwWindow.hpp"
#include "Globals.hpp"
#include "Uniforms.hpp"
#include "Vertex.hpp"
#include "vulkan/vulkan.hpp"
#include <GLFW/glfw3.h>
#include <algorithm>
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <ios>
#include <limits>
#include <print>
#include <stdexcept>
#include <vulkan/vulkan_core.h>
#include <vulkan/vulkan_raii.hpp>
#include <vulkan/vulkan_to_string.hpp>
using namespace std;

namespace Blackframe::shaderCompilation {
static std::vector<char> readFile(const char *fileName) {
  std::ifstream file(fileName, std::ios::ate | std::ios::binary);
  if (!file.is_open())
    throw runtime_error("couldnt open the file" + string(fileName));
  std::vector<char> buffer(file.tellg());
  file.seekg(0, std::ios::beg);
  file.read(buffer.data(), static_cast<std::streamsize>(buffer.size()));
  file.close();
  return buffer;
}

}; // namespace Blackframe::shaderCompilation

namespace Blackframe::Renderer {

static vk::raii::DebugUtilsMessengerEXT debugMessenger{nullptr};
static VKAPI_ATTR vk::Bool32 VKAPI_CALL validationMessage(
    vk::DebugUtilsMessageSeverityFlagBitsEXT,
    vk::DebugUtilsMessageTypeFlagsEXT,
    const vk::DebugUtilsMessengerCallbackDataEXT *data, void *) {
  std::println(stderr, "Vulkan validation: {}", data->pMessage);
  return VK_FALSE;
}
static void setupDebugMessenger() {
  if (!enableValidationlayers)
    return;

  const vk::DebugUtilsMessengerCreateInfoEXT messengerInfo{
      .messageSeverity = vk::DebugUtilsMessageSeverityFlagBitsEXT::eWarning |
                         vk::DebugUtilsMessageSeverityFlagBitsEXT::eError,
      .messageType = vk::DebugUtilsMessageTypeFlagBitsEXT::eGeneral |
                     vk::DebugUtilsMessageTypeFlagBitsEXT::eValidation |
                     vk::DebugUtilsMessageTypeFlagBitsEXT::ePerformance,
      .pfnUserCallback = validationMessage};
  debugMessenger = vk::raii::DebugUtilsMessengerEXT(instance, messengerInfo);
}
void initVulkan() {
  auto glfwExtentions = glfwGetRequiredInstanceExtensions(&glfwExtentionCount);
  if (!glfwExtentions)
    throw runtime_error("GLFW could not provide the required Vulkan extensions");

  std::vector<const char *> requiredExtensions(glfwExtentions, glfwExtentions + glfwExtentionCount);
  if (enableValidationlayers)
    requiredExtensions.push_back(vk::EXTDebugUtilsExtensionName);

  auto extensionProperties = context.enumerateInstanceExtensionProperties();
  for (const char *extension : requiredExtensions) {
    if (std::ranges::none_of(extensionProperties, [extension](const auto &property) {
          return strcmp(property.extensionName, extension) == 0;
        }))
      throw runtime_error("Required instance extension not supported: " + std::string(extension));
  }
  auto requiredLayers = vk_createValidationLayers();

  createInfo.pApplicationInfo = &appInfo;
  createInfo.enabledExtensionCount = static_cast<uint32_t>(requiredExtensions.size());
  createInfo.ppEnabledExtensionNames = requiredExtensions.data();
  createInfo.ppEnabledLayerNames = requiredLayers.data();
  createInfo.enabledLayerCount = static_cast<uint32_t>(requiredLayers.size());

  instance = vk::raii::Instance(context, createInfo);
  setupDebugMessenger();
  println("instance was created");
  vk_createSurface();
  vk_pickPhysicalDevice();
  vk_createLogicalDevice();
  vk_createSwapChain();
  vk_createImageViews();

  vk_createDescriptorSetLayout();
  vk_createGraphicsPipeline();
  vk_createUniformBuffers();
  vk_createDescriptorPool();
  vk_createDescriptorSets();
  vk_createCommandPool();
  vk_createBuffer();
  vk_createCommandBuffer();
  vk_createSyncObjects();
}
std::vector<char const *> vk_createValidationLayers() {
  std::vector<char const *> requiredLayers;
  if (enableValidationlayers)
    requiredLayers.assign(validationLayers.begin(), validationLayers.end());

  auto layerProperties = context.enumerateInstanceLayerProperties();
  // clang-format off
  // 
  auto unsupportedLayerIt = ranges::find_if(requiredLayers,[&layerProperties](auto const & requiredLayer){
		  return std::ranges::none_of(layerProperties , [requiredLayer](auto const & layerProperty){
				  return strcmp(layerProperty.layerName, requiredLayer) ==0 ;
				  });
		        });

  // clang-format on
  if (unsupportedLayerIt != requiredLayers.end()) {
    throw runtime_error("Required layer not supported" + string(*unsupportedLayerIt));
  }
  println("All required layers are supported");
  return requiredLayers;
}
// jrt
bool isDeviceSuitable(vk::raii::PhysicalDevice const &physicalDevice) {
  bool supportsVulkan1_4 = physicalDevice.getProperties().apiVersion >= vk::ApiVersion14;
  auto queueFamilies = physicalDevice.getQueueFamilyProperties();
  bool supportsGraphics = std::ranges::any_of(queueFamilies, [](auto const &qfp) { return !!(qfp.queueFlags & vk::QueueFlagBits::eGraphics); });

  auto availableDeviceExtensions = physicalDevice.enumerateDeviceExtensionProperties();
  bool supportsAllRequiredExtensions =
      std::ranges::all_of(requiredDeviceExtension,
                          [&availableDeviceExtensions](auto const &requiredDeviceExtension) {
                            return std::ranges::any_of(availableDeviceExtensions,
                                                       [requiredDeviceExtension](auto const &availableDeviceExtension) { return strcmp(availableDeviceExtension.extensionName, requiredDeviceExtension) == 0; });
                          });

  // Check if the physicalDevice supports the required features (shader draw parameters, dynamic rendering and extended dynamic state)
  auto features = physicalDevice.template getFeatures2<vk::PhysicalDeviceFeatures2,
                                                       vk::PhysicalDeviceVulkan11Features,
                                                       vk::PhysicalDeviceVulkan13Features,
                                                       vk::PhysicalDeviceExtendedDynamicStateFeaturesEXT>();

  bool supportsRequiredFeatures = features.template get<vk::PhysicalDeviceVulkan11Features>().shaderDrawParameters &&
                                  features.template get<vk::PhysicalDeviceVulkan13Features>().dynamicRendering &&
                                  features.template get<vk::PhysicalDeviceExtendedDynamicStateFeaturesEXT>().extendedDynamicState;

  const auto &feature = features.get<vk::PhysicalDeviceVulkan13Features>();
  println("dynamicRenderering {} synchronization {}", bool(feature.dynamicRendering), bool(feature.synchronization2));

  // Return true if the physicalDevice meets all the criteria
  return supportsVulkan1_4 &&
         supportsGraphics && supportsAllRequiredExtensions && supportsRequiredFeatures;
}
void vk_pickPhysicalDevice() {
  std::vector<vk::raii::PhysicalDevice> physicalDevices = instance.enumeratePhysicalDevices();
  // clang-format off
 vector<uint32_t> versions ={ vk::ApiVersion10,vk::ApiVersion11 ,
		  vk::ApiVersion12 , vk::ApiVersion13 , vk::ApiVersion14};


  std::ranges::for_each(physicalDevices, [&](const auto & gpu) {
		   auto  p = gpu.getProperties();
		  println("Device Properties\n Device name: {} | Device type: {} | Image dimensions{} | is suitable {}" 
				  ,p.deviceName.data(),vk::to_string(p.deviceType),p.limits.maxImageDimension2D 
				  , isDeviceSuitable(gpu));});

  auto const devIter = std::ranges::find_if(physicalDevices, [&](auto const &physicalDevice) 
		  { return isDeviceSuitable(physicalDevice); });
  if (devIter == physicalDevices.end()) {
    throw std::runtime_error("failed to find a suitable GPU!");
  }
 physicalDevice = *devIter;
  // clang-format on
  auto props = physicalDevice.getProperties();

  println("GPU picked:{}", props.deviceName.data());
  println("apiVerson :{}", props.apiVersion);
  println("VK_API_VERSION_MINOR{} , VK_API_VERSION_MAJOR{}",
          VK_API_VERSION_MINOR(props.driverVersion), VK_API_VERSION_MAJOR(props.driverVersion));
}
// rt
void vk_createLogicalDevice() {
  vector<vk::QueueFamilyProperties> queueFamilyProperty = physicalDevice.getQueueFamilyProperties();

  /*
    int i = 0;
    ranges::for_each(queueFamilyProperty, [&i](auto const &family) {
      println("Family:{} | Queues:{} |Surface support:{}| Present:{}", i, family.queueCount, vk::to_string(family.queueFlags), bool(physicalDevice.getSurfaceSupportKHR(i, *surface)));
      i++;
    });
    // clang-format off
    for(uint32_t qfpIndex = 0 ; qfpIndex < queueFamilyProperty.size(); ++qfpIndex){
            if((queueFamilyProperty[qfpIndex].queueFlags & vk::QueueFlagBits::eGraphics)&&
                            physicalDevice.getSurfaceSupportKHR(qfpIndex, surface)){
                    graphicsQueueIndex = qfpIndex ;
                    break;
            }
    }
    if(graphicsQueueIndex == unsigned(~0)){
            throw runtime_error("Could not find a queue for graphics and present -> termination");
    }



    println("Family:{} | Queues:{} |Surface support:{}| Present:{}", graphicsQueueIndex, queueFamilyProperty[graphicsQueueIndex].queueCount, vk::to_string(queueFamilyProperty[graphicsQueueIndex].queueFlags), bool(physicalDevice.getSurfaceSupportKHR(graphicsQueueIndex, *surface)));


    float queuePriority = 0.5f;



    vk::DeviceQueueCreateInfo deviceQueueCreateInfo{.queueFamilyIndex = graphicsQueueIndex,
                                                    .queueCount =1 , .pQueuePriorities = &queuePriority};
  */
  std::vector<vk::DeviceQueueCreateInfo> deviceQueueCreateInfos;
  deviceQueueCreateInfos.emplace_back(vk_createGraphicsQueue(queueFamilyProperty));
  deviceQueueCreateInfos.emplace_back(vk_createTransferQueue(queueFamilyProperty));

  vk::StructureChain<vk::PhysicalDeviceFeatures2,
                     vk::PhysicalDeviceVulkan11Features,
                     vk::PhysicalDeviceVulkan12Features,
                     vk::PhysicalDeviceVulkan13Features,
                     vk::PhysicalDeviceExtendedDynamicStateFeaturesEXT>
      featureChain = {{},
                      {.shaderDrawParameters = true},
                      {.timelineSemaphore = true},
                      {
                          .synchronization2 = true,
                          .dynamicRendering = true,
                      },
                      {.extendedDynamicState = true}};

  vk::DeviceCreateInfo deviceCreateInfo{
      .pNext = &featureChain.get<vk::PhysicalDeviceFeatures2>(),
      .queueCreateInfoCount = static_cast<uint32_t>(deviceQueueCreateInfos.size()),
      .pQueueCreateInfos = deviceQueueCreateInfos.data(),
      .enabledExtensionCount = static_cast<uint32_t>(requiredDeviceExtension.size()),
      .ppEnabledExtensionNames = requiredDeviceExtension.data()};
  device = vk::raii::Device{physicalDevice, deviceCreateInfo};
  graphicsQueue = vk::raii::Queue{device, graphicsQueueIndex, 0};
  transferQueue = vk::raii::Queue{device, transferQueueIndex, 0};
  println("Logical device and graphicsQueue were created");
  // clang-format on

} // this one is working on a queue essentially in fulkan we can have multiple queues for many diffrent things a queue for
  // graphics tasks a queue for geometry shaders essentially and many more thinkgs [ps im not sure draw indirect counts as a diffrent queue ]

void vk_createSurface() {
  VkSurfaceKHR _surface;
  if (glfwCreateWindowSurface(*instance, GLFW::GLFW_WINDOW, nullptr, &_surface) != 0) {
    throw runtime_error("failed to create window surface!");
  }
  surface = vk::raii::SurfaceKHR(instance, _surface);
  println("surface was created");
}
vk::SurfaceFormatKHR chooseSwapSurfaceFormat(std::vector<vk::SurfaceFormatKHR> const &availableFormats) {
  assert(!availableFormats.empty());
  const auto formatIt = ranges::find_if(availableFormats, [](const auto &format) { return format.format == vk::Format::eB8G8R8A8Srgb && format.colorSpace == vk::ColorSpaceKHR::eSrgbNonlinear; });

  if (formatIt != availableFormats.end())
    println("found eB8G8R8A8Srgb and eSrgbNonLinear");

  return formatIt != availableFormats.end() ? *formatIt : availableFormats[0];
}
vk::PresentModeKHR chooseSwapPresentMode(std::vector<vk::PresentModeKHR> const &availablePresentModes) {
  assert(ranges::any_of(availablePresentModes, [](auto presentMode) { return presentMode == vk::PresentModeKHR::eFifo; }));
  return ranges::any_of(availablePresentModes, [](const vk::PresentModeKHR value) { return vk::PresentModeKHR::eMailbox == value; }) ? vk::PresentModeKHR::eMailbox : vk::PresentModeKHR::eFifo;
}
vk::Extent2D chooseSwapExtent(vk::SurfaceCapabilitiesKHR const &capabilities) {
  if (capabilities.currentExtent.width != numeric_limits<uint32_t>::max())
    return capabilities.currentExtent;
  return {
      clamp<uint32_t>(GLFW::WIDTH, capabilities.minImageExtent.width, capabilities.maxImageExtent.width),
      clamp<uint32_t>(GLFW::HEIGHT, capabilities.minImageExtent.height, capabilities.maxImageExtent.height)};
}
uint32_t chooseSwapMinImageCount(vk::SurfaceCapabilitiesKHR const &surfaceCapabilities) {
  auto minImageCount = max(3u, surfaceCapabilities.minImageCount);
  if ((0 < surfaceCapabilities.minImageCount) && (surfaceCapabilities.maxImageCount < minImageCount))
    minImageCount = surfaceCapabilities.maxImageCount;
  return minImageCount;
}
void vk_createSwapChain() {
  vk::SurfaceCapabilitiesKHR surfaceCapabilities = physicalDevice.getSurfaceCapabilitiesKHR(*surface);
  std::vector<vk::PresentModeKHR> availablePresentModes = physicalDevice.getSurfacePresentModesKHR(*surface);
  swapChainExtent = chooseSwapExtent(surfaceCapabilities);
  uint32_t minImageCount = chooseSwapMinImageCount(surfaceCapabilities);
  std::vector<vk::SurfaceFormatKHR> availableFormats = physicalDevice.getSurfaceFormatsKHR(*surface);
  swapChainFormat = chooseSwapSurfaceFormat(availableFormats);
  // clang-format off
  vk::SwapchainCreateInfoKHR swapChainCreateInfo = vk::SwapchainCreateInfoKHR{
	  .surface = *surface,
          .minImageCount = minImageCount,
          .imageFormat = swapChainFormat.format,
          .imageColorSpace = swapChainFormat.colorSpace,
          .imageExtent = swapChainExtent,
          .imageArrayLayers = 1,
          .imageUsage = vk::ImageUsageFlagBits::eColorAttachment,
          .imageSharingMode = vk::SharingMode::eExclusive,
          .preTransform = surfaceCapabilities.currentTransform,
          .compositeAlpha = vk::CompositeAlphaFlagBitsKHR::eOpaque,
          .presentMode = chooseSwapPresentMode(availablePresentModes),
          .clipped = true};

  // clang-format on
  swapChain = vk::raii::SwapchainKHR(device, swapChainCreateInfo);
  swapChainImages = swapChain.getImages();
  println("Swapchain was created");
}
void vk_createImageViews() {
  assert(swapChainImageViews.empty());
  vk::ImageViewCreateInfo imageViewCreateInfo{
      .viewType = vk::ImageViewType::e2D,
      .format = swapChainFormat.format,
      .subresourceRange = {vk::ImageAspectFlagBits::eColor, 0, 1, 0, 1}};
  for (auto &image : swapChainImages) {
    imageViewCreateInfo.image = image;
    swapChainImageViews.emplace_back(device, imageViewCreateInfo);
  }
  println("created image views");
}
[[nodiscard]] vk::raii::ShaderModule vk_createShaderModule(const vector<char> &code) {
  vk::ShaderModuleCreateInfo createInfo{.codeSize = code.size() * sizeof(char), .pCode = reinterpret_cast<const uint32_t *>(code.data())};
  return {device, createInfo};
}
void vk_createGraphicsPipeline() {
  // clang-format off
  vk::raii::ShaderModule sh = vk_createShaderModule(Blackframe::shaderCompilation::readFile("build/shaders/triangle.spv"));
  vk::PipelineShaderStageCreateInfo vertShaderInfo = {
	 						 .stage = vk::ShaderStageFlagBits::eVertex, 
	  						 .module = sh, .pName = "vertMain"};

  vk::PipelineShaderStageCreateInfo fragShaderInfo = {
	 						 .stage = vk::ShaderStageFlagBits::eFragment, 
	  						 .module = sh, .pName = "fragMain"};

  vk::PipelineShaderStageCreateInfo shaderStages[] = {vertShaderInfo, fragShaderInfo};
  std::vector<vk::DynamicState> dynamicStates ={vk::DynamicState::eViewport , vk::DynamicState::eScissor};
  vk::PipelineDynamicStateCreateInfo dynamicState { 
	  	  .dynamicStateCount = static_cast<uint32_t>(dynamicStates.size()),
		  .pDynamicStates = dynamicStates.data()};
  vk::PipelineVertexInputStateCreateInfo vertexInputInfo;
  Vertex::getVertexInfo(vertexInputInfo);
  vk::PipelineInputAssemblyStateCreateInfo inputAssembly{.topology = vk::PrimitiveTopology::eTriangleList};
  vk::PipelineViewportStateCreateInfo viewportState{.viewportCount =1 , .scissorCount = 1 };
  vk::PipelineRasterizationStateCreateInfo rastirizer{
	  .depthClampEnable = vk::False,
  	  .rasterizerDiscardEnable = vk::False,
  	  .polygonMode = vk::PolygonMode::eFill,
          .cullMode = vk::CullModeFlagBits::eBack,
          .frontFace = vk::FrontFace::eCounterClockwise, 
  	  .depthBiasEnable = vk::False, 
  	  .lineWidth =1.0f};
  vk::PipelineMultisampleStateCreateInfo multisampling{
	  .rasterizationSamples =vk::SampleCountFlagBits::e1 ,
	  .sampleShadingEnable = vk::False};
//depth and stencil testing space // use vk::pipelinedepthstencilstatecreateInfo
vk::PipelineColorBlendAttachmentState colorBlendAttachment{
    .blendEnable         = vk::True,
    .srcColorBlendFactor = vk::BlendFactor::eSrcAlpha,
    .dstColorBlendFactor = vk::BlendFactor::eOneMinusSrcAlpha,
    .colorBlendOp        = vk::BlendOp::eAdd,
    .srcAlphaBlendFactor = vk::BlendFactor::eOne,
    .dstAlphaBlendFactor = vk::BlendFactor::eZero,
    .alphaBlendOp        = vk::BlendOp::eAdd,
    .colorWriteMask      = vk::ColorComponentFlagBits::eR|
	   		   vk::ColorComponentFlagBits::eG| 
			   vk::ColorComponentFlagBits::eB| 
			   vk::ColorComponentFlagBits::eA};
vk::PipelineColorBlendStateCreateInfo colorBlending{
    .logicOpEnable = vk::False, .logicOp = vk::LogicOp::eCopy, .attachmentCount = 1, .pAttachments = &colorBlendAttachment};

//vk::PipelineLayoutCreateInfo pipelineLayoutInfo{.setLayoutCount = 0, .pushConstantRangeCount = 0};
//pipelineLayout = vk::raii::PipelineLayout(device, pipelineLayoutInfo);
//

vk::StructureChain<vk::GraphicsPipelineCreateInfo, vk::PipelineRenderingCreateInfo>pipelineCreateInfo ={{
     .stageCount          = 2,
     .pStages             = shaderStages,
     .pVertexInputState   = &vertexInputInfo,
     .pInputAssemblyState = &inputAssembly,
     .pViewportState      = &viewportState,
     .pRasterizationState = &rastirizer,
     .pMultisampleState   = &multisampling,
     .pColorBlendState    = &colorBlending,
     .pDynamicState       = &dynamicState,
     .layout              = pipelineLayout,
     .renderPass          = nullptr},
    {.colorAttachmentCount = 1, .pColorAttachmentFormats = &swapChainFormat.format}};



graphicsPipeline = vk::raii::Pipeline(device , nullptr, pipelineCreateInfo.get<vk::GraphicsPipelineCreateInfo>());
println("graphics pipeline initilized for triangle.slang");
  // clang-format on
}
// clang-format off
void vk_createDescriptorSetLayout() {

  vk::DescriptorSetLayoutBinding uboCameraLayoutBinding{
      .binding = 0, .descriptorType = vk::DescriptorType::eUniformBuffer, 
      .descriptorCount = 1, .stageFlags = vk::ShaderStageFlagBits::eVertex};
  vk::DescriptorSetLayoutCreateInfo layoutInfo{.bindingCount = 1 , .pBindings=&uboCameraLayoutBinding};
  cameraDescriptorSetLayout = vk::raii::DescriptorSetLayout(device , layoutInfo); 

  vk::PipelineLayoutCreateInfo pipelineLayoutInfo{
	  .setLayoutCount =1, 
	  .pSetLayouts =&*cameraDescriptorSetLayout,
	  .pushConstantRangeCount = 0}; 
  pipelineLayout = vk::raii::PipelineLayout(device , pipelineLayoutInfo);
  println("Descritor set created ");
}
void vk_createDescriptorSets(){

std::vector<vk::DescriptorSetLayout> layouts(MAX_FRAMES_IN_FLIGHT, *cameraDescriptorSetLayout);
vk::DescriptorSetAllocateInfo        allocInfo{.descriptorPool     = cameraDescriptorPool,
                                               .descriptorSetCount = static_cast<uint32_t>(layouts.size()),
                                               .pSetLayouts        = layouts.data()};

cameraDescriptorSets = device.allocateDescriptorSets(allocInfo);
for(uint32_t i = 0 ; i < MAX_FRAMES_IN_FLIGHT ; ++i){

	vk::DescriptorBufferInfo bufferInfo{
		.buffer = vertexUniformBuffers[i],
		.offset = 0,  
		.range = sizeof(Resources::Uniforms::CameraUniformObject)};
	vk::WriteDescriptorSet   descriptorWrite{.dstSet          = cameraDescriptorSets[i],
                                         .dstBinding      = 0,
                                         .dstArrayElement = 0,
                                         .descriptorCount = 1,
                                         .descriptorType  = vk::DescriptorType::eUniformBuffer,
                                         .pBufferInfo     = &bufferInfo};
	device.updateDescriptorSets(descriptorWrite,{});
}
}
void vk_createDescriptorPool(){
	vk::DescriptorPoolSize poolSize{.type = vk::DescriptorType::eUniformBuffer ,.descriptorCount = MAX_FRAMES_IN_FLIGHT};
	vk::DescriptorPoolCreateInfo poolInfo{.flags = vk::DescriptorPoolCreateFlagBits::eFreeDescriptorSet , .maxSets= MAX_FRAMES_IN_FLIGHT , .poolSizeCount = 1 , .pPoolSizes = &poolSize};
	cameraDescriptorPool = vk::raii::DescriptorPool(device , poolInfo);

}
// clang-format on 
void vk_createCommandPool() {
  vk_createGraphicsCommandPool();
  vk_createTransferCommandPool();
}
void vk_createCommandBuffer() {
  vk_createGraphicsCommandBuffer();
  vk_createTransferCommandBuffer();
}
// clang-format off
void transition_image_layout(
	    uint32_t                imageIndex,
	    vk::ImageLayout         old_layout,
	    vk::ImageLayout         new_layout,
	    vk::AccessFlags2        src_access_mask,
	    vk::AccessFlags2        dst_access_mask,
	    vk::PipelineStageFlags2 src_stage_mask,
	    vk::PipelineStageFlags2 dst_stage_mask)
{
		vk::ImageMemoryBarrier2 barrier = {
		    .srcStageMask        = src_stage_mask,
		    .srcAccessMask       = src_access_mask,
		    .dstStageMask        = dst_stage_mask,
		    .dstAccessMask       = dst_access_mask,
		    .oldLayout           = old_layout,
		    .newLayout           = new_layout,
		    .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
		    .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
		    .image               = swapChainImages[imageIndex],
		    .subresourceRange    = {
		           .aspectMask     = vk::ImageAspectFlagBits::eColor,
		           .baseMipLevel   = 0,
		           .levelCount     = 1,
		           .baseArrayLayer = 0,
		           .layerCount     = 1}};
		vk::DependencyInfo dependency_info = {
		    .dependencyFlags         = {},
		    .imageMemoryBarrierCount = 1,
		    .pImageMemoryBarriers    = &barrier};
    graphicsCommandBuffers[currentFrame].pipelineBarrier2(dependency_info);
}
// clang-format on
void vk_recordTransferCommandBuffer() {
  transferCommandBuffer.begin({});
  vk::BufferCopy region{
      .srcOffset = 0,
      .dstOffset = 0,
      .size = Vertex::VerteciesSize};
  transferCommandBuffer.copyBuffer(stagingBuffer, vertexBuffer, region);
  println("vertecies size:{} , indecies size:{}", Vertex::VerteciesSize, Vertex::IndicesSize);
  vk::BufferCopy regionIndeces{
      .srcOffset = Vertex::VerteciesSize,
      .dstOffset = 0,
      .size = Vertex::IndicesSize};
  transferCommandBuffer.copyBuffer(stagingBuffer, indeciesBuffer, regionIndeces);

  transferCommandBuffer.end();
}
void vk_recordCommandBuffer(uint32_t imageIndex) {
  // clang-format on
  graphicsCommandBuffers[currentFrame].begin({});
  transition_image_layout(imageIndex,
                          vk::ImageLayout::eUndefined,
                          vk::ImageLayout::eColorAttachmentOptimal,
                          {},
                          vk::AccessFlagBits2::eColorAttachmentWrite,
                          vk::PipelineStageFlagBits2::eColorAttachmentOutput,
                          vk::PipelineStageFlagBits2::eColorAttachmentOutput);

  vk::ClearValue clearColor = vk::ClearColorValue(0.0f, 0.0f, 0.0f, 1.0f);
  vk::RenderingAttachmentInfo attachmentInfo = {
      .imageView = swapChainImageViews[imageIndex],
      .imageLayout = vk::ImageLayout::eColorAttachmentOptimal,
      .loadOp = vk::AttachmentLoadOp::eClear,
      .storeOp = vk::AttachmentStoreOp::eStore,
      .clearValue = clearColor};
  vk::RenderingInfo renderingInfo = {
      .renderArea = {.offset{0, 0}, .extent = swapChainExtent},
      .layerCount = 1,
      .colorAttachmentCount = 1,
      .pColorAttachments = &attachmentInfo};
  graphicsCommandBuffers[currentFrame].beginRendering(renderingInfo);
  graphicsCommandBuffers[currentFrame].bindPipeline(vk::PipelineBindPoint::eGraphics, *graphicsPipeline);
  graphicsCommandBuffers[currentFrame].setViewport(0, vk::Viewport(0.0f, static_cast<float>(swapChainExtent.height),
                                                                   static_cast<float>(swapChainExtent.width),
                                                                   -static_cast<float>(swapChainExtent.height), 0.0f, 1.0f));
  graphicsCommandBuffers[currentFrame].setScissor(0, vk::Rect2D(vk::Offset2D(0, 0), swapChainExtent));
  graphicsCommandBuffers[currentFrame].bindVertexBuffers(0, *vertexBuffer, {0});
  graphicsCommandBuffers[currentFrame].bindIndexBuffer(*indeciesBuffer, 0, vk::IndexType::eUint16);
  graphicsCommandBuffers[currentFrame].bindDescriptorSets(vk::PipelineBindPoint::eGraphics, pipelineLayout, 0, *cameraDescriptorSets[currentFrame], nullptr);

  // graphicsCommandBuffers[currentFrame].draw(Vertex::cubeVertices.size(), 1, 0, 0);
  graphicsCommandBuffers[currentFrame].drawIndexed(Vertex::cubeIndices.size(), 1, 0, 0, 0);

  graphicsCommandBuffers[currentFrame].endRendering();
  transition_image_layout(imageIndex,
                          vk::ImageLayout::eColorAttachmentOptimal,
                          vk::ImageLayout::ePresentSrcKHR,
                          vk::AccessFlagBits2::eColorAttachmentWrite,
                          vk::AccessFlags2{},
                          vk::PipelineStageFlagBits2::eColorAttachmentOutput,
                          vk::PipelineStageFlagBits2::eBottomOfPipe);

  graphicsCommandBuffers[currentFrame].end();
  // clang-format off
}
void vk_createSyncObjects(){

	
	for(size_t i = 0 ; i< MAX_FRAMES_IN_FLIGHT ; ++i){
	presentCompleteSemaphores.emplace_back(vk::raii::Semaphore(device,vk::SemaphoreCreateInfo()));
	inFlightFences.emplace_back( vk::raii::Fence(device,{.flags = vk::FenceCreateFlagBits::eSignaled}));
	}

	for(size_t i = 0 ; i < swapChainImages.size(); ++i)
		rendererFinishedSemaphores.emplace_back(vk::raii::Semaphore(device,vk::SemaphoreCreateInfo()));


	graphicsComplitionSemaphore = vk::raii::Semaphore(device,
			vk::SemaphoreCreateInfo{.pNext=  
			vk::SemaphoreTypeCreateInfo{.semaphoreType= vk::SemaphoreType::eTimeline , .initialValue =0}});

	transferComplitionSemaphore= vk::raii::Semaphore(device,
			vk::SemaphoreCreateInfo{.pNext=  
			vk::SemaphoreTypeCreateInfo{.semaphoreType= vk::SemaphoreType::eTimeline , .initialValue =0}});

	
}
void vk_cleanupSwapChain(){
	swapChainImageViews.clear(); 
	swapChain = nullptr ; 

}
void vk_cleanup(){
	vk_cleanupSwapChain(); 

}
void vk_recreateSwapChain(){
	glfwGetFramebufferSize(GLFW::GLFW_WINDOW,&GLFW::WIDTH , &GLFW::HEIGHT); 
	while((GLFW::WIDTH == 0 && GLFW::HEIGHT == 0) &&!glfwWindowShouldClose(GLFW::GLFW_WINDOW)){
		glfwGetFramebufferSize(GLFW::GLFW_WINDOW, &GLFW::WIDTH, &GLFW::HEIGHT); 
		glfwWaitEvents();
	}//handles if the window is minimized so its idling instead of doing shit 
	if(glfwWindowShouldClose(GLFW::GLFW_WINDOW))
		return; 
	device.waitIdle(); 
	vk_cleanupSwapChain();
	vk_createSwapChain(); 
	vk_createImageViews();
	std::vector <vk::raii::Semaphore> rendererFinishedSemaphores_cp; 

	for(size_t i = 0 ; i < swapChainImages.size(); ++i)
		rendererFinishedSemaphores_cp.emplace_back(vk::raii::Semaphore(device,vk::SemaphoreCreateInfo()));

	rendererFinishedSemaphores = std::move(rendererFinishedSemaphores_cp); 



}

//////////////////////////////////////asset shit 

std::pair<uint32_t , vk::DeviceSize> vk_bufferMemRequirments(vk::raii::Buffer& buffer){

	vk::MemoryRequirements memRequirments = buffer.getMemoryRequirements();
        vk::PhysicalDeviceMemoryProperties memProperties=  physicalDevice.getMemoryProperties();
	
	uint32_t flagvalue = memProperties.memoryTypeCount; 
	for(uint32_t i = 0 ; i <memProperties.memoryTypeCount; ++i){
	if(memRequirments.memoryTypeBits &(1 << i)&&((memProperties.memoryTypes[i].propertyFlags) & 
			 (vk::MemoryPropertyFlagBits::eDeviceLocal | vk::MemoryPropertyFlagBits::eHostCoherent)) == 
			(vk::MemoryPropertyFlagBits::eDeviceLocal | vk::MemoryPropertyFlagBits::eHostCoherent)){
	flagvalue = i ; 
	break;
			}
	}

	if(flagvalue == memProperties.memoryTypeCount){
	throw runtime_error(std::format( "couldnt find memory with the required flags {} {}" , 
				vk::to_string(vk::MemoryPropertyFlagBits::eDeviceLocal ),
				vk::to_string(vk::MemoryPropertyFlagBits::eHostCoherent)));
	}
	return {flagvalue , static_cast<uint32_t>(memRequirments.size)};   

}
 // clang-format off
void vk_createUniformBuffers() {//goddamn this will be ugly makefunction dude
	for(uint32_t i = 0 ; i < MAX_FRAMES_IN_FLIGHT ; ++i){
		vk::BufferCreateInfo uniformBufferInfo{ 
		.size = sizeof(Blackframe::Resources::Uniforms::CameraUniformObject),
		.usage = vk::BufferUsageFlagBits::eUniformBuffer,
		.sharingMode = vk::SharingMode::eExclusive 
		};	
		vertexUniformBuffers.emplace_back(vk::raii::Buffer(device ,uniformBufferInfo));
		vk::MemoryRequirements memRequirments =vertexUniformBuffers[i].getMemoryRequirements();
        	vk::PhysicalDeviceMemoryProperties memProperties=  physicalDevice.getMemoryProperties();
		uint32_t flagRequirmentFound = memProperties.memoryTypeCount ;
		uint32_t fl = 0;
		for(uint32_t c = 0 ; c < flagRequirmentFound ;++c){
			if( memRequirments.memoryTypeBits &(1 << c)
			&&((memProperties.memoryTypes[c].propertyFlags) 
			& (vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent ))){

				break; 
			}
			fl ++ ;
		}

		if(fl == flagRequirmentFound)
			throw runtime_error("couldnt find memory requirments for unifom buffers"); 
		vk::MemoryAllocateInfo memUnifomInfo{
			.allocationSize = sizeof(Blackframe::Resources::Uniforms::CameraUniformObject),
			.memoryTypeIndex =fl 
		};
		vertexUniformBufferMemory.emplace_back(device,memUnifomInfo);
		vertexUniformBuffers[i].bindMemory(*vertexUniformBufferMemory[i], 0);
		vertexUnifomBufferMappedMemory.emplace_back(vertexUniformBufferMemory[i].mapMemory(0,
					sizeof(Blackframe::Resources::Uniforms::CameraUniformObject)));
		memcpy(vertexUnifomBufferMappedMemory[i], 
				 &Blackframe::Resources::Globals::engineCamera 
				,sizeof(Blackframe::Resources::Globals::engineCamera));
	//	vertexUniformBufferMemory[i].unmapMemory();

		//TODO is this function niggerlishus or just devine intervention IS THIS TOO MUCH VOODO FOR ONE FUNCTION	
	}
	println("uniform buffer have been mapped");

}
// clang-format on

// clang-format off

// clang-format on
void vk_reallocBufferMemory(vk::raii::DeviceMemory &bufferMemory, const void *data, uint32_t size) {
  void *dat = bufferMemory.mapMemory(0, size);
  memcpy(dat, data, size);
  bufferMemory.unmapMemory();
}
void vk_createBuffer() {

  /////////////////////////////////////////staging buffer////////////////////////////////
  vk::BufferCreateInfo stagingBufferInfo{
      .size = Vertex::VerteciesSize + Vertex::IndicesSize,
      .usage = vk::BufferUsageFlagBits::eTransferSrc,
      .sharingMode = vk::SharingMode::eExclusive};
  stagingBuffer = vk::raii::Buffer(device, stagingBufferInfo);
  std::pair<uint32_t, vk::DeviceSize> stagingData = vk_bufferMemRequirments(stagingBuffer);

  vk::MemoryAllocateInfo memStagingInfo{
      .allocationSize = stagingData.second,
      .memoryTypeIndex = stagingData.first};

  stagingBufferMemory = vk::raii::DeviceMemory(device, memStagingInfo);
  stagingBuffer.bindMemory(*stagingBufferMemory, 0);
  // vk_reallocBufferMemory(stagingBufferMemory, Vertex::cubeVertices.data(), Vertex::VerteciesSize + Vertex::IndicesSize);
  void *dat = stagingBufferMemory.mapMemory(0, Vertex::VerteciesSize + Vertex::IndicesSize);
  memcpy(dat, Vertex::cubeVertices.data(), Vertex::VerteciesSize);
  void *cdat = static_cast<void *>(static_cast<char *>(dat) + Vertex::VerteciesSize);
  memcpy(cdat, Vertex::cubeIndices.data(), Vertex::IndicesSize);
  stagingBufferMemory.unmapMemory();

  ////////////////////////////////////////////////////////////////////////////////////////////
  /////////////////////////////////////////vertex buffer////////////////////////////////

  std::array<uint32_t, 2> queueIndexes{
      graphicsQueueIndex,
      transferQueueIndex};
  vk::BufferCreateInfo vertexBufferInfo{
      .size = sizeof(Blackframe::Vertex::Vertex) * Blackframe::Vertex::cubeVertices.size(),
      .usage = vk::BufferUsageFlagBits::eVertexBuffer | vk::BufferUsageFlagBits::eTransferDst,
      .sharingMode = vk::SharingMode::eConcurrent,
      .queueFamilyIndexCount = 2,
      .pQueueFamilyIndices = queueIndexes.data()

  };
  vertexBuffer = vk::raii::Buffer(device, vertexBufferInfo);

  std::pair<uint32_t, vk::DeviceSize> vertexData = vk_bufferMemRequirments(vertexBuffer);
  vk::MemoryAllocateInfo memVertexInfo{
      .allocationSize = vertexData.second,
      .memoryTypeIndex = vertexData.first};

  vertexBufferMemory = vk::raii::DeviceMemory(device, memVertexInfo);
  vertexBuffer.bindMemory(*vertexBufferMemory, 0);
  ///////////////////////////////////////////IndexBuffer-using the same index buffer//////////////////////////////////////////////
  vk::BufferCreateInfo indeciesBufferInfo{
      .size = sizeof(uint16_t) * Blackframe::Vertex::cubeIndices.size(),
      .usage = vk::BufferUsageFlagBits::eIndexBuffer | vk::BufferUsageFlagBits::eTransferDst,
      .sharingMode = vk::SharingMode::eConcurrent,
      .queueFamilyIndexCount = 2,
      .pQueueFamilyIndices = queueIndexes.data()

  };
  indeciesBuffer = vk::raii::Buffer(device, indeciesBufferInfo);

  std::pair<uint32_t, vk::DeviceSize> indeciesData = vk_bufferMemRequirments(indeciesBuffer);
  vk::MemoryAllocateInfo memIndeciesInfo{
      .allocationSize = indeciesData.second,
      .memoryTypeIndex = indeciesData.first};

  indeciesBufferMemory = vk::raii::DeviceMemory(device, memIndeciesInfo);
  indeciesBuffer.bindMemory(*indeciesBufferMemory, 0);
}
vk::DeviceQueueCreateInfo vk_createGraphicsQueue(vector<vk::QueueFamilyProperties> queueFamilyProperty) {
  // clang-format off
  for(uint32_t qfpIndex = 0 ; qfpIndex < queueFamilyProperty.size(); ++qfpIndex){
	  if((queueFamilyProperty[qfpIndex].queueFlags & vk::QueueFlagBits::eGraphics)&&
			  physicalDevice.getSurfaceSupportKHR(qfpIndex, surface)){
		  graphicsQueueIndex = qfpIndex ; 
		  break; 
	  }
  }

  if(graphicsQueueIndex == unsigned(~0)){
	  throw runtime_error("Could not find a queue for graphics and present -> termination");
  }



  println("Family:{} | Queues:{} |Surface support:{}| Present:{}", graphicsQueueIndex, queueFamilyProperty[graphicsQueueIndex].queueCount, vk::to_string(queueFamilyProperty[graphicsQueueIndex].queueFlags), bool(physicalDevice.getSurfaceSupportKHR(graphicsQueueIndex, *surface)));


//  float queuePriority = 0.5f; 



  vk::DeviceQueueCreateInfo deviceQueueCreateInfo{.queueFamilyIndex = graphicsQueueIndex,
	    					  .queueCount =1 , .pQueuePriorities = &graphicsQueuePriority};
  
  

  return deviceQueueCreateInfo;


}
vk::DeviceQueueCreateInfo vk_createTransferQueue( std::vector<vk::QueueFamilyProperties> queueFamilyProperty){
  for(uint32_t qfpIndex = 0 ; qfpIndex < queueFamilyProperty.size(); ++qfpIndex){
	  if(!(queueFamilyProperty[qfpIndex].queueFlags & vk::QueueFlagBits::eGraphics)
	   && (queueFamilyProperty[qfpIndex].queueFlags & vk::QueueFlagBits::eTransfer)){
		  transferQueueIndex= qfpIndex ; 
		  break; 
	  }
  }
  if(transferQueueIndex == unsigned(~0)) {
	  throw runtime_error("Could not find a queue for etransfer and without graphics-> termination");
  }

  println("Family:{} | Queues:{} |Surface support:{}| Present:{}", 
		  transferQueueIndex, queueFamilyProperty[transferQueueIndex].queueCount, 
		  vk::to_string(queueFamilyProperty[transferQueueIndex].queueFlags), 
		  bool(physicalDevice.getSurfaceSupportKHR(transferQueueIndex, *surface)));



  vk::DeviceQueueCreateInfo deviceQueueCreateInfo{.queueFamilyIndex = transferQueueIndex,
	    					  .queueCount =1 , .pQueuePriorities = &transferQueuePriority};
  return deviceQueueCreateInfo; 
 }
void vk_createGraphicsCommandPool(){
  vk::CommandPoolCreateInfo commandPoolInfo{
      .flags = vk::CommandPoolCreateFlagBits::eResetCommandBuffer,
      .queueFamilyIndex = graphicsQueueIndex};
  graphicsCommandPool = vk::raii::CommandPool(device, commandPoolInfo);

}
void vk_createTransferCommandPool(){
vk::CommandPoolCreateInfo commandPoolInfo{
      .flags = vk::CommandPoolCreateFlagBits::eResetCommandBuffer,
      .queueFamilyIndex = transferQueueIndex};
  transferCommandPool = vk::raii::CommandPool(device, commandPoolInfo);
}
void vk_createGraphicsCommandBuffer(){
  vk::CommandBufferAllocateInfo commandInfo{.commandPool = graphicsCommandPool, .level = vk::CommandBufferLevel::ePrimary, .commandBufferCount = MAX_FRAMES_IN_FLIGHT};
  graphicsCommandBuffers = vk::raii::CommandBuffers(device, commandInfo);

}
void vk_createTransferCommandBuffer(){

  vk::CommandBufferAllocateInfo commandInfo{.commandPool = transferCommandPool, .level = vk::CommandBufferLevel::ePrimary, .commandBufferCount = 1};

  std::vector<vk::raii::CommandBuffer> buffers =  vk::raii::CommandBuffers(device, commandInfo);
  transferCommandBuffer= std::move(buffers[0]); 
  }





}; // namespace Blackframe::Renderer
