#include "Enemy/EnemyAI.h"
#include "Core/Game.h"
#include "Player/FPSController.h"
#include "Renderer/MeshBuilder.h"

#ifdef __APPLE__
#include <OpenGL/gl.h>
#else
#include <GL/gl.h>
#endif

#include <cmath>
#include <cstdlib>
#include <algorithm>

EnemyAI::EnemyAI(Game* game, const glm::vec3& spawnPos, int index)
    : _game(game), _position(spawnPos), _spawnPos(spawnPos), _index(index) {
    findPatrolTarget();
}

EnemyAI::~EnemyAI() {}

AABB EnemyAI::getWorldAABB() const {
    return AABB{
        _position + glm::vec3(-0.4f, -0.9f, -0.4f),
        _position + glm::vec3(0.4f, 0.9f, 0.4f)
    };
}

AABB EnemyAI::getHeadAABB() const {
    // Head is at _position + (0, ~0.76f, 0) relative to feet pivot
    // In local space: center.y = 0.76 (after -0.7 offset + 1.46 head center)
    return AABB{
        _position + glm::vec3(-0.11f, 0.64f, -0.11f),
        _position + glm::vec3(0.11f, 0.88f, 0.11f)
    };
}

// ============================================================
// AI Logic
// ============================================================

void EnemyAI::update(float delta) {
    if (_state == EnemyState::Dead) return;
    _attackTimer += delta;
    _stateTimer += delta;
    _bobTimer += delta;

    // Hit flash decay
    _flashTimer -= delta;
    // Knockback decay
    _knockbackDir *= expf(-8.0f * delta);
    if (glm::length(_knockbackDir) < 0.001f) _knockbackDir = glm::vec3(0);

    auto* player = _game->getPlayer();
    if (player && player->isDead()) { setState(EnemyState::Idle); return; }

    bool playerVisible = canSeePlayer();
    switch (_state) {
        case EnemyState::Idle:
            if (playerVisible) setState(EnemyState::Chase);
            else if (_stateTimer > 2.0f) setState(EnemyState::Patrol);
            break;
        case EnemyState::Patrol:
            if (playerVisible) setState(EnemyState::Chase);
            else { updateMovement(delta); if (_stateTimer > 5.0f) { findPatrolTarget(); _stateTimer = 0; } }
            break;
        case EnemyState::Chase:
            if (!playerVisible) { if (_stateTimer > 3.0f) setState(EnemyState::Patrol); }
            else { updateMovement(delta); if (glm::length(player->getPosition() - _position) < _attackRange) setState(EnemyState::Attack); }
            break;
        case EnemyState::Attack:
            if (!playerVisible) setState(EnemyState::Chase);
            else { if (glm::length(player->getPosition() - _position) > _attackRange * 1.5f) setState(EnemyState::Chase); else updateAttack(delta); }
            break;
        default: break;
    }
}

void EnemyAI::setState(EnemyState newState) {
    if (_state == newState) return;
    _state = newState;
    _stateTimer = 0;
    if (newState == EnemyState::Patrol) findPatrolTarget();
}

void EnemyAI::updateMovement(float delta) {
    auto* player = _game->getPlayer();
    glm::vec3 targetPos = (_state == EnemyState::Chase || _state == EnemyState::Attack)
        ? player->getPosition() : _patrolTarget;

    glm::vec3 dir = targetPos - _position;
    dir.y = 0;
    float dist = glm::length(dir);
    if (dist < 0.4f) return;
    dir = glm::normalize(dir);

    _angle = atan2f(dir.x, dir.z) * 180.0f / M_PI;
    float speed = (_state == EnemyState::Chase) ? _chaseSpeed : _moveSpeed;
    glm::vec3 newPos = _position + dir * speed * delta + _knockbackDir * delta;

    bool blocked = false;
    float r = 0.4f;
    for (const auto& wall : _game->getWalls()) {
        const auto& a = wall.aabb;
        if (newPos.x+r > a.min.x && newPos.x-r < a.max.x &&
            newPos.z+r > a.min.z && newPos.z-r < a.max.z &&
            newPos.y > a.min.y-1.2f && newPos.y-1.8f < a.max.y) { blocked = true; break; }
    }
    if (!blocked) _position = newPos;
}

void EnemyAI::updateAttack(float delta) {
    if (_attackTimer >= _attackCooldown) {
        _attackTimer = 0;
        if (auto* p = _game->getPlayer()) p->takeDamage(_attackDamage);
    }
}

bool EnemyAI::canSeePlayer() {
    auto* p = _game->getPlayer();
    if (!p || p->isDead()) return false;
    float dist = glm::length(p->getPosition() - _position);
    if (dist > _detectionRange) return false;
    glm::vec3 dir = glm::normalize(p->getPosition() - _position);
    Ray ray{_position, dir};
    for (const auto& w : _game->getWalls()) {
        float d = 0;
        if (ray.intersects(w.aabb, &d) && d < dist) return false;
    }
    return true;
}

void EnemyAI::findPatrolTarget() {
    float a = static_cast<float>(rand() % 360) * M_PI / 180.0f;
    float d = 3.0f + static_cast<float>(rand() % 8);
    _patrolTarget = _position + glm::vec3(cosf(a) * d, 0, sinf(a) * d);
}

void EnemyAI::takeDamage(int damage, bool headshot) {
    if (_state == EnemyState::Dead) return;

    int actualDamage = headshot ? damage * 3 : damage;
    _health -= actualDamage;
    _lastHitHeadshot = headshot;

    // Hit feedback — stronger for headshots
    _flashTimer = headshot ? 0.20f : 0.12f;

    // Knockback away from player
    if (auto* p = _game->getPlayer()) {
        glm::vec3 dir = _position - p->getPosition();
        dir.y = 0;
        if (glm::length(dir) > 0.01f) {
            dir = glm::normalize(dir);
            _knockbackDir = dir * (headshot ? 0.30f : 0.15f);
        }
    }

    if (_health <= 0) {
        _health = 0;
        setState(EnemyState::Dead);
        _game->addKill();
    } else {
        setState(EnemyState::Chase);
    }
}

// ============================================================
// Rendering — Humanoid character
// ============================================================

void EnemyAI::render() {
    if (_state == EnemyState::Dead) return;

    // Animation parameters
    float walkCycle = sinf(_bobTimer * 6.0f);
    float walkCycle2 = sinf(_bobTimer * 6.0f + M_PI);
    float isMoving = (_state == EnemyState::Chase || _state == EnemyState::Patrol) ? 1.0f : 0.0f;
    float limbSwing = 35.0f * isMoving;  // degrees

    // Select torso color based on state
    Material torsoMat = Materials::DarkFabric();
    Material headMat  = Materials::Skin();
    if (_state == EnemyState::Attack) {
        torsoMat = Materials::RedFabric();
    } else if (_state == EnemyState::Chase) {
        torsoMat = Material({0.06f,0.03f,0.03f}, {0.35f,0.12f,0.08f}, {0.02f,0.01f,0.01f}, 0.5f);
    }

    glPushMatrix();
    glTranslatef(_position.x, _position.y - 0.7f, _position.z);  // feet on ground
    glRotatef(_angle, 0, 1, 0);

    // Hit flash — override ambient to red
    GLfloat savedAmbient[4];
    if (_flashTimer > 0) {
        glGetFloatv(GL_LIGHT_MODEL_AMBIENT, savedAmbient);
        float intensity = _flashTimer / 0.12f;
        GLfloat flashAmb[] = {0.8f, intensity * 0.15f, intensity * 0.15f, 1.0f};
        glLightModelfv(GL_LIGHT_MODEL_AMBIENT, flashAmb);
    }

    glEnable(GL_LIGHTING);

    // === Legs ===
    // Left upper leg
    glPushMatrix();
    glTranslatef(-0.18f, 0.65f, 0);
    glRotatef(walkCycle * limbSwing, 1, 0, 0);
    MeshBuilder::drawBox(glm::vec3(0, -0.2f, 0), glm::vec3(0.16f, 0.40f, 0.16f), Materials::DarkFabric());
    // Left lower leg
    glTranslatef(0, -0.4f, 0);
    glRotatef(walkCycle * limbSwing * 0.5f, 1, 0, 0);
    MeshBuilder::drawBox(glm::vec3(0, -0.18f, 0), glm::vec3(0.14f, 0.36f, 0.14f), Materials::DarkFabric());
    // Left boot
    glTranslatef(0, -0.36f, 0.02f);
    MeshBuilder::drawBox(glm::vec3(0, -0.06f, 0.04f), glm::vec3(0.15f, 0.12f, 0.20f), Materials::Boots());
    glPopMatrix();

    // Right upper leg
    glPushMatrix();
    glTranslatef(0.18f, 0.65f, 0);
    glRotatef(walkCycle2 * limbSwing, 1, 0, 0);
    MeshBuilder::drawBox(glm::vec3(0, -0.2f, 0), glm::vec3(0.16f, 0.40f, 0.16f), Materials::DarkFabric());
    // Right lower leg
    glTranslatef(0, -0.4f, 0);
    glRotatef(walkCycle2 * limbSwing * 0.5f, 1, 0, 0);
    MeshBuilder::drawBox(glm::vec3(0, -0.18f, 0), glm::vec3(0.14f, 0.36f, 0.14f), Materials::DarkFabric());
    // Right boot
    glTranslatef(0, -0.36f, 0.02f);
    MeshBuilder::drawBox(glm::vec3(0, -0.06f, 0.04f), glm::vec3(0.15f, 0.12f, 0.20f), Materials::Boots());
    glPopMatrix();

    // === Pelvis ===
    MeshBuilder::drawBox(glm::vec3(0, 0.78f, 0), glm::vec3(0.40f, 0.18f, 0.22f), Materials::DarkFabric());

    // === Torso ===
    glPushMatrix();
    glTranslatef(0, 1.05f, 0);
    MeshBuilder::drawBox(glm::vec3(0, 0, 0), glm::vec3(0.44f, 0.50f, 0.24f), torsoMat);
    // Belt
    MeshBuilder::drawBox(glm::vec3(0, -0.22f, 0), glm::vec3(0.45f, 0.06f, 0.26f), Materials::Boots());

    // === Arms ===
    // Left upper arm
    glPushMatrix();
    glTranslatef(-0.30f, 0.15f, 0);
    glRotatef(-walkCycle * limbSwing, 1, 0, 0);
    MeshBuilder::drawBox(glm::vec3(0, -0.14f, 0), glm::vec3(0.12f, 0.30f, 0.12f), torsoMat);
    // Left lower arm
    glTranslatef(0, -0.30f, 0);
    glRotatef(-walkCycle * limbSwing * 0.4f, 1, 0, 0);
    MeshBuilder::drawBox(glm::vec3(0, -0.13f, 0), glm::vec3(0.10f, 0.26f, 0.10f), Materials::Skin());
    glPopMatrix();

    // Right upper arm
    glPushMatrix();
    glTranslatef(0.30f, 0.15f, 0);
    glRotatef(-walkCycle2 * limbSwing, 1, 0, 0);
    MeshBuilder::drawBox(glm::vec3(0, -0.14f, 0), glm::vec3(0.12f, 0.30f, 0.12f), torsoMat);
    // Right lower arm
    glTranslatef(0, -0.30f, 0);
    glRotatef(-walkCycle2 * limbSwing * 0.4f, 1, 0, 0);
    MeshBuilder::drawBox(glm::vec3(0, -0.13f, 0), glm::vec3(0.10f, 0.26f, 0.10f), Materials::Skin());
    glPopMatrix();

    glPopMatrix(); // end torso

    // === Neck ===
    MeshBuilder::drawBox(glm::vec3(0, 1.34f, 0), glm::vec3(0.12f, 0.08f, 0.12f), Materials::Skin());

    // === Head ===
    glPushMatrix();
    glTranslatef(0, 1.46f, 0);
    // Head box
    MeshBuilder::drawBox(glm::vec3(0, 0.04f, 0.01f), glm::vec3(0.22f, 0.24f, 0.22f), headMat);
    // Eyes (dark spots)
    MeshBuilder::drawBox(glm::vec3(-0.05f, 0.10f, 0.12f), glm::vec3(0.04f, 0.03f, 0.02f), Materials::Boots());
    MeshBuilder::drawBox(glm::vec3(0.05f, 0.10f, 0.12f), glm::vec3(0.04f, 0.03f, 0.02f), Materials::Boots());
    glPopMatrix();

    // === Health bar (always visible above head, no lighting) ===
    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);

    float hpRatio = static_cast<float>(_health) / _maxHealth;

    // Background (dark)
    MeshBuilder::drawBoxFlat(
        glm::vec3(0, 1.82f, 0), glm::vec3(0.72f, 0.07f, 0.05f),
        Color(0.1f, 0.1f, 0.1f, 0.9f));

    // Health fill — color changes based on HP
    Color barColor(0, 1, 0);
    if (hpRatio < 0.3f) barColor = Color(1, 0.15f, 0.15f);
    else if (hpRatio < 0.6f) barColor = Color(1, 0.8f, 0.1f);

    MeshBuilder::drawBoxFlat(
        glm::vec3((hpRatio - 1.0f) * 0.36f, 1.82f, 0),
        glm::vec3(hpRatio * 0.72f, 0.07f, 0.05f),
        barColor);

    glEnable(GL_DEPTH_TEST);

    glDisable(GL_LIGHTING);
    glPopMatrix(); // end character

    // Restore ambient
    if (_flashTimer > 0) {
        glLightModelfv(GL_LIGHT_MODEL_AMBIENT, savedAmbient);
    }
}
