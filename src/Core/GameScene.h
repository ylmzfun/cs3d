#pragma once

#include "cocos2d.h"
#include "3d/CCSprite3D.h"

class FPSController;
class MapGenerator;
class WeaponSystem;
class EnemyAI;
class GameHUD;

class GameScene : public cocos2d::Scene {
public:
    static cocos2d::Scene* createScene();
    virtual bool init() override;
    virtual void update(float delta) override;
    virtual void onEnter() override;
    virtual void onExit() override;

    CREATE_FUNC(GameScene);

    cocos2d::Camera* getFPSCamera() const { return _fpsCamera; }
    cocos2d::Node* getWorldRoot() const { return _worldRoot; }
    const std::vector<cocos2d::Sprite3D*>& getWalls() const { return _walls; }
    const std::vector<cocos2d::AABB>& getWallAABBs() const { return _wallAABBs; }

private:
    void setupCamera();
    void setupLighting();
    void createWallsFromMap();

    cocos2d::Camera* _fpsCamera = nullptr;
    cocos2d::Node* _worldRoot = nullptr; // 3D world container

    FPSController* _fpsController = nullptr;
    MapGenerator* _mapGen = nullptr;
    WeaponSystem* _weaponSys = nullptr;
    EnemyAI* _enemyAI = nullptr;
    GameHUD* _hud = nullptr;

    std::vector<cocos2d::Sprite3D*> _walls;
    std::vector<cocos2d::AABB> _wallAABBs;
};
