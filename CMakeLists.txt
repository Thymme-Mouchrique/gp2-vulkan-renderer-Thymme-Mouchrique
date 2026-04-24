cmake_minimum_required(VERSION 3.20)

project(gp2-vulkan-renderer-Thymme-Mouchrique LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Vulkan REQUIRED)

include(FetchContent)

set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_INSTALL OFF CACHE BOOL "" FORCE)


FetchContent_Declare(
    glfw
    GIT_REPOSITORY https://github.com/glfw/glfw.git
    GIT_TAG 3.3.8
)

FetchContent_Declare(
    glm
    GIT_REPOSITORY https://github.com/g-truc/glm.git
    GIT_TAG 1.0.3
)

set(TINYGLTF_HEADER_ONLY ON CACHE INTERNAL "" FORCE)
set(TINYGLTF_INSTALL OFF CACHE INTERNAL "" FORCE)

set(TINYGLTF_BUILD_LOADER_EXAMPLE OFF CACHE BOOL "" FORCE)
set(TINYGLTF_BUILD_GL_EXAMPLE OFF CACHE BOOL "" FORCE)
set(TINYGLTF_BUILD_VALIDATOR OFF CACHE BOOL "" FORCE)
set(TINYGLTF_INSTALL OFF CACHE BOOL "" FORCE)
set(TINYGLTF_HEADER_ONLY ON CACHE BOOL "" FORCE)


FetchContent_Declare(
    tinygltf
    GIT_REPOSITORY https://github.com/syoyo/tinygltf.git
    GIT_TAG v2.9.6
)

FetchContent_MakeAvailable(glfw glm tinygltf)

add_executable(${PROJECT_NAME}
    src/main.cpp

    src/Window.h
    src/Window.cpp

    src/Instance.h
    src/Instance.cpp

    src/PhysicalDevice.h
    src/PhysicalDevice.cpp

    src/LogicalDevice.h
    src/LogicalDevice.cpp

    src/VulkanGlobals.h
    src/VulkanGlobals.cpp

    src/SwapChain.h
    src/SwapChain.cpp

    src/Renderer.h
    src/Renderer.cpp

    src/Texture.h
    src/Texture.cpp

    src/Image.h
    src/Image.cpp

    src/Buffer.h
    src/Buffer.cpp

    src/Pipeline.h
    src/Pipeline.cpp

    src/DescriptorManager.h
    src/DescriptorManager.cpp

    src/SyncObjects.h
    src/SyncObjects.cpp

    src/CommandSystem.h
    src/CommandSystem.cpp

    src/Mesh.h
    src/Mesh.cpp

    src/Vertex.h

    src/Camera.h
    src/Camera.cpp

    src/Model.h
    src/Model.cpp
)

target_include_directories(${PROJECT_NAME} PRIVATE
    ${CMAKE_SOURCE_DIR}/src
)

target_link_libraries(${PROJECT_NAME} PRIVATE
    glfw
    glm
    Vulkan::Vulkan
    tinygltf
)

add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory
            $<TARGET_FILE_DIR:${PROJECT_NAME}>/shaders
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            ${CMAKE_SOURCE_DIR}/shaders/vert.spv
            $<TARGET_FILE_DIR:${PROJECT_NAME}>/shaders/vert.spv
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            ${CMAKE_SOURCE_DIR}/shaders/frag.spv
            $<TARGET_FILE_DIR:${PROJECT_NAME}>/shaders/frag.spv

    COMMAND ${CMAKE_COMMAND} -E make_directory
            $<TARGET_FILE_DIR:${PROJECT_NAME}>/textures
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            ${CMAKE_SOURCE_DIR}/textures/texture.jpg
            $<TARGET_FILE_DIR:${PROJECT_NAME}>/textures/texture.jpg
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_SOURCE_DIR}/assets
            $<TARGET_FILE_DIR:${PROJECT_NAME}>/assets
)

