#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <vector>
#include "Renderer/Renderer.h"
#include "Renderer/MeshBuilder.h"

class App;
class FPSController;
class WeaponSystem;
class EnemyAI;
class GameHUD;

enum class WallType {
    Concrete,
    Brick,
    Plaster,
    Crate,
    Metal,
    Wood
};

struct WallData {
    glm::vec3 position;
    glm::vec3 size;
    WallType type = WallType::Concrete;
    AABB aabb;
    bool isBarrel = false;
    float barrelRadius = 0;
};

class Game {
public:
    explicit Game(App* app);
    ~Game();

    void init();
    void update(float delta);
    void render();

    App* getApp() const { return _app; }
    const std::vector<WallData>& getWalls() const { return _walls; }
    FPSController* getPlayer() const { return _player; }
    WeaponSystem* getWeaponSystem() const { return _weaponSys; }
    const std::vector<EnemyAI*>& getEnemies() const { return _enemies; }

    void addKill();
    void restart();
    int getKillCount() const { return _kills; }
    int getWidth() const;
    int getHeight() const;

private:
    void render3D();
    void renderHUD();
    void setupLighting();
    void generateMap();
    void addWall(float x, float z, float sx, float sz, WallType type);
    void addBarrel(float x, float z, float radius, float height);
    void addCrate(float x, float z, float size);

    Material wallMaterial(WallType type) const;

    App* _app = nullptr;
    FPSController* _player = nullptr;
    WeaponSystem* _weaponSys = nullptr;
    std::vector<EnemyAI*> _enemies;
    GameHUD* _hud = nullptr;

    std::vector<WallData> _walls;
    std::vector<glm::vec3> _enemySpawns;
    glm::vec3 _playerSpawn;
    int _kills = 0;
};
