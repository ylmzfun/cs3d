#include "Weapons/WeaponSystem.h"
#include "Core/Game.h"
#include "Core/App.h"
#include "Player/FPSController.h"
#include "Enemy/EnemyAI.h"
#include "Renderer/MeshBuilder.h"
#include <GLFW/glfw3.h>
#include <cmath>
#include <cstdlib>

#ifdef __APPLE__
#include <OpenGL/gl.h>
#else
#include <GL/gl.h>
#endif

WeaponSystem::WeaponSystem(Game* game) : _game(game) {
    // 伤害平衡：需要多枪才能击杀（敌人100HP）
    // Pistol:  5枪  (20×5=100)
    // Rifle:   4枪  (26×4=104)
    // Shotgun: 每个弹丸8点，5发弹丸，全中3枪
    _weapons = {
        {"Pistol",  12, 20, 0.35f, 80.0f,  false, 1.0f, 1},
        {"Rifle",   30, 26, 0.12f, 100.0f, true,  2.2f, 1},
        {"Shotgun", 8,   8, 0.85f, 30.0f,  false, 6.0f, 5},
    };
    _currentAmmo = _weapons[_currentWeapon].maxAmmo;
}

WeaponSystem::~WeaponSystem() {}

float WeaponSystem::getReloadProgress() const {
    return _reloading ? _reloadTimer / _reloadTime : 0.0f;
}

void WeaponSystem::update(float delta) {
    auto* window = _game->getApp()->getWindow();

    _fireTimer += delta;
    _muzzleFlashTimer -= delta;
    _bobPhase += delta;
    _switchAnim += delta * 6.0f; // switch animation speed

    // Recoil recovery
    _recoilVisual *= expf(-12.0f * delta);  // smooth decay
    _recoilOffset *= 0.85f;
    if (_recoilOffset < 0.01f) _recoilOffset = 0;

    // Reload
    if (_reloading) {
        _reloadTimer += delta;
        if (_reloadTimer >= _reloadTime) {
            _reloading = false;
            _currentAmmo = _weapons[_currentWeapon].maxAmmo;
        }
    }

    // Key bindings
    static bool rPressed = false;
    if (glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS) {
        if (!rPressed) { reload(); rPressed = true; }
    } else { rPressed = false; }

    static bool onePressed = false, twoPressed = false, threePressed = false;
    auto checkKey = [&](int key, bool& state, int idx) {
        if (glfwGetKey(window, key) == GLFW_PRESS && !state) { switchWeapon(idx); state = true; }
        if (glfwGetKey(window, key) == GLFW_RELEASE) state = false;
    };
    checkKey(GLFW_KEY_1, onePressed, 0);
    checkKey(GLFW_KEY_2, twoPressed, 1);
    checkKey(GLFW_KEY_3, threePressed, 2);

    static bool qPress = false, ePress = false;
    if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS && !qPress) { prevWeapon(); qPress = true; }
    if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_RELEASE) qPress = false;
    if (glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS && !ePress) { nextWeapon(); ePress = true; }
    if (glfwGetKey(window, GLFW_KEY_E) == GLFW_RELEASE) ePress = false;

    // Fire
    int mouse = glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT);
    if (mouse == GLFW_PRESS) {
        if (_weapons[_currentWeapon].automatic || !_mouseHeld) fire();
        _mouseHeld = true;
    } else {
        _mouseHeld = false;
    }
}

void WeaponSystem::fire() {
    if (_reloading) return;
    if (_currentAmmo <= 0) { reload(); return; }

    const auto& weapon = _weapons[_currentWeapon];
    if (_fireTimer < weapon.fireRate) return;

    _fireTimer = 0;
    _currentAmmo--;
    _recoilOffset = weapon.recoilAmount;
    _recoilVisual = weapon.recoilAmount * 0.03f;
    _muzzleFlashTimer = 0.06f;

    // Shotgun fires multiple pellets
    int pellets = weapon.pellets;
    for (int i = 0; i < pellets; i++) {
        performRaycast();
    }
}

void WeaponSystem::performRaycast() {
    auto* player = _game->getPlayer();
    if (!player) return;

    glm::vec3 origin = player->getPosition();
    glm::vec3 forward = player->getForward();

    // Recoil spread
    if (_recoilOffset > 0) {
        float rx = (rand() % 200 - 100) / 800.0f * _recoilOffset;
        float ry = (rand() % 200 - 100) / 800.0f * _recoilOffset;
        forward += player->getRight() * rx + glm::vec3(0, ry, 0);
        forward = glm::normalize(forward);
    }

    const auto& weapon = _weapons[_currentWeapon];
    Ray ray{origin, forward};

    float closestHit = weapon.range;
    EnemyAI* hitEnemy = nullptr;
    bool isHeadshot = false;

    // Check enemy head AABBs first (headshot priority)
    for (auto* enemy : _game->getEnemies()) {
        if (enemy->isDead()) continue;
        float dist = 0;
        if (ray.intersects(enemy->getHeadAABB(), &dist) && dist < closestHit) {
            closestHit = dist;
            hitEnemy = enemy;
            isHeadshot = true;
        }
    }

    // Check enemy body AABBs (only if no headshot or headshot is farther)
    for (auto* enemy : _game->getEnemies()) {
        if (enemy->isDead()) continue;
        float dist = 0;
        if (ray.intersects(enemy->getWorldAABB(), &dist) && dist < closestHit) {
            closestHit = dist;
            hitEnemy = enemy;
            isHeadshot = false;
        }
    }

    for (const auto& wall : _game->getWalls()) {
        float dist = 0;
        if (ray.intersects(wall.aabb, &dist) && dist < closestHit) {
            closestHit = dist;
            hitEnemy = nullptr;
        }
    }

    if (hitEnemy) {
        hitEnemy->takeDamage(weapon.damage, isHeadshot);
    }
}

void WeaponSystem::reload() {
    if (_reloading) return;
    if (_currentAmmo >= _weapons[_currentWeapon].maxAmmo) return;
    _reloading = true;
    _reloadTimer = 0;
}

void WeaponSystem::switchWeapon(int index) {
    if (index < 0 || index >= static_cast<int>(_weapons.size())) return;
    if (index == _currentWeapon) return;
    _currentWeapon = index;
    _currentAmmo = _weapons[_currentWeapon].maxAmmo;
    _reloading = false;
    _recoilOffset = 0;
    _recoilVisual = 0;
    _switchAnim = 0;
}

void WeaponSystem::nextWeapon() {
    switchWeapon((_currentWeapon + 1) % _weapons.size());
}

void WeaponSystem::prevWeapon() {
    int idx = _currentWeapon - 1;
    if (idx < 0) idx = static_cast<int>(_weapons.size()) - 1;
    switchWeapon(idx);
}

// ============================================================
// View-Model Weapon Rendering
// ============================================================

void WeaponSystem::renderViewModel() {
    auto* player = _game->getPlayer();
    if (!player) return;
    // Gun stays visible even when dead — just can't fire

    auto* window = _game->getApp()->getWindow();
    int w, h;
    glfwGetFramebufferSize(window, &w, &h);

    // View-model space: separate projection for the gun
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    float aspect = static_cast<float>(w) / static_cast<float>(h);
    // Narrow FOV for weapon to reduce distortion
    glm::mat4 gunProj = glm::perspective(glm::radians(45.0f), aspect, 0.01f, 10.0f);
    glLoadMatrixf(&gunProj[0][0]);

    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();

    // Clear depth so gun always renders on top
    glClear(GL_DEPTH_BUFFER_BIT);
    glEnable(GL_DEPTH_TEST);

    // Bobbing from movement
    auto* appWindow = _game->getApp()->getWindow();
    bool moving = glfwGetKey(appWindow, GLFW_KEY_W) == GLFW_PRESS ||
                  glfwGetKey(appWindow, GLFW_KEY_A) == GLFW_PRESS ||
                  glfwGetKey(appWindow, GLFW_KEY_S) == GLFW_PRESS ||
                  glfwGetKey(appWindow, GLFW_KEY_D) == GLFW_PRESS;

    float bobX = 0, bobY = 0;
    if (moving) {
        bobX = sinf(_bobPhase * 9.0f) * 0.012f;
        bobY = fabsf(sinf(_bobPhase * 9.0f)) * 0.015f;
    }

    // Recoil kick
    float kickBack = _recoilVisual;
    float kickUp = _recoilVisual * 1.5f;

    // Base position: bottom-right of view
    // View-model sits at a fixed offset from camera
    glTranslatef(0.18f + bobX, -0.18f + bobY - kickUp, -0.45f + kickBack);
    glRotatef(-3.0f, 0, 1, 0);   // slight inward angle
    glRotatef(2.0f, 1, 0, 0);    // slight downward tilt

    // Switch animation (slide from below)
    float switchSlide = std::min(_switchAnim, 1.0f);
    float slideIn = 1.0f - cosf(switchSlide * M_PI * 0.5f);
    glTranslatef(0, -slideIn * 0.3f, 0);

    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);  // re-enable light for gun

    switch (_currentWeapon) {
        case 0: drawPistol(); break;
        case 1: drawRifle(); break;
        case 2: drawShotgun(); break;
    }

    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);

    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
    glPopMatrix();
}

// ---- Pistol: compact handgun ----
void WeaponSystem::drawPistol() {
    Material metal({0.05f,0.05f,0.06f}, {0.35f,0.35f,0.38f}, {0.70f,0.70f,0.75f}, 64.0f);
    Material grip({0.03f,0.02f,0.01f}, {0.15f,0.10f,0.06f}, {0.05f,0.03f,0.02f}, 2.0f);

    // Slide / barrel
    MeshBuilder::drawBox(glm::vec3(0, 0.04f, -0.08f), glm::vec3(0.025f, 0.04f, 0.16f), metal);
    // Frame
    MeshBuilder::drawBox(glm::vec3(0, -0.01f, -0.02f), glm::vec3(0.022f, 0.045f, 0.06f), metal);
    // Trigger guard
    MeshBuilder::drawBox(glm::vec3(0, -0.035f, 0.01f), glm::vec3(0.015f, 0.015f, 0.025f), metal);
    // Grip
    MeshBuilder::drawBox(glm::vec3(0, -0.065f, -0.01f), glm::vec3(0.020f, 0.06f, 0.03f), grip);
    // Magazine base
    MeshBuilder::drawBox(glm::vec3(0, -0.095f, -0.008f), glm::vec3(0.018f, 0.01f, 0.025f), metal);

    // Muzzle flash
    if (_muzzleFlashTimer > 0) {
        float alpha = _muzzleFlashTimer / 0.06f;
        glDisable(GL_LIGHTING);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE);
        MeshBuilder::drawBoxFlat(glm::vec3(0, 0.04f, -0.17f),
            glm::vec3(0.04f, 0.05f, 0.04f),
            Color(1.0f, 0.9f, 0.3f, alpha));
        glDisable(GL_BLEND);
        glEnable(GL_LIGHTING);
    }
}

// ---- Rifle: assault rifle ----
void WeaponSystem::drawRifle() {
    Material metal({0.05f,0.05f,0.06f}, {0.28f,0.28f,0.30f}, {0.60f,0.60f,0.65f}, 64.0f);
    Material body({0.02f,0.02f,0.02f}, {0.10f,0.10f,0.12f}, {0.05f,0.05f,0.05f}, 4.0f);
    Material grip({0.02f,0.01f,0.01f}, {0.12f,0.08f,0.05f}, {0.02f,0.01f,0.01f}, 1.0f);

    // Barrel
    MeshBuilder::drawBox(glm::vec3(0, 0.03f, -0.20f), glm::vec3(0.018f, 0.025f, 0.28f), metal);
    // Handguard
    MeshBuilder::drawBox(glm::vec3(0, 0.01f, -0.10f), glm::vec3(0.025f, 0.035f, 0.12f), body);
    // Receiver
    MeshBuilder::drawBox(glm::vec3(0, 0.04f, -0.02f), glm::vec3(0.028f, 0.04f, 0.10f), metal);
    // Stock
    MeshBuilder::drawBox(glm::vec3(0, 0.03f, 0.06f), glm::vec3(0.022f, 0.03f, 0.07f), body);
    // Pistol grip
    MeshBuilder::drawBox(glm::vec3(0, -0.05f, 0.01f), glm::vec3(0.018f, 0.06f, 0.03f), grip);
    // Magazine
    MeshBuilder::drawBox(glm::vec3(0, -0.065f, 0.0f), glm::vec3(0.015f, 0.07f, 0.04f), metal);
    // Front sight
    MeshBuilder::drawBox(glm::vec3(0, 0.055f, -0.18f), glm::vec3(0.006f, 0.012f, 0.008f), metal);
    // Rear sight
    MeshBuilder::drawBox(glm::vec3(0, 0.06f, -0.04f), glm::vec3(0.008f, 0.01f, 0.006f), metal);

    // Muzzle flash
    if (_muzzleFlashTimer > 0) {
        float alpha = _muzzleFlashTimer / 0.06f;
        glDisable(GL_LIGHTING);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE);
        MeshBuilder::drawBoxFlat(glm::vec3(0, 0.03f, -0.35f),
            glm::vec3(0.05f, 0.06f, 0.06f),
            Color(1.0f, 0.85f, 0.2f, alpha));
        glDisable(GL_BLEND);
        glEnable(GL_LIGHTING);
    }
}

// ---- Shotgun: pump-action ----
void WeaponSystem::drawShotgun() {
    Material metal({0.05f,0.05f,0.06f}, {0.30f,0.30f,0.32f}, {0.65f,0.65f,0.70f}, 64.0f);
    Material wood({0.05f,0.03f,0.02f}, {0.35f,0.20f,0.10f}, {0.05f,0.03f,0.02f}, 2.0f);
    Material body({0.02f,0.02f,0.03f}, {0.08f,0.08f,0.10f}, {0.03f,0.03f,0.03f}, 3.0f);

    // Barrel (wide)
    MeshBuilder::drawBox(glm::vec3(0, 0.03f, -0.22f), glm::vec3(0.03f, 0.03f, 0.30f), metal);
    // Magazine tube (below barrel)
    MeshBuilder::drawBox(glm::vec3(0, -0.005f, -0.20f), glm::vec3(0.015f, 0.015f, 0.24f), metal);
    // Forend (pump)
    MeshBuilder::drawBox(glm::vec3(0, 0.0f, -0.12f), glm::vec3(0.032f, 0.04f, 0.08f), wood);
    // Receiver
    MeshBuilder::drawBox(glm::vec3(0, 0.04f, -0.01f), glm::vec3(0.03f, 0.04f, 0.10f), metal);
    // Stock
    MeshBuilder::drawBox(glm::vec3(0, 0.03f, 0.06f), glm::vec3(0.025f, 0.035f, 0.08f), wood);
    // Trigger guard
    MeshBuilder::drawBox(glm::vec3(0, -0.03f, 0.02f), glm::vec3(0.018f, 0.015f, 0.025f), metal);
    // Front sight bead
    MeshBuilder::drawBox(glm::vec3(0, 0.055f, -0.28f), glm::vec3(0.005f, 0.008f, 0.006f), metal);

    // Muzzle flash
    if (_muzzleFlashTimer > 0) {
        float alpha = _muzzleFlashTimer / 0.06f;
        glDisable(GL_LIGHTING);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE);
        MeshBuilder::drawBoxFlat(glm::vec3(0, 0.03f, -0.38f),
            glm::vec3(0.07f, 0.08f, 0.07f),
            Color(1.0f, 0.8f, 0.15f, alpha));
        glDisable(GL_BLEND);
        glEnable(GL_LIGHTING);
    }
}
