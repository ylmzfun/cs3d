#pragma once

#include <string>
#include <vector>

class Game;

struct KillFeedEntry {
    std::string text;
    float timer = 0.0f;
    float lifetime = 3.2f;
    bool headshot = false;
};

class GameHUD {
public:
    GameHUD(Game* game);
    ~GameHUD();

    void update(float delta);
    void render();
    void onHit(bool headshot, bool killed);
    void addKillFeed(const std::string& weaponName, bool headshot,
                     const std::string& victimType = "TERRORIST");
    void onRestart();
    int hitTestStartMenu(float x, float y) const;
    int hitTestBuyMenu(float x, float y) const;

private:
    void drawCrosshair(float ui);
    void drawHealth(float ui);
    void drawAmmo(float ui);
    void drawRoundInfo(float ui);
    void drawRadar(float ui);
    void drawKillFeed(float ui);
    void drawPlantPrompt(float ui);
    void drawDamageVignette(float ui);
    void drawDamageIndicator(float ui);
    void drawFlashOverlay(float ui);
    void drawSmokeOverlay(float ui);
    void drawScopeOverlay(float ui);
    void drawStartHint(float ui);
    void drawStartMenu(float ui);
    void drawBuyMenu(float ui);
    void drawPauseMenu(float ui);
    void drawScoreboard(float ui);
    void drawDeathScreen(float ui);
    void drawRoundBanner(float ui);
    void drawText(float x, float y, const std::string& text, float pixel,
                  float r, float g, float b, float a = 1.0f, bool shadow = true);
    float measureText(const std::string& text, float pixel) const;
    std::string formatTime(float seconds) const;

    Game* _game = nullptr;
    float _hitMarkerTimer = 0.0f;
    bool _hitMarkerHeadshot = false;
    float _hitMarkerLife = 0.14f;
    float _startHintTimer = 0.0f;

    std::vector<KillFeedEntry> _feed;
};
