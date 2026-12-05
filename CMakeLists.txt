cmake_minimum_required(VERSION 3.20)
project(bedrocklauncher CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON) # clangd (Zed) reads build/compile_commands.json

include(FetchContent)
FetchContent_Declare(glfw  GIT_REPOSITORY https://github.com/glfw/glfw.git   GIT_TAG 3.4)
FetchContent_Declare(rmlui GIT_REPOSITORY https://github.com/mikke89/RmlUi.git GIT_TAG 6.0)
set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
FetchContent_Declare(freetype GIT_REPOSITORY https://github.com/freetype/freetype.git GIT_TAG VER-2-13-3)
FetchContent_MakeAvailable(freetype)
if(NOT TARGET Freetype::Freetype)
  add_library(Freetype::Freetype ALIAS freetype)
endif()
FetchContent_MakeAvailable(glfw rmlui)

find_package(OpenGL REQUIRED)
set(B ${rmlui_SOURCE_DIR}/Backends)
add_executable(launcher main.cpp core/window/winapi.cpp core/log/log.cpp core/ui/ui.cpp
  ${B}/RmlUi_Platform_GLFW.cpp ${B}/RmlUi_Renderer_GL3.cpp ${B}/RmlUi_Backend_GLFW_GL3.cpp)
target_include_directories(launcher PRIVATE ${B})
if(MSVC)
  target_compile_options(launcher PRIVATE /utf-8) # Cyrillic string literals in ui.cpp
endif()
target_link_libraries(launcher PRIVATE RmlUi::RmlUi glfw OpenGL::GL winmm)

# --- assets: copy assets/ next to launcher.exe (build/assets) on every build ---
add_custom_target(copy_assets ALL
  COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_SOURCE_DIR}/assets ${CMAKE_BINARY_DIR}/assets)
add_dependencies(launcher copy_assets)
