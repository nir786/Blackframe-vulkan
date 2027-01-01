# Rendering

[All labs and setup](VULKAN_LABS.md) · Run `make shaders && make run` from the project root unless indicated otherwise.

## 1. Where did the triangle go? · 10 min

**[IDEA]** How does Vulkan decide which side of a triangle faces you? Start with the saved pipeline in `src/Renderer.cpp`, which uses `eBack` and `eCounterClockwise`.

**[CHANGE]** In `shaders/triangle.slang`, immediately after assigning `output.sv_postion` in `vertMain`, add the following line. The spelling matches the shader.

```hlsl
output.sv_postion.y *= -1.0;
```

Build and run. Then keep the flip and change only `rastirizer.cullMode` in the initializer inside `vk_createGraphicsPipeline` to `vk::CullModeFlagBits::eNone`. Run again. Which run shows an upside-down triangle?

**[TASK]** Bring back `eBack` and keep the flipped triangle visible by changing only `.frontFace`. Sketch the three vertices in index order before and after the flip. Mark which way the arrows turn on screen.

## 2. Who paints the background? · 5 min

**[IDEA]** Can a frame have a color even when the GPU draws zero triangles?

**[CHANGE]** In `src/Renderer.cpp`, find `vk_recordCommandBuffer`. Set the four floats in `clearColor` to `0.0f, 0.15f, 0.3f, 1.0f`. Run once. Then comment out only `commandBuffer.draw(3, 1, 0, 0);` and rerun. Leave both layout transitions and the rendering scope intact.

**[TASK]** Follow `clearColor` through `attachmentInfo` and `renderingInfo` to the command that starts rendering. Identify the field that requests a clear. Restore the draw and make the background a color none of the vertices use.

## 3. Crop or shrink? · 10 min

**[IDEA]** A viewport maps coordinates into framebuffer pixels. A scissor limits which pixels a draw can update. What does half width mean for each?

**[CHANGE]** In `vk_recordCommandBuffer`, replace the `setScissor` call with this block.

```cpp
auto half = swapChainExtent;
half.width /= 2;
commandBuffer.setScissor(0, vk::Rect2D(vk::Offset2D(0, 0), half));
```

Run it. Restore the original scissor. Now halve only the width argument of `setViewport` using `swapChainExtent.width * 0.5f`. Run again. Track the white tip and the two bottom corners.

**[TASK]** Show the complete triangle in the right half of the window. Keep the full scissor. Which viewport argument moves the tip without changing the triangle's width?

## 4. Where do the colors between vertices come from? · 10 min

**[IDEA]** The shader stores three colors, yet the triangle contains many more. Where does the gradient appear?

**[CHANGE]** In `triangle.slang`, replace the three entries in `colors` with pure red, green and blue in that order. Run. Then replace the return statement in `fragMain` with this one and run again.

```hlsl
return float4(vertIn.color.rrr, 1.0);
```

Look for the brightest corner. What happens along the opposite edge?

**[TASK]** Shade only the region where the red contribution exceeds 0.5 in white. Make the rest black. Predict the shape of the boundary before running. Try 0.8 next.

## 5. Is alpha doing anything? · 10 min

**[IDEA]** Your pipeline already enables blending. Find `srcColorBlendFactor` and `dstColorBlendFactor` in `colorBlendAttachment`. What fraction of each color should survive?

**[CHANGE]** Set the clear color to opaque blue. In `fragMain`, return `float4(1.0, 0.0, 0.0, 0.5)`. Run, then set `.blendEnable = vk::False` in `src/Renderer.cpp` and rerun.

**[TASK]** Turn blending back on. Try alpha values 0, 0.25 and 1. Write down the red and blue contributions for each. Use the blend equation in linear space. An sRGB swapchain encodes the result for display, so a screenshot's channel values may differ from your arithmetic.

## 6. Two draws, one pipeline · 15 min

**[IDEA]** When you record a second draw, which settings carry over from the first?

**[CHANGE]** In `vk_recordCommandBuffer`, leave the full scissor in place. Replace the single draw with this block inside the existing rendering scope.

```cpp
const float w = swapChainExtent.width * 0.5f;
const float h = static_cast<float>(swapChainExtent.height);
commandBuffer.setViewport(0, vk::Viewport(0.f, 0.f, w, h, 0.f, 1.f));
commandBuffer.draw(3, 1, 0, 0);
commandBuffer.setViewport(0, vk::Viewport(w, 0.f, w, h, 0.f, 1.f));
commandBuffer.draw(3, 1, 0, 0);
```

Run. Then comment out just the second viewport command. How many triangles can you distinguish now? How many draws did you record?

**[TASK]** Make a 2×2 grid with a loop and a single pipeline bind. Keep each draw at three vertices. The shader indexes two three-element arrays with `SV_VertexID`, so simply increasing the vertex count would read past their ends.

## 7. Which image am I looking at? · 15 min

**[IDEA]** Is the acquired image index a frame counter? Trace it from `EngineDrawFrame` in `src/Blackframe.cpp` to the image barrier, attachment view and presentation request.

**[CHANGE]** Replace the per-frame `println("renderering");` with this bounded trace.

```cpp
static unsigned frame = 0;
if (frame < 20) {
  println("frame {} used image {}", frame, imageIndex);
  ++frame;
}
```

In `vk_createSwapChain`, immediately after `swapChain.getImages()` is assigned, add the following line and run.

```cpp
println("requested at least {}, got {}", minImageCount, swapChainImages.size());
```

**[TASK]** Count distinct indices in your trace. Compare that count with the number of images created. Give each image a different clear color using `imageIndex`. If you see only one color, check the trace before blaming the shader. A particular acquisition order is never guaranteed.

## 8. Who waits for whom? · 15 min

**[IDEA]** Separate CPU waiting from GPU dependencies. Your frame uses a fence, two binary semaphores and a queue idle wait. What question does each answer?

**[CHANGE]** Add `#include <chrono>` to `src/Blackframe.cpp`. In `EngineDrawFrame`, put these lines immediately before `waitForFences`.

```cpp
using Clock = std::chrono::steady_clock;
const auto start = Clock::now();
```

Immediately after the fence wait, capture `const auto afterFence = Clock::now();`. Immediately after `acquireNextImage`, capture `const auto afterAcquire = Clock::now();`. Replace the per-frame print with this sample and run for a few seconds.

```cpp
static unsigned sample = 0;
if (sample++ % 60 == 0) {
  using Us = std::chrono::microseconds;
  println("fence {} us, acquire {} us",
          std::chrono::duration_cast<Us>(afterFence - start).count(),
          std::chrono::duration_cast<Us>(afterAcquire - afterFence).count());
}
```

These are CPU elapsed times. The acquisition interval includes the fence reset. A fast acquisition can return before the GPU may write the image.

**[TASK]** Draw three arrows linking acquisition, submission, presentation and the next CPU fence wait. Label each arrow with the actual object name. Circle the wait that protects command buffer reuse. Leave synchronization in place. A completed submit fence alone doesn't prove presentation has consumed its semaphore.

## 9. Follow one image through a frame · 10 min

**[IDEA]** How does the image go from disposable contents to a visible frame? Investigate the difference between an image layout and an access mask.

**[CHANGE]** At the top of `transition_image_layout` in `src/Renderer.cpp`, add this temporary trace and run.

```cpp
static unsigned transitions = 0;
if (transitions < 6) {
  println("image {} layout {} -> {}", imageIndex,
          vk::to_string(old_layout), vk::to_string(new_layout));
  ++transitions;
}
```

Compare each pair of lines with the commands between the two calls. The trace shows what the CPU records. It doesn't measure GPU execution.

**[TASK]** Write a two-row table with old layout, new layout, and which side of the barrier writes color. Explain why starting with `eUndefined` works with a full clear. Would you trust the previous frame's pixels if you changed only `eClear` to `eLoad`? Answer on paper and leave the working barriers intact.
