cmake_minimum_required(VERSION 3.16)

set(APP_NAME CS3D)
project(${APP_NAME})

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# --- GLFW via FetchContent ---
include(FetchContent)
FetchContent_Declare(
    glfw
    GIT_REPOSITORY https://github.com/glfw/glfw.git
    GIT_TAG 3.4
    GIT_SHALLOW TRUE
)
set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(glfw)

# --- GLM (header-only, via FetchContent) ---
FetchContent_Declare(
    glm
    GIT_REPOSITORY https://github.com/g-truc/glm.git
    GIT_TAG 1.0.1
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(glm)

# --- OpenGL (macOS framework) ---
find_library(OPENGL_LIB OpenGL REQUIRED)
find_library(COCOA_LIB Cocoa REQUIRED)
find_library(IOKIT_LIB IOKit REQUIRED)

# --- Sources ---
set(GAME_SOURCES
    src/main.cpp
    src/Core/App.mm
    src/Core/Game.cpp
    src/Player/FPSController.cpp
    src/Weapons/WeaponSystem.cpp
    src/Enemy/EnemyAI.cpp
    src/UI/GameHUD.cpp
    src/Audio/Audio.cpp
    src/Renderer/Renderer.cpp
    src/Renderer/MeshBuilder.cpp
    src/Renderer/Texture.cpp
)

set(GAME_HEADERS
    src/Core/App.h
    src/Core/Game.h
    src/Player/FPSController.h
    src/Weapons/WeaponSystem.h
    src/Enemy/EnemyAI.h
    src/UI/GameHUD.h
    src/Audio/Audio.h
    src/Renderer/Renderer.h
    src/Renderer/MeshBuilder.h
    src/Renderer/Texture.h
)

add_executable(${APP_NAME} ${GAME_SOURCES} ${GAME_HEADERS})

target_include_directories(${APP_NAME} PRIVATE src)
target_compile_definitions(${APP_NAME} PRIVATE GL_SILENCE_DEPRECATION)

target_link_libraries(${APP_NAME}
    glfw
    glm::glm
    ${OPENGL_LIB}
    ${COCOA_LIB}
    ${IOKIT_LIB}
)

if(APPLE)
    target_link_libraries(${APP_NAME}
        "-framework AudioToolbox"
        "-framework CoreAudio"
    )
endif()

# macOS specific
if(APPLE)
    set(APP_ICON "${CMAKE_CURRENT_SOURCE_DIR}/Resources/CS3D.icns")
    set_source_files_properties(${APP_ICON} PROPERTIES
        MACOSX_PACKAGE_LOCATION "Resources"
    )
    target_sources(${APP_NAME} PRIVATE ${APP_ICON})
    set_target_properties(${APP_NAME} PROPERTIES
        MACOSX_BUNDLE TRUE
        MACOSX_BUNDLE_GUI_IDENTIFIER "com.cs3d.game"
        MACOSX_BUNDLE_BUNDLE_NAME "CS3D"
        MACOSX_BUNDLE_BUNDLE_VERSION "1.0"
        MACOSX_BUNDLE_SHORT_VERSION_STRING "1.0"
        MACOSX_BUNDLE_ICON_FILE "CS3D.icns"
        XCODE_ATTRIBUTE_CODE_SIGN_IDENTITY ""
    )
endif()
