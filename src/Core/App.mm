#include "Core/App.h"
#include "Core/Game.h"
#include <GLFW/glfw3.h>
#include <iostream>

#ifdef __APPLE__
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

App::~App() {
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

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 2);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
    glfwWindowHint(GLFW_RESIZABLE, GL_TRUE);
    glfwWindowHint(GLFW_FOCUSED, GL_TRUE);
    glfwWindowHint(GLFW_VISIBLE, GL_TRUE);
    glfwWindowHint(GLFW_FOCUS_ON_SHOW, GL_TRUE);

    _window = glfwCreateWindow(_width, _height, "CS3D - FPS Game", nullptr, nullptr);
    if (!_window) {
        std::cerr << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return false;
    }

    glfwSetWindowUserPointer(_window, this);
    glfwMakeContextCurrent(_window);
    glfwSwapInterval(1);

    glfwFocusWindow(_window);

    glfwSetFramebufferSizeCallback(_window, framebufferSizeCallback);
    glfwSetCursorPosCallback(_window, mouseCallback);
    glfwSetKeyCallback(_window, keyCallback);
    glfwSetMouseButtonCallback(_window, mouseButtonCallback);
    glfwSetWindowFocusCallback(_window, windowFocusCallback);

    captureCursor();

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    glClearColor(0.3f, 0.35f, 0.45f, 1.0f);

    return true;
}

void App::captureCursor() {
    if (_window) {
        glfwSetInputMode(_window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
        if (glfwRawMouseMotionSupported()) {
            glfwSetInputMode(_window, GLFW_RAW_MOUSE_MOTION, GL_TRUE);
        }
    }
}

void App::run() {
    Game game(this);
    game.init();

    double lastTime = glfwGetTime();

    while (!glfwWindowShouldClose(_window)) {
        double currentTime = glfwGetTime();
        float deltaTime = static_cast<float>(currentTime - lastTime);
        lastTime = currentTime;

        if (deltaTime > 0.1f) deltaTime = 0.1f;

        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        game.update(deltaTime);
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
    if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS) {
        glfwSetWindowShouldClose(window, GL_TRUE);
    }
}

void App::mouseButtonCallback(GLFWwindow* window, int, int action, int) {
    if (action == GLFW_PRESS) {
        auto* app = static_cast<App*>(glfwGetWindowUserPointer(window));
        if (app && glfwGetInputMode(window, GLFW_CURSOR) != GLFW_CURSOR_DISABLED) {
            app->captureCursor();
        }
    }
}

void App::windowFocusCallback(GLFWwindow* window, int focused) {
    if (focused) {
        auto* app = static_cast<App*>(glfwGetWindowUserPointer(window));
        if (app) app->captureCursor();
    }
}
