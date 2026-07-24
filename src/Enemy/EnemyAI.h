#pragma once

#include <glm/glm.hpp>
#include <string>
#include "Renderer/Renderer.h"

class Game;
class FPSController;

enum class EnemyState {
    Idle, Patrol, Chase, Attack, Dead
};

class EnemyAI {
public:
    EnemyAI(Game* game, const glm::vec3& spawnPos, int index);
    ~EnemyAI();

    void update(float delta);
    void render();
    void takeDamage(int damage, bool headshot = false);

    bool isDead() const { return _state == EnemyState::Dead; }
    int getHealth() const { return _health; }
    int getMaxHealth() const { return _maxHealth; }
    glm::vec3 getPosition() const { return _position; }
    AABB getWorldAABB() const;
    AABB getHeadAABB() const;
    bool wasLastHitHeadshot() const { return _lastHitHeadshot; }
    void clearHeadshotFlag() { _lastHitHeadshot = false; }

private:
    void setState(EnemyState newState);
    void updateMovement(float delta);
    void updateAttack(float delta);
    bool canSeePlayer();
    void findPatrolTarget();

    Game* _game = nullptr;
    glm::vec3 _position;
    glm::vec3 _spawnPos;
    glm::vec3 _patrolTarget;
    EnemyState _state = EnemyState::Idle;
    float _stateTimer = 0.0f;

    float _moveSpeed = 3.5f;
    float _chaseSpeed = 5.5f;
    float _attackRange = 20.0f;
    float _detectionRange = 30.0f;
    float _attackDamage = 10.0f;
    float _attackCooldown = 0.5f;
    float _attackTimer = 0.0f;

    int _health = 100;
    int _maxHealth = 100;
    int _index = 0;

    float _angle = 0.0f;
    float _bobTimer = 0.0f;

    // Hit feedback
    float _flashTimer = 0.0f;
    glm::vec3 _knockbackDir{0};
    bool _lastHitHeadshot = false;
};
