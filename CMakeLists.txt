cmake_minimum_required(VERSION 3.20)

project(gp2-vulkan-renderer-Thymme-Mouchrique LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ---- Find Vulkan ----
find_package(Vulkan REQUIRED)

# ---- Fetch GLFW ----
include(FetchContent)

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
FetchContent_MakeAvailable(glfw)
FetchContent_MakeAvailable(glm)

# ---- Collect Sources ----
file(GLOB_RECURSE SRC_FILES CONFIGURE_DEPENDS
    ${CMAKE_SOURCE_DIR}/src/*.cpp
)

# ---- Executable ----
add_executable(${PROJECT_NAME} ${SRC_FILES})

# ---- Include dirs ----
target_include_directories(${PROJECT_NAME} PRIVATE
    ${CMAKE_SOURCE_DIR}/src
)

# ---- Link Libraries ----
target_link_libraries(${PROJECT_NAME} PRIVATE
    glfw
    Vulkan::Vulkan
)
target_link_libraries(${PROJECT_NAME} PRIVATE
    glm
    Vulkan::Vulkan
)