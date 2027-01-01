# Blackframe Vulkan labs

You have a working triangle. Use it as a measuring instrument. Allow 5–20 minutes per lab. Labs 15–18 build on each other.

1. Save a copy of the files you'll edit. Run the baseline once.
2. Predict what you'll see. Make the change, then run this from the project root.

   ```sh
   make shaders && make run
   ```

3. Close the window between runs. Record one surprise, finish the small task, then undo the edits unless the guide says to keep them.

The Makefile builds shaders separately. If a shader edit seems invisible, check that `build/shaders/triangle.spv` was rebuilt. Keep validation on. None of these labs requires a new validation error.

- [Labs 1–9 · Rendering](RENDERING_LABS.md)
- [Labs 10–18 · Hardware, queues and buffers](ENGINE_LABS.md)
- [Labs 19–24 · C++ and engine architecture](CPP_LABS.md)
