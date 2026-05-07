cmake_minimum_required(VERSION 3.15)
project(GoingBall3D LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
# Export the compile database so clangd can resolve Homebrew/OpenGL headers.
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Suppress macOS OpenGL deprecation warnings
add_definitions(-DGL_SILENCE_DEPRECATION)

# ── Find packages installed via Homebrew ──────────────────────────────
find_package(glfw3 3.3 REQUIRED)
find_package(GLEW REQUIRED)
find_package(glm REQUIRED)
find_package(Freetype REQUIRED)

# SDL2 — use cmake config if available, fallback to manual
find_package(SDL2 CONFIG QUIET)
if(NOT SDL2_FOUND)
    # Manual SDL2 detection via Homebrew
    set(SDL2_INCLUDE_DIRS "/opt/homebrew/include/SDL2")
    set(SDL2_LIBRARIES "/opt/homebrew/lib/libSDL2.dylib")
endif()

# SDL2_mixer — manual detection
set(SDL2_MIXER_INCLUDE_DIRS "/opt/homebrew/include/SDL2")
set(SDL2_MIXER_LIBRARIES "/opt/homebrew/lib/libSDL2_mixer.dylib")

# ── Collect source files ──────────────────────────────────────────────
file(GLOB SOURCES "src/*.cpp")

# ── Create executable ────────────────────────────────────────────────
add_executable(${PROJECT_NAME} ${SOURCES})

# ── Include directories ──────────────────────────────────────────────
target_include_directories(${PROJECT_NAME} PRIVATE
    ${FREETYPE_INCLUDE_DIRS}
    ${SDL2_INCLUDE_DIRS}
    ${SDL2_MIXER_INCLUDE_DIRS}
)

# ── Link libraries ───────────────────────────────────────────────────
target_link_libraries(${PROJECT_NAME} PRIVATE
    glfw
    GLEW::GLEW
    glm::glm
    ${FREETYPE_LIBRARIES}
    ${SDL2_LIBRARIES}
    ${SDL2_MIXER_LIBRARIES}
    "-framework OpenGL"
    "-framework Cocoa"
    "-framework IOKit"
    "-framework CoreVideo"
)

# ── Copy assets to build directory ───────────────────────────────────
add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_SOURCE_DIR}/shaders $<TARGET_FILE_DIR:${PROJECT_NAME}>/shaders
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_SOURCE_DIR}/assets $<TARGET_FILE_DIR:${PROJECT_NAME}>/assets
)
