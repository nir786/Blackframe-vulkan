.DEFAULT_GOAL := all
ifeq ($(MAKELEVEL),0)
ifeq ($(filter -j%,$(MAKEFLAGS)),)
MAKEFLAGS += -j$(shell nproc)
endif
endif

CXX = g++
PKG_CONFIG ?= pkg-config

SRC_DIR := src
INCLUDE_DIR := include
BUILD_DIR := build
TARGET := $(BUILD_DIR)/vulkan_engine

SOURCES := $(wildcard $(SRC_DIR)/*.cpp)
OBJECTS := $(patsubst $(SRC_DIR)/%.cpp,$(BUILD_DIR)/%.o,$(SOURCES))
DEPFILES := $(OBJECTS:.o=.d)

SHADER_DIR := shaders
SHADER_BUILD_DIR := $(BUILD_DIR)/shaders
SHADER_SOURCES := $(wildcard $(SHADER_DIR)/*.slang)
SHADER_OBJECTS := $(patsubst $(SHADER_DIR)/%.slang,$(SHADER_BUILD_DIR)/%.spv,$(SHADER_SOURCES))
SHADER_DEPFILES := $(SHADER_OBJECTS:.spv=.d)

SLANGC ?= slangc
SLANGFLAGS ?= -target spirv -profile spirv_1_4 -emit-spirv-directly -fvk-use-entrypoint-name

GRAPHICS_PACKAGES := glfw3 vulkan
GRAPHICS_CFLAGS = $(shell $(PKG_CONFIG) --cflags $(GRAPHICS_PACKAGES))
GRAPHICS_LIBS = $(shell $(PKG_CONFIG) --libs $(GRAPHICS_PACKAGES))
THREAD_FLAGS := -pthread

# GLM is header-only and is available on the compiler's system include path.
CPPFLAGS += -I$(INCLUDE_DIR)
CXXFLAGS += -std=c++23 -Wall -Wextra -g3 -O0 -fno-omit-frame-pointer -DVULKAN_HPP_NO_STRUCT_CONSTRUCTORS

.PHONY: all run clean shaders

all: $(TARGET)

$(TARGET): $(OBJECTS) | $(BUILD_DIR)
	$(CXX) $(LDFLAGS) $(THREAD_FLAGS) -o $@ $(OBJECTS) $(GRAPHICS_LIBS) $(LDLIBS)

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.cpp | $(BUILD_DIR)
	$(CXX) $(CPPFLAGS) $(GRAPHICS_CFLAGS) $(CXXFLAGS) $(THREAD_FLAGS) -MMD -MP -c $< -o $@

$(BUILD_DIR):
	mkdir -p $@

shaders: $(SHADER_OBJECTS)

$(SHADER_BUILD_DIR)/%.spv: $(SHADER_DIR)/%.slang
	@mkdir -p "$(@D)"
	"$(SLANGC)" "$<" $(SLANGFLAGS) -depfile "$(@:.spv=.d)" -o "$@" || { rm -f "$@" "$(@:.spv=.d)"; exit 1; }

run: $(TARGET)
	./$(TARGET)

clean:
	$(RM) -r $(BUILD_DIR)

-include $(DEPFILES) $(SHADER_DEPFILES)
