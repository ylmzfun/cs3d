#pragma once

#include <glm/glm.hpp>

struct GLFWwindow;

class App {
public:
    App() = default;
    ~App();

    bool init();
    void run();

    GLFWwindow* getWindow() const { return _window; }
    int getWidth() const { return _width; }
    int getHeight() const { return _height; }
    void captureCursor();

private:
    static void framebufferSizeCallback(GLFWwindow* window, int width, int height);
    static void mouseCallback(GLFWwindow* window, double xpos, double ypos);
    static void keyCallback(GLFWwindow* window, int key, int scancode, int action, int mods);
    static void mouseButtonCallback(GLFWwindow* window, int button, int action, int mods);
    static void windowFocusCallback(GLFWwindow* window, int focused);

    GLFWwindow* _window = nullptr;
    int _width = 1280;
    int _height = 720;
};
