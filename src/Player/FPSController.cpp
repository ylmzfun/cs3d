#include "Player/FPSController.h"
#include "Core/Game.h"
#include "Core/App.h"
#include "Weapons/WeaponSystem.h"
#include "Audio/Audio.h"
#include <GLFW/glfw3.h>
#include <cmath>
#include <algorithm>

FPSController::FPSController(Game* game, const glm::vec3& spawnPos)
    : _game(game), _position(spawnPos) {
    _position.y = _eyeHeight;
}

FPSController::~FPSController() {}

glm::vec3 FPSController::getForward() const {
    float yawRad = glm::radians(_yaw + _recoilYaw);
    float pitchRad = glm::radians(glm::clamp(_pitch + _recoilPitch, -89.0f, 89.0f));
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

bool FPSController::isMoving() const {
    return glm::length(glm::vec2(_velocity.x, _velocity.z)) > 0.6f;
}

void FPSController::update(float delta) {
    _damageFlash = std::max(0.0f, _damageFlash - delta * 1.8f);
    _damageDirTimer = std::max(0.0f, _damageDirTimer - delta);

    // Recoil recovers toward the original aim point, CS-style view punch.
    _recoilPitch *= expf(-7.5f * delta);
    _recoilYaw *= expf(-7.5f * delta);
    if (fabsf(_recoilPitch) < 0.01f) _recoilPitch = 0;
    if (fabsf(_recoilYaw) < 0.01f) _recoilYaw = 0;

    handleMouseLook();

    if (isDead()) {
        _health = 0;
        return;
    }

    handleMovement(delta);

    if (isMoving() && _onGround) {
        _stepTimer -= delta;
        if (_stepTimer <= 0.0f) {
            if (auto* audio = _game->getAudio()) {
                float gain = _crouch ? 0.25f : (_keyShift ? 0.35f : 0.48f);
                audio->play(SoundId::Footstep, gain);
            }
            _stepTimer = _crouch ? 0.55f : (_keyShift ? 0.48f : 0.36f);
        }
    } else {
        _stepTimer = 0.05f;
    }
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

    // Scoped rifles reduce look speed like a real zoomed optic.
    float scopeFactor = 1.0f;
    if (auto* ws = _game->getWeaponSystem()) {
        scopeFactor = ws->getScopeSensitivityFactor();
    }
    xOffset *= scopeFactor;
    yOffset *= scopeFactor;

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
    _crouch = glfwGetKey(window, GLFW_KEY_LEFT_CONTROL) == GLFW_PRESS ||
              glfwGetKey(window, GLFW_KEY_RIGHT_CONTROL) == GLFW_PRESS;

    // Crouch changes eye height, feet stay planted.
    float targetEye = _crouch ? _crouchEye : _standingEye;
    float newEye = _eyeHeight + (targetEye - _eyeHeight) * std::min(1.0f, 12.0f * delta);
    _eyeHeight = newEye;

    // Jump
    bool spaceNow = glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS;
    if (!_inputPrimed) {
        _spaceWasDown = spaceNow;
        _inputPrimed = true;
    }
    if (spaceNow && !_spaceWasDown && _onGround) {
        _velocityY = 4.6f;
        _onGround = false;
    }
    _spaceWasDown = spaceNow;

    if (!_onGround) {
        _velocityY -= 20.0f * delta;
        _position.y += _velocityY * delta;
        if (_position.y <= _eyeHeight) {
            _position.y = _eyeHeight;
            _velocityY = 0;
            _onGround = true;
        }
    } else {
        _position.y = _eyeHeight;
    }

    glm::vec3 forward = getForward();
    glm::vec3 right = getRight();
    forward.y = 0;
    if (glm::length(forward) > 0.001f) forward = glm::normalize(forward);

    glm::vec3 moveDir(0);
    if (_keyW) moveDir += forward;
    if (_keyS) moveDir -= forward;
    if (_keyD) moveDir += right;
    if (_keyA) moveDir -= right;
    if (glm::length(moveDir) > 0) moveDir = glm::normalize(moveDir);

    float speed = _moveSpeed * _moveSpeedMultiplier;
    if (_keyShift) speed *= _walkMultiplier;
    if (_crouch) speed *= _crouchMultiplier;
    if (auto* ws = _game->getWeaponSystem()) {
        speed *= ws->getScopeSpeedFactor();
    }

    // Accelerate toward the wish velocity instead of teleporting at full speed.
    glm::vec3 wishVel = moveDir * speed;
    float accel = _onGround ? 16.0f : 4.0f;
    float blend = std::min(1.0f, accel * delta);
    _velocity.x += (wishVel.x - _velocity.x) * blend;
    _velocity.z += (wishVel.z - _velocity.z) * blend;

    if (moveDir == glm::vec3(0) && _onGround) {
        float friction = expf(-11.0f * delta);
        _velocity.x *= friction;
        _velocity.z *= friction;
        if (glm::length(glm::vec2(_velocity.x, _velocity.z)) < 0.05f) {
            _velocity.x = 0;
            _velocity.z = 0;
        }
    }

    glm::vec3 deltaMove(_velocity.x * delta, 0.0f, _velocity.z * delta);
    glm::vec3 newPos = _position + deltaMove;

    if (checkWallCollision(newPos)) {
        glm::vec3 xOnly(_position.x + deltaMove.x, _position.y, _position.z);
        glm::vec3 zOnly(_position.x, _position.y, _position.z + deltaMove.z);

        if (!checkWallCollision(xOnly)) {
            newPos.x = xOnly.x;
            _velocity.z = 0;
        }
        if (!checkWallCollision(zOnly)) {
            newPos.z = zOnly.z;
            _velocity.x = 0;
        }
        if (checkWallCollision(newPos)) {
            newPos.x = _position.x;
            newPos.z = _position.z;
            _velocity.x = 0;
            _velocity.z = 0;
        }
    }

    _position.x = newPos.x;
    _position.z = newPos.z;
}

bool FPSController::checkWallCollision(const glm::vec3& pos) {
    float feet = pos.y - _eyeHeight + 0.05f;
    float head = pos.y + 0.08f;

    for (const auto& wall : _game->getWalls()) {
        const auto& aabb = wall.aabb;
        if (pos.x + _playerRadius > aabb.min.x && pos.x - _playerRadius < aabb.max.x &&
            pos.z + _playerRadius > aabb.min.z && pos.z - _playerRadius < aabb.max.z &&
            head > aabb.min.y && feet < aabb.max.y) {
            return true;
        }
    }
    return false;
}

void FPSController::takeDamage(float amount, const glm::vec3& sourcePos) {
    if (isDead()) return;

    float healthDamage = amount;
    if (_armor > 0) {
        int absorbed = std::min(_armor, static_cast<int>(amount * 0.5f));
        _armor -= absorbed;
        healthDamage -= static_cast<float>(absorbed);
    }
    _health -= healthDamage;
    if (_health < 0) _health = 0;
    _damageFlash = std::min(1.0f, _damageFlash + 0.45f);

    glm::vec3 dir = sourcePos - _position;
    dir.y = 0;
    if (glm::length(dir) > 0.001f) {
        _lastDamageDir = glm::normalize(dir);
        _damageDirTimer = 0.9f;
    }

    if (auto* audio = _game->getAudio()) audio->play(SoundId::Hurt, 0.55f);
}

void FPSController::setMouseSensitivity(float sensitivity) {
    _mouseSensitivity = std::clamp(sensitivity, 0.02f, 0.35f);
}

void FPSController::setProfile(int maxHealth, float moveSpeedMultiplier, int armor) {
    _maxHealth = static_cast<float>(std::max(1, maxHealth));
    _health = _maxHealth;
    _moveSpeedMultiplier = std::clamp(moveSpeedMultiplier, 0.75f, 1.25f);
    _maxArmor = std::max(0, armor);
    _armor = _maxArmor;
}

void FPSController::buyArmor() {
    _maxArmor = std::max(_maxArmor, 100);
    _armor = _maxArmor;
}

void FPSController::addRecoil(float pitchDeg, float yawDeg) {
    _recoilPitch += pitchDeg;
    _recoilYaw += yawDeg;
}

void FPSController::respawn(const glm::vec3& spawnPos) {
    _position = spawnPos;
    _eyeHeight = _standingEye;
    _position.y = _eyeHeight;
    _velocity = glm::vec3(0);
    _velocityY = 0;
    _onGround = true;
    _yaw = -90.0f;
    _pitch = 0.0f;
    _recoilPitch = 0.0f;
    _recoilYaw = 0.0f;
    _health = _maxHealth;
    _armor = _maxArmor;
    _damageFlash = 0.0f;
    _lastDamageDir = glm::vec3(0);
    _damageDirTimer = 0.0f;
    _firstMouse = true;
    _spaceWasDown = false;
    _inputPrimed = false;
    _stepTimer = 0.0f;
}
