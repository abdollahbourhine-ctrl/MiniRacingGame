cmake_minimum_required(VERSION 3.16)
project(MiniRacingGame_J2 CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
add_subdirectory(external/glfw)
add_subdirectory(external/glm)

add_executable(racing src/main.cpp)
target_include_directories(racing PRIVATE src)
target_link_libraries(racing PRIVATE glfw glm::glm)