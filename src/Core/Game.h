#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <vector>
#include <string>
#include "Renderer/Renderer.h"
#include "Renderer/MeshBuilder.h"

class App;
class FPSController;
class WeaponSystem;
class EnemyAI;
class GameHUD;
class Audio;

enum class WallType {
    Sandstone,
    SandstoneLight,
    Plaster,
    Brick,
    Crate,
    Metal,
    Concrete
};

enum class RoundState {
    Playing,
    Won,
    Lost,
    Dead
};

enum class GrenadeType {
    Frag,
    Flash,
    Smoke
};

struct WallData {
    glm::vec3 position;
    glm::vec3 size;
    WallType type = WallType::Concrete;
    AABB aabb;
    bool isBarrel = false;
    bool isCrate = false;
    bool isSandbag = false;
    float barrelRadius = 0;
};

struct BulletDecal {
    glm::vec3 position;
    glm::vec3 normal;
    float age = 0.0f;
    float life = 25.0f;
    float size = 0.07f;
};

struct BloodParticle {
    glm::vec3 position;
    glm::vec3 velocity;
    float age = 0.0f;
    float life = 0.5f;
    float size = 0.05f;
    Color color{0.35f, 0.02f, 0.02f, 0.9f};
};

struct TracerEffect {
    glm::vec3 start;
    glm::vec3 end;
    float age = 0.0f;
    float life = 0.055f;
};

struct GrenadeProjectile {
    glm::vec3 position{0};
    glm::vec3 velocity{0};
    float fuse = 2.2f;
    float spin = 0.0f;
    GrenadeType type = GrenadeType::Frag;
    EnemyAI* owner = nullptr;
};

struct SmokeCloud {
    glm::vec3 position{0};
    float age = 0.0f;
    float life = 15.0f;
    float radius = 3.2f;
    unsigned int seed = 0;
};

struct LoadoutInfo {
    const char* name;
    const char* weapon;
    const char* role;
    int primaryIndex;
    int grenades;
    int armor;
    int flashes;
    int smokes;
};

struct OperatorInfo {
    const char* name;
    const char* role;
    int maxHealth;
    int speedPercent;
    glm::vec3 accent;
};

struct DifficultyInfo {
    const char* name;
    const char* tagline;
    int enemyCount;
    float damageScale;
    float reactionScale;
    float healthScale;
};

struct OutfitInfo {
    const char* name;
    const char* tagline;
    glm::vec3 accent;
};

struct PeripheralInfo {
    const char* name;
    const char* tagline;
    float sensitivity;
    int crosshair;
};

struct SceneInfo {
    const char* name;
    const char* tagline;
    glm::vec3 skyTop;
    glm::vec3 skyHorizon;
    glm::vec3 fogColor;
    glm::vec3 ambient;
    glm::vec3 sunDiffuse;
    glm::vec3 sunPosition;
    glm::vec3 fillDiffuse;
    glm::vec3 fillPosition;
    float fogStart;
    float fogEnd;
    glm::vec3 orbColor;
    float orbX;
    float orbY;
    float orbRadius;
};

class Game {
public:
    explicit Game(App* app);
    ~Game();

    void init();
    void update(float delta);
    void render();

    bool isInMenu() const { return _inMenu; }
    int getMenuFocus() const { return _menuFocus; }
    int getMenuTab() const { return _menuTab; }
    int getMenuHover() const { return _menuHover; }
    int getBuyMenuHover() const { return _buyMenuHover; }
    int getSelectedLoadoutIndex() const { return _loadoutIndex; }
    int getSelectedOperatorIndex() const { return _operatorIndex; }
    int getSelectedSceneIndex() const { return _sceneIndex; }
    int getSelectedDifficultyIndex() const { return _difficultyIndex; }
    int getSelectedOutfitIndex() const { return _outfitIndex; }
    int getSelectedPeripheralIndex() const { return _peripheralIndex; }
    int getLoadoutCount() const;
    int getOperatorCount() const;
    int getSceneCount() const;
    int getDifficultyCount() const;
    int getOutfitCount() const;
    int getPeripheralCount() const;
    const LoadoutInfo& getLoadoutInfo(int index) const;
    const OperatorInfo& getOperatorInfo(int index) const;
    const SceneInfo& getSceneInfo(int index) const;
    const DifficultyInfo& getDifficultyInfo(int index) const;
    const OutfitInfo& getOutfitInfo(int index) const;
    const PeripheralInfo& getPeripheralInfo(int index) const;
    glm::vec3 getAccentColor() const;
    float getDifficultyDamageScale() const;
    float getDifficultyReactionScale() const;
    float getDifficultyHealthScale() const;

    App* getApp() const { return _app; }
    const std::vector<WallData>& getWalls() const { return _walls; }
    FPSController* getPlayer() const { return _player; }
    WeaponSystem* getWeaponSystem() const { return _weaponSys; }
    const std::vector<EnemyAI*>& getEnemies() const { return _enemies; }
    Audio* getAudio() const { return _audio; }

    void addKill(const std::string& weaponName, bool headshot,
                 const std::string& victimType = "TERRORIST");
    void onHit(bool headshot, bool killed);
    void registerShot(bool hit);
    void notifyGunshot();
    void spawnBulletImpact(const glm::vec3& point, const glm::vec3& normal);
    void spawnBlood(const glm::vec3& point, const glm::vec3& dir);
    void spawnTracer(const glm::vec3& start, const glm::vec3& end);
    void throwGrenade();
    void throwFlashbang();
    void throwSmoke();
    void throwEnemyGrenade(const glm::vec3& from, const glm::vec3& target,
                           EnemyAI* owner = nullptr);
    int getGrenadeCount() const { return _grenadeCount; }
    int getFlashCount() const { return _flashCount; }
    int getSmokeCount() const { return _smokeCount; }
    float getFlashAlpha() const { return _flashAlpha; }
    float getSmokeScreenAlpha() const;
    bool smokeBlocksSight(const glm::vec3& from, const glm::vec3& to) const;
    int getMoney() const { return _money; }
    float getMoneyPopupTimer() const { return _moneyPopupTimer; }
    int getMoneyPopupAmount() const { return _moneyPopupAmount; }
    int getLastRoundReward() const { return _lastRoundReward; }
    int getLossStreak() const { return _lossStreak; }
    bool isBuyMenuOpen() const { return _buyMenuOpen; }
    bool isInBuyZone() const;
    bool isBombPlanted() const { return _bombPlanted; }
    glm::vec3 getBombPosition() const { return _bombPos; }
    float getBombTimeLeft() const { return _bombTimer; }
    float getDefuseProgress() const;
    float getPlantProgress() const {
        return _plantProgress > 0.0f ? std::min(1.0f, _plantProgress / 3.0f) : 0.0f;
    }
    int getBombSite() const;
    bool isWonByBomb() const { return _wonByBomb; }
    bool isBombDefused() const { return _bombDefused; }
    void onBombDefused();

    void restart();
    int getKillCount() const { return _kills; }
    int getHeadshotKillCount() const { return _headshotKills; }
    int getShotsFired() const { return _shotsFired; }
    int getShotsHit() const { return _shotsHit; }
    int getDeathCount() const { return _deaths; }
    float getAccuracy() const {
        return _shotsFired > 0 ? static_cast<float>(_shotsHit) / _shotsFired * 100.0f : 0.0f;
    }
    bool isScoreboardOpen() const { return _scoreboardOpen; }
    int getRound() const { return _round; }
    int getEnemiesAlive() const;
    int getEnemyTotal() const;
    RoundState getRoundState() const { return _roundState; }
    float getRoundTimer() const { return _roundTimer; }
    float getTimeLeft() const { return _roundTimeLeft; }
    float getTimeLimit() const { return _roundTimeLimit; }
    float getBuyPhaseTimer() const { return _buyPhaseTimer; }
    bool isBuyPhaseActive() const { return _buyPhaseTimer > 0.0f; }
    bool isPaused() const { return _paused; }
    void togglePause();
    bool isQuitRequested() const { return _quitRequested; }
    float getSensitivity() const;
    void adjustSensitivity(float delta);
    float getMasterVolume() const { return _masterVolume; }
    bool isMuted() const { return _muted; }
    void adjustVolume(float delta);
    void toggleMute();
    int getCrosshairColorIndex() const { return _crosshairColorIndex; }
    const char* getCrosshairColorName() const;
    glm::vec3 getCrosshairColor() const;
    void cycleCrosshairColor();
    int getWidth() const;
    int getHeight() const;

private:
    void renderSky();
    void render3D();
    void renderStaticGeometry();
    void renderEffects();
    void renderDecals();
    void renderHUD();
    void setupLighting();
    void generateMap();
    void buildMapShell();
    void buildDustMid();
    void buildSiegeMid();
    void buildContainerMid();
    void rebuildMap();
    void updateMenuInput(float delta);
    void startMatch();
    void applyMatchSetup();
    void resetActors();
    void returnToMenu();
    void setBuyMenuOpen(bool open);
    void updateBuyMenuInput();
    bool buyItem(int item);
    void awardRound(bool won);
    void updateSystemInput();
    void updateEffects(float delta);
    void updateGrenades(float delta);
    void throwGrenadeProjectile(GrenadeType type);
    void explodeGrenade(const glm::vec3& pos, bool hurtPlayer = true,
                        bool creditKill = true, EnemyAI* owner = nullptr);
    void detonateFlash(const glm::vec3& pos);
    void detonateSmoke(const glm::vec3& pos);
    void renderSmoke();
    void updateBomb(float delta);
    void detonateBomb();
    bool grenadeBlocked(const glm::vec3& pos) const;
    void loadSettings();
    void saveSettings();
    void buildStaticMap();
    void drawFloorLetter(char letter, float x, float z, float cell, const Color& color);
    void addWall(float x, float z, float sx, float sz, WallType type, float height = 3.2f);
    void addWallBox(float x, float z, float sx, float sz, WallType type,
                    float baseY, float height);
    void addBarrel(float x, float z, float radius, float height);
    void addCrate(float x, float z, float size, float baseY = 0.0f);
    void addSandbag(float x, float z, float width, float depth, int layers = 3);

    Material wallMaterial(WallType type, const glm::vec3& pos) const;

    App* _app = nullptr;
    FPSController* _player = nullptr;
    WeaponSystem* _weaponSys = nullptr;
    std::vector<EnemyAI*> _enemies;
    GameHUD* _hud = nullptr;
    Audio* _audio = nullptr;

    std::vector<WallData> _walls;
    std::vector<glm::vec3> _enemySpawns;
    glm::vec3 _playerSpawn;

    bool _inMenu = true;
    int _menuFocus = 0;
    int _menuTab = 0;
    int _menuHover = -1;
    int _loadoutIndex = 0;
    int _operatorIndex = 0;
    int _sceneIndex = 0;
    int _difficultyIndex = 1;
    int _outfitIndex = 0;
    int _peripheralIndex = 1;
    bool _menuInputPrimed = false;
    bool _menuUpWasDown = false;
    bool _menuDownWasDown = false;
    bool _menuLeftWasDown = false;
    bool _menuRightWasDown = false;
    bool _menuEnterWasDown = false;
    bool _menuTabWasDown = false;
    bool _menuEscWasDown = false;
    bool _menuMouseWasDown = false;

    int _money = 1000;
    float _moneyPopupTimer = 0.0f;
    int _moneyPopupAmount = 0;
    int _lastRoundReward = 0;
    int _lossStreak = 0;
    bool _buyMenuOpen = false;
    int _buyMenuHover = -1;
    bool _buyKeyWasDown = false;
    bool _buyMouseWasDown = false;
    bool _buyChoiceDown[10] = {false, false, false, false, false,
                               false, false, false, false, false};
    bool _roundRewardGranted = false;

    std::vector<BulletDecal> _decals;
    std::vector<BloodParticle> _particles;
    std::vector<TracerEffect> _tracers;
    std::vector<GrenadeProjectile> _grenadeProjectiles;
    std::vector<SmokeCloud> _smokeClouds;
    int _grenadeCount = 2;
    int _flashCount = 1;
    int _smokeCount = 1;
    bool _grenadeKeyWasDown = false;
    bool _flashKeyWasDown = false;
    bool _smokeKeyWasDown = false;
    float _flashAlpha = 0.0f;

    bool _bombPlanted = false;
    bool _wonByBomb = false;
    bool _bombDefused = false;
    glm::vec3 _bombPos{0};
    float _bombTimer = 0.0f;
    float _bombBeepTimer = 0.0f;
    float _plantProgress = 0.0f;

    int _kills = 0;
    int _headshotKills = 0;
    int _shotsFired = 0;
    int _shotsHit = 0;
    int _deaths = 0;
    bool _scoreboardOpen = false;
    int _round = 1;
    RoundState _roundState = RoundState::Playing;
    float _roundTimer = 0.0f;
    float _roundTimeLeft = 0.0f;
    float _roundTimeLimit = 120.0f;
    float _buyPhaseTimer = 0.0f;
    bool _spaceWasDown = false;

    bool _paused = false;
    bool _quitRequested = false;
    bool _escWasDown = false;
    bool _mainMenuKeyWasDown = false;
    bool _quitKeyWasDown = false;
    bool _restartKeyWasDown = false;
    bool _sensDownWasDown = false;
    bool _sensUpWasDown = false;
    bool _muteKeyWasDown = false;
    bool _volDownWasDown = false;
    bool _volUpWasDown = false;
    bool _colorKeyWasDown = false;
    float _sensitivity = 0.11f;
    float _masterVolume = 0.85f;
    bool _muted = false;
    int _crosshairColorIndex = 0;
    double _lastHitSoundTime = -1.0;
    unsigned int _mapDisplayList = 0;
};
