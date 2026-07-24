#include "UI/GameHUD.h"
#include "Core/Game.h"
#include "Core/App.h"
#include "Player/FPSController.h"
#include "Weapons/WeaponSystem.h"
#include "Enemy/EnemyAI.h"
#include <GLFW/glfw3.h>
#include <algorithm>
#include <cmath>

#ifdef __APPLE__
#include <OpenGL/gl.h>
#else
#include <GL/gl.h>
#endif

GameHUD::GameHUD(Game* game) : _game(game) {}
GameHUD::~GameHUD() {}

void GameHUD::update(float delta) {
    _hitMarkerTimer -= delta;

    // Update notifications
    for (auto& n : _notifications) n.timer += delta;
    _notifications.erase(
        std::remove_if(_notifications.begin(), _notifications.end(),
            [](const KillNotification& n) { return n.timer >= n.lifetime; }),
        _notifications.end());
}

void GameHUD::onKill() {
    _kills++;
    _hitMarkerTimer = 0.15f;

    // Check if any enemy was killed by headshot
    bool headshot = false;
    for (auto* enemy : _game->getEnemies()) {
        if (enemy->isDead() && enemy->wasLastHitHeadshot()) {
            headshot = true;
            enemy->clearHeadshotFlag();
            break;
        }
    }

    if (headshot) {
        onHeadshotKill();
    } else {
        _notifications.push_back({"Enemy Killed", 0.0f, 2.5f, false});
    }
}

void GameHUD::onHeadshotKill() {
    _notifications.push_back({"HEADSHOT!", 0.0f, 3.0f, true});
}

void GameHUD::onRestart() {
    _kills = 0;
    _notifications.clear();
}

void GameHUD::render() {
    auto* window = _game->getApp()->getWindow();
    int w, h;
    glfwGetFramebufferSize(window, &w, &h);

    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    glOrtho(0, w, 0, h, -1, 1);

    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();

    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);

    drawCrosshair();
    drawHealthBar();
    drawAmmo();
    drawKillCount();
    drawKillFeed();

    if (_game->getPlayer()->isDead()) {
        drawDeathScreen();
    }

    glEnable(GL_CULL_FACE);
    glEnable(GL_DEPTH_TEST);

    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
    glPopMatrix();
}

void GameHUD::drawCrosshair() {
    auto* window = _game->getApp()->getWindow();
    int w, h;
    glfwGetFramebufferSize(window, &w, &h);
    float cx = w / 2.0f;
    float cy = h / 2.0f;
    float size = 12.0f, gap = 5.0f;

    glLineWidth(2.0f);
    glBegin(GL_LINES);
    glColor4f(0.0f, 1.0f, 0.0f, 0.8f);
    glVertex2f(cx, cy + gap); glVertex2f(cx, cy + gap + size);
    glVertex2f(cx, cy - gap); glVertex2f(cx, cy - gap - size);
    glVertex2f(cx - gap, cy); glVertex2f(cx - gap - size, cy);
    glVertex2f(cx + gap, cy); glVertex2f(cx + gap + size, cy);
    glEnd();

    glPointSize(3.0f);
    glBegin(GL_POINTS);
    glColor4f(0.0f, 1.0f, 0.0f, 0.8f);
    glVertex2f(cx, cy);
    glEnd();

    if (_hitMarkerTimer > 0) {
        float a = _hitMarkerTimer / 0.15f;
        glLineWidth(2.5f);
        glBegin(GL_LINES);
        glColor4f(1, 1, 1, a);
        float hs = 18.0f;
        glVertex2f(cx - hs, cy - hs); glVertex2f(cx + hs, cy + hs);
        glVertex2f(cx + hs, cy - hs); glVertex2f(cx - hs, cy + hs);
        glEnd();
    }
}

void GameHUD::drawHealthBar() {
    auto* player = _game->getPlayer();
    int w, h;
    glfwGetFramebufferSize(_game->getApp()->getWindow(), &w, &h);

    float barW = 250.0f, barH = 20.0f, x = 30.0f, y = 40.0f;

    glBegin(GL_QUADS);
    glColor4f(0.15f, 0.15f, 0.15f, 0.8f);
    glVertex2f(x, y); glVertex2f(x + barW, y);
    glVertex2f(x + barW, y + barH); glVertex2f(x, y + barH);
    glEnd();

    float ratio = player->getHealth() / player->getMaxHealth();
    if (ratio > 0) {
        float cr = 1.0f, cg = 0.2f, cb = 0.2f;
        if (ratio > 0.6f) { cr = 0.2f; cg = 0.8f; cb = 0.2f; }
        else if (ratio > 0.3f) { cr = 0.9f; cg = 0.9f; cb = 0.2f; }

        glBegin(GL_QUADS);
        glColor4f(cr, cg, cb, 0.9f);
        glVertex2f(x, y); glVertex2f(x + barW * ratio, y);
        glVertex2f(x + barW * ratio, y + barH); glVertex2f(x, y + barH);
        glEnd();
    }

    glBegin(GL_LINE_LOOP);
    glColor4f(1, 1, 1, 0.5f);
    glVertex2f(x, y); glVertex2f(x + barW, y);
    glVertex2f(x + barW, y + barH); glVertex2f(x, y + barH);
    glEnd();
}

void GameHUD::drawAmmo() {
    auto* ws = _game->getWeaponSystem();
    int w, h;
    glfwGetFramebufferSize(_game->getApp()->getWindow(), &w, &h);

    float x = w - 180.0f, y = 40.0f;

    // Weapon name
    std::string weaponName = ws->getWeaponName();
    glColor4f(0.7f, 0.7f, 0.7f, 1.0f);
    glRasterPos2f(x, y + 35);
    for (char c : weaponName) {
        // Placeholder - on macOS we can use glutBitmapCharacter
    }

    // Ammo count
    std::string ammoStr;
    if (ws->isReloading()) {
        ammoStr = "Reloading...";
        glColor4f(1.0f, 0.8f, 0.2f, 1.0f);
    } else {
        ammoStr = std::to_string(ws->getCurrentAmmo()) + " / " + std::to_string(ws->getMaxAmmo());
        if (ws->getCurrentAmmo() <= 3) glColor4f(1, 0.2f, 0.2f, 1);
        else glColor4f(1, 1, 1, 1);
    }

    // Draw ammo as simple GL lines (bitmap font replacement)
    // For now, just draw a visual indicator
    float ammoRatio = ws->isReloading() ? ws->getReloadProgress() :
                      static_cast<float>(ws->getCurrentAmmo()) / ws->getMaxAmmo();

    float barW = 160.0f, barH = 14.0f;
    glBegin(GL_QUADS);
    glColor4f(0.15f, 0.15f, 0.15f, 0.8f);
    glVertex2f(x, y); glVertex2f(x + barW, y);
    glVertex2f(x + barW, y + barH); glVertex2f(x, y + barH);
    glEnd();

    glBegin(GL_QUADS);
    glColor4f(1, 0.85f, 0.3f, 0.9f);
    glVertex2f(x, y); glVertex2f(x + barW * ammoRatio, y);
    glVertex2f(x + barW * ammoRatio, y + barH); glVertex2f(x, y + barH);
    glEnd();

    // Weapon slots
    for (int i = 0; i < ws->getWeaponCount(); i++) {
        float slotX = x + i * 55.0f;
        float slotY = y + 20.0f;
        glBegin(GL_LINE_LOOP);
        if (i == ws->getWeaponIndex())
            glColor4f(1, 0.8f, 0.2f, 0.9f);
        else
            glColor4f(0.4f, 0.4f, 0.4f, 0.5f);
        glVertex2f(slotX, slotY); glVertex2f(slotX + 50, slotY);
        glVertex2f(slotX + 50, slotY + 12); glVertex2f(slotX, slotY + 12);
        glEnd();
    }
}

void GameHUD::drawKillCount() {
    int w, h;
    glfwGetFramebufferSize(_game->getApp()->getWindow(), &w, &h);

    float x = w - 130.0f, y = h - 30.0f;
    glColor4f(1, 1, 1, 1);
    glRasterPos2f(x, y);

    // Draw kill counter as visual bars
    int displayKills = std::min(_kills, 20);
    for (int i = 0; i < displayKills; i++) {
        float bx = x + i * 6.0f;
        glBegin(GL_QUADS);
        glColor4f(1, 1, 1, 0.8f);
        glVertex2f(bx, y); glVertex2f(bx + 4, y);
        glVertex2f(bx + 4, y + 14); glVertex2f(bx, y + 14);
        glEnd();
    }
}

void GameHUD::drawDeathScreen() {
    int w, h;
    glfwGetFramebufferSize(_game->getApp()->getWindow(), &w, &h);

    float cx = w / 2.0f;
    float cy = h / 2.0f;

    auto* window = _game->getApp()->getWindow();
    float pulse = 0.6f + 0.4f * fabsf(sinf(static_cast<float>(glfwGetTime()) * 2.5f));

    // Clean death card — dark rounded rect
    float cardW = 240.0f, cardH = 56.0f;
    float cardX = cx - cardW * 0.5f;
    float cardY = cy - cardH * 0.5f;

    // Card background
    glBegin(GL_QUADS);
    glColor4f(0.08f, 0.08f, 0.10f, 0.85f);
    glVertex2f(cardX, cardY); glVertex2f(cardX + cardW, cardY);
    glVertex2f(cardX + cardW, cardY + cardH); glVertex2f(cardX, cardY + cardH);
    glEnd();

    // Card border
    glBegin(GL_LINE_LOOP);
    glColor4f(0.6f, 0.6f, 0.65f, 0.9f);
    glVertex2f(cardX, cardY); glVertex2f(cardX + cardW, cardY);
    glVertex2f(cardX + cardW, cardY + cardH); glVertex2f(cardX, cardY + cardH);
    glEnd();

    // Top accent line
    glBegin(GL_LINES);
    glColor4f(0.7f, 0.55f, 0.35f, 0.9f);
    glVertex2f(cardX + 20, cardY + cardH - 2);
    glVertex2f(cardX + cardW - 20, cardY + cardH - 2);
    glEnd();

    // Death icon — simple skull outline
    float ix = cardX + 32.0f, iy = cardY + cardH * 0.5f;
    float is = 10.0f;
    glLineWidth(2.0f);
    glBegin(GL_LINE_LOOP);
    glColor4f(0.85f, 0.80f, 0.75f, 0.9f);
    // Head circle (octagon approximation)
    for (int i = 0; i < 8; i++) {
        float a = i * M_PI / 4.0f - M_PI / 2.0f;
        glVertex2f(ix + cosf(a) * is * 0.9f, iy + sinf(a) * is);
    }
    glEnd();
    // Eyes
    glPointSize(3.0f);
    glBegin(GL_POINTS);
    glVertex2f(ix - 3.5f, iy + 1.5f);
    glVertex2f(ix + 3.5f, iy + 1.5f);
    glEnd();

    // "ELIMINATED" text bar
    float textX = cardX + 60.0f;
    float textW = cardW - 75.0f;
    float textH = 8.0f;
    float textY = cardY + cardH * 0.65f;

    glBegin(GL_QUADS);
    glColor4f(0.75f, 0.70f, 0.65f, 0.9f);
    glVertex2f(textX, textY); glVertex2f(textX + textW, textY);
    glVertex2f(textX + textW, textY + textH); glVertex2f(textX, textY + textH);
    glEnd();

    // Restart prompt
    float promptY = cardY + 14.0f;
    glBegin(GL_QUADS);
    glColor4f(0.6f, 0.60f, 0.62f, 0.5f * pulse);
    float pw = textW * 0.70f;
    glVertex2f(textX, promptY); glVertex2f(textX + pw, promptY);
    glVertex2f(textX + pw, promptY + 6); glVertex2f(textX, promptY + 6);
    glEnd();

    // Blinking dots
    float dotX = textX + pw + 10.0f;
    glPointSize(3.0f);
    glBegin(GL_POINTS);
    glColor4f(1, 1, 1, pulse);
    for (int i = 0; i < 3; i++) {
        glVertex2f(dotX + i * 7.0f, promptY + 3);
    }
    glEnd();
}

void GameHUD::drawString(float x, float y, const std::string& text, float r, float g, float b) {
    glColor4f(r, g, b, 1.0f);
    glRasterPos2f(x, y);
    for (char c : text) {
        // macOS: use glutBitmapCharacter if available
#ifdef __APPLE__
        extern void glutBitmapCharacter(void* font, int character);
        // glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, c);
#endif
    }
}

void GameHUD::drawKillFeed() {
    int w, h;
    glfwGetFramebufferSize(_game->getApp()->getWindow(), &w, &h);

    float baseX = w / 2.0f;
    float baseY = h - 120.0f;
    float spacing = 26.0f;

    for (size_t i = 0; i < _notifications.size(); i++) {
        const auto& n = _notifications[i];
        float alpha = 1.0f;
        float progress = n.timer / n.lifetime;
        if (progress > 0.7f) alpha = 1.0f - (progress - 0.7f) / 0.3f;

        float y = baseY - i * spacing;
        float barW = n.headshot ? 160.0f : 130.0f;
        float barH = 22.0f;
        float x = baseX - barW * 0.5f;

        // Background
        glBegin(GL_QUADS);
        if (n.headshot) {
            glColor4f(0.8f, 0.1f, 0.1f, 0.7f * alpha);
        } else {
            glColor4f(0.05f, 0.05f, 0.05f, 0.7f * alpha);
        }
        glVertex2f(x, y); glVertex2f(x + barW, y);
        glVertex2f(x + barW, y + barH); glVertex2f(x, y + barH);
        glEnd();

        // Border
        glBegin(GL_LINE_LOOP);
        if (n.headshot) {
            glColor4f(1.0f, 0.8f, 0.2f, alpha);
        } else {
            glColor4f(0.5f, 0.5f, 0.5f, alpha);
        }
        glVertex2f(x, y); glVertex2f(x + barW, y);
        glVertex2f(x + barW, y + barH); glVertex2f(x, y + barH);
        glEnd();

        // Icon — skull for headshot, cross for normal
        if (n.headshot) {
            // Star/skull indicator (simple diamond for headshot)
            glLineWidth(2.0f);
            glBegin(GL_LINES);
            glColor4f(1, 0.8f, 0.1f, alpha);
            float cx = x + 14.0f, cy = y + 11.0f, s = 7.0f;
            glVertex2f(cx, cy - s); glVertex2f(cx, cy + s);
            glVertex2f(cx - s, cy); glVertex2f(cx + s, cy);
            glVertex2f(cx - s*0.7f, cy - s*0.7f); glVertex2f(cx + s*0.7f, cy + s*0.7f);
            glVertex2f(cx + s*0.7f, cy - s*0.7f); glVertex2f(cx - s*0.7f, cy + s*0.7f);
            glEnd();
        } else {
            glLineWidth(2.0f);
            glBegin(GL_LINES);
            glColor4f(1, 1, 1, alpha);
            float cx = x + 14.0f, cy = y + 11.0f, s = 5.0f;
            glVertex2f(cx - s, cy - s); glVertex2f(cx + s, cy + s);
            glVertex2f(cx + s, cy - s); glVertex2f(cx - s, cy + s);
            glEnd();
        }

        // Text indicator bar
        float textBarX = x + 26.0f;
        float textBarW = barW - 34.0f;
        glBegin(GL_QUADS);
        if (n.headshot) {
            glColor4f(1.0f, 0.9f, 0.2f, 0.9f * alpha);
        } else {
            glColor4f(0.9f, 0.9f, 0.9f, 0.9f * alpha);
        }
        float tw = textBarW * (1.0f - progress * 0.3f);
        glVertex2f(textBarX, y + 6); glVertex2f(textBarX + tw, y + 6);
        glVertex2f(textBarX + tw, y + barH - 6); glVertex2f(textBarX, y + barH - 6);
        glEnd();
    }
}
