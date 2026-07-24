#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

class Game;

class FPSController {
public:
    FPSController(Game* game, const glm::vec3& spawnPos);
    ~FPSController();

    void update(float delta);
    void takeDamage(float amount);

    glm::vec3 getPosition() const { return _position; }
    glm::vec3 getForward() const;
    glm::vec3 getRight() const;
    float getYaw() const { return _yaw; }
    float getPitch() const { return _pitch; }

    float getHealth() const { return _health; }
    float getMaxHealth() const { return _maxHealth; }
    bool isDead() const { return _health <= 0; }

private:
    void handleMovement(float delta);
    void handleMouseLook();
    bool checkWallCollision(const glm::vec3& pos);

    Game* _game = nullptr;
    glm::vec3 _position;
    glm::vec3 _velocity{0};

    float _yaw = -90.0f;
    float _pitch = 0.0f;
    float _moveSpeed = 8.0f;
    float _sprintMultiplier = 1.6f;
    float _mouseSensitivity = 0.1f;
    float _playerHeight = 1.7f;
    float _playerRadius = 0.4f;

    float _health = 100.0f;
    float _maxHealth = 100.0f;

    bool _keyW = false, _keyA = false, _keyS = false, _keyD = false;
    bool _keyShift = false;

    double _lastMouseX = 0, _lastMouseY = 0;
    bool _firstMouse = true;
};
