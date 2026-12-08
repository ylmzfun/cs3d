#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

class Game;

class FPSController {
public:
    FPSController(Game* game, const glm::vec3& spawnPos);
    ~FPSController();

    void update(float delta);
    void takeDamage(float amount, const glm::vec3& sourcePos);
    void respawn(const glm::vec3& spawnPos);
    void setProfile(int maxHealth, float moveSpeedMultiplier, int armor);
    void buyArmor();
    void addRecoil(float pitchDeg, float yawDeg);

    glm::vec3 getPosition() const { return _position; }
    glm::vec3 getForward() const;   // aim direction, includes recoil
    glm::vec3 getRight() const;
    float getYaw() const { return _yaw + _recoilYaw; }
    float getPitch() const { return _pitch + _recoilPitch; }

    float getHealth() const { return _health; }
    float getMaxHealth() const { return _maxHealth; }
    int getArmor() const { return _armor; }
    int getMaxArmor() const { return _maxArmor; }
    bool isDead() const { return _health <= 0; }
    bool isMoving() const;
    bool isWalking() const { return _keyShift; }
    bool isCrouching() const { return _crouch; }
    float getDamageFlash() const { return _damageFlash; }
    glm::vec3 getLastDamageDir() const { return _lastDamageDir; }
    float getDamageDirTimer() const { return _damageDirTimer; }
    float getEyeHeight() const { return _eyeHeight; }
    float getMouseSensitivity() const { return _mouseSensitivity; }
    void setMouseSensitivity(float sensitivity);
    void resetMouseLook() { _firstMouse = true; }

private:
    void handleMovement(float delta);
    void handleMouseLook();
    bool checkWallCollision(const glm::vec3& pos);

    Game* _game = nullptr;
    glm::vec3 _position;
    glm::vec3 _velocity{0};

    float _yaw = -90.0f;
    float _pitch = 0.0f;
    float _recoilPitch = 0.0f;
    float _recoilYaw = 0.0f;

    float _eyeHeight = 1.66f;
    float _standingEye = 1.66f;
    float _crouchEye = 1.12f;
    float _moveSpeed = 4.9f;
    float _moveSpeedMultiplier = 1.0f;
    float _walkMultiplier = 0.55f;
    float _crouchMultiplier = 0.42f;
    float _mouseSensitivity = 0.11f;
    float _playerRadius = 0.34f;

    float _velocityY = 0.0f;
    bool _onGround = true;

    float _health = 100.0f;
    float _maxHealth = 100.0f;
    int _armor = 0;
    int _maxArmor = 0;
    float _damageFlash = 0.0f;
    glm::vec3 _lastDamageDir{0};
    float _damageDirTimer = 0.0f;

    bool _keyW = false, _keyA = false, _keyS = false, _keyD = false;
    bool _keyShift = false;
    bool _crouch = false;
    float _stepTimer = 0.0f;

    double _lastMouseX = 0, _lastMouseY = 0;
    bool _firstMouse = true;
    bool _spaceWasDown = false;
    bool _inputPrimed = false;
};
