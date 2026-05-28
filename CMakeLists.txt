cmake_minimum_required(VERSION 3.20)

project(gp2-vulkan-renderer-Thymme-Mouchrique LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Vulkan REQUIRED)

find_program(GLSLC glslc HINTS "$ENV{VULKAN_SDK}/Bin")

if (NOT GLSLC)
    message(FATAL_ERROR "glslc not found. Install Vulkan SDK and make sure VULKAN_SDK is set.")
endif()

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

set(TINYGLTF_HEADER_ONLY ON CACHE BOOL "" FORCE)
set(TINYGLTF_INSTALL OFF CACHE BOOL "" FORCE)
set(TINYGLTF_BUILD_LOADER_EXAMPLE OFF CACHE BOOL "" FORCE)
set(TINYGLTF_BUILD_GL_EXAMPLE OFF CACHE BOOL "" FORCE)
set(TINYGLTF_BUILD_VALIDATOR OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
    tinygltf
    GIT_REPOSITORY https://github.com/syoyo/tinygltf.git
    GIT_TAG v2.9.6
)

FetchContent_Declare(
    vma
    GIT_REPOSITORY https://github.com/GPUOpen-LibrariesAndSDKs/VulkanMemoryAllocator.git
    GIT_TAG v3.1.0
)

FetchContent_MakeAvailable(glfw glm tinygltf vma)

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
    src/RendererTypes.h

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

    src/VulkanAllocator.h
    src/VulkanAllocator.cpp

    src/LightingPipeline.h
    src/LightingPipeline.cpp

    src/LightingDescriptorManager.h
    src/LightingDescriptorManager.cpp

    src/ToneMappingPipeline.h
    src/ToneMappingPipeline.cpp

    src/ToneMappingDescriptorManager.h
    src/ToneMappingDescriptorManager.cpp

    src/DepthPrepassPipeline.h
    src/DepthPrepassPipeline.cpp

    src/LightingSystem.h
    src/LightingSystem.cpp

    src/CubeMesh.h
    src/CubeMesh.cpp

    src/CubeMapPipeline.h
    src/CubeMapPipeline.cpp

    src/CubeMapDescriptorManager.h
    src/CubeMapDescriptorManager.cpp

    src/ShadowSystem.h
    src/ShadowSystem.cpp
 "src/GBuffer.h" "src/GBuffer.cpp" "src/CameraController.h" "src/CameraController.cpp" "src/IBLSystem.h" "src/IBLSystem.cpp" "src/RenderPassRecorder.h" "src/RenderPassRecorder.cpp")

target_include_directories(${PROJECT_NAME} PRIVATE
    "${CMAKE_SOURCE_DIR}/src"
    "${glfw_SOURCE_DIR}/include"
    "${glm_SOURCE_DIR}"
    "${tinygltf_SOURCE_DIR}"
    "${vma_SOURCE_DIR}/include"
)

target_link_libraries(${PROJECT_NAME} PRIVATE
    glfw
    Vulkan::Vulkan
)

target_compile_definitions(${PROJECT_NAME} PRIVATE
    ASSET_DIR=\"assets\"
    TEXTURE_DIR=\"textures\"
    SHADER_DIR=\"shaders\"
)

set_target_properties(${PROJECT_NAME} PROPERTIES
    VS_DEBUGGER_WORKING_DIRECTORY "$<TARGET_FILE_DIR:${PROJECT_NAME}>"
)

set(SHADER_SOURCE_DIR "${CMAKE_SOURCE_DIR}/shaders")
set(COMPILED_SHADER_DIR "${CMAKE_BINARY_DIR}/compiled_shaders")

set(GEOMETRY_VERT_SHADER "${SHADER_SOURCE_DIR}/shader.vert")
set(GEOMETRY_FRAG_SHADER "${SHADER_SOURCE_DIR}/shader.frag")

set(DEPTH_PREPASS_VERT_SHADER "${SHADER_SOURCE_DIR}/depth_prepass.vert")
set(DEPTH_PREPASS_FRAG_SHADER "${SHADER_SOURCE_DIR}/depth_prepass.frag")

set(FULLSCREEN_VERT_SHADER "${SHADER_SOURCE_DIR}/fullscreen.vert")
set(LIGHTING_FRAG_SHADER "${SHADER_SOURCE_DIR}/lighting.frag")
set(TONEMAP_FRAG_SHADER "${SHADER_SOURCE_DIR}/tonemap.frag")

set(CUBEMAP_VERT_SHADER "${SHADER_SOURCE_DIR}/cubemap.vert")
set(EQUIRECT_TO_CUBEMAP_FRAG_SHADER "${SHADER_SOURCE_DIR}/equirect_to_cubemap.frag")
set(IRRADIANCE_CONVOLUTION_FRAG_SHADER "${SHADER_SOURCE_DIR}/irradiance_convolution.frag")

set(SHADOW_VERT_SHADER "${SHADER_SOURCE_DIR}/shadow.vert")
set(SHADOW_FRAG_SHADER "${SHADER_SOURCE_DIR}/shadow.frag")

set(GEOMETRY_VERT_SPV "${COMPILED_SHADER_DIR}/vert.spv")
set(GEOMETRY_FRAG_SPV "${COMPILED_SHADER_DIR}/frag.spv")

set(DEPTH_PREPASS_VERT_SPV "${COMPILED_SHADER_DIR}/depth_prepass.vert.spv")
set(DEPTH_PREPASS_FRAG_SPV "${COMPILED_SHADER_DIR}/depth_prepass.frag.spv")

set(FULLSCREEN_VERT_SPV "${COMPILED_SHADER_DIR}/fullscreen.vert.spv")
set(LIGHTING_FRAG_SPV "${COMPILED_SHADER_DIR}/lighting.frag.spv")
set(TONEMAP_FRAG_SPV "${COMPILED_SHADER_DIR}/tonemap.frag.spv")

set(CUBEMAP_VERT_SPV "${COMPILED_SHADER_DIR}/cubemap.vert.spv")
set(EQUIRECT_TO_CUBEMAP_FRAG_SPV "${COMPILED_SHADER_DIR}/equirect_to_cubemap.frag.spv")
set(IRRADIANCE_CONVOLUTION_FRAG_SPV "${COMPILED_SHADER_DIR}/irradiance_convolution.frag.spv")

set(SHADOW_VERT_SPV "${COMPILED_SHADER_DIR}/shadow.vert.spv")
set(SHADOW_FRAG_SPV "${COMPILED_SHADER_DIR}/shadow.frag.spv")

function(compile_shader INPUT OUTPUT COMMENT_TEXT)
    add_custom_command(
        OUTPUT "${OUTPUT}"
        COMMAND ${CMAKE_COMMAND} -E make_directory "${COMPILED_SHADER_DIR}"
        COMMAND ${GLSLC} "${INPUT}" -o "${OUTPUT}"
        DEPENDS "${INPUT}"
        COMMENT "${COMMENT_TEXT}"
        VERBATIM
    )
endfunction()

compile_shader("${GEOMETRY_VERT_SHADER}" "${GEOMETRY_VERT_SPV}" "Compiling geometry vertex shader")
compile_shader("${GEOMETRY_FRAG_SHADER}" "${GEOMETRY_FRAG_SPV}" "Compiling geometry fragment shader")

compile_shader("${DEPTH_PREPASS_VERT_SHADER}" "${DEPTH_PREPASS_VERT_SPV}" "Compiling depth prepass vertex shader")
compile_shader("${DEPTH_PREPASS_FRAG_SHADER}" "${DEPTH_PREPASS_FRAG_SPV}" "Compiling depth prepass fragment shader")

compile_shader("${FULLSCREEN_VERT_SHADER}" "${FULLSCREEN_VERT_SPV}" "Compiling fullscreen vertex shader")
compile_shader("${LIGHTING_FRAG_SHADER}" "${LIGHTING_FRAG_SPV}" "Compiling lighting fragment shader")
compile_shader("${TONEMAP_FRAG_SHADER}" "${TONEMAP_FRAG_SPV}" "Compiling tonemap fragment shader")

compile_shader("${CUBEMAP_VERT_SHADER}" "${CUBEMAP_VERT_SPV}" "Compiling cubemap vertex shader")
compile_shader("${EQUIRECT_TO_CUBEMAP_FRAG_SHADER}" "${EQUIRECT_TO_CUBEMAP_FRAG_SPV}" "Compiling equirectangular to cubemap fragment shader")
compile_shader("${IRRADIANCE_CONVOLUTION_FRAG_SHADER}" "${IRRADIANCE_CONVOLUTION_FRAG_SPV}" "Compiling irradiance convolution fragment shader")

compile_shader("${SHADOW_VERT_SHADER}" "${SHADOW_VERT_SPV}" "Compiling shadow vertex shader")
compile_shader("${SHADOW_FRAG_SHADER}" "${SHADOW_FRAG_SPV}" "Compiling shadow fragment shader")

add_custom_target(compile_shaders ALL
    DEPENDS
        "${GEOMETRY_VERT_SPV}"
        "${GEOMETRY_FRAG_SPV}"
        "${DEPTH_PREPASS_VERT_SPV}"
        "${DEPTH_PREPASS_FRAG_SPV}"
        "${FULLSCREEN_VERT_SPV}"
        "${LIGHTING_FRAG_SPV}"
        "${TONEMAP_FRAG_SPV}"
        "${CUBEMAP_VERT_SPV}"
        "${EQUIRECT_TO_CUBEMAP_FRAG_SPV}"
        "${IRRADIANCE_CONVOLUTION_FRAG_SPV}"
        "${SHADOW_VERT_SPV}"
        "${SHADOW_FRAG_SPV}"
)

add_dependencies(${PROJECT_NAME} compile_shaders)

add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:${PROJECT_NAME}>/shaders"

    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${GEOMETRY_VERT_SPV}" "$<TARGET_FILE_DIR:${PROJECT_NAME}>/shaders/vert.spv"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${GEOMETRY_FRAG_SPV}" "$<TARGET_FILE_DIR:${PROJECT_NAME}>/shaders/frag.spv"

    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${DEPTH_PREPASS_VERT_SPV}" "$<TARGET_FILE_DIR:${PROJECT_NAME}>/shaders/depth_prepass.vert.spv"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${DEPTH_PREPASS_FRAG_SPV}" "$<TARGET_FILE_DIR:${PROJECT_NAME}>/shaders/depth_prepass.frag.spv"

    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${FULLSCREEN_VERT_SPV}" "$<TARGET_FILE_DIR:${PROJECT_NAME}>/shaders/fullscreen.vert.spv"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${LIGHTING_FRAG_SPV}" "$<TARGET_FILE_DIR:${PROJECT_NAME}>/shaders/lighting.frag.spv"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${TONEMAP_FRAG_SPV}" "$<TARGET_FILE_DIR:${PROJECT_NAME}>/shaders/tonemap.frag.spv"

    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${CUBEMAP_VERT_SPV}" "$<TARGET_FILE_DIR:${PROJECT_NAME}>/shaders/cubemap.vert.spv"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${EQUIRECT_TO_CUBEMAP_FRAG_SPV}" "$<TARGET_FILE_DIR:${PROJECT_NAME}>/shaders/equirect_to_cubemap.frag.spv"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${IRRADIANCE_CONVOLUTION_FRAG_SPV}" "$<TARGET_FILE_DIR:${PROJECT_NAME}>/shaders/irradiance_convolution.frag.spv"

    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${SHADOW_VERT_SPV}" "$<TARGET_FILE_DIR:${PROJECT_NAME}>/shaders/shadow.vert.spv"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${SHADOW_FRAG_SPV}" "$<TARGET_FILE_DIR:${PROJECT_NAME}>/shaders/shadow.frag.spv"

    COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_SOURCE_DIR}/assets" "$<TARGET_FILE_DIR:${PROJECT_NAME}>/assets"
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_SOURCE_DIR}/textures" "$<TARGET_FILE_DIR:${PROJECT_NAME}>/textures"
)