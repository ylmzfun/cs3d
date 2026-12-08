#include "Weapons/WeaponSystem.h"
#include "Core/Game.h"
#include "Core/App.h"
#include "Player/FPSController.h"
#include "Enemy/EnemyAI.h"
#include "Audio/Audio.h"
#include "Renderer/MeshBuilder.h"
#include <GLFW/glfw3.h>
#include <cmath>
#include <cstdlib>
#include <algorithm>

#ifdef __APPLE__
#include <OpenGL/gl.h>
#else
#include <GL/gl.h>
#endif

namespace {

float rand01() {
    return static_cast<float>(rand() % 10000) / 10000.0f;
}

glm::vec3 spreadDirection(const glm::vec3& forward, const glm::vec3& right,
                         const glm::vec3& up, float spreadDeg) {
    if (spreadDeg <= 0.001f) return forward;
    float radius = tanf(glm::radians(spreadDeg)) * sqrtf(rand01());
    float angle = rand01() * 2.0f * M_PI;
    return glm::normalize(forward + right * (cosf(angle) * radius) +
                          up * (sinf(angle) * radius));
}

} // namespace

WeaponSystem::WeaponSystem(Game* game) : _game(game) {
    // CS-style damage: rifle kills in 3 chest shots, 1 headshot;
    // pistol 4 chest / 2 head; shotgun one-shot up close; AWP one-shot body.
    _weapons = {
        {"GLOCK-18", 20, 60, 26, 0.15f, 80.0f, false, 0.9f, 0.35f, 0.30f, 1.6f, 0.30f, 1, 1.8f},
        {"AK-47",    30, 90, 34, 0.10f, 110.0f, true, 1.25f, 1.00f, 0.25f, 3.0f, 0.32f, 1, 2.2f},
        {"NOVA",      8, 32, 22, 0.95f, 32.0f, false, 2.4f, 1.50f, 2.4f, 2.6f, 0.00f, 8, 2.6f},
        {"AWP",      10, 30, 115, 1.45f, 200.0f, false, 3.8f, 1.00f, 3.2f, 3.8f, 0.00f, 1, 2.9f},
        {"MP5",      30, 120, 27, 0.08f, 85.0f, true, 0.7f, 0.55f, 0.45f, 4.2f, 0.24f, 1, 2.4f},
        {"M4A1",     30, 90, 31, 0.095f, 110.0f, true, 1.05f, 0.80f, 0.22f, 2.7f, 0.30f, 1, 2.1f},
        {"DEAGLE",    7, 35, 35, 0.24f, 115.0f, false, 2.6f, 0.60f, 0.90f, 3.8f, 0.60f, 1, 1.9f},
    };

    _magAmmo.resize(_weapons.size());
    _reserveAmmo.resize(_weapons.size());
    _available.assign(_weapons.size(), true);
    for (size_t i = 0; i < _weapons.size(); i++) {
        _magAmmo[i] = _weapons[i].maxAmmo;
        _reserveAmmo[i] = _weapons[i].reserveMax;
    }
}

WeaponSystem::~WeaponSystem() {}

float WeaponSystem::getReloadProgress() const {
    if (!_reloading) return 0.0f;
    return std::clamp(_reloadTimer / _weapons[_currentWeapon].reloadTime, 0.0f, 1.0f);
}

float WeaponSystem::getCrosshairSpread() const {
    auto* player = _game->getPlayer();

    if (_currentWeapon == 3) {
        float moving = (player && player->isMoving()) ? 1.0f : 0.0f;
        float scoped = 0.02f + moving * 1.0f;
        float hip = 3.2f + moving * 1.1f;
        return hip * (1.0f - _scopeBlend) + scoped * _scopeBlend;
    }

    const auto& weapon = _weapons[_currentWeapon];
    float extra = _spread;
    if (player) {
        if (player->isMoving()) extra += player->isWalking() ? 0.35f : 1.1f;
        if (player->isCrouching()) extra *= 0.6f;
    }
    return weapon.spreadBase + extra;
}

float WeaponSystem::getFOV() const {
    return 60.0f - 36.0f * _scopeBlend;
}

float WeaponSystem::getScopeSensitivityFactor() const {
    return 1.0f - 0.65f * _scopeBlend;
}

float WeaponSystem::getScopeSpeedFactor() const {
    return 1.0f - 0.62f * _scopeBlend;
}

void WeaponSystem::toggleScope() {
    if (_currentWeapon != 3 || _reloading) return;
    if (auto* player = _game->getPlayer()) {
        if (player->isDead()) return;
    }
    _scopeDesired = !_scopeDesired;
    if (auto* audio = _game->getAudio()) audio->play(SoundId::Scope, 0.5f);
}

void WeaponSystem::update(float delta) {
    auto* window = _game->getApp()->getWindow();
    auto* player = _game->getPlayer();

    _fireTimer += delta;
    _muzzleFlashTimer -= delta;
    _recoilVisual *= expf(-11.0f * delta);
    _switchAnim += delta * 4.5f;
    _spread *= expf(-4.5f * delta);
    _boltTimer = std::max(0.0f, _boltTimer - delta);
    _pumpTimer = std::max(0.0f, _pumpTimer - delta);
    _smokeTimer = std::max(0.0f, _smokeTimer - delta);
    if (_spread < 0.001f) _spread = 0.0f;

    if (player && player->isMoving()) {
        _bobPhase += delta * (player->isWalking() ? 7.0f : 9.0f);
    }

    if (_reloading) {
        _reloadTimer += delta;
        if (_reloadTimer >= _weapons[_currentWeapon].reloadTime) {
            _reloading = false;
            int need = _weapons[_currentWeapon].maxAmmo - _magAmmo[_currentWeapon];
            int take = std::min(need, _reserveAmmo[_currentWeapon]);
            _magAmmo[_currentWeapon] += take;
            _reserveAmmo[_currentWeapon] -= take;
        }
    }

    // Bindings are primed on the first frame so keys/mouse already held when
    // the window opens do not instantly fire, reload or switch weapons.
    static bool rPressed = false;
    static bool onePressed = false, twoPressed = false, threePressed = false,
                fourPressed = false, fivePressed = false, sixPressed = false;
    static bool qPress = false, ePress = false;

    if (!_inputsPrimed) {
        rPressed = glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS;
        onePressed = glfwGetKey(window, GLFW_KEY_1) == GLFW_PRESS;
        twoPressed = glfwGetKey(window, GLFW_KEY_2) == GLFW_PRESS;
        threePressed = glfwGetKey(window, GLFW_KEY_3) == GLFW_PRESS;
        fourPressed = glfwGetKey(window, GLFW_KEY_4) == GLFW_PRESS;
        fivePressed = glfwGetKey(window, GLFW_KEY_5) == GLFW_PRESS;
        sixPressed = glfwGetKey(window, GLFW_KEY_6) == GLFW_PRESS;
        qPress = glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS;
        ePress = glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS;
        _mouseHeld = glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS;
        _rightMouseHeld = glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS;
        _inputsPrimed = true;
    }

    // Reload
    if (glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS) {
        if (!rPressed) { reload(); rPressed = true; }
    } else {
        rPressed = false;
    }

    // Weapon slots
    auto checkKey = [&](int key, bool& state, int idx) {
        if (glfwGetKey(window, key) == GLFW_PRESS && !state) {
            switchWeapon(idx);
            state = true;
        }
        if (glfwGetKey(window, key) == GLFW_RELEASE) state = false;
    };
    checkKey(GLFW_KEY_1, onePressed, _pistolIndex);
    checkKey(GLFW_KEY_2, twoPressed, 1);
    checkKey(GLFW_KEY_3, threePressed, 2);
    checkKey(GLFW_KEY_4, fourPressed, 3);
    checkKey(GLFW_KEY_5, fivePressed, 4);
    checkKey(GLFW_KEY_6, sixPressed, 5);

    // AWP optic
    bool canScope = _currentWeapon == 3 && !_reloading && player && !player->isDead();
    int rightMouse = glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_RIGHT);
    if (rightMouse == GLFW_PRESS && !_rightMouseHeld && canScope) {
        toggleScope();
    }
    _rightMouseHeld = rightMouse == GLFW_PRESS;
    if (!canScope) _scopeDesired = false;
    float scopeTarget = (_scopeDesired && canScope) ? 1.0f : 0.0f;
    _scopeBlend += (scopeTarget - _scopeBlend) * std::min(1.0f, 18.0f * delta);
    if (_scopeBlend < 0.001f) _scopeBlend = 0.0f;

    // Cycle
    if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS && !qPress) { prevWeapon(); qPress = true; }
    if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_RELEASE) qPress = false;
    if (glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS && !ePress) { nextWeapon(); ePress = true; }
    if (glfwGetKey(window, GLFW_KEY_E) == GLFW_RELEASE) ePress = false;

    // Fire
    if (player && !player->isDead()) {
        int mouse = glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT);
        if (mouse == GLFW_PRESS) {
            const auto& weapon = _weapons[_currentWeapon];
            if (weapon.automatic || !_mouseHeld) fire();
            _mouseHeld = true;
        } else {
            _mouseHeld = false;
        }
    } else {
        _mouseHeld = false;
    }
}

void WeaponSystem::fire() {
    if (_reloading) return;
    if (_fireTimer < _weapons[_currentWeapon].fireRate) return;

    const auto& weapon = _weapons[_currentWeapon];

    if (_magAmmo[_currentWeapon] <= 0) {
        if (_reserveAmmo[_currentWeapon] <= 0) {
            _fireTimer = 0.0f;
            if (auto* audio = _game->getAudio()) audio->play(SoundId::Empty, 0.6f);
        } else {
            reload();
        }
        return;
    }

    _fireTimer = 0.0f;
    _magAmmo[_currentWeapon]--;
    _muzzleFlashTimer = 0.055f;
    _recoilVisual = 1.0f;
    _smokeTimer = 0.28f;
    if (_currentWeapon == 2) _pumpTimer = 0.5f;
    if (_currentWeapon == 3) _boltTimer = 0.55f;

    bool hit = performShot();
    _game->registerShot(hit);

    if (auto* audio = _game->getAudio()) {
        SoundId sound = SoundId::Rifle;
        switch (_currentWeapon) {
            case 0: sound = SoundId::Pistol; break;
            case 1: sound = SoundId::Rifle; break;
            case 2: sound = SoundId::Shotgun; break;
            case 3: sound = SoundId::AWP; break;
            case 4: sound = SoundId::SMG; break;
            case 5: sound = SoundId::RifleM4; break;
            case 6: sound = SoundId::Deagle; break;
        }
        audio->play(sound, 1.0f);
    }

    // View kick applies AFTER the bullet leaves the barrel so the first shot
    // stays on the crosshair, CS-style.
    if (auto* player = _game->getPlayer()) {
        float yawKick = (rand01() * 2.0f - 1.0f) * weapon.recoilYaw;
        player->addRecoil(weapon.recoilPitch, yawKick);
    }

    _spread = std::min(weapon.spreadMax - weapon.spreadBase,
                       _spread + weapon.spreadPerShot);
    _game->notifyGunshot();
}

WeaponSystem::ShotResult WeaponSystem::trace(const glm::vec3& origin,
                                             const glm::vec3& dir, float range) const {
    ShotResult result;
    result.distance = range;

    Ray ray{origin, dir};

    // Nearest enemy part — body and head are separate boxes, so headshots
    // are no longer swallowed by the body box.
    float enemyDist = range + 1.0f;
    EnemyAI* enemy = nullptr;
    bool headshot = false;

    for (auto* e : _game->getEnemies()) {
        if (e->isDead()) continue;

        float dHead = 0, dBody = 0;
        bool hitHead = ray.intersects(e->getHeadAABB(), &dHead) && dHead < range;
        bool hitBody = ray.intersects(e->getBodyAABB(), &dBody) && dBody < range;

        if (hitHead && (!hitBody || dHead <= dBody)) {
            if (dHead < enemyDist) {
                enemyDist = dHead;
                enemy = e;
                headshot = true;
            }
        } else if (hitBody) {
            if (dBody < enemyDist) {
                enemyDist = dBody;
                enemy = e;
                headshot = false;
            }
        }
    }

    // Nearest wall (also gives us the face normal for bullet holes).
    float wallDist = range + 1.0f;
    glm::vec3 wallNormal(0, 1, 0);
    for (const auto& wall : _game->getWalls()) {
        float d = 0;
        glm::vec3 n(0, 1, 0);
        if (ray.intersectsFace(wall.aabb, &d, &n) && d < wallDist && d >= 0) {
            wallDist = d;
            wallNormal = n;
        }
    }

    if (enemy && enemyDist <= wallDist && enemyDist < range) {
        result.hitEnemy = true;
        result.headshot = headshot;
        result.distance = enemyDist;
        result.point = origin + dir * enemyDist;
        result.enemy = enemy;
        return result;
    }

    if (wallDist < range) {
        result.hitWall = true;
        result.distance = wallDist;
        result.point = origin + dir * wallDist;
        result.normal = wallNormal;
        return result;
    }

    result.distance = range;
    result.point = origin + dir * range;
    return result;
}

bool WeaponSystem::performShot() {
    auto* player = _game->getPlayer();
    if (!player) return false;

    const auto& weapon = _weapons[_currentWeapon];

    glm::vec3 forward = player->getForward();
    glm::vec3 right = player->getRight();
    glm::vec3 up = glm::normalize(glm::cross(right, forward));

    float spreadDeg = getCrosshairSpread();
    bool anyHit = false;

    glm::vec3 start = player->getPosition() + forward * 0.45f +
                      right * 0.14f + glm::vec3(0, -0.10f, 0);

    glm::vec3 tracerStart = start;
    glm::vec3 tracerEnd = start + forward * weapon.range;

    for (int pellet = 0; pellet < weapon.pellets; pellet++) {
        glm::vec3 dir = spreadDirection(forward, right, up, spreadDeg);
        ShotResult hit = trace(player->getPosition(), dir, weapon.range);

        if (pellet == 0) tracerEnd = hit.point;

        if (hit.hitEnemy && hit.enemy) {
            anyHit = true;
            _game->spawnBlood(hit.point, dir);
            bool killed = hit.enemy->takeDamage(weapon.damage, hit.headshot);
            _game->onHit(hit.headshot, killed);
            if (killed) {
                _game->addKill(weapon.name, hit.headshot, hit.enemy->getTypeName());
            }
        } else if (hit.hitWall) {
            _game->spawnBulletImpact(hit.point, hit.normal);
        }
    }

    _game->spawnTracer(tracerStart, tracerEnd);
    return anyHit;
}

void WeaponSystem::reload() {
    if (_reloading) return;
    if (_magAmmo[_currentWeapon] >= _weapons[_currentWeapon].maxAmmo) return;
    if (_reserveAmmo[_currentWeapon] <= 0) return;
    _scopeDesired = false;
    _reloading = true;
    _reloadTimer = 0.0f;
    if (auto* audio = _game->getAudio()) audio->play(SoundId::Reload, 0.7f);
}

void WeaponSystem::switchWeapon(int index) {
    if (index < 0 || index >= static_cast<int>(_weapons.size())) return;
    if (!_available[index]) return;
    if (index == _currentWeapon) return;
    _currentWeapon = index;
    _reloading = false;
    _reloadTimer = 0;
    _fireTimer = 0.0f;
    _recoilVisual = 0;
    _switchAnim = 0.0f;
    _spread = 0.0f;
    _scopeDesired = false;
    if (auto* audio = _game->getAudio()) audio->play(SoundId::WeaponSwitch, 0.55f);
}

void WeaponSystem::applyLoadout(int primaryIndex) {
    if (primaryIndex <= 0 || primaryIndex >= static_cast<int>(_weapons.size())) {
        primaryIndex = 1;
    }
    _primaryIndex = primaryIndex;
    _pistolIndex = 0;
    _available.assign(_weapons.size(), false);
    _available[0] = true;
    _available[primaryIndex] = true;
    _currentWeapon = primaryIndex;
    _reloading = false;
    _reloadTimer = 0.0f;
    _fireTimer = 1.0f;
    _recoilVisual = 0.0f;
    _switchAnim = 0.0f;
    _spread = 0.0f;
    _scopeDesired = false;
    _scopeBlend = 0.0f;
    _inputsPrimed = false;
}

bool WeaponSystem::buySidearm(int index) {
    if (index <= 0 || index >= static_cast<int>(_weapons.size())) return false;
    if (index == _pistolIndex) return false;

    _available[_pistolIndex] = false;
    _pistolIndex = index;
    _available[index] = true;
    _currentWeapon = index;
    _reloading = false;
    _reloadTimer = 0.0f;
    _fireTimer = 0.0f;
    _recoilVisual = 0.0f;
    _switchAnim = 0.0f;
    _spread = 0.0f;
    _scopeDesired = false;
    _scopeBlend = 0.0f;
    if (auto* audio = _game->getAudio()) audio->play(SoundId::WeaponSwitch, 0.55f);
    return true;
}

bool WeaponSystem::isAvailable(int index) const {
    return index >= 0 && index < static_cast<int>(_available.size()) && _available[index];
}

bool WeaponSystem::buyPrimary(int primaryIndex) {
    if (primaryIndex <= 0 || primaryIndex >= static_cast<int>(_weapons.size())) return false;
    if (primaryIndex == _primaryIndex) return false;

    _primaryIndex = primaryIndex;
    _available.assign(_weapons.size(), false);
    _available[_pistolIndex] = true;
    _available[primaryIndex] = true;
    _currentWeapon = primaryIndex;
    _reloading = false;
    _reloadTimer = 0.0f;
    _fireTimer = 0.0f;
    _recoilVisual = 0.0f;
    _switchAnim = 0.0f;
    _spread = 0.0f;
    _scopeDesired = false;
    _scopeBlend = 0.0f;
    if (auto* audio = _game->getAudio()) audio->play(SoundId::WeaponSwitch, 0.55f);
    return true;
}

std::string WeaponSystem::getLoadoutSummary() const {
    return "1 PISTOL   " + std::to_string(_primaryIndex + 1) + " " +
           _weapons[_primaryIndex].name + "   Q/E CYCLE";
}

void WeaponSystem::nextWeapon() {
    for (int step = 1; step <= static_cast<int>(_weapons.size()); step++) {
        int idx = (_currentWeapon + step) % static_cast<int>(_weapons.size());
        if (_available[idx]) {
            switchWeapon(idx);
            return;
        }
    }
}

void WeaponSystem::prevWeapon() {
    for (int step = 1; step <= static_cast<int>(_weapons.size()); step++) {
        int idx = (_currentWeapon - step + static_cast<int>(_weapons.size())) %
                  static_cast<int>(_weapons.size());
        if (_available[idx]) {
            switchWeapon(idx);
            return;
        }
    }
}

// ============================================================
// View-model rendering
// ============================================================

void WeaponSystem::renderViewModel() {
    auto* player = _game->getPlayer();
    if (!player) return;

    // While zoomed through the AWP scope the first-person model is hidden.
    if (_currentWeapon == 3 && _scopeBlend > 0.55f) return;

    auto* window = _game->getApp()->getWindow();
    int w, h;
    glfwGetFramebufferSize(window, &w, &h);

    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    float aspect = static_cast<float>(w) / static_cast<float>(h);
    glm::mat4 gunProj = glm::perspective(glm::radians(48.0f), aspect, 0.01f, 10.0f);
    glLoadMatrixf(&gunProj[0][0]);

    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();

    glClear(GL_DEPTH_BUFFER_BIT);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    glEnable(GL_LIGHT1);

    // Dedicated camera-side fill so the view-model reads as metal, not a silhouette.
    GLfloat gunLightPos[]  = {0.25f, 0.35f, 1.0f, 0.0f};
    GLfloat gunLightDiff[] = {0.55f, 0.53f, 0.50f, 1.0f};
    GLfloat gunLightSpec[] = {0.35f, 0.35f, 0.35f, 1.0f};
    GLfloat gunLightAmb[]  = {0.05f, 0.05f, 0.05f, 1.0f};
    glLightfv(GL_LIGHT2, GL_POSITION, gunLightPos);
    glLightfv(GL_LIGHT2, GL_DIFFUSE,  gunLightDiff);
    glLightfv(GL_LIGHT2, GL_SPECULAR, gunLightSpec);
    glLightfv(GL_LIGHT2, GL_AMBIENT,  gunLightAmb);
    glEnable(GL_LIGHT2);

    float bobX = 0, bobY = 0;
    if (player->isMoving()) {
        bobX = sinf(_bobPhase) * 0.010f;
        bobY = fabsf(sinf(_bobPhase)) * 0.012f;
    }

    float kickBack = _recoilVisual * 0.035f;
    float kickUp = _recoilVisual * 0.022f;

    glTranslatef(0.155f + bobX, -0.150f + bobY - kickUp, -0.44f + kickBack);
    glRotatef(8.0f, 0, 1, 0);
    glRotatef(2.0f, 1, 0, 0);

    float switchSlide = std::min(_switchAnim, 1.0f);
    float slideIn = 1.0f - cosf(switchSlide * M_PI * 0.5f);
    glTranslatef(0, -slideIn * 0.30f, 0);

    // Reload dip: the weapon tilts down and sinks while magazines change.
    if (_reloading) {
        float t = std::clamp(_reloadTimer / _weapons[_currentWeapon].reloadTime, 0.0f, 1.0f);
        float dip = sinf(t * M_PI);
        glTranslatef(0, -dip * 0.10f, dip * 0.02f);
        glRotatef(dip * 20.0f, 1, 0, 0);
    }

    switch (_currentWeapon) {
        case 0: drawPistol(); break;
        case 1: drawRifle(); break;
        case 2: drawShotgun(); break;
        case 3: drawAWP(); break;
        case 4: drawSMG(); break;
        case 5: drawCarbine(); break;
        case 6: drawDeagle(); break;
    }

    if (_smokeTimer > 0.0f) {
        float progress = 1.0f - _smokeTimer / 0.28f;
        float alpha = (1.0f - progress) * 0.30f;
        float muzzleZ = -0.265f;
        switch (_currentWeapon) {
            case 0: muzzleZ = -0.265f; break;
            case 1: muzzleZ = -0.555f; break;
            case 2: muzzleZ = -0.555f; break;
            case 3: muzzleZ = -0.650f; break;
            case 4: muzzleZ = -0.480f; break;
            case 5: muzzleZ = -0.545f; break;
            case 6: muzzleZ = -0.300f; break;
        }

        glDisable(GL_LIGHTING);
        glDisable(GL_TEXTURE_2D);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        for (int i = 0; i < 3; i++) {
            float size = 0.045f + progress * 0.09f + i * 0.010f;
            glm::vec3 center(0.055f + i * 0.012f,
                             0.045f + progress * 0.03f + i * 0.02f,
                             muzzleZ + 0.06f + progress * 0.05f + i * 0.025f);
            MeshBuilder::drawBillboardQuad(center,
                                           glm::vec3(1, 0, 0), glm::vec3(0, 1, 0),
                                           size, size,
                                           Color(0.62f, 0.60f, 0.56f, alpha));
        }
        glDisable(GL_BLEND);
        glEnable(GL_LIGHTING);
    }

    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_LIGHT2);

    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
    glPopMatrix();
}

void WeaponSystem::drawMuzzleFlash(float z) {
    if (_muzzleFlashTimer <= 0) return;
    float alpha = std::clamp(_muzzleFlashTimer / 0.055f, 0.0f, 1.0f);

    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);

    MeshBuilder::drawBoxFlat(glm::vec3(0, 0.055f, z),
                             glm::vec3(0.075f, 0.075f, 0.10f),
                             Color(1.0f, 0.82f, 0.35f, alpha));

    glPushMatrix();
    glTranslatef(0, 0.055f, z + 0.02f);
    glRotatef(45.0f, 0, 0, 1);
    MeshBuilder::drawBoxFlat(glm::vec3(0, 0, 0),
                             glm::vec3(0.14f, 0.035f, 0.07f),
                             Color(1.0f, 0.65f, 0.20f, alpha * 0.8f));
    glPopMatrix();

    glDisable(GL_BLEND);
    glEnable(GL_LIGHTING);
}

void WeaponSystem::drawWeaponHands(int type) {
    Material sleeve = Materials::PlayerSleeve();
    Material glove = Materials::PlayerGlove();
    glm::vec3 accent = _game->getAccentColor();

    int outfit = _game->getSelectedOutfitIndex();
    if (outfit == 1) {
        sleeve.ambient = glm::vec3(0.14f, 0.10f, 0.06f);
        sleeve.diffuse = glm::vec3(0.46f, 0.35f, 0.19f);
    } else if (outfit == 2) {
        sleeve.ambient = glm::vec3(0.09f, 0.13f, 0.16f);
        sleeve.diffuse = glm::vec3(0.34f, 0.43f, 0.50f);
    }
    sleeve.diffuse = glm::mix(sleeve.diffuse, accent, 0.18f);
    glove.ambient = glm::mix(glove.ambient, accent, 0.08f);
    glove.diffuse = glm::mix(glove.diffuse, accent, 0.10f);

    if (type == 0) {
        // Pistol: right hand wrapped around the grip.
        glPushMatrix();
        glTranslatef(0.0f, -0.075f, 0.035f);
        glRotatef(-14.0f, 1, 0, 0);
        MeshBuilder::drawBox(glm::vec3(0.0f, -0.055f, 0.0f),
                             glm::vec3(0.085f, 0.13f, 0.12f), glove);
        glPopMatrix();

        glPushMatrix();
        glTranslatef(0.055f, -0.16f, 0.14f);
        glRotatef(-28.0f, 1, 0, 0);
        glRotatef(-10.0f, 0, 0, 1);
        MeshBuilder::drawBox(glm::vec3(0, -0.12f, 0), glm::vec3(0.09f, 0.28f, 0.10f), sleeve);
        glPopMatrix();
    } else if (type == 1) {
        // Rifle: right hand on pistol grip, left hand under the handguard.
        MeshBuilder::drawBox(glm::vec3(0.0f, -0.085f, 0.02f),
                             glm::vec3(0.075f, 0.115f, 0.105f), glove);
        MeshBuilder::drawBox(glm::vec3(-0.01f, -0.045f, -0.29f),
                             glm::vec3(0.095f, 0.075f, 0.13f), glove);

        glPushMatrix();
        glTranslatef(0.08f, -0.19f, 0.15f);
        glRotatef(-24.0f, 1, 0, 0);
        glRotatef(-12.0f, 0, 0, 1);
        MeshBuilder::drawBox(glm::vec3(0, -0.16f, 0), glm::vec3(0.09f, 0.36f, 0.10f), sleeve);
        glPopMatrix();

        glPushMatrix();
        glTranslatef(-0.13f, -0.22f, -0.13f);
        glRotatef(-38.0f, 1, 0, 0);
        glRotatef(20.0f, 0, 0, 1);
        MeshBuilder::drawBox(glm::vec3(0, -0.18f, 0), glm::vec3(0.09f, 0.40f, 0.10f), sleeve);
        glPopMatrix();
    } else {
        // Shotgun: left hand on the pump, right hand on the grip.
        MeshBuilder::drawBox(glm::vec3(0.0f, -0.085f, 0.05f),
                             glm::vec3(0.075f, 0.115f, 0.105f), glove);
        MeshBuilder::drawBox(glm::vec3(-0.01f, -0.015f, -0.29f),
                             glm::vec3(0.10f, 0.075f, 0.14f), glove);

        glPushMatrix();
        glTranslatef(0.08f, -0.19f, 0.16f);
        glRotatef(-24.0f, 1, 0, 0);
        MeshBuilder::drawBox(glm::vec3(0, -0.16f, 0), glm::vec3(0.09f, 0.36f, 0.10f), sleeve);
        glPopMatrix();

        glPushMatrix();
        glTranslatef(-0.15f, -0.18f, -0.15f);
        glRotatef(-32.0f, 1, 0, 0);
        MeshBuilder::drawBox(glm::vec3(0, -0.16f, 0), glm::vec3(0.09f, 0.34f, 0.10f), sleeve);
        glPopMatrix();
    }
}

// ---- Pistol: two-tone service handgun ----
void WeaponSystem::drawPistol() {
    Material metal = Materials::GunMetal();
    Material frame = Materials::GunMetalWorn();
    Material grip = Materials::WoodGrip();

    MeshBuilder::drawBox(glm::vec3(0, 0.065f, -0.13f), glm::vec3(0.032f, 0.050f, 0.22f), metal);
    MeshBuilder::drawBox(glm::vec3(0, 0.055f, -0.245f), glm::vec3(0.027f, 0.027f, 0.02f), metal);
    MeshBuilder::drawBox(glm::vec3(0, 0.018f, -0.055f), glm::vec3(0.030f, 0.042f, 0.15f), frame);
    MeshBuilder::drawBox(glm::vec3(0, -0.010f, 0.02f), glm::vec3(0.022f, 0.016f, 0.035f), frame);

    glPushMatrix();
    glTranslatef(0, -0.055f, 0.028f);
    glRotatef(-16.0f, 1, 0, 0);
    MeshBuilder::drawBox(glm::vec3(0, -0.055f, 0), glm::vec3(0.026f, 0.11f, 0.05f), grip);
    glPopMatrix();

    // Sights
    MeshBuilder::drawBox(glm::vec3(0, 0.092f, -0.235f), glm::vec3(0.006f, 0.010f, 0.010f), metal);
    MeshBuilder::drawBox(glm::vec3(0, 0.092f, -0.045f), glm::vec3(0.014f, 0.010f, 0.010f), metal);

    drawWeaponHands(0);
    drawMuzzleFlash(-0.265f);
}

// ---- Deagle: heavy long-slide hand cannon ----
void WeaponSystem::drawDeagle() {
    Material steel = Materials::GunMetal();
    steel.ambient = glm::vec3(0.045f, 0.045f, 0.050f);
    steel.diffuse = glm::vec3(0.20f, 0.21f, 0.23f);
    Material dark = Materials::GunMetalWorn();
    Material grip = Materials::WoodGrip();
    grip.ambient = glm::vec3(0.04f, 0.03f, 0.02f);
    grip.diffuse = glm::vec3(0.10f, 0.08f, 0.07f);

    MeshBuilder::drawBox(glm::vec3(0, 0.072f, -0.125f), glm::vec3(0.040f, 0.062f, 0.27f), steel);
    MeshBuilder::drawBox(glm::vec3(0, 0.060f, -0.268f), glm::vec3(0.032f, 0.032f, 0.03f), dark);
    MeshBuilder::drawBox(glm::vec3(0, 0.018f, -0.045f), glm::vec3(0.036f, 0.05f, 0.17f), dark);
    MeshBuilder::drawBox(glm::vec3(0, -0.012f, 0.022f), glm::vec3(0.026f, 0.018f, 0.04f), dark);

    glPushMatrix();
    glTranslatef(0, -0.060f, 0.032f);
    glRotatef(-15.0f, 1, 0, 0);
    MeshBuilder::drawBox(glm::vec3(0, -0.06f, 0), glm::vec3(0.032f, 0.12f, 0.056f), grip);
    glPopMatrix();

    MeshBuilder::drawBox(glm::vec3(0, 0.108f, -0.252f), glm::vec3(0.007f, 0.012f, 0.012f), dark);
    MeshBuilder::drawBox(glm::vec3(0, 0.108f, -0.040f), glm::vec3(0.018f, 0.012f, 0.012f), dark);

    drawWeaponHands(0);
    drawMuzzleFlash(-0.300f);
}

// ---- Carbine: flat-top black polymer rifle ----
void WeaponSystem::drawCarbine() {
    Material metal = Materials::GunMetal();
    Material worn = Materials::GunMetalWorn();
    Material polymer = Materials::GunMetalWorn();
    polymer.ambient = glm::vec3(0.018f, 0.020f, 0.022f);
    polymer.diffuse = glm::vec3(0.080f, 0.085f, 0.090f);

    // Upper/lower receiver with flat top
    MeshBuilder::drawBox(glm::vec3(0, 0.050f, -0.10f), glm::vec3(0.048f, 0.078f, 0.30f), metal);
    MeshBuilder::drawBox(glm::vec3(0, 0.010f, -0.075f), glm::vec3(0.042f, 0.040f, 0.18f), polymer);
    // Free-float handguard and barrel
    MeshBuilder::drawBox(glm::vec3(0, 0.048f, -0.315f), glm::vec3(0.044f, 0.058f, 0.22f), polymer);
    MeshBuilder::drawBox(glm::vec3(0, 0.055f, -0.475f), glm::vec3(0.022f, 0.022f, 0.14f), worn);
    MeshBuilder::drawBox(glm::vec3(0, 0.055f, -0.555f), glm::vec3(0.028f, 0.028f, 0.035f), metal);

    // Carry handle / optic rail
    MeshBuilder::drawBox(glm::vec3(0, 0.098f, -0.115f), glm::vec3(0.020f, 0.016f, 0.20f), metal);
    MeshBuilder::drawBox(glm::vec3(0, 0.116f, -0.145f), glm::vec3(0.026f, 0.026f, 0.07f), polymer);

    // Straight magazine
    glPushMatrix();
    glTranslatef(0, -0.035f, -0.095f);
    glRotatef(-4.0f, 1, 0, 0);
    MeshBuilder::drawBox(glm::vec3(0, -0.085f, 0), glm::vec3(0.034f, 0.17f, 0.065f), polymer);
    glPopMatrix();

    // Pistol grip and collapsible stock
    glPushMatrix();
    glTranslatef(0, -0.045f, 0.035f);
    glRotatef(-18.0f, 1, 0, 0);
    MeshBuilder::drawBox(glm::vec3(0, -0.06f, 0), glm::vec3(0.034f, 0.13f, 0.055f), polymer);
    glPopMatrix();
    MeshBuilder::drawBox(glm::vec3(0, 0.030f, 0.16f), glm::vec3(0.034f, 0.058f, 0.16f), polymer);
    MeshBuilder::drawBox(glm::vec3(0, 0.008f, 0.245f), glm::vec3(0.040f, 0.075f, 0.03f), metal);

    // Flip-up sights
    MeshBuilder::drawBox(glm::vec3(0, 0.112f, -0.470f), glm::vec3(0.006f, 0.020f, 0.010f), metal);
    MeshBuilder::drawBox(glm::vec3(0, 0.112f, -0.070f), glm::vec3(0.016f, 0.018f, 0.010f), metal);

    drawWeaponHands(1);
    drawMuzzleFlash(-0.545f);
}

// ---- Rifle: wooden-furniture assault rifle ----
void WeaponSystem::drawRifle() {
    Material metal = Materials::GunMetal();
    Material worn = Materials::GunMetalWorn();
    Material wood = Materials::WoodGrip();

    // Receiver
    MeshBuilder::drawBox(glm::vec3(0, 0.045f, -0.10f), glm::vec3(0.050f, 0.082f, 0.30f), metal);
    // Barrel
    MeshBuilder::drawBox(glm::vec3(0, 0.058f, -0.38f), glm::vec3(0.025f, 0.025f, 0.27f), worn);
    // Muzzle brake
    MeshBuilder::drawBox(glm::vec3(0, 0.058f, -0.525f), glm::vec3(0.032f, 0.032f, 0.04f), metal);

    // Wooden handguard
    MeshBuilder::drawBox(glm::vec3(0, 0.030f, -0.29f), glm::vec3(0.046f, 0.062f, 0.20f), wood);
    // Wooden stock
    MeshBuilder::drawBox(glm::vec3(0, 0.005f, 0.13f), glm::vec3(0.042f, 0.075f, 0.19f), wood);

    // Curved magazine
    glPushMatrix();
    glTranslatef(0, -0.035f, -0.10f);
    glRotatef(-18.0f, 1, 0, 0);
    MeshBuilder::drawBox(glm::vec3(0, -0.08f, 0), glm::vec3(0.036f, 0.16f, 0.075f), worn);
    glPopMatrix();

    // Pistol grip
    glPushMatrix();
    glTranslatef(0, -0.045f, 0.035f);
    glRotatef(-18.0f, 1, 0, 0);
    MeshBuilder::drawBox(glm::vec3(0, -0.06f, 0), glm::vec3(0.034f, 0.13f, 0.055f), wood);
    glPopMatrix();

    // Sights
    MeshBuilder::drawBox(glm::vec3(0, 0.095f, -0.465f), glm::vec3(0.007f, 0.018f, 0.012f), metal);
    MeshBuilder::drawBox(glm::vec3(0, 0.095f, -0.075f), glm::vec3(0.018f, 0.014f, 0.012f), metal);

    drawWeaponHands(1);
    drawMuzzleFlash(-0.555f);
}

// ---- SMG: compact high-rate submachine gun ----
void WeaponSystem::drawSMG() {
    Material metal = Materials::GunMetal();
    Material worn = Materials::GunMetalWorn();
    Material grip = Materials::PlayerGlove();

    // Receiver / barrel shroud
    MeshBuilder::drawBox(glm::vec3(0, 0.045f, -0.09f), glm::vec3(0.050f, 0.080f, 0.28f), metal);
    MeshBuilder::drawBox(glm::vec3(0, 0.055f, -0.32f), glm::vec3(0.040f, 0.040f, 0.22f), worn);
    MeshBuilder::drawBox(glm::vec3(0, 0.055f, -0.445f), glm::vec3(0.026f, 0.026f, 0.045f), metal);

    // Retractable stock
    MeshBuilder::drawBox(glm::vec3(0, 0.025f, 0.17f), glm::vec3(0.036f, 0.055f, 0.20f), worn);
    MeshBuilder::drawBox(glm::vec3(0, 0.055f, 0.06f), glm::vec3(0.020f, 0.018f, 0.10f), metal);

    // Magazine
    glPushMatrix();
    glTranslatef(0, -0.030f, -0.06f);
    glRotatef(-10.0f, 1, 0, 0);
    MeshBuilder::drawBox(glm::vec3(0, -0.085f, 0.01f), glm::vec3(0.034f, 0.16f, 0.060f), worn);
    glPopMatrix();

    // Pistol grip + fore grip
    glPushMatrix();
    glTranslatef(0, -0.045f, 0.055f);
    glRotatef(-20.0f, 1, 0, 0);
    MeshBuilder::drawBox(glm::vec3(0, -0.055f, 0), glm::vec3(0.032f, 0.12f, 0.050f), grip);
    glPopMatrix();
    MeshBuilder::drawBox(glm::vec3(0, -0.020f, -0.25f), glm::vec3(0.034f, 0.070f, 0.050f), grip);

    // Sights
    MeshBuilder::drawBox(glm::vec3(0, 0.095f, -0.42f), glm::vec3(0.007f, 0.016f, 0.010f), metal);
    MeshBuilder::drawBox(glm::vec3(0, 0.095f, -0.04f), glm::vec3(0.015f, 0.014f, 0.010f), metal);

    drawWeaponHands(1);
    drawMuzzleFlash(-0.485f);
}

// ---- Shotgun: pump-action with wooden furniture ----
void WeaponSystem::drawShotgun() {
    Material metal = Materials::GunMetal();
    Material worn = Materials::GunMetalWorn();
    Material wood = Materials::WoodGrip();

    // Barrel
    MeshBuilder::drawBox(glm::vec3(0, 0.060f, -0.34f), glm::vec3(0.040f, 0.040f, 0.40f), metal);
    // Magazine tube
    MeshBuilder::drawBox(glm::vec3(0, 0.010f, -0.32f), glm::vec3(0.026f, 0.026f, 0.36f), worn);
    // Receiver
    MeshBuilder::drawBox(glm::vec3(0, 0.040f, -0.06f), glm::vec3(0.052f, 0.075f, 0.22f), metal);
    // Pump forend
    float pump = 0.0f;
    if (_pumpTimer > 0.0f) {
        float t = 1.0f - _pumpTimer / 0.5f;
        pump = sinf(t * M_PI) * 0.07f;
    }
    MeshBuilder::drawBox(glm::vec3(0, 0.012f, -0.25f + pump), glm::vec3(0.058f, 0.055f, 0.17f), wood);
    // Stock
    MeshBuilder::drawBox(glm::vec3(0, 0.005f, 0.15f), glm::vec3(0.046f, 0.080f, 0.20f), wood);
    // Bead sight
    MeshBuilder::drawBox(glm::vec3(0, 0.084f, -0.525f), glm::vec3(0.007f, 0.008f, 0.008f), metal);

    drawWeaponHands(2);
    drawMuzzleFlash(-0.555f);
}

// ---- AWP: scoped bolt-action rifle ----
void WeaponSystem::drawAWP() {
    Material metal = Materials::GunMetal();
    Material worn = Materials::GunMetalWorn();
    Material stock({0.080f,0.095f,0.060f}, {0.300f,0.340f,0.230f}, {0.060f,0.065f,0.050f}, 12.0f);
    Material glass({0.020f,0.035f,0.060f}, {0.110f,0.170f,0.240f}, {0.800f,0.850f,0.900f}, 96.0f);

    // Receiver
    MeshBuilder::drawBox(glm::vec3(0, 0.045f, -0.04f), glm::vec3(0.055f, 0.090f, 0.34f), metal);
    // Long barrel + muzzle
    MeshBuilder::drawBox(glm::vec3(0, 0.060f, -0.42f), glm::vec3(0.030f, 0.030f, 0.40f), worn);
    MeshBuilder::drawBox(glm::vec3(0, 0.060f, -0.625f), glm::vec3(0.036f, 0.036f, 0.05f), metal);
    // Olive stock and cheek rest
    MeshBuilder::drawBox(glm::vec3(0, 0.025f, 0.20f), glm::vec3(0.052f, 0.095f, 0.30f), stock);
    MeshBuilder::drawBox(glm::vec3(0, 0.085f, 0.14f), glm::vec3(0.045f, 0.030f, 0.16f), stock);
    // Magazine
    glPushMatrix();
    glTranslatef(0, -0.035f, -0.04f);
    glRotatef(-12.0f, 1, 0, 0);
    MeshBuilder::drawBox(glm::vec3(0, -0.07f, 0), glm::vec3(0.038f, 0.14f, 0.075f), worn);
    glPopMatrix();
    // Pistol grip
    glPushMatrix();
    glTranslatef(0, -0.045f, 0.07f);
    glRotatef(-18.0f, 1, 0, 0);
    MeshBuilder::drawBox(glm::vec3(0, -0.06f, 0), glm::vec3(0.034f, 0.13f, 0.055f), stock);
    glPopMatrix();

    // Scope tube, objective and eyepiece
    MeshBuilder::drawBox(glm::vec3(0, 0.140f, 0.02f), glm::vec3(0.040f, 0.040f, 0.28f), metal);
    MeshBuilder::drawBox(glm::vec3(0, 0.140f, -0.145f), glm::vec3(0.056f, 0.056f, 0.045f), metal);
    MeshBuilder::drawBox(glm::vec3(0, 0.140f, 0.170f), glm::vec3(0.048f, 0.048f, 0.035f), metal);
    MeshBuilder::drawBox(glm::vec3(0, 0.140f, -0.170f), glm::vec3(0.042f, 0.042f, 0.008f), glass);
    MeshBuilder::drawBox(glm::vec3(0, 0.140f, 0.190f), glm::vec3(0.036f, 0.036f, 0.008f), glass);
    // Scope mounts
    MeshBuilder::drawBox(glm::vec3(0, 0.100f, -0.06f), glm::vec3(0.045f, 0.050f, 0.030f), metal);
    MeshBuilder::drawBox(glm::vec3(0, 0.100f, 0.09f), glm::vec3(0.045f, 0.050f, 0.030f), metal);

    // Bolt handle
    float bolt = 0.0f;
    if (_boltTimer > 0.0f) {
        float t = 1.0f - _boltTimer / 0.55f;
        bolt = sinf(t * M_PI) * 0.06f;
    }
    MeshBuilder::drawBox(glm::vec3(0.060f + bolt * 0.25f, 0.060f, 0.055f + bolt),
                         glm::vec3(0.075f, 0.018f, 0.030f), metal);

    drawWeaponHands(1);
    drawMuzzleFlash(-0.650f);
}
