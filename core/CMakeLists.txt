cmake_minimum_required(VERSION 3.13.4)

# Force C++20 standard
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Vulkan REQUIRED)

add_library(core STATIC
	window.cpp
	camera.cpp
	camera_controller.cpp
	vulkan_context.cpp
	swapchain.cpp
	renderer.cpp
	depth_attachment.cpp
	buffer.cpp
	buffer_uploader.cpp
	descriptor_set_manager.cpp
	graphics_pipeline.cpp
	graphics_pipeline_builder.cpp
)

target_include_directories(core
	PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}
)

target_compile_definitions(core PRIVATE GENESISVK_SOURCE_DIR="${PROJECT_SOURCE_DIR}")

target_link_libraries(core
	PUBLIC glfw
	PUBLIC glm
	PUBLIC Vulkan::Vulkan
	PRIVATE imgui
)


