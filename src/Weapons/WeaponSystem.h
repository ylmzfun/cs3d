#pragma once

#include <glm/glm.hpp>
#include <vector>
#include <string>

class Game;
class FPSController;

struct WeaponDef {
    std::string name;
    int maxAmmo;
    int damage;       // per hit
    float fireRate;   // seconds between shots
    float range;
    bool automatic;
    float recoilAmount;
    int   pellets;    // for shotguns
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

    void renderViewModel();

    int getCurrentAmmo() const { return _currentAmmo; }
    int getMaxAmmo() const { return _weapons[_currentWeapon].maxAmmo; }
    const std::string& getWeaponName() const { return _weapons[_currentWeapon].name; }
    int getWeaponIndex() const { return _currentWeapon; }
    int getWeaponCount() const { return static_cast<int>(_weapons.size()); }
    bool isReloading() const { return _reloading; }
    float getReloadProgress() const;
    bool justFired() const { return _muzzleFlashTimer > 0; }

private:
    void performRaycast();
    void drawPistol();
    void drawRifle();
    void drawShotgun();

    Game* _game = nullptr;
    std::vector<WeaponDef> _weapons;
    int _currentWeapon = 1;
    int _currentAmmo = 30;

    float _fireTimer = 0.0f;
    float _recoilOffset = 0.0f;
    float _recoilVisual = 0.0f;
    float _muzzleFlashTimer = 0.0f;
    float _bobPhase = 0.0f;
    float _switchAnim = 0.0f;

    bool _reloading = false;
    float _reloadTimer = 0.0f;
    float _reloadTime = 2.0f;
    bool _mouseHeld = false;
};
