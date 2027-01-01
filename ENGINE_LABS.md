# Hardware, queues and buffers

[All labs and setup](VULKAN_LABS.md) · Run `make shaders && make run` from the project root unless indicated otherwise.

Follow a frame from hardware selection to submission, then practice extracting small pieces of the backend. Most changes go in `src/Renderer.cpp`. Keep the buffer labs 15–18 together in one local function called once after `vk_createLogicalDevice()`. Elsewhere start fresh unless a lab says to keep an earlier edit.

**Before you start**, check for the earlier synchronization warning. The saved source calls `pipelineBarrier2` while the device feature chain only requests `dynamicRendering` in its Vulkan 1.3 entry. If that's still true, do lab 10 first and keep its change for later runs. Use startup prints for hardware experiments. You can temporarily silence the per-frame `println("renderering")` in `src/Blackframe.cpp`.

## 10. Supported versus enabled · 10 min

**[IDEA]** What does the driver report, and which features does Blackframe request? Compare `isDeviceSuitable` with `vk_createLogicalDevice`.

**[CHANGE]** After the feature query in `isDeviceSuitable`, print the two bits. Build and compare the output with the initializer in `featureChain`.

```cpp
const auto& v13 = features.get<vk::PhysicalDeviceVulkan13Features>();
std::println("dynamic rendering {}   synchronization2 {}",
             bool(v13.dynamicRendering), bool(v13.synchronization2));
```

**[TASK]** Require both bits in the suitability test. In the device chain use `{.synchronization2 = true, .dynamicRendering = true}` in declaration order. Run again and check for the earlier barrier warning. If there is no suitable GPU, report the missing feature during selection and stop there. DONE

## 11. Which GPU won? · 10 min

**[IDEA]** Does the engine rank devices or take the first one that passes? A physical device describes hardware or a software implementation. Your logical device is the interface you create to use it.

**[CHANGE]** In `vk_pickPhysicalDevice`, just before `find_if`, add a loop and run.

```cpp
for (const auto& gpu : physicalDevices) {
  const auto p = gpu.getProperties();
  std::println("{} | {} | max 2D dimension {} | suitable {}",
               p.deviceName.data(), vk::to_string(p.deviceType),
               p.limits.maxImageDimension2D, isDeviceSuitable(gpu));
}
```

**[TASK]** Add the API major and minor versions using `VK_API_VERSION_MAJOR` and `VK_API_VERSION_MINOR`. Print the four existing suitability checks individually for each candidate. Explain what happens if two devices pass. A single listed GPU is a perfectly good result.

## 12. Queue family 0 versus queue 0 · 15 min

**[IDEA]** A family advertises capabilities and a queue count. The logical device requests some queues from that family. Which two numbers does Blackframe pass to the queue constructor?

**[CHANGE]** After fetching `queueFamilyProperty` in `vk_createLogicalDevice`, print every family before the selection loop breaks early.

```cpp
for (uint32_t i = 0; i < queueFamilyProperty.size(); ++i) {
  const auto& family = queueFamilyProperty[i];
  std::println("family {} | {} queues | {} | present {}",
               i, family.queueCount, vk::to_string(family.queueFlags),
               bool(physicalDevice.getSurfaceSupportKHR(i, *surface)));
}
```

**[TASK]** Print the chosen family, number requested and queue index within that family. Find the same family in `vk_createCommandPool`. Explain why changing the final 0 in `Queue{device, queueIndex, 0}` to 1 would be invalid with the current request, even on a family offering eight queues. Leave the index alone.

## 13. Can this GPU present to this window? · 20 min

**[IDEA]** The suitability test checks graphics support. A later loop requires graphics and presentation in the same family. Can the first test pass while the second fails?

**[CHANGE]** In `isDeviceSuitable`, use the loop from lab 12 with the local `queueFamilies` vector. Compute a second boolean for whether any single family passes both checks. Print it alongside `supportsGraphics` and run. The surface already exists at this point in `initVulkan`.

**[TASK]** Extract the combined search into a function returning `std::optional<uint32_t>` from `<optional>`. Return `std::nullopt` after an unsuccessful search. Use it in both selection and device creation. Try a paper example with graphics only on family 0 and presentation only on family 1. What should this engine return given its single-queue design?

## 14. Recording versus executing · 10 min

**[IDEA]** A command pool provides storage for command buffers. A queue receives recorded work. Which operation actually hands the work to the driver for execution?

**[CHANGE]** In `EngineDrawFrame`, add a local `static bool trace = true;`. Use `if (trace) std::println("...");` immediately after recording, after `graphicsQueue.waitIdle()`, after `submit` and after `presentKHR`. Set `trace = false;` after the last print. Run once.

**[TASK]** Mark the earliest point the GPU could execute this frame's draw. Which submission could the existing idle wait possibly be waiting for? Find the flag in `vk_createCommandPool` that permits individual command buffer resets. Keep the waits in place. Returning from submit tells you the call returned, not when the GPU finished.

## 15. Map the GPU's memory · 15 min

**[IDEA]** A heap reports capacity. A memory type points to a heap and describes how you can access its memory. Several types can share a heap.

**[CHANGE]** Define `void inspectBuffer()` inside `Blackframe::Renderer` above `initVulkan`. Call it once after logical device creation. Put this in its body and run.

```cpp
const auto mem = physicalDevice.getMemoryProperties();
for (uint32_t i = 0; i < mem.memoryTypeCount; ++i) {
  const auto& type = mem.memoryTypes[i];
  const auto& heap = mem.memoryHeaps[type.heapIndex];
  std::println("type {} | heap {} | {} MiB | {}", i, type.heapIndex,
               heap.size / (1024 * 1024), vk::to_string(type.propertyFlags));
}
```

**[TASK]** Print each heap once using `memoryHeapCount`. Find a host-visible type and a device-local type. Can one type have both flags on your machine? Explain why summing the sizes in the first printout could overcount memory. Heap size alone doesn't tell you the available budget.

## 16. Ask a buffer what it needs · 10 min

**[IDEA]** How much memory does a 36-byte vertex buffer require on your driver? The unused `buffer{nullptr}` in `include/Renderer.hpp` is an empty handle. Use a local probe so this experiment cleans itself up.

**[CHANGE]** Append this inside `inspectBuffer` and run. No memory binding is needed to query requirements.

```cpp
vk::raii::Buffer probe(device, vk::BufferCreateInfo{
    .size = 36,
    .usage = vk::BufferUsageFlagBits::eVertexBuffer,
    .sharingMode = vk::SharingMode::eExclusive});
const auto req = probe.getMemoryRequirements();
std::println("required {} bytes | alignment {} | allowed types {:#x}",
             req.size, req.alignment, req.memoryTypeBits);
```

**[TASK]** Repeat with 37 and 4096 bytes. Record all three results, even if alignment stays constant. Which field constrains the offset where you bind memory? Restore 36 bytes before continuing.

## 17. Decode a bitmask · 15 min

**[IDEA]** Bit i of `memoryTypeBits` says whether type i is compatible with this particular buffer. You also want CPU access and coherent writes for this exercise.

**[CHANGE]** Append this loop after the requirements query. Run and compare the matching indices with lab 15.

```cpp
const auto wanted = vk::MemoryPropertyFlagBits::eHostVisible |
                    vk::MemoryPropertyFlagBits::eHostCoherent;
for (uint32_t i = 0; i < mem.memoryTypeCount; ++i) {
  bool allowed = (req.memoryTypeBits & (1u << i)) != 0;
  bool matches = (mem.memoryTypes[i].propertyFlags & wanted) == wanted;
  std::println("type {} | compatible {} | desired flags {}", i, allowed, matches);
}
```

**[TASK]** Save the first index passing both checks in `std::optional<uint32_t> selected;`. Include `<optional>`. If empty, print a message and return from the probe. Check your logic on paper with mask `0b1010` and desired flags available on types 0 and 3. Don't assume type 0 is usable.

## 18. Write a real buffer · 20 min

**[IDEA]** Creating a buffer, allocating memory, binding it and writing bytes are four separate operations. Can you verify a CPU write before touching the pipeline?

**[CHANGE]** Keep labs 15–17. Declare `vk::raii::DeviceMemory storage{nullptr};` **before** declaring `probe` so the buffer dies first. Include `<array>` and `<cstring>`. After the successful selection check, add this code and run.

```cpp
storage = vk::raii::DeviceMemory(device, vk::MemoryAllocateInfo{
    .allocationSize = req.size, .memoryTypeIndex = *selected});
probe.bindMemory(*storage, 0);
const std::array<float, 3> sent{0.25f, 0.5f, 1.0f};
std::array<float, 3> received{};
void* mapped = storage.mapMemory(0, sizeof(sent));
std::memcpy(mapped, sent.data(), sizeof(sent));
std::memcpy(received.data(), mapped, sizeof(received));
storage.unmapMemory();
std::println("CPU round trip {}", sent == received);
```

**[TASK]** Expand both arrays to nine floats using your three vertex colors. Print the byte count and check it fits the requested buffer size. The triangle should look identical. Find where `vertMain` still gets its colors. This checks mapped CPU access only. Keep this local buffer out of recorded draws because it dies before the frame loop begins.
