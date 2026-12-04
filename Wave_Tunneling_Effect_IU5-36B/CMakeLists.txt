cmake_minimum_required(VERSION 3.10)
project(WaveTunneling VERSION 1.0.0 LANGUAGES CXX)

# Стандарт C++
set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Исправляем предупреждение CMP0072 (GLVND vs legacy OpenGL)
if(POLICY CMP0072)
    cmake_policy(SET CMP0072 NEW)
endif()
set(OpenGL_GL_PREFERENCE GLVND)

# Собираем все .cpp и .h файлы из ТЕКУЩЕЙ папки (где лежит CMakeLists.txt)
file(GLOB SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/*.cpp)
file(GLOB HEADERS ${CMAKE_CURRENT_SOURCE_DIR}/*.h)

# Создаём исполняемый файл
add_executable(${PROJECT_NAME} ${SOURCES} ${HEADERS})

# Ищем OpenGL и GLUT
find_package(OpenGL REQUIRED)
find_package(GLUT REQUIRED)

# Линкуем библиотеки
target_link_libraries(${PROJECT_NAME} PRIVATE
    OpenGL::GL
    OpenGL::GLU
    ${GLUT_LIBRARIES}
)

# Подключаем заголовки GLUT
target_include_directories(${PROJECT_NAME} PRIVATE ${GLUT_INCLUDE_DIR})

# Математическая библиотека (нужна на Linux)
if(UNIX AND NOT APPLE)
    target_link_libraries(${PROJECT_NAME} PRIVATE m)
endif()

# Предупреждения компилятора
target_compile_options(${PROJECT_NAME} PRIVATE -Wall -Wextra)

# Вывод информации
message(STATUS "")
message(STATUS "=== ${PROJECT_NAME} v${PROJECT_VERSION} ===")
message(STATUS "  Found sources: ${SOURCES}")
message(STATUS "  OpenGL: ${OPENGL_LIBRARIES}")
message(STATUS "  GLUT  : ${GLUT_LIBRARIES}")
message(STATUS "")
