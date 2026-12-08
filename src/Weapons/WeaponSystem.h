#pragma once

#include <glm/glm.hpp>
#include <vector>
#include <string>

class Game;
class FPSController;
class EnemyAI;

struct WeaponDef {
    std::string name;
    int maxAmmo;
    int reserveMax;
    int damage;
    float fireRate;      // seconds between shots
    float range;
    bool automatic;
    float recoilPitch;   // degrees of upward view kick per shot
    float recoilYaw;     // max random horizontal view kick
    float spreadBase;    // accurate first-shot cone, degrees
    float spreadMax;     // sustained-fire cone, degrees
    float spreadPerShot; // cone growth per shot
    int pellets;
    float reloadTime;
};

class WeaponSystem {
public:
    WeaponSystem(Game* game);
    ~WeaponSystem();

    void update(float delta);
    void fire();
    void reload();
    void switchWeapon(int index);
    void nextWeapon();
    void prevWeapon();
    void applyLoadout(int primaryIndex);
    bool buyPrimary(int primaryIndex);
    bool buySidearm(int index);
    bool isAvailable(int index) const;
    std::string getLoadoutSummary() const;

    void renderViewModel();

    int getCurrentAmmo() const { return _magAmmo[_currentWeapon]; }
    int getReserveAmmo() const { return _reserveAmmo[_currentWeapon]; }
    int getMaxAmmo() const { return _weapons[_currentWeapon].maxAmmo; }
    const std::string& getWeaponName() const { return _weapons[_currentWeapon].name; }
    int getWeaponIndex() const { return _currentWeapon; }
    int getPrimaryIndex() const { return _primaryIndex; }
    int getPistolIndex() const { return _pistolIndex; }
    int getWeaponCount() const { return static_cast<int>(_weapons.size()); }
    bool isReloading() const { return _reloading; }
    float getReloadProgress() const;
    float getCrosshairSpread() const;

    // AWP optic
    void toggleScope();
    void cancelScope() { _scopeDesired = false; _scopeBlend = 0.0f; }
    float getScopeBlend() const { return _scopeBlend; }
    bool isScoped() const { return _scopeBlend > 0.5f; }
    float getFOV() const;                       // world FOV used by the camera
    float getScopeSensitivityFactor() const;
    float getScopeSpeedFactor() const;

private:
    struct ShotResult {
        bool hitEnemy = false;
        bool headshot = false;
        bool hitWall = false;
        float distance = 0;
        glm::vec3 point{0};
        glm::vec3 normal{0};
        EnemyAI* enemy = nullptr;
    };

    ShotResult trace(const glm::vec3& origin, const glm::vec3& dir, float range) const;
    bool performShot();
    void drawPistol();
    void drawDeagle();
    void drawRifle();
    void drawCarbine();
    void drawSMG();
    void drawShotgun();
    void drawAWP();
    void drawMuzzleFlash(float z);
    void drawWeaponHands(int type);

    Game* _game = nullptr;
    std::vector<WeaponDef> _weapons;
    std::vector<bool> _available;
    int _currentWeapon = 1;
    int _primaryIndex = 1;
    int _pistolIndex = 0;

    std::vector<int> _magAmmo;
    std::vector<int> _reserveAmmo;

    float _fireTimer = 1.0f;
    float _recoilVisual = 0.0f;
    float _muzzleFlashTimer = 0.0f;
    float _bobPhase = 0.0f;
    float _switchAnim = 0.0f;
    float _spread = 0.0f;
    float _boltTimer = 0.0f;
    float _pumpTimer = 0.0f;
    float _smokeTimer = 0.0f;

    bool _reloading = false;
    float _reloadTimer = 0.0f;

    bool _mouseHeld = false;
    bool _rightMouseHeld = false;
    bool _inputsPrimed = false;

    bool _scopeDesired = false;
    float _scopeBlend = 0.0f;
};
