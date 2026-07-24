#pragma once

#include <glm/glm.hpp>
#include <string>
#include <vector>

class Game;
class WeaponSystem;
class FPSController;

struct KillNotification {
    std::string text;
    float timer = 0.0f;
    float lifetime = 2.5f;
    bool headshot = false;
};

class GameHUD {
public:
    GameHUD(Game* game);
    ~GameHUD();

    void update(float delta);
    void render();
    void onKill();
    void onHeadshotKill();
    void onRestart();

private:
    void drawCrosshair();
    void drawHealthBar();
    void drawAmmo();
    void drawKillCount();
    void drawKillFeed();
    void drawDeathScreen();
    void drawString(float x, float y, const std::string& text, float r, float g, float b);

    Game* _game = nullptr;
    int _kills = 0;
    float _hitMarkerTimer = 0.0f;
    bool _wasHit = false;

    std::vector<KillNotification> _notifications;
};
