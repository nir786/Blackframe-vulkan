# C++ and engine architecture

[All labs and setup](VULKAN_LABS.md) · Run `make shaders && make run` from the project root unless indicated otherwise.

Blackframe builds in C++23 mode. Some patterns here come from earlier standards. The labs use C++23's `std::println` and `std::expected` alongside ranges, spans, lambdas and ordinary file I/O. Include each facility's header directly.

## 19. Translate a nested lambda · 15 min

**[IDEA]** In `isDeviceSuitable`, read the nested `all_of` and `any_of` out loud. Which collection must be fully covered? Which needs just one match per search?

**[CHANGE]** Beside the current check, write two ordinary loops over `requiredDeviceExtension` and `availableDeviceExtensions`. Start each inner search with `bool found = false;`. Compare names with `std::strcmp` and print any missing name. Run and compare your result with `supportsAllRequiredExtensions`.

**[TASK]** Add a made-up extension to a local copy of the requirements for your test only. Check that your loop detects it. Keep the real device request untouched. Explain what the original captures by reference and what it copies. Why would comparing two raw name pointers with `==` be unreliable?

## 20. Read a SPIR-V header · 15 min

**[IDEA]** Trace `Blackframe::shaderCompilation::readFile` from `std::ios::ate` to `seekg` and `read`. The file loader reads bytes. Parsing begins when you assign meaning to them.

**[CHANGE]** After reading the shader, check the stream and inspect its first word before returning the vector. Include `<cstring>` and `<cstdint>`.

```cpp
if (!file || buffer.size() < 20 || buffer.size() % 4 != 0)
  throw std::runtime_error("Incomplete SPIR-V file");
std::uint32_t magic{};
std::memcpy(&magic, buffer.data(), sizeof(magic));
std::println("{} bytes | {} words | magic {:#010x}",
             buffer.size(), buffer.size() / 4, magic);
```

**[TASK]** On your little-endian build, look for `0x07230203`. Read the second word the same way and extract the major and minor version using shifts of 16 and 8 and a mask of `0xffu`. Compare with the Makefile's shader profile. Add a check for failed `tellg()` before converting its result into a vector size. Header checks alone cannot validate a module.

## 21. Make a parser you can test without a GPU · 20 min

**[IDEA]** A `std::span` borrows a contiguous sequence. A C++23 `std::expected` returns either a value or an error you can inspect. Can the parser tell you why an input failed without creating a window?

**[CHANGE]** Create a temporary `shader_test.cpp` at the project root, outside `src/`. Include `<span>`, `<expected>`, `<string_view>`, `<cstdint>`, `<cstring>` and `<print>`. Start with this function and a tiny test.

```cpp
std::expected<std::uint32_t, std::string_view>
firstWord(std::span<const char> bytes) {
  if (bytes.size() < 4) return std::unexpected("short input");
  std::uint32_t word{};
  std::memcpy(&word, bytes.data(), sizeof(word));
  return word;
}

int main() {
  const char input[] = {3, 2, 35, 7};
  auto result = firstWord(input);
  if (result) std::println("{:#x}", *result);
  else std::println("{}", result.error());
}
```

Run `g++ -std=c++23 -Wall -Wextra shader_test.cpp -o build/shader_test && ./build/shader_test` from the root after building the engine once.

**[TASK]** Pass a three-byte span using `std::span{input}.first(3)`. Then add a separate error for incorrect magic and test four zeros. Keep all three cases in the program. Explain why returning a span into a local vector would be dangerous.

## 22. Parse a startup option · 15 min

**[IDEA]** How can you reject malformed input before touching Vulkan? Practice parsing a requested window width in `src/main.cpp`.

**[CHANGE]** Use `int main(int argc, char** argv)`. Include `<charconv>` and `<string_view>`. Insert this before constructing the engine.

```cpp
if (argc > 1) {
  std::string_view arg{argv[1]};
  unsigned width{};
  const auto end = arg.data() + arg.size();
  const auto [ptr, ec] = std::from_chars(arg.data(), end, width);
  std::println("parsed {} | complete {} | width {}",
               ec == std::errc{}, ptr == end, width);
  return 0;
}
```

Build with `make shaders && make`. Run `./build/vulkan_engine 1280`, then try `1280px`, `-1`, `0` and a 30-digit number. The early return keeps this experiment independent of GLFW.

**[TASK]** Write a `parseWidth` function that returns `std::expected<unsigned, std::string_view>`. Distinguish overflow, missing digits, leftover characters and zero. Which test exposes the difference between successfully parsing a prefix and consuming the entire string?

## 23. Move one decision out of Renderer · 20 min

**[IDEA]** A namespace groups names. It doesn't manage object lifetimes. Start with a function that owns no handles and can be tested without opening a window.

**[CHANGE]** Move `chooseSwapMinImageCount` from `Renderer.cpp` into `Blackframe::Vulkan`. Declare it in `include/SwapchainPolicy.hpp` with `#pragma once` and `#include <vulkan/vulkan.hpp>`. Put the definition in `src/SwapchainPolicy.cpp`, include the new header and `<algorithm>`, and qualify `std::max`. Include the header in `Renderer.cpp` and call `Blackframe::Vulkan::chooseSwapMinImageCount(surfaceCapabilities)`. The Makefile discovers new `src/*.cpp` files. Build and run before changing the logic.

**[TASK]** Test these synthetic capabilities in a small root-level program, keeping them away from the live swapchain. Compile it with `g++ -std=c++23 -DVULKAN_HPP_NO_STRUCT_CONSTRUCTORS -Iinclude policy_test.cpp src/SwapchainPolicy.cpp -o build/policy_test && ./build/policy_test`.

| Minimum | Maximum | Expected request for a target of 3 |
|---:|---:|---:|
| 2 | 4 | 3 |
| 2 | 2 | 2 |
| 4 | 5 | 4 |
| 2 | 0 | 3 |

Zero maximum means no explicit upper limit. Find which field the current guard checks before applying the cap. Make all four tests pass, then rerun the triangle.

## 24. Who owns the Vulkan objects? · 15 min

**[IDEA]** Before moving global handles out of `include/Renderer.hpp`, find out which objects depend on each other. C++ destroys members in reverse declaration order.

**[CHANGE]** In a scratch program, simulate a device, pool and command buffer using a small type with a destructor that prints its name. Include `<print>` and run it with the same standalone command as lab 21, changing the filenames.

```cpp
struct Trace {
  const char* name;
  ~Trace() { std::println("destroy {}", name); }
};
struct Commands {
  Trace device{"device"};
  Trace pool{"pool"};
  Trace buffer{"command buffer"};
};
int main() { Commands commands; }
```

**[TASK]** Reorder the mock pool and buffer to match the declarations in `Renderer.hpp`. Compare the trace with the order you want for a command buffer that frees itself through its pool. Sketch a backend owner with device, command pool, command buffer, swapchain and image views. Draw arrows from each dependent to its parent. Mark where GPU work must finish before teardown. Keep the real handles in place until you can explain every arrow.
