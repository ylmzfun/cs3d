#include "Core/App.h"
#include "Core/Game.h"
#include <GLFW/glfw3.h>
#include <iostream>
#include <filesystem>
#include <fstream>
#include <algorithm>
#include <cstdlib>
#include <string>

#ifdef __APPLE__
#define GLFW_EXPOSE_NATIVE_COCOA
#include <GLFW/glfw3native.h>
#include <OpenGL/gl.h>
#import <Cocoa/Cocoa.h>
#else
#include <GL/gl.h>
#endif

#ifdef __APPLE__
static void activateMacOSApp() {
    [NSApplication sharedApplication];
    [NSApp setActivationPolicy:NSApplicationActivationPolicyRegular];
    [NSApp activateIgnoringOtherApps:YES];
}
#endif

static std::filesystem::path windowSettingsPath() {
    const char* home = getenv("HOME");
    std::filesystem::path dir = home
        ? std::filesystem::path(home) / "Library" / "Application Support" / "CS3D"
        : std::filesystem::path(".");
    return dir / "window.ini";
}

void App::loadWindowSettings() {
    std::filesystem::path path = windowSettingsPath();
    std::ifstream in(path);
    if (!in) {
        _startFullscreen = true;
        return;
    }

    std::string line;
    while (std::getline(in, line)) {
        size_t eq = line.find('=');
        if (eq == std::string::npos) continue;
        std::string key = line.substr(0, eq);
        std::string value = line.substr(eq + 1);
        try {
            if (key == "fullscreen") {
                _startFullscreen = std::stoi(value) != 0;
            } else if (key == "windowedX") {
                _windowedX = std::stoi(value);
                _hasWindowGeometry = true;
            } else if (key == "windowedY") {
                _windowedY = std::stoi(value);
                _hasWindowGeometry = true;
            } else if (key == "windowedW") {
                _windowedW = std::stoi(value);
                _hasWindowGeometry = true;
            } else if (key == "windowedH") {
                _windowedH = std::stoi(value);
                _hasWindowGeometry = true;
            }
        } catch (...) {
        }
    }
}

void App::saveWindowSettings() {
    std::filesystem::path path = windowSettingsPath();
    std::error_code ec;
    std::filesystem::create_directories(path.parent_path(), ec);
    std::ofstream out(path);
    if (!out) return;
    out << "fullscreen=" << (_startFullscreen ? 1 : 0) << "\n";
    out << "windowedX=" << _windowedX << "\n";
    out << "windowedY=" << _windowedY << "\n";
    out << "windowedW=" << _windowedW << "\n";
    out << "windowedH=" << _windowedH << "\n";
}

App::~App() {
    if (_window && !_fullscreen && !_startFullscreen) {
        glfwGetWindowPos(_window, &_windowedX, &_windowedY);
        glfwGetWindowSize(_window, &_windowedW, &_windowedH);
    }
    saveWindowSettings();
    if (_window) {
        glfwDestroyWindow(_window);
    }
    glfwTerminate();
}

bool App::init() {
#ifdef __APPLE__
    activateMacOSApp();
#endif

    if (!glfwInit()) {
        std::cerr << "Failed to initialize GLFW" << std::endl;
        return false;
    }

    loadWindowSettings();

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 2);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
    glfwWindowHint(GLFW_STENCIL_BITS, 8);
    glfwWindowHint(GLFW_RESIZABLE, GL_TRUE);
    glfwWindowHint(GLFW_FOCUSED, GL_TRUE);
    glfwWindowHint(GLFW_VISIBLE, GL_FALSE);
    glfwWindowHint(GLFW_FOCUS_ON_SHOW, GL_TRUE);

    GLFWmonitor* monitor = glfwGetPrimaryMonitor();
    int workX = 0, workY = 0, workW = 1280, workH = 720;
    if (monitor) {
        glfwGetMonitorWorkarea(monitor, &workX, &workY, &workW, &workH);
    }

    int windowW, windowH;
    int windowX, windowY;

    if (_hasWindowGeometry) {
        windowW = std::clamp(_windowedW, 960, workW);
        windowH = std::clamp(_windowedH, 540, workH);
        windowX = std::clamp(_windowedX, workX, workX + workW - windowW);
        windowY = std::clamp(_windowedY, workY, workY + workH - windowH);
    } else {
        windowW = std::min(1280, static_cast<int>(workW * 0.86f));
        windowH = static_cast<int>(windowW * 9.0f / 16.0f);
        if (windowH > static_cast<int>(workH * 0.86f)) {
            windowH = static_cast<int>(workH * 0.86f);
            windowW = static_cast<int>(windowH * 16.0f / 9.0f);
        }
        windowW = std::max(960, windowW);
        windowH = std::max(540, windowH);
        windowX = workX + (workW - windowW) / 2;
        windowY = workY + (workH - windowH) / 2;
    }

    _width = windowW;
    _height = windowH;

    _windowedX = windowX;
    _windowedY = windowY;
    _windowedW = windowW;
    _windowedH = windowH;

    _window = glfwCreateWindow(windowW, windowH, "CS3D - FPS Game", nullptr, nullptr);
    if (!_window) {
        std::cerr << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return false;
    }

    glfwSetWindowUserPointer(_window, this);
    glfwMakeContextCurrent(_window);
    glfwSwapInterval(1);

    // Explicitly start windowed so macOS state restoration cannot leave us
    // in a surprise fullscreen Space.
    glfwSetWindowMonitor(_window, nullptr, windowX, windowY, windowW, windowH, 0);

    glfwShowWindow(_window);
    glfwFocusWindow(_window);

    glfwSetFramebufferSizeCallback(_window, framebufferSizeCallback);
    glfwSetCursorPosCallback(_window, mouseCallback);
    glfwSetKeyCallback(_window, keyCallback);
    glfwSetMouseButtonCallback(_window, mouseButtonCallback);
    glfwSetWindowFocusCallback(_window, windowFocusCallback);

    captureCursor();

    glEnable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glClearColor(0.80f, 0.75f, 0.66f, 1.0f);

    saveWindowSettings();
    return true;
}

void App::captureCursor() {
    if (_window) {
        _cursorLocked = true;
        glfwSetInputMode(_window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
        if (glfwRawMouseMotionSupported()) {
            glfwSetInputMode(_window, GLFW_RAW_MOUSE_MOTION, GL_TRUE);
        }
    }
}

void App::releaseCursor() {
    if (!_window) return;
    _cursorLocked = false;
    glfwSetInputMode(_window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
    if (glfwRawMouseMotionSupported()) {
        glfwSetInputMode(_window, GLFW_RAW_MOUSE_MOTION, GLFW_FALSE);
    }
    int w = 1, h = 1;
    glfwGetWindowSize(_window, &w, &h);
    glfwSetCursorPos(_window, w * 0.5, h * 0.5);
}

bool App::isNativeFullscreen() const {
#ifdef __APPLE__
    if (!_window) return false;
    NSWindow* window = (NSWindow*)glfwGetCocoaWindow(_window);
    return window && (([window styleMask] & NSWindowStyleMaskFullScreen) != 0);
#else
    return _fullscreen;
#endif
}

bool App::tryEnterFullscreen() {
    if (!_window) return false;
    if (isNativeFullscreen()) {
        _fullscreen = true;
        return true;
    }
    if (_fullscreen) return true;
    double now = glfwGetTime();
    if (now - _fullscreenToggleTime < 2.0) return false;

#ifdef __APPLE__
    NSWindow* window = (NSWindow*)glfwGetCocoaWindow(_window);
    if (!window) return false;
    glfwGetWindowPos(_window, &_windowedX, &_windowedY);
    glfwGetWindowSize(_window, &_windowedW, &_windowedH);
    [window toggleFullScreen:nil];
#else
    GLFWmonitor* monitor = glfwGetPrimaryMonitor();
    const GLFWvidmode* mode = monitor ? glfwGetVideoMode(monitor) : nullptr;
    if (!mode) return false;
    glfwGetWindowPos(_window, &_windowedX, &_windowedY);
    glfwGetWindowSize(_window, &_windowedW, &_windowedH);
    glfwSetWindowMonitor(_window, monitor, 0, 0,
                         mode->width, mode->height, mode->refreshRate);
#endif

    _fullscreen = true;
    _fullscreenToggleTime = now;
    saveWindowSettings();
    if (_cursorLocked) captureCursor();
    else releaseCursor();
    return true;
}

void App::toggleFullscreen() {
    if (!_window) return;
    bool actual = isNativeFullscreen();
    _startFullscreen = !actual;

    if (actual) {
#ifdef __APPLE__
        NSWindow* window = (NSWindow*)glfwGetCocoaWindow(_window);
        if (window) [window toggleFullScreen:nil];
#else
        glfwSetWindowMonitor(_window, nullptr,
                             _windowedX, _windowedY,
                             _windowedW, _windowedH, 0);
#endif
        _fullscreen = false;
        _fullscreenToggleTime = glfwGetTime();
        saveWindowSettings();
    } else {
        tryEnterFullscreen();
    }
}

void App::run() {
    Game game(this);
    game.init();

    double lastTime = glfwGetTime();
    // Give macOS a few frames to finish putting the window on screen before
    // asking for native fullscreen.
    double lastFullscreenRetry = lastTime - 0.6;

    while (!glfwWindowShouldClose(_window)) {
        double currentTime = glfwGetTime();
        float deltaTime = static_cast<float>(currentTime - lastTime);
        lastTime = currentTime;

        if (_startFullscreen && !_fullscreen && currentTime - lastFullscreenRetry > 1.0) {
            lastFullscreenRetry = currentTime;
            tryEnterFullscreen();
        }

        // Native macOS fullscreen can also be toggled by the green button.
        // Keep the persisted preference in sync once the Space animation settles.
        bool nativeFullscreen = isNativeFullscreen();
        if (nativeFullscreen && !_fullscreen) {
            _fullscreen = true;
        } else if (!nativeFullscreen && _fullscreen &&
                   currentTime - _fullscreenToggleTime > 2.0) {
            _fullscreen = false;
            _startFullscreen = false;
            saveWindowSettings();
        }

        if (deltaTime > 0.1f) deltaTime = 0.1f;

        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);

        game.update(deltaTime);
        if (game.isQuitRequested()) break;
        game.render();

        glfwSwapBuffers(_window);
        glfwPollEvents();
    }
}

void App::framebufferSizeCallback(GLFWwindow* window, int width, int height) {
    glViewport(0, 0, width, height);
    auto* app = static_cast<App*>(glfwGetWindowUserPointer(window));
    if (app) { app->_width = width; app->_height = height; }
}

void App::mouseCallback(GLFWwindow*, double, double) {}

void App::keyCallback(GLFWwindow* window, int key, int, int action, int) {
    if (key == GLFW_KEY_F11 && action == GLFW_PRESS) {
        auto* app = static_cast<App*>(glfwGetWindowUserPointer(window));
        if (app) app->toggleFullscreen();
    }
    // ESC is handled by Game as the pause menu toggle (Q quits from there).
}

void App::mouseButtonCallback(GLFWwindow* window, int, int action, int) {
    if (action == GLFW_PRESS) {
        auto* app = static_cast<App*>(glfwGetWindowUserPointer(window));
        if (app && app->_cursorLocked &&
            glfwGetInputMode(window, GLFW_CURSOR) != GLFW_CURSOR_DISABLED) {
            app->captureCursor();
        }
    }
}

void App::windowFocusCallback(GLFWwindow* window, int focused) {
    if (focused) {
        auto* app = static_cast<App*>(glfwGetWindowUserPointer(window));
        if (app && app->_cursorLocked) app->captureCursor();
    }
}
