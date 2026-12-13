
cmake_minimum_required(VERSION 3.13.4)

project(GenesisVK)

# Force C++20 standard
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Initialize and update git submodules
find_package(Git QUIET)
if(GIT_FOUND AND EXISTS "${PROJECT_SOURCE_DIR}/.git")
	option(GIT_SUBMODULE "Check submodules during build" ON)
	if(GIT_SUBMODULE)
		message(STATUS "Submodule update")
		execute_process(
			COMMAND ${GIT_EXECUTABLE} submodule update --init --recursive
			WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
			RESULT_VARIABLE GIT_SUBMODULE_RESULT
		)
		if(NOT GIT_SUBMODULE_RESULT EQUAL "0")
			message(FATAL_ERROR "git submodule update --init --recursive failed with ${GIT_SUBMODULE_RESULT}, please checkout submodules")
		endif()
	endif()
endif()

# Check all submodules
if(NOT EXISTS "${PROJECT_SOURCE_DIR}/external/glfw/CMakeLists.txt")
	message(FATAL_ERROR "The glfw submodule was not downloaded! GIT_SUBMODULE was turned off or failed")
endif()

if(NOT EXISTS "${PROJECT_SOURCE_DIR}/external/glm/CMakeLists.txt")
	message(FATAL_ERROR "The glm submodule was not downloaded! GIT_SUBMODULE was turned off or failed")
endif()

if(NOT EXISTS "${PROJECT_SOURCE_DIR}/external/imgui/imgui.cpp")
	message(FATAL_ERROR "The imgui submodule was not downloaded! GIT_SUBMODULE was turned off or failed")
endif()

# Initialize Vulkan
find_package(Vulkan REQUIRED)

# Function to compile SLANG shaders to SPIR-V
function(compile_slang_shader)
	set(options)
	set(oneValueArgs TARGET SHADER_FILE ENTRY_POINT OUTPUT_DIR)
	set(multiValueArgs EXTRA_ENTRIES DEPENDENCIES)
	cmake_parse_arguments(SHADER "${options}" "${oneValueArgs}" "${multiValueArgs}" ${ARGN})

	# Validate required arguments
	if(NOT SHADER_TARGET OR NOT SHADER_SHADER_FILE OR NOT SHADER_ENTRY_POINT)
		message(FATAL_ERROR "compile_slang_shader: TARGET, SHADER_FILE, and ENTRY_POINT are required")
	endif()

	# Set output directory; default to PROJECT_SOURCE_DIR/assets/spir-v
	if(NOT SHADER_OUTPUT_DIR)
		set(SHADER_OUTPUT_DIR "${CMAKE_SOURCE_DIR}/assets/spir-v")
	endif()

	# Get absolute paths
	if(NOT IS_ABSOLUTE "${SHADER_SHADER_FILE}")
		set(SHADER_SHADER_FILE "${CMAKE_CURRENT_SOURCE_DIR}/${SHADER_SHADER_FILE}")
	endif()

	# Find slangc.exe
	find_program(SLANGC_EXECUTABLE 
		NAMES slangc.exe slangc
		PATHS "$ENV{VULKAN_SDK}/bin"
		DOC "Path to slangc shader compiler"
		REQUIRED
	)

	# Determine output filename
	get_filename_component(SHADER_NAME "${SHADER_SHADER_FILE}" NAME_WE)
	set(SHADER_OUTPUT "${SHADER_OUTPUT_DIR}/${SHADER_NAME}.spv")

	# Build entry point arguments
	set(ENTRY_ARGS "-entry" "${SHADER_ENTRY_POINT}")
	if(SHADER_EXTRA_ENTRIES)
		foreach(ENTRY ${SHADER_EXTRA_ENTRIES})
			list(APPEND ENTRY_ARGS "-entry" "${ENTRY}")
		endforeach()
	endif()

	# Create output directory
	file(MAKE_DIRECTORY "${SHADER_OUTPUT_DIR}")

	# Add custom command to compile shader
	add_custom_command(
		OUTPUT "${SHADER_OUTPUT}"
		COMMAND "${SLANGC_EXECUTABLE}"
			"${SHADER_SHADER_FILE}"
			-target spirv
			-profile spirv_1_4
			-emit-spirv-directly
			-fvk-use-entrypoint-name
			${ENTRY_ARGS}
			-o "${SHADER_OUTPUT}"
		DEPENDS "${SHADER_SHADER_FILE}" ${SHADER_DEPENDENCIES}
		COMMENT "Compiling SLANG shader: ${SHADER_SHADER_FILE}"
		VERBATIM
	)

	# Add custom target to depend on
	add_custom_target("${SHADER_TARGET}_compile"
		DEPENDS "${SHADER_OUTPUT}"
		SOURCES "${SHADER_SHADER_FILE}"
	)

	# Make the main target depend on shader compilation
	add_dependencies("${SHADER_TARGET}" "${SHADER_TARGET}_compile")

	# Message for user
	message(STATUS "Shader compilation enabled for ${SHADER_TARGET}: ${SHADER_SHADER_FILE} -> ${SHADER_OUTPUT}")
endfunction()

add_executable(${PROJECT_NAME} main.cpp terrain.cpp axes.cpp main_gui.cpp menu.cpp igui.cpp)

add_subdirectory(external/glfw)
add_subdirectory(external/glm)
add_subdirectory(core)

add_library(imgui STATIC
	external/imgui/imgui.cpp
	external/imgui/imgui_draw.cpp
	external/imgui/imgui_tables.cpp
	external/imgui/imgui_widgets.cpp
	external/imgui/backends/imgui_impl_glfw.cpp
	external/imgui/backends/imgui_impl_vulkan.cpp
)
target_include_directories(imgui PUBLIC external/imgui)
target_link_libraries(imgui PRIVATE glfw Vulkan::Vulkan)

target_link_libraries(${PROJECT_NAME}
	PRIVATE core
	PRIVATE imgui
	PRIVATE glfw
	PRIVATE Vulkan::Vulkan
	PRIVATE glm
)

 compile_slang_shader(
     TARGET ${PROJECT_NAME}
     SHADER_FILE assets/shaders/shader.slang
     ENTRY_POINT vertMain
     EXTRA_ENTRIES fragMain terrainFragMain overlayVertMain hullMain domainMain
     DEPENDENCIES terrain_height.h
 )
