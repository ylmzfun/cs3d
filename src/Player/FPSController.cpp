#include "Player/FPSController.h"
#include "Core/Game.h"
#include "Core/App.h"
#include <GLFW/glfw3.h>
#include <cmath>
#include <algorithm>

FPSController::FPSController(Game* game, const glm::vec3& spawnPos)
    : _game(game), _position(spawnPos) {}

FPSController::~FPSController() {}

glm::vec3 FPSController::getForward() const {
    float yawRad = glm::radians(_yaw);
    float pitchRad = glm::radians(_pitch);
    return glm::normalize(glm::vec3(
        cosf(pitchRad) * cosf(yawRad),
        sinf(pitchRad),
        cosf(pitchRad) * sinf(yawRad)
    ));
}

glm::vec3 FPSController::getRight() const {
    float yawRad = glm::radians(_yaw);
    return glm::normalize(glm::vec3(-sinf(yawRad), 0, cosf(yawRad)));
}

void FPSController::update(float delta) {
    handleMouseLook();
    handleMovement(delta);

    if (_health <= 0) _health = 0;
}

void FPSController::handleMouseLook() {
    auto* window = _game->getApp()->getWindow();
    double mx, my;
    glfwGetCursorPos(window, &mx, &my);

    if (_firstMouse) {
        _lastMouseX = mx;
        _lastMouseY = my;
        _firstMouse = false;
        return;
    }

    double xOffset = (mx - _lastMouseX) * _mouseSensitivity;
    double yOffset = (my - _lastMouseY) * _mouseSensitivity;

    _lastMouseX = mx;
    _lastMouseY = my;

    _yaw += static_cast<float>(xOffset);
    _pitch -= static_cast<float>(yOffset);

    _pitch = std::clamp(_pitch, -89.0f, 89.0f);
}

void FPSController::handleMovement(float delta) {
    auto* window = _game->getApp()->getWindow();

    _keyW = glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS;
    _keyA = glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS;
    _keyS = glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS;
    _keyD = glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS;
    _keyShift = glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS ||
                glfwGetKey(window, GLFW_KEY_RIGHT_SHIFT) == GLFW_PRESS;

    glm::vec3 forward = getForward();
    glm::vec3 right = getRight();
    forward.y = 0;
    forward = glm::normalize(forward);

    glm::vec3 moveDir(0);
    if (_keyW) moveDir += forward;
    if (_keyS) moveDir -= forward;
    if (_keyD) moveDir += right;
    if (_keyA) moveDir -= right;

    if (glm::length(moveDir) > 0) moveDir = glm::normalize(moveDir);

    float speed = _moveSpeed * (_keyShift ? _sprintMultiplier : 1.0f);
    glm::vec3 newPos = _position + moveDir * speed * delta;

    // Wall collision sliding
    if (checkWallCollision(newPos)) {
        glm::vec3 xOnly(_position.x + moveDir.x * speed * delta, _position.y, _position.z);
        if (checkWallCollision(xOnly)) xOnly.x = _position.x;

        glm::vec3 zOnly(_position.x, _position.y, _position.z + moveDir.z * speed * delta);
        if (checkWallCollision(zOnly)) zOnly.z = _position.z;

        newPos = glm::vec3(xOnly.x, _position.y, zOnly.z);
    }

    _position = newPos;
}

bool FPSController::checkWallCollision(const glm::vec3& pos) {
    for (const auto& wall : _game->getWalls()) {
        const auto& aabb = wall.aabb;
        if (pos.x + _playerRadius > aabb.min.x && pos.x - _playerRadius < aabb.max.x &&
            pos.y > aabb.min.y - _playerHeight && pos.y - _playerHeight < aabb.max.y &&
            pos.z + _playerRadius > aabb.min.z && pos.z - _playerRadius < aabb.max.z) {
            return true;
        }
    }
    return false;
}

void FPSController::takeDamage(float amount) {
    _health -= amount;
    if (_health < 0) _health = 0;
}
