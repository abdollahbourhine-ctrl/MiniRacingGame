cmake_minimum_required(VERSION 3.16)
project(MiniRacingScene CXX C)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# GLFW
set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_WAYLAND OFF CACHE BOOL "" FORCE)
add_subdirectory(external/glfw)

# GLM
add_subdirectory(external/glm)

# Assimp (static library, OBJ + glTF importers only for fast portable builds)
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_ASSIMP_TOOLS OFF CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_SAMPLES OFF CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(ASSIMP_INSTALL OFF CACHE BOOL "" FORCE)
set(ASSIMP_NO_EXPORT ON CACHE BOOL "" FORCE)
set(ASSIMP_WARNINGS_AS_ERRORS OFF CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_ALL_IMPORTERS_BY_DEFAULT OFF CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_ALL_EXPORTERS_BY_DEFAULT OFF CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_OBJ_IMPORTER ON CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_GLTF_IMPORTER ON CACHE BOOL "" FORCE)
add_subdirectory(external/assimp)

# GLAD (OpenGL 3.3 Core loader)
add_library(glad STATIC external/glad/src/glad.c)
target_include_directories(glad PUBLIC external/glad/include)

set(SOURCES
    src/main.cpp
    src/Shader.cpp
    src/Texture.cpp
    src/Mesh.cpp
    src/Model.cpp
    src/Camera.cpp
    src/SceneNode.cpp
    src/Track.cpp
    src/Car.cpp
    src/Skybox.cpp
    src/ShadowMap.cpp
    src/PostProcessor.cpp
    src/InstancedGrass.cpp
    src/HUD.cpp
    src/Scene.cpp
)

add_executable(racing ${SOURCES})
target_include_directories(racing PRIVATE src external/stb)
target_compile_definitions(racing PRIVATE PROJECT_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(racing PRIVATE glfw glad glm::glm assimp::assimp)

if(MSVC)
    target_compile_options(racing PRIVATE /W3 /wd4996)
endif()

# Copy shaders and assets next to the executable after build
add_custom_command(TARGET racing POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/shaders"
        "$<TARGET_FILE_DIR:racing>/shaders"
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/assets"
        "$<TARGET_FILE_DIR:racing>/assets"
    COMMENT "Copying shaders and assets to output directory"
)
