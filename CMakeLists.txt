cmake_minimum_required(VERSION 4.1)
project(GLFWTest C)

include(FetchContent)

FetchContent_Declare(
        glfw
        GIT_REPOSITORY https://github.com/glfw/glfw.git
        GIT_TAG        3.3.8
)
FetchContent_MakeAvailable(glfw)

set(CMAKE_C_STANDARD 11)

file(COPY ${CMAKE_SOURCE_DIR}/simple.fsh DESTINATION ${CMAKE_BINARY_DIR}/)
file(COPY ${CMAKE_SOURCE_DIR}/simple.vsh DESTINATION ${CMAKE_BINARY_DIR}/)
file(COPY ${CMAKE_SOURCE_DIR}/loritta.png DESTINATION ${CMAKE_BINARY_DIR}/)

include_directories(${CMAKE_SOURCE_DIR}/include)
add_executable(GLFWTest main.c glad.c include/stb_image.h)
target_link_libraries(GLFWTest glfw opengl32)