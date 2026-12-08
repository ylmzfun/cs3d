#pragma once

#include <glm/glm.hpp>
#include <string>
#include "Renderer/Renderer.h"

class Game;
class FPSController;

enum class EnemyState {
    Idle, Patrol, Chase, Attack, Dead
};

enum class EnemyType {
    Rifleman,
    Heavy,
    Scout,
    Sniper,
    Shotgunner
};

class EnemyAI {
public:
    EnemyAI(Game* game, const glm::vec3& spawnPos, int index,
            EnemyType type = EnemyType::Rifleman);
    ~EnemyAI();

    void update(float delta);
    void render();
    bool takeDamage(int damage, bool headshot = false);
    void alert(const glm::vec3& targetPos);
    void flash(float duration);

    bool isDead() const { return _state == EnemyState::Dead; }
    bool isAlerted() const { return _state == EnemyState::Chase || _state == EnemyState::Attack; }
    const char* getTypeName() const;
    float getDefuseTimer() const { return _state == EnemyState::Dead ? 0.0f : _defuseTimer; }
    int getHealth() const { return _health; }
    int getMaxHealth() const { return _maxHealth; }
    glm::vec3 getPosition() const { return _position; }   // feet
    glm::vec3 getEyePosition() const { return _position + glm::vec3(0, 1.62f * _scale, 0); }
    AABB getBodyAABB() const;
    AABB getHeadAABB() const;

private:
    void setState(EnemyState newState);
    void updateMovement(float delta);
    void updateAttack(float delta);
    bool canSeePlayer();
    void findPatrolTarget();
    bool moveWithSliding(const glm::vec3& delta);

    Game* _game = nullptr;
    glm::vec3 _position;      // feet position
    glm::vec3 _spawnPos;
    glm::vec3 _patrolTarget;
    glm::vec3 _lastKnownPos{0};
    bool _hasLastKnown = false;
    bool _playerVisible = false;
    EnemyState _state = EnemyState::Idle;
    float _stateTimer = 0.0f;

    float _moveSpeed = 2.2f;
    float _chaseSpeed = 4.3f;
    float _attackRange = 15.0f;
    float _preferredRange = 8.0f;
    float _detectionRange = 38.0f;
    float _attackDamage = 9.0f;
    float _attackCooldown = 0.42f;
    float _attackTimer = 0.0f;
    float _reactionTimer = 0.0f;
    float _reactionDelay = 0.35f;

    int _health = 100;
    int _maxHealth = 100;
    int _index = 0;
    EnemyType _type = EnemyType::Rifleman;
    float _scale = 1.0f;

    float _angle = 0.0f;
    float _bobTimer = 0.0f;

    float _flashTimer = 0.0f;
    float _muzzleFlash = 0.0f;
    float _aimGlint = 0.0f;
    float _grenadeCooldown = 0.0f;
    float _deadTimer = 0.0f;
    float _gunKick = 0.0f;
    float _strafeTimer = 0.0f;
    int _strafeDir = 1;
    float _defuseTimer = 0.0f;
    float _blindTimer = 0.0f;
    glm::vec3 _knockbackDir{0};
};
