#include "Core/GameScene.h"
#include "Player/FPSController.h"
#include "Map/MapGenerator.h"
#include "Weapons/WeaponSystem.h"
#include "Enemy/EnemyAI.h"
#include "UI/GameHUD.h"

USING_NS_CC;

Scene* GameScene::createScene() {
    auto scene = GameScene::create();
    return scene;
}

bool GameScene::init() {
    if (!Scene::init()) return false;

    // Create 3D world root
    _worldRoot = Node::create();
    this->addChild(_worldRoot, 0);

    setupCamera();
    setupLighting();

    // Create map first (walls needed for collision)
    _mapGen = MapGenerator::create(this);
    if (_mapGen) {
        _mapGen->generateMap();
    }

    // Create FPS controller
    _fpsController = FPSController::create(this);
    if (_fpsController) {
        this->addChild(_fpsController, 10);
        _fpsController->scheduleUpdate();
    }

    // Create weapon system
    _weaponSys = WeaponSystem::create(this, _fpsController);
    if (_weaponSys) {
        this->addChild(_weaponSys, 20);
        _weaponSys->scheduleUpdate();
    }

    // Create enemy AI
    _enemyAI = EnemyAI::create(this, _fpsController, Vec3::ZERO, -1);
    if (_enemyAI) {
        this->addChild(_enemyAI, 5);
    }

    // Create HUD
    _hud = GameHUD::create(_weaponSys, _fpsController);
    if (_hud) {
        this->addChild(_hud, 100);
        _hud->scheduleUpdate();
    }

    this->scheduleUpdate();
    return true;
}

void GameScene::setupCamera() {
    auto visibleSize = Director::getInstance()->getVisibleSize();

    _fpsCamera = Camera::createPerspective(
        60.0f,
        visibleSize.width / visibleSize.height,
        0.1f,
        500.0f
    );
    _fpsCamera->setCameraFlag(CameraFlag::USER1);
    _fpsCamera->setPosition3D(Vec3(0, 1.7f, 5));
    _fpsCamera->lookAt(Vec3(0, 1.7f, 0), Vec3::UNIT_Y);

    this->addChild(_fpsCamera, 1);
}

void GameScene::setupLighting() {
    // Ambient light
    auto ambient = AmbientLight::create(Color3B(60, 60, 70));
    ambient->setCameraMask((unsigned short)CameraFlag::USER1);
    _worldRoot->addChild(ambient);

    // Directional light (sun)
    auto dirLight = DirectionLight::create(
        Vec3(-0.5f, -1.0f, -0.3f), Color3B(200, 195, 180));
    dirLight->setCameraMask((unsigned short)CameraFlag::USER1);
    _worldRoot->addChild(dirLight);
}

void GameScene::createWallsFromMap() {
    // Walls are created by MapGenerator, this method is a no-op
    // The MapGenerator already populates _wallAABBs
}

void GameScene::update(float delta) {
    // Update is handled by child nodes' own update()
}

void GameScene::onEnter() {
    Scene::onEnter();
}

void GameScene::onExit() {
    Scene::onExit();
}
