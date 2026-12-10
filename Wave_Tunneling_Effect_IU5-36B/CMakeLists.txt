cmake_minimum_required(VERSION 3.10)
project(WaveTunneling VERSION 1.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(POLICY CMP0072)
    cmake_policy(SET CMP0072 NEW)
endif()
set(OpenGL_GL_PREFERENCE GLVND)

file(GLOB SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp")
file(GLOB HEADERS CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/*.h")

find_package(OpenGL REQUIRED)
find_package(GLUT REQUIRED)
find_package(Freetype REQUIRED)

add_executable(${PROJECT_NAME} ${SOURCES} ${HEADERS})

target_link_libraries(${PROJECT_NAME} PRIVATE
    OpenGL::GL
    OpenGL::GLU
    ${GLUT_LIBRARIES}
    Freetype::Freetype
)

target_include_directories(${PROJECT_NAME} PRIVATE ${GLUT_INCLUDE_DIR})
if(UNIX AND NOT APPLE)
    target_link_libraries(${PROJECT_NAME} PRIVATE m)
endif()

target_compile_options(${PROJECT_NAME} PRIVATE -Wall -Wextra)

message(STATUS "")
message(STATUS "=== ${PROJECT_NAME} v${PROJECT_VERSION} ===")
message(STATUS "Найдены исходные файлы: ${SOURCES}")
message(STATUS "OpenGL: ${OPENGL_LIBRARIES}")
message(STATUS "GLUT: ${GLUT_LIBRARIES}")
message(STATUS "FreeType: поддержка русского текста")
message(STATUS "")
