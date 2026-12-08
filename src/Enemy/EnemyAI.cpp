#include "Enemy/EnemyAI.h"
#include "Core/Game.h"
#include "Player/FPSController.h"
#include "Audio/Audio.h"
#include "Renderer/MeshBuilder.h"

#ifdef __APPLE__
#include <OpenGL/gl.h>
#else
#include <GL/gl.h>
#endif

#include <cmath>
#include <cstdlib>
#include <algorithm>

namespace {

bool blockedAt(Game* game, const glm::vec3& pos, float radius) {
    for (const auto& wall : game->getWalls()) {
        const auto& a = wall.aabb;
        if (pos.x + radius > a.min.x && pos.x - radius < a.max.x &&
            pos.z + radius > a.min.z && pos.z - radius < a.max.z &&
            a.max.y > 0.1f && a.min.y < 1.7f) {
            return true;
        }
    }
    return false;
}

} // namespace

EnemyAI::EnemyAI(Game* game, const glm::vec3& spawnPos, int index, EnemyType type)
    : _game(game), _position(spawnPos), _spawnPos(spawnPos), _index(index),
      _type(type) {
    _position.y = 0.0f;
    _angle = static_cast<float>(rand() % 360);
    _reactionDelay = 0.28f + static_cast<float>(rand() % 25) / 100.0f;
    _strafeDir = (rand() % 2 == 0) ? -1 : 1;
    _grenadeCooldown = 4.0f + static_cast<float>(rand() % 5);

    float healthScale = _game->getDifficultyHealthScale();
    _health = std::max(1, static_cast<int>(std::round(100.0f * healthScale)));
    _maxHealth = _health;
    _attackDamage *= _game->getDifficultyDamageScale();
    _reactionDelay *= _game->getDifficultyReactionScale();
    _detectionRange *= std::max(0.8f, _game->getDifficultyReactionScale());

    if (_type == EnemyType::Heavy) {
        _health = std::max(1, static_cast<int>(std::round(_health * 1.5f)));
        _maxHealth = _health;
        _moveSpeed *= 0.82f;
        _chaseSpeed *= 0.84f;
        _attackDamage *= 1.25f;
        _attackCooldown *= 0.9f;
        _scale = 1.10f;
    } else if (_type == EnemyType::Scout) {
        _health = std::max(1, static_cast<int>(std::round(_health * 0.7f)));
        _maxHealth = _health;
        _moveSpeed *= 1.18f;
        _chaseSpeed *= 1.18f;
        _attackDamage *= 0.8f;
        _attackCooldown *= 0.85f;
        _scale = 0.93f;
        _preferredRange = 7.0f;
    } else if (_type == EnemyType::Sniper) {
        _health = std::max(1, static_cast<int>(std::round(_health * 0.85f)));
        _maxHealth = _health;
        _moveSpeed *= 0.90f;
        _chaseSpeed *= 0.92f;
        _attackRange = 34.0f;
        _preferredRange = 20.0f;
        _detectionRange = 48.0f;
        _attackDamage *= 2.2f;
        _attackCooldown = 1.55f;
        _reactionDelay *= 1.15f;
    } else if (_type == EnemyType::Shotgunner) {
        _health = std::max(1, static_cast<int>(std::round(_health * 1.1f)));
        _maxHealth = _health;
        _moveSpeed *= 0.95f;
        _chaseSpeed *= 0.98f;
        _attackRange = 8.0f;
        _preferredRange = 5.5f;
        _detectionRange = 30.0f;
        _attackDamage *= 1.55f;
        _attackCooldown = 1.05f;
        _scale = 1.02f;
    }

    findPatrolTarget();
}

EnemyAI::~EnemyAI() {}

const char* EnemyAI::getTypeName() const {
    switch (_type) {
        case EnemyType::Heavy: return "HEAVY";
        case EnemyType::Scout: return "SCOUT";
        case EnemyType::Sniper: return "SNIPER";
        case EnemyType::Shotgunner: return "SHOTGUNNER";
        default: return "RIFLEMAN";
    }
}

AABB EnemyAI::getBodyAABB() const {
    return AABB{
        _position + glm::vec3(-0.30f * _scale, 0.05f * _scale, -0.30f * _scale),
        _position + glm::vec3(0.30f * _scale, 1.50f * _scale, 0.30f * _scale)
    };
}

AABB EnemyAI::getHeadAABB() const {
    return AABB{
        _position + glm::vec3(-0.15f * _scale, 1.52f * _scale, -0.15f * _scale),
        _position + glm::vec3(0.15f * _scale, 1.82f * _scale, 0.15f * _scale)
    };
}

// ============================================================
// AI logic
// ============================================================

void EnemyAI::alert(const glm::vec3& targetPos) {
    if (_state == EnemyState::Dead) return;
    float dist = glm::length(targetPos - _position);
    if (dist < 42.0f) {
        _lastKnownPos = targetPos;
        _hasLastKnown = true;
        if (_state != EnemyState::Attack) setState(EnemyState::Chase);
    }
}

void EnemyAI::flash(float duration) {
    if (_state == EnemyState::Dead) return;
    _blindTimer = std::max(_blindTimer, duration);
    _playerVisible = false;
    _reactionTimer = 0.0f;
    _attackTimer = 0.0f;
    _aimGlint = 0.0f;
}

void EnemyAI::update(float delta) {
    _flashTimer -= delta;
    _blindTimer = std::max(0.0f, _blindTimer - delta);
    _muzzleFlash -= delta;
    _gunKick *= expf(-14.0f * delta);
    _grenadeCooldown = std::max(0.0f, _grenadeCooldown - delta);
    _knockbackDir *= expf(-9.0f * delta);
    if (glm::length(_knockbackDir) < 0.01f) _knockbackDir = glm::vec3(0);

    if (_state == EnemyState::Dead) {
        _deadTimer += delta;
        _aimGlint = 0.0f;
        return;
    }

    if (_blindTimer > 0.0f) {
        _bobTimer += delta;
        _playerVisible = false;
        _aimGlint = 0.0f;
        return;
    }

    _stateTimer += delta;
    _attackTimer += delta;

    // Knockback slides, with wall collision.
    if (glm::length(_knockbackDir) > 0.01f) {
        moveWithSliding(_knockbackDir * delta);
    }

    auto* player = _game->getPlayer();
    if (!player || player->isDead()) {
        setState(EnemyState::Idle);
        return;
    }

    // Once C4 is down, every living defender abandons its patrol and either
    // rushes the bomb or starts defusing it.
    if (_game->isBombPlanted()) {
        glm::vec3 bomb = _game->getBombPosition();
        glm::vec3 toBomb = bomb - _position;
        toBomb.y = 0;
        float bombDist = glm::length(toBomb);
        if (bombDist <= 1.5f) {
            _defuseTimer += delta;
            _bobTimer += delta;
            if (bombDist > 0.01f) {
                float targetAngle = atan2f(toBomb.x, toBomb.z) * 180.0f / M_PI;
                float diff = fmodf(targetAngle - _angle + 540.0f, 360.0f) - 180.0f;
                _angle += diff * std::min(1.0f, 8.0f * delta);
            }
            if (_defuseTimer >= 7.0f) {
                _game->onBombDefused();
            }
            return;
        }

        _defuseTimer = 0.0f;
        _bobTimer += delta;
        glm::vec3 dir = toBomb;
        if (bombDist > 0.001f) dir = glm::normalize(dir);
        float targetAngle = atan2f(dir.x, dir.z) * 180.0f / M_PI;
        float diff = fmodf(targetAngle - _angle + 540.0f, 360.0f) - 180.0f;
        _angle += diff * std::min(1.0f, 10.0f * delta);
        moveWithSliding(dir * _chaseSpeed * delta);
        return;
    }
    _defuseTimer = 0.0f;

    bool visible = canSeePlayer();
    _playerVisible = visible;
    if (visible) {
        _lastKnownPos = player->getPosition();
        _hasLastKnown = true;
    }

    // Grenade carriers lob a frag at the last known position when the player
    // breaks line of sight, flushing them out of cover.
    if ((_type == EnemyType::Rifleman || _type == EnemyType::Shotgunner) &&
        !visible && _hasLastKnown && _grenadeCooldown <= 0.0f &&
        (_state == EnemyState::Chase || _state == EnemyState::Attack)) {
        float gap = glm::length(_lastKnownPos - _position);
        if (gap > 4.0f && gap < 19.0f) {
            _game->throwEnemyGrenade(_position, _lastKnownPos, this);
            _grenadeCooldown = 9.0f + static_cast<float>(rand() % 6);
        }
    }
    if (_type == EnemyType::Sniper && _state == EnemyState::Attack && visible) {
        float untilShot = _attackCooldown - _attackTimer;
        _aimGlint = (untilShot > 0.0f && untilShot < 0.5f)
                        ? (1.0f - untilShot / 0.5f)
                        : 0.0f;
    } else {
        _aimGlint = 0.0f;
    }
    if (visible && (_state == EnemyState::Idle || _state == EnemyState::Patrol)) {
        setState(EnemyState::Chase);
    }

    switch (_state) {
        case EnemyState::Idle:
            if (_stateTimer > 1.5f) setState(EnemyState::Patrol);
            break;

        case EnemyState::Patrol:
            _bobTimer += delta;
            if (visible) {
                setState(EnemyState::Chase);
            } else {
                updateMovement(delta);
                if (_stateTimer > 4.5f) findPatrolTarget();
            }
            break;

        case EnemyState::Chase: {
            _bobTimer += delta;
            if (!visible) {
                if (_hasLastKnown && _stateTimer < 4.0f) {
                    float distToLast = glm::length(_lastKnownPos - _position);
                    if (distToLast < 0.8f) {
                        _hasLastKnown = false;
                        setState(EnemyState::Patrol);
                    } else {
                        updateMovement(delta);
                    }
                } else if (_stateTimer > 2.5f) {
                    _hasLastKnown = false;
                    setState(EnemyState::Patrol);
                }
                break;
            }
            _reactionTimer += delta;

            float dist = glm::length(player->getPosition() - _position);
            if (dist > _preferredRange) {
                updateMovement(delta);
            } else if (dist <= _attackRange) {
                setState(EnemyState::Attack);
            }
            break;
        }

        case EnemyState::Attack: {
            float dist = glm::length(player->getPosition() - _position);
            if (!visible) {
                if (_stateTimer > 0.7f) setState(EnemyState::Chase);
                break;
            }
            _reactionTimer += delta;

            if (dist > _attackRange * 1.35f) {
                setState(EnemyState::Chase);
                break;
            }

            // Face the player while shooting.
            glm::vec3 toPlayer = player->getPosition() - getEyePosition();
            toPlayer.y = 0;
            if (glm::length(toPlayer) > 0.01f) {
                float targetAngle = atan2f(toPlayer.x, toPlayer.z) * 180.0f / M_PI;
                float diff = fmodf(targetAngle - _angle + 540.0f, 360.0f) - 180.0f;
                _angle += diff * std::min(1.0f, 10.0f * delta);
            }

            // Short lateral shuffles make close-range duels less static.
            if (dist < 12.0f) {
                _strafeTimer -= delta;
                if (_strafeTimer <= 0.0f) {
                    _strafeDir = (rand() % 2 == 0) ? -1 : 1;
                    _strafeTimer = 0.45f + static_cast<float>(rand() % 40) / 100.0f;
                }
                glm::vec3 facing(sinf(_angle * M_PI / 180.0f), 0,
                                 cosf(_angle * M_PI / 180.0f));
                glm::vec3 right(facing.z, 0, -facing.x);
                moveWithSliding(right * (_strafeDir * 1.9f * delta));
            }

            if (dist > _preferredRange) {
                _bobTimer += delta;
                updateMovement(delta);
            }

            updateAttack(delta);
            break;
        }

        case EnemyState::Dead:
            break;
    }
}

void EnemyAI::setState(EnemyState newState) {
    if (_state == newState) return;
    _state = newState;
    _stateTimer = 0;
    if (newState == EnemyState::Chase || newState == EnemyState::Attack) {
        _reactionTimer = 0;
    }
    if (newState == EnemyState::Patrol) findPatrolTarget();
}

void EnemyAI::updateMovement(float delta) {
    auto* player = _game->getPlayer();

    glm::vec3 targetPos;
    float speed;
    if (_state == EnemyState::Chase || _state == EnemyState::Attack) {
        if (!_playerVisible && _hasLastKnown) {
            targetPos = _lastKnownPos;
        } else {
            targetPos = player->getPosition();
        }
        speed = _chaseSpeed;
    } else {
        targetPos = _patrolTarget;
        speed = _moveSpeed;
    }

    glm::vec3 dir = targetPos - _position;
    dir.y = 0;
    float dist = glm::length(dir);
    if (dist < 0.35f) {
        if (_state == EnemyState::Patrol) findPatrolTarget();
        return;
    }
    dir = glm::normalize(dir);

    float targetAngle = atan2f(dir.x, dir.z) * 180.0f / M_PI;
    float diff = fmodf(targetAngle - _angle + 540.0f, 360.0f) - 180.0f;
    _angle += diff * std::min(1.0f, 10.0f * delta);

    glm::vec3 move = dir * speed * delta;
    moveWithSliding(move);
}

bool EnemyAI::moveWithSliding(const glm::vec3& delta) {
    glm::vec3 target = _position + delta;
    if (!blockedAt(_game, target, 0.34f)) {
        _position = target;
        _position.y = 0;
        return true;
    }

    glm::vec3 xOnly(_position.x + delta.x, 0, _position.z);
    glm::vec3 zOnly(_position.x, 0, _position.z + delta.z);

    if (!blockedAt(_game, xOnly, 0.34f)) {
        _position = xOnly;
        return true;
    }
    if (!blockedAt(_game, zOnly, 0.34f)) {
        _position = zOnly;
        return true;
    }
    return false;
}

void EnemyAI::updateAttack(float delta) {
    if (_reactionTimer < _reactionDelay) return;
    if (_attackTimer < _attackCooldown) return;

    _attackTimer = 0;
    _muzzleFlash = 0.055f;
    _gunKick = 1.0f;

    auto* player = _game->getPlayer();
    if (!player || player->isDead()) return;

    glm::vec3 facing(sinf(_angle * M_PI / 180.0f), 0,
                     cosf(_angle * M_PI / 180.0f));
    glm::vec3 right(facing.z, 0, -facing.x);

    glm::vec3 start = _position + glm::vec3(0, 1.27f, 0) +
                      facing * 0.45f + right * 0.10f;
    glm::vec3 target = player->getPosition();
    float dist = glm::length(target - start);

    float hitChance;
    if (_type == EnemyType::Sniper) {
        hitChance = 0.74f - dist * 0.007f;
    } else if (_type == EnemyType::Shotgunner) {
        hitChance = 0.92f - dist * 0.065f;
    } else {
        hitChance = 0.82f - dist * 0.022f;
    }
    hitChance = std::clamp(hitChance, 0.12f, 0.9f);
    bool hit = (static_cast<float>(rand() % 1000) / 1000.0f) < hitChance;

    glm::vec3 end = target;
    if (!hit) {
        glm::vec3 off(static_cast<float>(rand() % 200 - 100) / 100.0f,
                      static_cast<float>(rand() % 160 - 60) / 100.0f,
                      static_cast<float>(rand() % 200 - 100) / 100.0f);
        end = target + off;
    }

    _game->spawnTracer(start, end);

    if (auto* audio = _game->getAudio()) {
        float volume = std::clamp(0.75f - dist * 0.012f, 0.15f, 0.7f);
        audio->play(SoundId::EnemyShot, volume);
    }

    if (hit) {
        player->takeDamage(_attackDamage + static_cast<float>(rand() % 4), _position);
    }
}

bool EnemyAI::canSeePlayer() {
    auto* p = _game->getPlayer();
    if (!p || p->isDead()) return false;
    if (_blindTimer > 0.0f) return false;

    glm::vec3 eye = getEyePosition();
    glm::vec3 target = p->getPosition();
    float dist = glm::length(target - eye);
    if (dist > _detectionRange) return false;
    if (_game->smokeBlocksSight(eye, target)) return false;

    glm::vec3 dir = glm::normalize(target - eye);

    // They can't see behind themselves while idle/patrolling.
    if (_state == EnemyState::Idle || _state == EnemyState::Patrol) {
        glm::vec3 facing(sinf(_angle * M_PI / 180.0f), 0,
                         cosf(_angle * M_PI / 180.0f));
        glm::vec3 flatDir(dir.x, 0, dir.z);
        if (glm::length(flatDir) > 0.001f) {
            flatDir = glm::normalize(flatDir);
            if (glm::dot(facing, flatDir) < 0.15f) return false;
        }
    }

    Ray ray{eye, dir};
    for (const auto& wall : _game->getWalls()) {
        float d = 0;
        if (ray.intersects(wall.aabb, &d) && d < dist) return false;
    }
    return true;
}

void EnemyAI::findPatrolTarget() {
    float a = static_cast<float>(rand() % 360) * M_PI / 180.0f;
    float d = 2.0f + static_cast<float>(rand() % 5);
    _patrolTarget = _spawnPos + glm::vec3(cosf(a) * d, 0, sinf(a) * d);
    _stateTimer = 0;
}

bool EnemyAI::takeDamage(int damage, bool headshot) {
    if (_state == EnemyState::Dead) return false;

    int actualDamage = headshot ? damage * 4 : damage;
    _health -= actualDamage;
    _flashTimer = headshot ? 0.16f : 0.10f;

    if (auto* p = _game->getPlayer()) {
        glm::vec3 dir = _position - p->getPosition();
        dir.y = 0;
        if (glm::length(dir) > 0.01f) {
            dir = glm::normalize(dir);
            _knockbackDir = dir * (headshot ? 0.9f : 0.45f);
        }
    }

    if (_health <= 0) {
        _health = 0;
        setState(EnemyState::Dead);
        _deadTimer = 0;
        if (auto* audio = _game->getAudio()) {
            auto* p = _game->getPlayer();
            float dist = p ? glm::length(p->getPosition() - _position) : 20.0f;
            audio->play(SoundId::EnemyDeath,
                        std::clamp(0.8f - dist * 0.012f, 0.2f, 0.8f));
        }
        return true;
    }

    if (_state == EnemyState::Idle || _state == EnemyState::Patrol) {
        setState(EnemyState::Chase);
    }
    return false;
}

// ============================================================
// Rendering — tan "T" operator
// ============================================================

void EnemyAI::render() {
    // Fake contact shadow keeps the soldier glued to the floor.
    if (_state != EnemyState::Dead) {
        glDisable(GL_LIGHTING);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDepthMask(GL_FALSE);
        MeshBuilder::drawPlaneFlat(_position + glm::vec3(0.08f, 0.008f, 0.06f),
                                   0.95f, 0.75f, Color(0.02f, 0.018f, 0.015f, 0.32f));
        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);
        glEnable(GL_LIGHTING);
    }

    // Blood pool under the corpse.
    if (_state == EnemyState::Dead) {
        glDisable(GL_LIGHTING);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        MeshBuilder::drawPlaneFlat(_position + glm::vec3(0.15f, 0.008f, 0.2f),
                                   1.35f, 1.7f, Color(0.22f, 0.03f, 0.02f, 0.55f));
        glDisable(GL_BLEND);
        glEnable(GL_LIGHTING);
    }

    Material torso = Materials::TerroristShirt();
    Material sleeves = Materials::TerroristShirtDark();
    Material pants = Materials::TerroristPants();
    Material vest = Materials::Vest();
    Material headMat = Materials::Balaclava();

    if (_type == EnemyType::Heavy) {
        torso = Material({0.08f, 0.06f, 0.05f}, {0.28f, 0.22f, 0.17f},
                         {0.08f, 0.07f, 0.06f}, 2.0f);
        vest = Material({0.10f, 0.035f, 0.03f}, {0.42f, 0.12f, 0.08f},
                        {0.15f, 0.04f, 0.03f}, 3.0f);
    } else if (_type == EnemyType::Scout) {
        torso = Material({0.28f, 0.30f, 0.22f}, {0.58f, 0.62f, 0.45f},
                         {0.10f, 0.10f, 0.08f}, 1.0f);
        vest = Material({0.08f, 0.09f, 0.10f}, {0.20f, 0.23f, 0.24f},
                        {0.06f, 0.07f, 0.07f}, 4.0f);
    } else if (_type == EnemyType::Sniper) {
        torso = Material({0.04f, 0.055f, 0.03f}, {0.16f, 0.22f, 0.11f},
                         {0.05f, 0.06f, 0.04f}, 1.0f);
        vest = Material({0.05f, 0.06f, 0.05f}, {0.14f, 0.17f, 0.14f},
                        {0.04f, 0.05f, 0.04f}, 2.0f);
    } else if (_type == EnemyType::Shotgunner) {
        torso = Material({0.16f, 0.10f, 0.06f}, {0.38f, 0.26f, 0.16f},
                         {0.06f, 0.04f, 0.03f}, 1.5f);
        vest = Material({0.10f, 0.07f, 0.04f}, {0.30f, 0.22f, 0.12f},
                        {0.06f, 0.04f, 0.02f}, 2.0f);
    }

    if (_flashTimer > 0) {
        Material flash({0.45f, 0.10f, 0.06f}, {0.95f, 0.32f, 0.24f}, {0.10f, 0.03f, 0.02f}, 2.0f);
        torso = flash;
        vest = flash;
    }
    if (_blindTimer > 0) {
        Material blinded({0.62f, 0.60f, 0.52f}, {0.96f, 0.94f, 0.82f},
                         {0.30f, 0.30f, 0.28f}, 4.0f);
        vest = blinded;
    }

    float fall = 0.0f;
    if (_state == EnemyState::Dead) {
        fall = std::min(1.0f, _deadTimer / 0.38f);
    }

    glPushMatrix();
    glTranslatef(_position.x, _position.y + fall * 0.17f, _position.z);
    glScalef(_scale, _scale, _scale);
    glRotatef(_angle, 0, 1, 0);
    if (fall > 0.0f) glRotatef(fall * 88.0f, 1, 0, 0);

    float moving = (_state == EnemyState::Chase || _state == EnemyState::Patrol) ? 1.0f : 0.0f;
    float swing = sinf(_bobTimer * 9.0f) * 26.0f * moving;

    glEnable(GL_LIGHTING);

    // ---- Legs (pivot at hips) ----
    for (int side = -1; side <= 1; side += 2) {
        float phase = side < 0 ? swing : -swing;
        glPushMatrix();
        glTranslatef(side * 0.13f, 0.92f, 0.0f);
        glRotatef(phase, 1, 0, 0);
        MeshBuilder::drawBox(glm::vec3(0, -0.22f, 0.0f), glm::vec3(0.19f, 0.44f, 0.21f), pants);
        MeshBuilder::drawBox(glm::vec3(0, -0.59f, 0.01f), glm::vec3(0.16f, 0.34f, 0.18f), pants);
        MeshBuilder::drawBox(glm::vec3(0, -0.83f, 0.05f), glm::vec3(0.17f, 0.12f, 0.28f), Materials::Boots());
        glPopMatrix();
    }

    // ---- Pelvis / belt ----
    MeshBuilder::drawBox(glm::vec3(0, 0.98f, 0), glm::vec3(0.36f, 0.16f, 0.24f), pants);
    MeshBuilder::drawBox(glm::vec3(0, 1.03f, 0), glm::vec3(0.38f, 0.07f, 0.26f), Materials::Boots());

    // ---- Torso ----
    MeshBuilder::drawBox(glm::vec3(0, 1.25f, 0), glm::vec3(0.42f, 0.47f, 0.24f), torso);

    // ---- Tactical vest (plate carrier, leaves the tan shirt visible) ----
    if (_state != EnemyState::Dead || fall > 0.5f) {
        MeshBuilder::drawBox(glm::vec3(0, 1.31f, 0.015f), glm::vec3(0.43f, 0.27f, 0.26f), vest);
        MeshBuilder::drawBox(glm::vec3(-0.11f, 1.23f, 0.155f), glm::vec3(0.13f, 0.10f, 0.05f), Materials::BagPouch());
        MeshBuilder::drawBox(glm::vec3(0.11f, 1.23f, 0.155f), glm::vec3(0.13f, 0.10f, 0.05f), Materials::BagPouch());
        MeshBuilder::drawBox(glm::vec3(0, 1.44f, 0.015f), glm::vec3(0.43f, 0.04f, 0.27f), Materials::Boots());
    }

    // ---- Arms holding a rifle ----
    for (int side = -1; side <= 1; side += 2) {
        glPushMatrix();
        glTranslatef(side * 0.27f, 1.40f, 0.0f);
        glRotatef(-18.0f, 1, 0, 0);
        glRotatef(side * 18.0f, 0, 0, 1);
        MeshBuilder::drawBox(glm::vec3(0, -0.15f, 0.0f), glm::vec3(0.13f, 0.30f, 0.14f), sleeves);
        glTranslatef(0, -0.28f, 0.02f);
        glRotatef(-58.0f, 1, 0, 0);
        MeshBuilder::drawBox(glm::vec3(0, -0.13f, 0.0f), glm::vec3(0.11f, 0.26f, 0.12f), sleeves);
        MeshBuilder::drawBox(glm::vec3(0, -0.27f, 0.0f), glm::vec3(0.095f, 0.11f, 0.11f), Materials::Glove());
        glPopMatrix();
    }

    // ---- Rifle held across the chest ----
    {
        float barrelLen = 0.30f;
        float barrelWidth = 0.035f;
        float barrelZ = 0.32f;
        float muzzleZ = 0.64f;
        if (_type == EnemyType::Sniper) {
            barrelLen = 0.56f;
            barrelZ = 0.45f;
            muzzleZ = 0.80f;
        } else if (_type == EnemyType::Shotgunner) {
            barrelLen = 0.22f;
            barrelWidth = 0.055f;
            barrelZ = 0.28f;
            muzzleZ = 0.58f;
        }

        float kick = _gunKick * 0.05f;
        glPushMatrix();
        glTranslatef(0.03f, 1.22f, 0.16f - kick);
        MeshBuilder::drawBox(glm::vec3(0, 0, 0.08f), glm::vec3(0.07f, 0.10f, 0.30f), Materials::GunMetal());
        MeshBuilder::drawBox(glm::vec3(0, 0.02f, barrelZ), glm::vec3(barrelWidth, barrelWidth, barrelLen), Materials::GunMetal());
        if (_type == EnemyType::Sniper) {
            MeshBuilder::drawBox(glm::vec3(0, 0.075f, 0.20f), glm::vec3(0.03f, 0.03f, 0.11f), Materials::GunMetalWorn());
        }
        MeshBuilder::drawBox(glm::vec3(0, 0.03f, 0.20f), glm::vec3(0.05f, 0.06f, 0.16f), Materials::WoodGrip());
        MeshBuilder::drawBox(glm::vec3(0, 0.01f, -0.10f), glm::vec3(0.05f, 0.075f, 0.14f), Materials::WoodGrip());
        glPushMatrix();
        glTranslatef(0, -0.05f, 0.06f);
        glRotatef(-18.0f, 1, 0, 0);
        MeshBuilder::drawBox(glm::vec3(0, -0.08f, 0), glm::vec3(0.045f, 0.16f, 0.07f), Materials::GunMetalWorn());
        glPopMatrix();
        glPopMatrix();

        if (_muzzleFlash > 0) {
            float a = std::max(0.0f, _muzzleFlash / 0.055f);
            glDisable(GL_LIGHTING);
            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE);
            MeshBuilder::drawBoxFlat(glm::vec3(0.03f, 1.24f, muzzleZ),
                                     glm::vec3(0.10f, 0.10f, 0.14f),
                                     Color(1.0f, 0.75f, 0.25f, a));
            glDisable(GL_BLEND);
            glEnable(GL_LIGHTING);
        }
    }

    // ---- Neck / head ----
    MeshBuilder::drawBox(glm::vec3(0, 1.51f, 0), glm::vec3(0.13f, 0.08f, 0.13f), headMat);
    MeshBuilder::drawBox(glm::vec3(0, 1.67f, 0), glm::vec3(0.24f, 0.27f, 0.24f), headMat);

    // Face band with eyes
    MeshBuilder::drawBox(glm::vec3(0, 1.69f, 0.121f), glm::vec3(0.19f, 0.075f, 0.012f), Materials::Skin());
    MeshBuilder::drawBox(glm::vec3(-0.055f, 1.695f, 0.129f), glm::vec3(0.035f, 0.028f, 0.010f), Materials::Balaclava());
    MeshBuilder::drawBox(glm::vec3( 0.055f, 1.695f, 0.129f), glm::vec3(0.035f, 0.028f, 0.010f), Materials::Balaclava());

    // Field cap / head wrap
    MeshBuilder::drawBox(glm::vec3(0, 1.795f, 0), glm::vec3(0.26f, 0.05f, 0.26f), Materials::TerroristShirtDark());

    // Sniper scope glint: a brief warning before the shot lands.
    if (_aimGlint > 0.001f) {
        float pulse = 0.7f + 0.3f * sinf(_bobTimer * 22.0f);
        glDisable(GL_LIGHTING);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE);
        MeshBuilder::drawBillboardQuad(glm::vec3(0, 1.70f, 0.16f),
                                       glm::vec3(1, 0, 0), glm::vec3(0, 1, 0),
                                       0.10f, 0.10f,
                                       Color(0.78f, 0.92f, 1.0f,
                                             0.60f * _aimGlint * pulse));
        glDisable(GL_BLEND);
        glEnable(GL_LIGHTING);
    }

    glPopMatrix();
    glDisable(GL_LIGHTING);
}
