#include "UI/GameHUD.h"
#include "Core/Game.h"
#include "Core/App.h"
#include "Player/FPSController.h"
#include "Weapons/WeaponSystem.h"
#include "Enemy/EnemyAI.h"
#include <GLFW/glfw3.h>
#include <cmath>
#include <algorithm>
#include <cctype>
#include <cstdio>

#ifdef __APPLE__
#include <OpenGL/gl.h>
#else
#include <GL/gl.h>
#endif

// ============================================================
// 5x7 bitmap font (Adafruit-style column encoding, bit 0 = top)
// ============================================================
static const unsigned char* glyphFor(char c) {
    static const unsigned char A[5] = {0x7E,0x11,0x11,0x11,0x7E};
    static const unsigned char B[5] = {0x7F,0x49,0x49,0x49,0x36};
    static const unsigned char C[5] = {0x3E,0x41,0x41,0x41,0x22};
    static const unsigned char D[5] = {0x7F,0x41,0x41,0x41,0x7F};
    static const unsigned char E[5] = {0x7F,0x49,0x49,0x49,0x41};
    static const unsigned char F[5] = {0x7F,0x09,0x09,0x09,0x01};
    static const unsigned char G[5] = {0x3E,0x41,0x49,0x49,0x7A};
    static const unsigned char H[5] = {0x7F,0x08,0x08,0x08,0x7F};
    static const unsigned char I[5] = {0x00,0x41,0x7F,0x41,0x00};
    static const unsigned char J[5] = {0x20,0x40,0x41,0x41,0x3E};
    static const unsigned char K[5] = {0x7F,0x08,0x14,0x22,0x41};
    static const unsigned char L[5] = {0x7F,0x40,0x40,0x40,0x40};
    static const unsigned char M[5] = {0x7F,0x02,0x0C,0x02,0x7F};
    static const unsigned char N[5] = {0x7F,0x04,0x08,0x10,0x7F};
    static const unsigned char O[5] = {0x3E,0x41,0x41,0x41,0x3E};
    static const unsigned char P[5] = {0x7F,0x09,0x09,0x09,0x06};
    static const unsigned char Q[5] = {0x3E,0x41,0x51,0x21,0x5E};
    static const unsigned char R[5] = {0x7F,0x09,0x19,0x29,0x46};
    static const unsigned char S[5] = {0x46,0x49,0x49,0x49,0x31};
    static const unsigned char T[5] = {0x01,0x01,0x01,0x7F,0x01};
    static const unsigned char U[5] = {0x3F,0x40,0x40,0x40,0x3F};
    static const unsigned char V[5] = {0x1F,0x20,0x40,0x20,0x1F};
    static const unsigned char W[5] = {0x3F,0x40,0x38,0x40,0x3F};
    static const unsigned char X[5] = {0x63,0x14,0x08,0x14,0x63};
    static const unsigned char Y[5] = {0x07,0x08,0x08,0x08,0x07};
    static const unsigned char Z[5] = {0x61,0x51,0x49,0x45,0x43};

    static const unsigned char N0[5] = {0x3E,0x51,0x49,0x45,0x3E};
    static const unsigned char N1[5] = {0x00,0x42,0x7F,0x40,0x00};
    static const unsigned char N2[5] = {0x42,0x61,0x51,0x49,0x46};
    static const unsigned char N3[5] = {0x21,0x41,0x45,0x4B,0x31};
    static const unsigned char N4[5] = {0x18,0x14,0x12,0x7F,0x12};
    static const unsigned char N5[5] = {0x27,0x45,0x45,0x45,0x39};
    static const unsigned char N6[5] = {0x3C,0x4A,0x49,0x49,0x30};
    static const unsigned char N7[5] = {0x01,0x71,0x09,0x05,0x03};
    static const unsigned char N8[5] = {0x36,0x49,0x49,0x49,0x36};
    static const unsigned char N9[5] = {0x06,0x49,0x49,0x29,0x1E};

    static const unsigned char SLASH[5] = {0x20,0x10,0x08,0x04,0x02};
    static const unsigned char DASH[5]  = {0x08,0x08,0x08,0x08,0x08};
    static const unsigned char DOT[5]   = {0x00,0x60,0x60,0x00,0x00};
    static const unsigned char BANG[5]  = {0x00,0x00,0x5F,0x00,0x00};
    static const unsigned char COLON[5] = {0x00,0x36,0x36,0x00,0x00};
    static const unsigned char LT[5]    = {0x04,0x08,0x10,0x08,0x04};
    static const unsigned char GT[5]    = {0x10,0x08,0x04,0x08,0x10};
    static const unsigned char PLUS[5]  = {0x08,0x08,0x3E,0x08,0x08};
    static const unsigned char QMARK[5] = {0x02,0x01,0x51,0x09,0x06};
    static const unsigned char PERCENT[5] = {0x62,0x64,0x08,0x13,0x23};
    static const unsigned char LBRACKET[5] = {0x00,0x7E,0x42,0x42,0x00};
    static const unsigned char RBRACKET[5] = {0x00,0x42,0x42,0x7E,0x00};
    static const unsigned char BLANK[5] = {0,0,0,0,0};

    switch (c) {
        case 'A': return A; case 'B': return B; case 'C': return C;
        case 'D': return D; case 'E': return E; case 'F': return F;
        case 'G': return G; case 'H': return H; case 'I': return I;
        case 'J': return J; case 'K': return K; case 'L': return L;
        case 'M': return M; case 'N': return N; case 'O': return O;
        case 'P': return P; case 'Q': return Q; case 'R': return R;
        case 'S': return S; case 'T': return T; case 'U': return U;
        case 'V': return V; case 'W': return W; case 'X': return X;
        case 'Y': return Y; case 'Z': return Z;
        case '0': return N0; case '1': return N1; case '2': return N2;
        case '3': return N3; case '4': return N4; case '5': return N5;
        case '6': return N6; case '7': return N7; case '8': return N8;
        case '9': return N9;
        case '/': return SLASH; case '-': return DASH; case '.': return DOT;
        case '!': return BANG;  case ':': return COLON; case '<': return LT;
        case '>': return GT;    case '+': return PLUS;  case '?': return QMARK;
        case '%': return PERCENT;
        case '[': return LBRACKET; case ']': return RBRACKET;
        case ' ': return BLANK;
        default: return BLANK;
    }
}

GameHUD::GameHUD(Game* game) : _game(game) {}
GameHUD::~GameHUD() {}

namespace {
struct StartMenuLayout {
    float rowX;
    float rowW;
    float gap;
    float cardH;
    float rowBottom[3];
    float deployX;
    float deployY;
    float deployW;
    float deployH;
};

int startMenuCardCount(int row) {
    return row == 0 ? 4 : 3;
}

StartMenuLayout computeStartMenuLayout(int w, int h, float ui) {
    StartMenuLayout layout;
    layout.rowW = std::min(static_cast<float>(w) - 120.0f * ui, 1040.0f * ui);
    layout.rowX = (static_cast<float>(w) - layout.rowW) * 0.5f;
    layout.gap = 12.0f * ui;
    layout.cardH = 112.0f * ui;
    layout.rowBottom[0] = h - 315.0f * ui;
    layout.rowBottom[1] = h - 465.0f * ui;
    layout.rowBottom[2] = h - 615.0f * ui;
    layout.deployW = 340.0f * ui;
    layout.deployH = 54.0f * ui;
    layout.deployX = (static_cast<float>(w) - layout.deployW) * 0.5f;
    layout.deployY = 18.0f * ui;
    return layout;
}

float startMenuCardWidth(const StartMenuLayout& layout, int row) {
    int count = startMenuCardCount(row);
    return (layout.rowW - layout.gap * (count - 1)) / count;
}
} // namespace

int GameHUD::hitTestStartMenu(float x, float y) const {
    int w, h;
    glfwGetFramebufferSize(_game->getApp()->getWindow(), &w, &h);
    float ui = h / 720.0f;
    StartMenuLayout layout = computeStartMenuLayout(w, h, ui);

    for (int row = 0; row < 3; row++) {
        int count = startMenuCardCount(row);
        float cardW = startMenuCardWidth(layout, row);
        float top = layout.rowBottom[row] + layout.cardH;
        for (int i = 0; i < count; i++) {
            float left = layout.rowX + i * (cardW + layout.gap);
            if (x >= left && x <= left + cardW &&
                y >= layout.rowBottom[row] && y <= top) {
                return row * 10 + i;
            }
        }
    }

    if (x >= layout.deployX && x <= layout.deployX + layout.deployW &&
        y >= layout.deployY && y <= layout.deployY + layout.deployH) {
        return 30;
    }
    return -1;
}

void GameHUD::update(float delta) {
    _hitMarkerTimer = std::max(0.0f, _hitMarkerTimer - delta);
    _startHintTimer += delta;

    for (auto& entry : _feed) entry.timer += delta;
    _feed.erase(std::remove_if(_feed.begin(), _feed.end(),
        [](const KillFeedEntry& e) { return e.timer >= e.lifetime; }),
        _feed.end());
}

void GameHUD::onHit(bool headshot, bool killed) {
    _hitMarkerTimer = killed ? 0.22f : _hitMarkerLife;
    _hitMarkerHeadshot = headshot;
}

void GameHUD::addKillFeed(const std::string& weaponName, bool headshot) {
    KillFeedEntry entry;
    entry.text = (headshot ? "HEADSHOT   " : "") + std::string("YOU   ") +
                 weaponName + "   TERRORIST";
    entry.headshot = headshot;
    entry.lifetime = headshot ? 4.0f : 3.2f;
    _feed.insert(_feed.begin(), entry);
    if (_feed.size() > 5) _feed.pop_back();
}

void GameHUD::onRestart() {
    _feed.clear();
    _hitMarkerTimer = 0.0f;
    _hitMarkerHeadshot = false;
    _startHintTimer = 0.0f;
}

std::string GameHUD::formatTime(float seconds) const {
    int total = std::max(0, static_cast<int>(std::ceil(seconds)));
    int minutes = total / 60;
    int secs = total % 60;
    char buf[16];
    snprintf(buf, sizeof(buf), "%d:%02d", minutes, secs);
    return std::string(buf);
}

// ============================================================
// Text
// ============================================================
float GameHUD::measureText(const std::string& text, float pixel) const {
    if (text.empty()) return 0.0f;
    return static_cast<float>(text.size()) * 6.0f * pixel - pixel;
}

void GameHUD::drawText(float x, float y, const std::string& text, float pixel,
                       float r, float g, float b, float a, bool shadow) {
    std::string upper;
    upper.reserve(text.size());
    for (char c : text) upper.push_back(static_cast<char>(toupper(static_cast<unsigned char>(c))));

    glDisable(GL_LIGHTING);
    glDisable(GL_FOG);
    glDisable(GL_DEPTH_TEST);

    auto emit = [&](float ox, float oy, float cr, float cg, float cb, float ca) {
        glColor4f(cr, cg, cb, ca);
        glBegin(GL_QUADS);
        for (size_t i = 0; i < upper.size(); i++) {
            const unsigned char* glyph = glyphFor(upper[i]);
            for (int col = 0; col < 5; col++) {
                unsigned char bits = glyph[col];
                for (int row = 0; row < 7; row++) {
                    if (!(bits & (1 << row))) continue;
                    float px = ox + (static_cast<float>(i) * 6.0f + col) * pixel;
                    float py = oy + (6.0f - row) * pixel;
                    glVertex2f(px, py);
                    glVertex2f(px + pixel, py);
                    glVertex2f(px + pixel, py + pixel);
                    glVertex2f(px, py + pixel);
                }
            }
        }
        glEnd();
    };

    if (shadow) {
        emit(x + pixel * 0.7f, y - pixel * 0.7f, 0.0f, 0.0f, 0.0f, 0.55f * a);
    }
    emit(x, y, r, g, b, a);
}

// ============================================================
// Render
// ============================================================
void GameHUD::render() {
    auto* window = _game->getApp()->getWindow();
    int w, h;
    glfwGetFramebufferSize(window, &w, &h);
    float ui = h / 720.0f;

    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    glOrtho(0, w, 0, h, -1, 1);

    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();

    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glDisable(GL_LIGHTING);
    glDisable(GL_FOG);
    glDisable(GL_TEXTURE_2D);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    if (_game->isInMenu()) {
        drawStartMenu(ui);
    } else if (_game->isPaused()) {
        drawPauseMenu(ui);
    } else {
        drawScopeOverlay(ui);
        drawDamageVignette(ui);
        drawCrosshair(ui);
        drawDamageIndicator(ui);
        drawHealth(ui);
        drawAmmo(ui);
        drawRoundInfo(ui);
        drawRadar(ui);
        drawKillFeed(ui);
        drawPlantPrompt(ui);
        drawStartHint(ui);
        drawFlashOverlay(ui);
        drawSmokeOverlay(ui);

        if (_game->getPlayer()->isDead()) {
            drawDeathScreen(ui);
        } else if (_game->getRoundState() == RoundState::Won ||
                   _game->getRoundState() == RoundState::Lost) {
            drawRoundBanner(ui);
        }

        if (_game->isScoreboardOpen()) {
            drawScoreboard(ui);
        }
    }

    glDisable(GL_STENCIL_TEST);
    glStencilMask(0xFF);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glDisable(GL_BLEND);
    glEnable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);

    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
    glPopMatrix();
}

void GameHUD::drawCrosshair(float ui) {
    auto* player = _game->getPlayer();
    if (!player || player->isDead()) return;

    auto* ws = _game->getWeaponSystem();
    int w, h;
    glfwGetFramebufferSize(_game->getApp()->getWindow(), &w, &h);
    float cx = w / 2.0f;
    float cy = h / 2.0f;

    if (ws && ws->getScopeBlend() > 0.35f) {
        if (_hitMarkerTimer > 0) {
            float a = std::min(1.0f, _hitMarkerTimer / _hitMarkerLife);
            float arm = 8.0f * ui;
            glLineWidth(2.0f * ui);
            glColor4f(_hitMarkerHeadshot ? 1.0f : 0.95f,
                      _hitMarkerHeadshot ? 0.85f : 0.95f,
                      _hitMarkerHeadshot ? 0.30f : 0.95f, a);
            glBegin(GL_LINES);
            glVertex2f(cx - arm, cy - arm); glVertex2f(cx + arm, cy + arm);
            glVertex2f(cx + arm, cy - arm); glVertex2f(cx - arm, cy + arm);
            glEnd();
        }
        return;
    }

    // Convert angular spread to pixels at the current vertical FOV.
    float pxPerDeg = (h * 0.5f) / tanf(glm::radians(30.0f));
    float spread = ws ? ws->getCrosshairSpread() : 0.0f;
    float gap = 3.0f * ui + tanf(glm::radians(spread)) * pxPerDeg;
    gap = std::clamp(gap, 4.0f * ui, 90.0f * ui);
    float len = 9.0f * ui;
    float thick = 2.0f * ui;

    glm::vec3 cross = _game->getCrosshairColor();
    glColor4f(cross.r, cross.g, cross.b, 0.88f);
    glBegin(GL_QUADS);
    // top
    glVertex2f(cx - thick * 0.5f, cy + gap);
    glVertex2f(cx + thick * 0.5f, cy + gap);
    glVertex2f(cx + thick * 0.5f, cy + gap + len);
    glVertex2f(cx - thick * 0.5f, cy + gap + len);
    // bottom
    glVertex2f(cx - thick * 0.5f, cy - gap - len);
    glVertex2f(cx + thick * 0.5f, cy - gap - len);
    glVertex2f(cx + thick * 0.5f, cy - gap);
    glVertex2f(cx - thick * 0.5f, cy - gap);
    // left
    glVertex2f(cx - gap - len, cy - thick * 0.5f);
    glVertex2f(cx - gap, cy - thick * 0.5f);
    glVertex2f(cx - gap, cy + thick * 0.5f);
    glVertex2f(cx - gap - len, cy + thick * 0.5f);
    // right
    glVertex2f(cx + gap, cy - thick * 0.5f);
    glVertex2f(cx + gap + len, cy - thick * 0.5f);
    glVertex2f(cx + gap + len, cy + thick * 0.5f);
    glVertex2f(cx + gap, cy + thick * 0.5f);
    glEnd();

    if (_hitMarkerTimer > 0) {
        float a = std::min(1.0f, _hitMarkerTimer / _hitMarkerLife);
        float arm = 8.0f * ui;
        glLineWidth(2.0f * ui);
        glColor4f(_hitMarkerHeadshot ? 1.0f : 0.95f,
                  _hitMarkerHeadshot ? 0.85f : 0.95f,
                  _hitMarkerHeadshot ? 0.30f : 0.95f, a);
        glBegin(GL_LINES);
        glVertex2f(cx - arm, cy - arm); glVertex2f(cx + arm, cy + arm);
        glVertex2f(cx + arm, cy - arm); glVertex2f(cx - arm, cy + arm);
        glEnd();
    }
}

void GameHUD::drawHealth(float ui) {
    auto* player = _game->getPlayer();
    if (!player) return;

    int w, h;
    glfwGetFramebufferSize(_game->getApp()->getWindow(), &w, &h);

    float x = 28.0f * ui;
    float y = 30.0f * ui;
    float ratio = std::max(0.0f, player->getHealth() / player->getMaxHealth());

    // Cross icon
    float iconX = x + 9.0f * ui;
    float iconY = y + 13.0f * ui;
    float arm = 11.0f * ui;
    float thick = 4.0f * ui;
    glColor4f(ratio > 0.3f ? 0.85f : 1.0f,
              ratio > 0.3f ? 0.95f : 0.35f,
              ratio > 0.3f ? 0.85f : 0.25f, 0.95f);
    glBegin(GL_QUADS);
    glVertex2f(iconX - thick * 0.5f, iconY - arm);
    glVertex2f(iconX + thick * 0.5f, iconY - arm);
    glVertex2f(iconX + thick * 0.5f, iconY + arm);
    glVertex2f(iconX - thick * 0.5f, iconY + arm);
    glVertex2f(iconX - arm, iconY - thick * 0.5f);
    glVertex2f(iconX + arm, iconY - thick * 0.5f);
    glVertex2f(iconX + arm, iconY + thick * 0.5f);
    glVertex2f(iconX - arm, iconY + thick * 0.5f);
    glEnd();

    std::string hp = std::to_string(static_cast<int>(std::ceil(player->getHealth())));
    float pixel = 4.2f * ui;
    float tx = x + 34.0f * ui;
    float ty = y + 4.0f * ui;

    if (ratio > 0.3f) {
        drawText(tx, ty, hp, pixel, 0.94f, 0.96f, 0.92f, 0.95f);
    } else {
        drawText(tx, ty, hp, pixel, 1.0f, 0.30f, 0.24f, 0.95f);
    }

    const OperatorInfo& op = _game->getOperatorInfo(_game->getSelectedOperatorIndex());
    drawText(tx, y + 35.0f * ui, op.name, 1.35f * ui,
             op.accent.r, op.accent.g, op.accent.b, 0.85f);

    int armor = player->getArmor();
    std::string armorText = "ARMOR " + std::to_string(armor);
    float armorPixel = 1.8f * ui;
    float armorX = x + 148.0f * ui;
    float armorY = y + 7.0f * ui;
    float armorAlpha = armor > 0 ? 0.88f : 0.48f;
    drawText(armorX, armorY, armorText, armorPixel,
             armor > 0 ? 0.55f : 0.55f,
             armor > 0 ? 0.85f : 0.55f,
             armor > 0 ? 1.00f : 0.55f,
             armorAlpha);
}

void GameHUD::drawAmmo(float ui) {
    auto* ws = _game->getWeaponSystem();
    if (!ws) return;

    int w, h;
    glfwGetFramebufferSize(_game->getApp()->getWindow(), &w, &h);

    float right = w - 28.0f * ui;
    float baseY = 28.0f * ui;

    // Weapon name above the ammo block
    float namePixel = 2.1f * ui;
    float nameW = measureText(ws->getWeaponName(), namePixel);
    drawText(right - nameW, baseY + 44.0f * ui, ws->getWeaponName(), namePixel,
             0.82f, 0.82f, 0.78f, 0.85f);

    std::string frag = "G FRAG " + std::to_string(_game->getGrenadeCount()) +
                       "   H FLASH " + std::to_string(_game->getFlashCount());
    float fragPixel = 1.55f * ui;
    float fragW = measureText(frag, fragPixel);
    float fragR = (_game->getGrenadeCount() > 0 || _game->getFlashCount() > 0) ? 0.82f : 0.55f;
    float fragG = (_game->getGrenadeCount() > 0 || _game->getFlashCount() > 0) ? 0.80f : 0.52f;
    float fragB = (_game->getGrenadeCount() > 0 || _game->getFlashCount() > 0) ? 0.72f : 0.48f;
    drawText(right - fragW, baseY + 64.0f * ui, frag, fragPixel,
             fragR, fragG, fragB, 0.82f);

    std::string smoke = "V SMOKE " + std::to_string(_game->getSmokeCount());
    float smokePixel = 1.45f * ui;
    float smokeW = measureText(smoke, smokePixel);
    float smokeBright = _game->getSmokeCount() > 0 ? 0.72f : 0.46f;
    drawText(right - smokeW, baseY + 82.0f * ui, smoke, smokePixel,
             0.62f, smokeBright, 0.66f, 0.78f);

    std::string mag = std::to_string(ws->getCurrentAmmo());
    std::string reserve = "/ " + std::to_string(ws->getReserveAmmo());
    float magPixel = 4.8f * ui;
    float reservePixel = 2.2f * ui;
    float magW = measureText(mag, magPixel);
    float reserveW = measureText(reserve, reservePixel);
    float x = right - magW - 8.0f * ui - reserveW;

    float magR = 0.94f, magG = 0.96f, magB = 0.92f;
    if (ws->getCurrentAmmo() == 0) {
        magR = 1.0f; magG = 0.30f; magB = 0.24f;
    } else if (ws->getCurrentAmmo() <= ws->getMaxAmmo() / 4) {
        magR = 1.0f; magG = 0.74f; magB = 0.28f;
    }

    drawText(x, baseY, mag, magPixel, magR, magG, magB, 0.96f);
    drawText(x + magW + 8.0f * ui, baseY + 4.0f * ui, reserve, reservePixel,
             0.78f, 0.78f, 0.74f, 0.8f);

    if (ws->isReloading()) {
        std::string label = "RELOADING";
        float labelPixel = 1.9f * ui;
        float labelW = measureText(label, labelPixel);
        drawText(right - labelW, baseY + 24.0f * ui, label, labelPixel,
                 1.0f, 0.72f, 0.25f, 0.95f);

        float barW = 130.0f * ui;
        float barH = 3.0f * ui;
        glColor4f(0.12f, 0.12f, 0.11f, 0.75f);
        glBegin(GL_QUADS);
        glVertex2f(right - barW, baseY + 16.0f * ui);
        glVertex2f(right, baseY + 16.0f * ui);
        glVertex2f(right, baseY + 16.0f * ui + barH);
        glVertex2f(right - barW, baseY + 16.0f * ui + barH);
        glEnd();

        glColor4f(1.0f, 0.78f, 0.28f, 0.9f);
        float fill = barW * ws->getReloadProgress();
        glBegin(GL_QUADS);
        glVertex2f(right - barW, baseY + 16.0f * ui);
        glVertex2f(right - barW + fill, baseY + 16.0f * ui);
        glVertex2f(right - barW + fill, baseY + 16.0f * ui + barH);
        glVertex2f(right - barW, baseY + 16.0f * ui + barH);
        glEnd();
    } else if (ws->getCurrentAmmo() == 0 && ws->getReserveAmmo() == 0) {
        std::string label = "NO AMMO";
        float labelPixel = 1.9f * ui;
        float labelW = measureText(label, labelPixel);
        drawText(right - labelW, baseY + 24.0f * ui, label, labelPixel,
                 1.0f, 0.30f, 0.24f, 0.95f);
    } else if (ws->getCurrentAmmo() == 0 && ws->getReserveAmmo() > 0) {
        float pulse = 0.55f + 0.45f * fabsf(sinf(static_cast<float>(glfwGetTime()) * 3.2f));
        std::string label = "PRESS R TO RELOAD";
        float labelPixel = 1.9f * ui;
        float labelW = measureText(label, labelPixel);
        drawText(right - labelW, baseY + 24.0f * ui, label, labelPixel,
                 1.0f, 0.74f, 0.28f, pulse);
    } else if (ws->getWeaponIndex() == 3 && ws->getScopeBlend() < 0.15f) {
        std::string label = "RMB TO SCOPE";
        float labelPixel = 1.6f * ui;
        float labelW = measureText(label, labelPixel);
        drawText(right - labelW, baseY + 24.0f * ui, label, labelPixel,
                 0.82f, 0.80f, 0.72f, 0.65f);
    }
}

void GameHUD::drawRoundInfo(float ui) {
    int w, h;
    glfwGetFramebufferSize(_game->getApp()->getWindow(), &w, &h);
    float cx = w / 2.0f;

    std::string timer = formatTime(_game->getTimeLeft());
    float timePixel = 3.0f * ui;
    float timeW = measureText(timer, timePixel);
    bool lowTime = _game->getTimeLeft() <= 20.0f;
    drawText(cx - timeW * 0.5f, h - 44.0f * ui, timer, timePixel,
             lowTime ? 1.0f : 0.94f,
             lowTime ? 0.28f : 0.92f,
             lowTime ? 0.22f : 0.86f, 0.95f);

    std::string line = "ROUND " + std::to_string(_game->getRound()) +
                       "    KILLS " + std::to_string(_game->getKillCount()) +
                       " / " + std::to_string(_game->getEnemyTotal());
    float small = 1.6f * ui;
    float lineW = measureText(line, small);
    drawText(cx - lineW * 0.5f, h - 64.0f * ui, line, small,
             0.82f, 0.80f, 0.74f, 0.72f);

    if (_game->isBombPlanted()) {
        std::string bomb = "BOMB  " + formatTime(_game->getBombTimeLeft());
        float bombPixel = 1.9f * ui;
        float bombW = measureText(bomb, bombPixel);
        bool urgent = _game->getBombTimeLeft() <= 10.0f;
        drawText(cx - bombW * 0.5f, h - 86.0f * ui, bomb, bombPixel,
                 urgent ? 1.0f : 1.0f,
                 urgent ? 0.28f : 0.80f,
                 urgent ? 0.22f : 0.30f, 0.95f);

        float defuse = _game->getDefuseProgress();
        if (defuse > 0.0f) {
            float pulse = 0.62f + 0.38f * fabsf(sinf(static_cast<float>(glfwGetTime()) * 8.5f));
            std::string warning = "BOMB BEING DEFUSED";
            float warnPixel = 1.75f * ui;
            float warnW = measureText(warning, warnPixel);
            drawText(cx - warnW * 0.5f, h - 111.0f * ui, warning, warnPixel,
                     1.0f, 0.30f, 0.22f, 0.95f * pulse);

            float barW = 280.0f * ui;
            float barH = 7.0f * ui;
            float bx = cx - barW * 0.5f;
            float by = h - 127.0f * ui;
            glColor4f(0.10f, 0.035f, 0.030f, 0.88f);
            glBegin(GL_QUADS);
            glVertex2f(bx, by); glVertex2f(bx + barW, by);
            glVertex2f(bx + barW, by + barH); glVertex2f(bx, by + barH);
            glEnd();
            glColor4f(0.95f, 0.22f, 0.16f, 0.95f);
            glBegin(GL_QUADS);
            glVertex2f(bx + 1.0f * ui, by + 1.0f * ui);
            glVertex2f(bx + barW * defuse - 1.0f * ui, by + 1.0f * ui);
            glVertex2f(bx + barW * defuse - 1.0f * ui, by + barH - 1.0f * ui);
            glVertex2f(bx + 1.0f * ui, by + barH - 1.0f * ui);
            glEnd();
        }
    } else {
        std::string objective = "PLANT C4 AT A/B (HOLD F) OR ELIMINATE";
        float objPixel = 1.5f * ui;
        float objW = measureText(objective, objPixel);
        drawText(cx - objW * 0.5f, h - 86.0f * ui, objective, objPixel,
                 0.80f, 0.77f, 0.68f, 0.72f);
    }
}

void GameHUD::drawRadar(float ui) {
    auto* player = _game->getPlayer();
    if (!player) return;

    int w, h;
    glfwGetFramebufferSize(_game->getApp()->getWindow(), &w, &h);

    float size = 150.0f * ui;
    float x = 22.0f * ui;
    float y = h - 22.0f * ui - size;
    float pad = 7.0f * ui;
    float inner = size - pad * 2.0f;

    // Panel
    glColor4f(0.015f, 0.020f, 0.018f, 0.86f);
    glBegin(GL_QUADS);
    glVertex2f(x, y); glVertex2f(x + size, y);
    glVertex2f(x + size, y + size); glVertex2f(x, y + size);
    glEnd();

    glColor4f(0.78f, 0.72f, 0.60f, 0.78f);
    glLineWidth(1.5f * ui);
    glBegin(GL_LINE_LOOP);
    glVertex2f(x, y); glVertex2f(x + size, y);
    glVertex2f(x + size, y + size); glVertex2f(x, y + size);
    glEnd();

    auto mapX = [&](float wx) { return x + pad + (wx + 30.0f) / 60.0f * inner; };
    auto mapY = [&](float wz) { return y + pad + (30.0f - wz) / 60.0f * inner; };

    // Architecture, crates, barrels
    for (const auto& wall : _game->getWalls()) {
        if (wall.aabb.min.y > 2.0f) continue;   // elevated door lintels
        if (wall.isBarrel) {
            glColor4f(0.55f, 0.55f, 0.48f, 0.70f);
            float px = mapX(wall.position.x);
            float py = mapY(wall.position.z);
            float r = 1.6f * ui;
            glBegin(GL_QUADS);
            glVertex2f(px - r, py - r); glVertex2f(px + r, py - r);
            glVertex2f(px + r, py + r); glVertex2f(px - r, py + r);
            glEnd();
            continue;
        }

        if (wall.isCrate) {
            glColor4f(0.68f, 0.52f, 0.32f, 0.72f);
        } else if (wall.isSandbag) {
            glColor4f(0.62f, 0.56f, 0.42f, 0.68f);
        } else {
            glColor4f(0.88f, 0.83f, 0.72f, 0.62f);
        }

        float x0 = mapX(wall.aabb.min.x);
        float x1 = mapX(wall.aabb.max.x);
        float y0 = mapY(wall.aabb.max.z);
        float y1 = mapY(wall.aabb.min.z);
        glBegin(GL_QUADS);
        glVertex2f(x0, y0); glVertex2f(x1, y0);
        glVertex2f(x1, y1); glVertex2f(x0, y1);
        glEnd();
    }

    // A / B site markers
    float markPixel = 1.9f * ui;
    {
        std::string a = "A";
        float aw = measureText(a, markPixel);
        drawText(mapX(-24) - aw * 0.5f, mapY(-26) - markPixel * 3.0f,
                 a, markPixel, 1.0f, 0.42f, 0.32f, 0.9f, false);
        std::string b = "B";
        float bw = measureText(b, markPixel);
        drawText(mapX(24) - bw * 0.5f, mapY(-26) - markPixel * 3.0f,
                 b, markPixel, 0.35f, 0.60f, 1.0f, 0.9f, false);
    }

    // Engaged enemies
    for (auto* enemy : _game->getEnemies()) {
        if (enemy->isDead() || !enemy->isAlerted()) continue;
        float px = mapX(enemy->getPosition().x);
        float py = mapY(enemy->getPosition().z);
        float r = 2.1f * ui;
        glColor4f(1.0f, 0.22f, 0.18f, 0.95f);
        glBegin(GL_QUADS);
        glVertex2f(px - r, py - r); glVertex2f(px + r, py - r);
        glVertex2f(px + r, py + r); glVertex2f(px - r, py + r);
        glEnd();
    }

    // Planted C4 marker
    if (_game->isBombPlanted()) {
        float px = mapX(_game->getBombPosition().x);
        float py = mapY(_game->getBombPosition().z);
        float r = 2.8f * ui;
        glColor4f(1.0f, 0.35f, 0.12f, 0.95f);
        glBegin(GL_QUADS);
        glVertex2f(px - r, py - r); glVertex2f(px + r, py - r);
        glVertex2f(px + r, py + r); glVertex2f(px - r, py + r);
        glEnd();
    }

    // Player arrow
    glm::vec3 f = player->getForward();
    glm::vec2 dir(f.x, -f.z);
    if (glm::length(dir) > 0.001f) dir = glm::normalize(dir);
    glm::vec2 perp(-dir.y, dir.x);
    float px = mapX(player->getPosition().x);
    float py = mapY(player->getPosition().z);
    float arrow = 6.5f * ui;
    glm::vec2 tip = glm::vec2(px, py) + dir * arrow;
    glm::vec2 b1 = glm::vec2(px, py) - dir * (arrow * 0.45f) + perp * (arrow * 0.55f);
    glm::vec2 b2 = glm::vec2(px, py) - dir * (arrow * 0.45f) - perp * (arrow * 0.55f);
    glColor4f(0.92f, 0.95f, 0.88f, 0.95f);
    glBegin(GL_TRIANGLES);
    glVertex2f(tip.x, tip.y);
    glVertex2f(b1.x, b1.y);
    glVertex2f(b2.x, b2.y);
    glEnd();
}

void GameHUD::drawScopeOverlay(float ui) {
    auto* ws = _game->getWeaponSystem();
    if (!ws) return;
    float blend = ws->getScopeBlend();
    if (blend < 0.02f) return;

    int w, h;
    glfwGetFramebufferSize(_game->getApp()->getWindow(), &w, &h);
    float cx = w / 2.0f;
    float cy = h / 2.0f;
    float radius = std::min(w, h) * 0.43f;
    float alpha = 0.96f * blend;

    GLint stencilBits = 0;
    glGetIntegerv(GL_STENCIL_BITS, &stencilBits);

    if (stencilBits > 0) {
        glClearStencil(0);
        glClear(GL_STENCIL_BUFFER_BIT);
        glEnable(GL_STENCIL_TEST);
        glStencilMask(0xFF);
        glStencilFunc(GL_ALWAYS, 1, 0xFF);
        glStencilOp(GL_REPLACE, GL_REPLACE, GL_REPLACE);
        glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);

        glBegin(GL_TRIANGLE_FAN);
        glVertex2f(cx, cy);
        for (int i = 0; i <= 64; i++) {
            float a = static_cast<float>(i) / 64.0f * 6.2831853f;
            glVertex2f(cx + cosf(a) * radius, cy + sinf(a) * radius);
        }
        glEnd();

        glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
        glStencilFunc(GL_NOTEQUAL, 1, 0xFF);
        glStencilOp(GL_KEEP, GL_KEEP, GL_KEEP);

        glColor4f(0.0f, 0.0f, 0.0f, alpha);
        glBegin(GL_QUADS);
        glVertex2f(0, 0); glVertex2f(w, 0);
        glVertex2f(w, h); glVertex2f(0, h);
        glEnd();

        glDisable(GL_STENCIL_TEST);
        glStencilMask(0xFF);

        // Scope ring
        glColor4f(0.0f, 0.0f, 0.0f, 0.85f * blend);
        glLineWidth(3.0f * ui);
        glBegin(GL_LINE_LOOP);
        for (int i = 0; i < 64; i++) {
            float a = static_cast<float>(i) / 64.0f * 6.2831853f;
            glVertex2f(cx + cosf(a) * radius, cy + sinf(a) * radius);
        }
        glEnd();
    } else {
        // Fallback square scope mask when no stencil buffer is available.
        glColor4f(0.0f, 0.0f, 0.0f, alpha);
        float hx = radius;
        float hy = radius;
        glBegin(GL_QUADS);
        glVertex2f(0, 0); glVertex2f(cx - hx, 0);
        glVertex2f(cx - hx, h); glVertex2f(0, h);
        glVertex2f(cx + hx, 0); glVertex2f(w, 0);
        glVertex2f(w, h); glVertex2f(cx + hx, h);
        glVertex2f(cx - hx, cy - hy); glVertex2f(cx + hx, cy - hy);
        glVertex2f(cx + hx, h); glVertex2f(cx - hx, h);
        glVertex2f(cx - hx, 0); glVertex2f(cx + hx, 0);
        glVertex2f(cx + hx, cy + hy); glVertex2f(cx - hx, cy + hy);
        glEnd();
    }

    // Reticle
    float tick = radius * 0.7f;
    glColor4f(0.0f, 0.0f, 0.0f, 0.92f * blend);
    glLineWidth(1.5f * ui);
    glBegin(GL_LINES);
    glVertex2f(cx, cy - radius); glVertex2f(cx, cy + radius);
    glVertex2f(cx - radius, cy); glVertex2f(cx + radius, cy);
    // Mil-dot ticks
    glVertex2f(cx - tick * 0.33f, cy - 3.0f * ui);
    glVertex2f(cx - tick * 0.33f, cy + 3.0f * ui);
    glVertex2f(cx + tick * 0.33f, cy - 3.0f * ui);
    glVertex2f(cx + tick * 0.33f, cy + 3.0f * ui);
    glVertex2f(cx - 3.0f * ui, cy - tick * 0.33f);
    glVertex2f(cx + 3.0f * ui, cy - tick * 0.33f);
    glVertex2f(cx - 3.0f * ui, cy + tick * 0.33f);
    glVertex2f(cx + 3.0f * ui, cy + tick * 0.33f);
    glEnd();

    glColor4f(0.0f, 0.0f, 0.0f, 0.95f * blend);
    glBegin(GL_QUADS);
    glVertex2f(cx - 1.5f * ui, cy - 1.5f * ui);
    glVertex2f(cx + 1.5f * ui, cy - 1.5f * ui);
    glVertex2f(cx + 1.5f * ui, cy + 1.5f * ui);
    glVertex2f(cx - 1.5f * ui, cy + 1.5f * ui);
    glEnd();
}

void GameHUD::drawStartHint(float ui) {
    if (_game->getPlayer()->isDead()) return;
    if (_game->getRound() != 1 || _startHintTimer > 9.0f) return;

    int w, h;
    glfwGetFramebufferSize(_game->getApp()->getWindow(), &w, &h);
    float cx = w / 2.0f;
    float alpha = std::min(1.0f, _startHintTimer / 0.6f) *
                  std::min(1.0f, (9.0f - _startHintTimer) / 1.5f);

    std::string weaponLine = _game->getWeaponSystem()->getLoadoutSummary() + "   SHIFT WALK   H FLASH   V SMOKE";
    std::string lines[3] = {
        "WASD MOVE     LMB FIRE     R RELOAD",
        weaponLine,
        "ELIMINATE 7 TERRORISTS OR PLANT C4 AT A/B (HOLD F)"
    };
    float pixel = 1.55f * ui;
    float lineH = 15.0f * ui;
    float maxW = 0.0f;
    for (const auto& l : lines) maxW = std::max(maxW, measureText(l, pixel));
    float panelW = maxW + 22.0f * ui;
    float panelH = lineH * 3.0f + 14.0f * ui;
    float panelX = cx - panelW * 0.5f;
    float panelY = 104.0f * ui;

    glColor4f(0.04f, 0.04f, 0.035f, 0.52f * alpha);
    glBegin(GL_QUADS);
    glVertex2f(panelX, panelY); glVertex2f(panelX + panelW, panelY);
    glVertex2f(panelX + panelW, panelY + panelH); glVertex2f(panelX, panelY + panelH);
    glEnd();

    for (int i = 0; i < 3; i++) {
        float lw = measureText(lines[i], pixel);
        drawText(cx - lw * 0.5f, panelY + panelH - lineH * (i + 1) + 3.0f * ui,
                 lines[i], pixel,
                 i == 2 ? 1.0f : 0.88f,
                 i == 2 ? 0.82f : 0.86f,
                 i == 2 ? 0.34f : 0.82f,
                 alpha);
    }
}

void GameHUD::drawStartMenu(float ui) {
    auto* window = _game->getApp()->getWindow();
    int w, h;
    glfwGetFramebufferSize(window, &w, &h);
    float cx = w * 0.5f;
    int focus = _game->getMenuFocus();
    int hover = _game->getMenuHover();
    const OperatorInfo& op = _game->getOperatorInfo(_game->getSelectedOperatorIndex());
    glm::vec3 accent = op.accent;
    StartMenuLayout layout = computeStartMenuLayout(w, h, ui);

    auto quad = [&](float x, float y, float qw, float qh,
                    float r, float g, float b, float a) {
        glColor4f(r, g, b, a);
        glBegin(GL_QUADS);
        glVertex2f(x, y);
        glVertex2f(x + qw, y);
        glVertex2f(x + qw, y + qh);
        glVertex2f(x, y + qh);
        glEnd();
    };

    auto border = [&](float x, float y, float qw, float qh, float t,
                      float r, float g, float b, float a) {
        quad(x, y, qw, t, r, g, b, a);
        quad(x, y + qh - t, qw, t, r, g, b, a);
        quad(x, y, t, qh, r, g, b, a);
        quad(x + qw - t, y, t, qh, r, g, b, a);
    };

    // Dim the live map behind the front-end so the selection cards stay readable.
    const int shadeBands = 18;
    glBegin(GL_QUADS);
    for (int i = 0; i < shadeBands; i++) {
        float t0 = static_cast<float>(i) / shadeBands;
        float t1 = static_cast<float>(i + 1) / shadeBands;
        float y0 = h * (1.0f - t1);
        float y1 = h * (1.0f - t0);
        float a0 = 0.60f + 0.18f * t0;
        float a1 = 0.60f + 0.18f * t1;
        glColor4f(0.015f, 0.020f, 0.022f, a0);
        glVertex2f(0, y0); glVertex2f(w, y0);
        glColor4f(0.035f, 0.032f, 0.028f, a1);
        glVertex2f(w, y1); glVertex2f(0, y1);
    }
    glEnd();

    drawText(layout.rowX, h - 28.0f * ui, "CS3D // FRONTLINE SIMULATION", 1.4f * ui,
             0.66f, 0.64f, 0.58f, 0.75f);
    std::string fullscreen = "F11 FULLSCREEN";
    float fsW = measureText(fullscreen, 1.4f * ui);
    drawText(layout.rowX + layout.rowW - fsW, h - 28.0f * ui, fullscreen, 1.4f * ui,
             0.66f, 0.64f, 0.58f, 0.75f);

    std::string title = "CS3D";
    float titlePixel = 9.5f * ui;
    float titleW = measureText(title, titlePixel);
    drawText(cx - titleW * 0.5f, h - 91.0f * ui, title, titlePixel,
             0.96f, 0.94f, 0.88f, 0.98f);

    std::string subtitle = "SELECT YOUR KIT, OPERATOR AND SCENE";
    float subPixel = 1.65f * ui;
    float subW = measureText(subtitle, subPixel);
    drawText(cx - subW * 0.5f, h - 122.0f * ui, subtitle, subPixel,
             0.72f, 0.70f, 0.62f, 0.88f);

    quad(layout.rowX, h - 143.0f * ui, layout.rowW, 1.5f * ui,
         accent.r, accent.g, accent.b, 0.55f);

    const char* labels[3] = {"LOADOUT", "OPERATOR", "SCENE"};
    for (int row = 0; row < 3; row++) {
        int selected = row == 0 ? _game->getSelectedLoadoutIndex()
                    : row == 1 ? _game->getSelectedOperatorIndex()
                               : _game->getSelectedSceneIndex();
        float labelY = layout.rowBottom[row] + layout.cardH + 17.0f * ui;
        bool focused = focus == row;
        char labelBuf[32];
        snprintf(labelBuf, sizeof(labelBuf), "%02d // %s", row + 1, labels[row]);
        drawText(layout.rowX, labelY, labelBuf, 1.8f * ui,
                 focused ? accent.r : 0.74f,
                 focused ? accent.g : 0.72f,
                 focused ? accent.b : 0.66f,
                 focused ? 0.96f : 0.82f);
        if (focused) {
            quad(layout.rowX - 12.0f * ui, labelY - 2.0f * ui, 4.0f * ui,
                 17.0f * ui, accent.r, accent.g, accent.b, 0.95f);
        }

        std::string active;
        if (row == 0) active = _game->getLoadoutInfo(selected).weapon;
        else if (row == 1) active = _game->getOperatorInfo(selected).name;
        else active = _game->getSceneInfo(selected).name;
        float activeW = measureText(active, 1.35f * ui);
        drawText(layout.rowX + layout.rowW - activeW, labelY, active, 1.35f * ui,
                 0.72f, 0.70f, 0.64f, 0.72f);

        int count = startMenuCardCount(row);
        float cardW = startMenuCardWidth(layout, row);
        float cardY = layout.rowBottom[row];
        for (int i = 0; i < count; i++) {
            float cardX = layout.rowX + i * (cardW + layout.gap);
            bool isSelected = selected == i;
            bool isHover = hover == row * 10 + i;
            float bgR = isSelected ? 0.075f : 0.025f;
            float bgG = isSelected ? 0.072f : 0.028f;
            float bgB = isSelected ? 0.060f : 0.028f;
            quad(cardX, cardY, cardW, layout.cardH, bgR, bgG, bgB, isSelected ? 0.92f : 0.82f);

            if (row == 2) {
                const SceneInfo& scene = _game->getSceneInfo(i);
                for (int band = 0; band < 8; band++) {
                    float t0 = static_cast<float>(band) / 8.0f;
                    float t1 = static_cast<float>(band + 1) / 8.0f;
                    glm::vec3 c0 = glm::mix(scene.skyHorizon, scene.skyTop,
                                            std::min(1.0f, t0 * 1.25f));
                    glm::vec3 c1 = glm::mix(scene.skyHorizon, scene.skyTop,
                                            std::min(1.0f, t1 * 1.25f));
                    quad(cardX, cardY + layout.cardH * t0, cardW,
                         layout.cardH * (t1 - t0), c0.r, c0.g, c0.b, 0.72f);
                }
                float orbX = cardX + cardW * scene.orbX;
                float orbY = cardY + layout.cardH * scene.orbY;
                float orbR = 9.0f * ui;
                glColor4f(scene.orbColor.r, scene.orbColor.g, scene.orbColor.b, 0.70f);
                glBegin(GL_TRIANGLE_FAN);
                glVertex2f(orbX, orbY);
                for (int k = 0; k <= 20; k++) {
                    float a = static_cast<float>(k) / 20.0f * 2.0f * M_PI;
                    glVertex2f(orbX + cosf(a) * orbR, orbY + sinf(a) * orbR);
                }
                glEnd();
                quad(cardX, cardY, cardW, layout.cardH * 0.45f,
                     0.015f, 0.020f, 0.022f, 0.72f);
            }

            if (isSelected) {
                border(cardX, cardY, cardW, layout.cardH, 2.0f * ui,
                       accent.r, accent.g, accent.b, 0.95f);
            } else if (isHover) {
                border(cardX, cardY, cardW, layout.cardH, 1.5f * ui,
                       accent.r, accent.g, accent.b, 0.55f);
            } else {
                border(cardX, cardY, cardW, layout.cardH, 1.0f * ui,
                       0.76f, 0.72f, 0.60f, 0.18f);
            }

            if (row == 0) {
                const LoadoutInfo& kit = _game->getLoadoutInfo(i);
                drawText(cardX + 12.0f * ui, cardY + layout.cardH - 22.0f * ui,
                         kit.name, 1.8f * ui,
                         isSelected ? accent.r : 0.86f,
                         isSelected ? accent.g : 0.84f,
                         isSelected ? accent.b : 0.76f, 0.94f);
                drawText(cardX + 12.0f * ui, cardY + layout.cardH - 40.0f * ui,
                         kit.weapon, 1.45f * ui, 0.92f, 0.90f, 0.83f, 0.90f);
                drawText(cardX + 12.0f * ui, cardY + layout.cardH - 55.0f * ui,
                         kit.role, 1.15f * ui, 0.64f, 0.62f, 0.56f, 0.78f);
                char spec[64];
                snprintf(spec, sizeof(spec), "FRAG %d  FLASH %d  SMOKE %d",
                         kit.grenades, kit.flashes, kit.smokes);
                drawText(cardX + 12.0f * ui, cardY + 20.0f * ui, spec, 1.0f * ui,
                         0.63f, 0.68f, 0.60f, 0.80f);
                char armorSpec[32];
                snprintf(armorSpec, sizeof(armorSpec), "ARMOR %d", kit.armor);
                drawText(cardX + 12.0f * ui, cardY + 8.0f * ui, armorSpec, 1.0f * ui,
                         0.58f, 0.62f, 0.58f, 0.72f);

                float ix = cardX + cardW * 0.70f;
                float iy = cardY + 40.0f * ui;
                auto bar = [&](float bx, float by, float bw, float bh,
                               float a = 0.75f) {
                    glColor4f(isSelected ? accent.r : 0.62f,
                              isSelected ? accent.g : 0.62f,
                              isSelected ? accent.b : 0.58f, a);
                    glBegin(GL_QUADS);
                    glVertex2f(bx, by); glVertex2f(bx + bw, by);
                    glVertex2f(bx + bw, by + bh); glVertex2f(bx, by + bh);
                    glEnd();
                };
                if (kit.primaryIndex == 1) {
                    bar(ix - 28.0f * ui, iy, 44.0f * ui, 7.0f * ui);
                    bar(ix + 16.0f * ui, iy + 1.0f * ui, 16.0f * ui, 4.0f * ui);
                    bar(ix - 24.0f * ui, iy - 8.0f * ui, 7.0f * ui, 10.0f * ui);
                    bar(ix - 12.0f * ui, iy - 14.0f * ui, 6.0f * ui, 14.0f * ui);
                    bar(ix + 2.0f * ui, iy - 10.0f * ui, 7.0f * ui, 10.0f * ui);
                } else if (kit.primaryIndex == 2) {
                    bar(ix - 30.0f * ui, iy, 48.0f * ui, 5.0f * ui);
                    bar(ix + 18.0f * ui, iy + 1.0f * ui, 16.0f * ui, 3.0f * ui);
                    bar(ix - 30.0f * ui, iy - 7.0f * ui, 14.0f * ui, 7.0f * ui);
                    bar(ix - 12.0f * ui, iy - 5.0f * ui, 13.0f * ui, 5.0f * ui);
                } else if (kit.primaryIndex == 3) {
                    bar(ix - 34.0f * ui, iy, 58.0f * ui, 4.0f * ui);
                    bar(ix - 8.0f * ui, iy + 7.0f * ui, 15.0f * ui, 7.0f * ui);
                    bar(ix + 24.0f * ui, iy + 1.0f * ui, 18.0f * ui, 2.0f * ui);
                    bar(ix - 28.0f * ui, iy - 9.0f * ui, 10.0f * ui, 9.0f * ui);
                } else {
                    bar(ix - 26.0f * ui, iy, 38.0f * ui, 7.0f * ui);
                    bar(ix + 12.0f * ui, iy + 1.0f * ui, 12.0f * ui, 4.0f * ui);
                    bar(ix - 8.0f * ui, iy - 15.0f * ui, 7.0f * ui, 15.0f * ui);
                    bar(ix - 20.0f * ui, iy - 7.0f * ui, 6.0f * ui, 7.0f * ui);
                }
            } else if (row == 1) {
                const OperatorInfo& operatorInfo = _game->getOperatorInfo(i);
                drawText(cardX + 12.0f * ui, cardY + layout.cardH - 22.0f * ui,
                         operatorInfo.name, 1.8f * ui,
                         isSelected ? operatorInfo.accent.r : 0.86f,
                         isSelected ? operatorInfo.accent.g : 0.84f,
                         isSelected ? operatorInfo.accent.b : 0.76f, 0.94f);
                drawText(cardX + 12.0f * ui, cardY + layout.cardH - 40.0f * ui,
                         operatorInfo.role, 1.2f * ui, 0.68f, 0.66f, 0.59f, 0.82f);

                char stats[48];
                snprintf(stats, sizeof(stats), "%d HP  /  %d SPD",
                         operatorInfo.maxHealth, operatorInfo.speedPercent);
                drawText(cardX + 12.0f * ui, cardY + 12.0f * ui, stats, 1.2f * ui,
                         0.70f, 0.74f, 0.70f, 0.84f);

                float px = cardX + cardW * 0.74f;
                float py = cardY + 27.0f * ui;
                quad(px - 29.0f * ui, py, 42.0f * ui, 18.0f * ui,
                     operatorInfo.accent.r * 0.45f,
                     operatorInfo.accent.g * 0.45f,
                     operatorInfo.accent.b * 0.45f, 0.90f);
                quad(px - 16.0f * ui, py + 14.0f * ui, 28.0f * ui, 16.0f * ui,
                     operatorInfo.accent.r * 0.65f,
                     operatorInfo.accent.g * 0.65f,
                     operatorInfo.accent.b * 0.65f, 0.90f);
                quad(px - 12.0f * ui, py + 24.0f * ui, 20.0f * ui, 5.0f * ui,
                     0.03f, 0.035f, 0.032f, 0.92f);
                quad(px - 4.0f * ui, py + 34.0f * ui, 8.0f * ui, 7.0f * ui,
                     operatorInfo.accent.r, operatorInfo.accent.g,
                     operatorInfo.accent.b, 0.80f);
            } else {
                const SceneInfo& scene = _game->getSceneInfo(i);
                drawText(cardX + 12.0f * ui, cardY + layout.cardH - 21.0f * ui,
                         scene.name, 1.75f * ui, 0.96f, 0.94f, 0.88f, 0.96f);
                drawText(cardX + 12.0f * ui, cardY + 12.0f * ui,
                         scene.tagline, 1.05f * ui, 0.82f, 0.80f, 0.72f, 0.90f);
            }

            if (isSelected) {
                drawText(cardX + cardW - 8.0f * ui, cardY + layout.cardH - 9.0f * ui,
                         "OK", 0.95f * ui, accent.r, accent.g, accent.b, 0.90f);
            }
        }
    }

    bool deployActive = focus == 3 || hover == 30;
    float dx = layout.deployX;
    float dy = layout.deployY;
    quad(dx, dy, layout.deployW, layout.deployH,
         deployActive ? accent.r * 0.82f : 0.045f,
         deployActive ? accent.g * 0.82f : 0.050f,
         deployActive ? accent.b * 0.82f : 0.045f,
         0.95f);
    border(dx, dy, layout.deployW, layout.deployH, 1.8f * ui,
           accent.r, accent.g, accent.b, deployActive ? 0.98f : 0.48f);

    std::string deploy = "DEPLOY";
    float deployPixel = 3.0f * ui;
    float deployW = measureText(deploy, deployPixel);
    drawText(cx - deployW * 0.5f, dy + 19.0f * ui, deploy, deployPixel,
             deployActive ? 0.035f : 0.92f,
             deployActive ? 0.035f : 0.90f,
             deployActive ? 0.030f : 0.84f, 0.98f);

    std::string helper = "CLICK A CARD OR USE ARROWS  /  ENTER DEPLOY  /  ESC QUIT";
    float helperPixel = 1.15f * ui;
    float helperW = measureText(helper, helperPixel);
    drawText(cx - helperW * 0.5f, 5.0f * ui, helper, helperPixel,
             0.62f, 0.60f, 0.54f, 0.72f);
}

void GameHUD::drawPauseMenu(float ui) {
    int w, h;
    glfwGetFramebufferSize(_game->getApp()->getWindow(), &w, &h);
    float cx = w / 2.0f;
    float cy = h / 2.0f;

    glColor4f(0.02f, 0.025f, 0.020f, 0.68f);
    glBegin(GL_QUADS);
    glVertex2f(0, 0); glVertex2f(w, 0);
    glVertex2f(w, h); glVertex2f(0, h);
    glEnd();

    std::string title = "PAUSED";
    float titlePixel = 7.0f * ui;
    float titleW = measureText(title, titlePixel);
    drawText(cx - titleW * 0.5f, cy + 150.0f * ui, title, titlePixel,
             0.94f, 0.92f, 0.86f, 0.96f);

    std::string sub = "ROUND " + std::to_string(_game->getRound()) +
                      "    TIME " + formatTime(_game->getTimeLeft());
    float subPixel = 1.7f * ui;
    float subW = measureText(sub, subPixel);
    drawText(cx - subW * 0.5f, cy + 122.0f * ui, sub, subPixel,
             0.75f, 0.73f, 0.67f, 0.85f);

    std::string weaponLine = _game->getWeaponSystem()->getLoadoutSummary() + "     TAB SCOREBOARD";
    std::string lines[6] = {
        "WASD MOVE       LMB FIRE",
        "SHIFT WALK      CTRL CROUCH",
        "SPACE JUMP      R RELOAD      G FRAG      H FLASH      V SMOKE",
        weaponLine,
        "F11 FULLSCREEN     N MAIN MENU     Q QUIT",
        "R RESTART ROUND     ESC RESUME"
    };
    float pixel = 1.8f * ui;
    float lineH = 19.0f * ui;
    for (int i = 0; i < 6; i++) {
        float lw = measureText(lines[i], pixel);
        float alpha = (i >= 4) ? 0.95f : 0.82f;
        float r = (i == 4) ? 1.0f : 0.88f;
        float g = (i == 4) ? 0.78f : 0.86f;
        float b = (i == 4) ? 0.30f : 0.82f;
        drawText(cx - lw * 0.5f, cy + 72.0f * ui - i * lineH,
                 lines[i], pixel, r, g, b, alpha);
    }

    char volBuf[72];
    if (_game->isMuted()) {
        snprintf(volBuf, sizeof(volBuf), "M UNMUTE     VOLUME %d   (MUTED)",
                 static_cast<int>(std::round(_game->getMasterVolume() * 100.0f)));
    } else {
        snprintf(volBuf, sizeof(volBuf), "M MUTE     - / + VOLUME   %d",
                 static_cast<int>(std::round(_game->getMasterVolume() * 100.0f)));
    }
    std::string volLine = volBuf;
    float volPixel = 1.6f * ui;
    float volW = measureText(volLine, volPixel);
    drawText(cx - volW * 0.5f, cy - 40.0f * ui, volLine, volPixel,
             0.86f, 0.83f, 0.74f, 0.9f);

    std::string colorLine = std::string("C CROSSHAIR COLOR   ") + _game->getCrosshairColorName();
    float colorPixel = 1.6f * ui;
    float colorW = measureText(colorLine, colorPixel);
    drawText(cx - colorW * 0.5f, cy - 57.0f * ui, colorLine, colorPixel,
             0.86f, 0.83f, 0.74f, 0.9f);

    char sensBuf[64];
    snprintf(sensBuf, sizeof(sensBuf), "MOUSE SENSITIVITY   %d",
             static_cast<int>(std::round(_game->getSensitivity() * 100.0f)));
    std::string sens = sensBuf;
    float sensPixel = 1.6f * ui;
    float sensW = measureText(sens, sensPixel);
    drawText(cx - sensW * 0.5f, cy - 74.0f * ui, sens, sensPixel,
             0.90f, 0.88f, 0.80f, 0.9f);

    std::string adjust = "[  ] ADJUST SENSITIVITY";
    float adjPixel = 1.5f * ui;
    float adjW = measureText(adjust, adjPixel);
    drawText(cx - adjW * 0.5f, cy - 92.0f * ui, adjust, adjPixel,
             0.70f, 0.69f, 0.63f, 0.8f);
}

void GameHUD::drawPlantPrompt(float ui) {
    auto* player = _game->getPlayer();
    if (!player || player->isDead() || _game->isBombPlanted()) return;

    int site = _game->getBombSite();
    if (site == 0) return;

    int w, h;
    glfwGetFramebufferSize(_game->getApp()->getWindow(), &w, &h);
    float cx = w / 2.0f;

    std::string siteName = (site == 1) ? "A SITE" : "B SITE";
    std::string label = "HOLD F TO PLANT C4 AT " + siteName;
    float pixel = 1.9f * ui;
    float labelW = measureText(label, pixel);
    float panelW = std::max(labelW + 30.0f * ui, 340.0f * ui);
    float panelH = 48.0f * ui;
    float px = cx - panelW * 0.5f;
    float py = 214.0f * ui;

    glColor4f(0.035f, 0.040f, 0.034f, 0.62f);
    glBegin(GL_QUADS);
    glVertex2f(px, py); glVertex2f(px + panelW, py);
    glVertex2f(px + panelW, py + panelH); glVertex2f(px, py + panelH);
    glEnd();

    drawText(cx - labelW * 0.5f, py + 27.0f * ui, label, pixel,
             0.94f, 0.90f, 0.80f, 0.92f);

    float progress = _game->getPlantProgress();
    float barW = 250.0f * ui;
    float barH = 5.0f * ui;
    float bx = cx - barW * 0.5f;
    float by = py + 11.0f * ui;

    glColor4f(0.12f, 0.12f, 0.11f, 0.8f);
    glBegin(GL_QUADS);
    glVertex2f(bx, by); glVertex2f(bx + barW, by);
    glVertex2f(bx + barW, by + barH); glVertex2f(bx, by + barH);
    glEnd();

    if (progress > 0.0f) {
        glColor4f(1.0f, 0.72f, 0.24f, 0.95f);
        glBegin(GL_QUADS);
        glVertex2f(bx, by); glVertex2f(bx + barW * progress, by);
        glVertex2f(bx + barW * progress, by + barH);
        glVertex2f(bx, by + barH);
        glEnd();
    }
}

void GameHUD::drawKillFeed(float ui) {
    int w, h;
    glfwGetFramebufferSize(_game->getApp()->getWindow(), &w, &h);
    float right = w - 24.0f * ui;
    float baseY = h - 92.0f * ui;
    float pixel = 1.9f * ui;

    int shown = std::min(static_cast<int>(_feed.size()), 5);
    for (int i = 0; i < shown; i++) {
        const auto& entry = _feed[i];
        float alpha = 1.0f;
        if (entry.timer > entry.lifetime - 0.5f) {
            alpha = (entry.lifetime - entry.timer) / 0.5f;
        }

        float tw = measureText(entry.text, pixel);
        float y = baseY - i * 28.0f * ui;

        glColor4f(0.05f, 0.05f, 0.045f, 0.55f * alpha);
        glBegin(GL_QUADS);
        glVertex2f(right - tw - 14.0f * ui, y - 6.0f * ui);
        glVertex2f(right + 6.0f * ui, y - 6.0f * ui);
        glVertex2f(right + 6.0f * ui, y + 17.0f * ui);
        glVertex2f(right - tw - 14.0f * ui, y + 17.0f * ui);
        glEnd();

        glColor4f(entry.headshot ? 1.0f : 0.85f,
                  entry.headshot ? 0.78f : 0.85f,
                  entry.headshot ? 0.25f : 0.82f, 0.95f * alpha);
        glBegin(GL_QUADS);
        glVertex2f(right - tw - 9.0f * ui, y - 2.0f * ui);
        glVertex2f(right - tw - 6.0f * ui, y - 2.0f * ui);
        glVertex2f(right - tw - 6.0f * ui, y + 13.0f * ui);
        glVertex2f(right - tw - 9.0f * ui, y + 13.0f * ui);
        glEnd();

        if (entry.headshot) {
            drawText(right - tw, y, entry.text, pixel, 1.0f, 0.84f, 0.35f, 0.95f * alpha);
        } else {
            drawText(right - tw, y, entry.text, pixel, 0.90f, 0.90f, 0.86f, 0.92f * alpha);
        }
    }
}

void GameHUD::drawDamageIndicator(float ui) {
    auto* player = _game->getPlayer();
    if (!player || player->isDead()) return;
    float timer = player->getDamageDirTimer();
    if (timer <= 0.01f) return;

    glm::vec3 dir = player->getLastDamageDir();
    glm::vec3 right = player->getRight();
    glm::vec3 forward = player->getForward();
    forward.y = 0;
    if (glm::length(forward) < 0.001f) return;
    forward = glm::normalize(forward);

    float rx = glm::dot(dir, right);
    float ry = glm::dot(dir, forward);
    glm::vec2 flat(rx, ry);
    if (glm::length(flat) < 0.001f) return;
    flat = glm::normalize(flat);

    int w, h;
    glfwGetFramebufferSize(_game->getApp()->getWindow(), &w, &h);
    float cx = w / 2.0f;
    float cy = h / 2.0f;
    float radius = 92.0f * ui;
    float alpha = std::min(1.0f, timer / 0.9f);

    glm::vec2 center(cx + flat.x * radius, cy + flat.y * radius);
    glm::vec2 perp(-flat.y, flat.x);
    glm::vec2 tip = center + flat * (9.0f * ui);
    glm::vec2 b1 = center - flat * (4.0f * ui) + perp * (6.0f * ui);
    glm::vec2 b2 = center - flat * (4.0f * ui) - perp * (6.0f * ui);

    glColor4f(1.0f, 0.14f, 0.09f, 0.9f * alpha);
    glBegin(GL_TRIANGLES);
    glVertex2f(tip.x, tip.y);
    glVertex2f(b1.x, b1.y);
    glVertex2f(b2.x, b2.y);
    glEnd();

    // A faint outer chevron makes the direction readable without covering the crosshair.
    glColor4f(1.0f, 0.14f, 0.09f, 0.35f * alpha);
    glBegin(GL_LINES);
    glVertex2f(center.x + perp.x * 10.0f * ui, center.y + perp.y * 10.0f * ui);
    glVertex2f(tip.x + perp.x * 7.0f * ui, tip.y + perp.y * 7.0f * ui);
    glVertex2f(center.x - perp.x * 10.0f * ui, center.y - perp.y * 10.0f * ui);
    glVertex2f(tip.x - perp.x * 7.0f * ui, tip.y - perp.y * 7.0f * ui);
    glEnd();
}

void GameHUD::drawFlashOverlay(float ui) {
    float alpha = _game->getFlashAlpha();
    if (alpha <= 0.001f) return;

    int w, h;
    glfwGetFramebufferSize(_game->getApp()->getWindow(), &w, &h);
    glColor4f(1.0f, 0.98f, 0.88f, std::min(0.94f, alpha));
    glBegin(GL_QUADS);
    glVertex2f(0, 0); glVertex2f(w, 0);
    glVertex2f(w, h); glVertex2f(0, h);
    glEnd();

    float ring = std::max(0.0f, alpha - 0.45f) * 0.5f;
    if (ring > 0.0f) {
        glColor4f(1.0f, 0.92f, 0.62f, ring);
        glBegin(GL_QUADS);
        float band = 50.0f * ui;
        glVertex2f(0, 0); glVertex2f(w, 0);
        glVertex2f(w, band); glVertex2f(0, band);
        glVertex2f(0, h - band); glVertex2f(w, h - band);
        glVertex2f(w, h); glVertex2f(0, h);
        glEnd();
    }
}

void GameHUD::drawSmokeOverlay(float ui) {
    float alpha = _game->getSmokeScreenAlpha();
    if (alpha <= 0.001f) return;

    int w, h;
    glfwGetFramebufferSize(_game->getApp()->getWindow(), &w, &h);
    glColor4f(0.46f, 0.49f, 0.46f, std::min(0.64f, alpha));
    glBegin(GL_QUADS);
    glVertex2f(0, 0); glVertex2f(w, 0);
    glVertex2f(w, h); glVertex2f(0, h);
    glEnd();
}

void GameHUD::drawDamageVignette(float ui) {    auto* player = _game->getPlayer();
    if (!player) return;
    float flash = player->getDamageFlash();
    if (flash <= 0.01f) return;

    int w, h;
    glfwGetFramebufferSize(_game->getApp()->getWindow(), &w, &h);

    float band = 110.0f * ui;
    float alpha = 0.34f * flash;

    glColor4f(0.65f, 0.02f, 0.02f, alpha);
    glBegin(GL_QUADS);
    // left
    glVertex2f(0, 0); glVertex2f(band, 0);
    glVertex2f(band, h); glVertex2f(0, h);
    // right
    glVertex2f(w - band, 0); glVertex2f(w, 0);
    glVertex2f(w, h); glVertex2f(w - band, h);
    // bottom
    glVertex2f(band, 0); glVertex2f(w - band, 0);
    glVertex2f(w - band, band); glVertex2f(band, band);
    // top
    glVertex2f(band, h - band); glVertex2f(w - band, h - band);
    glVertex2f(w - band, h); glVertex2f(band, h);
    glEnd();
}

void GameHUD::drawScoreboard(float ui) {
    int w, h;
    glfwGetFramebufferSize(_game->getApp()->getWindow(), &w, &h);
    float cx = w / 2.0f;
    float cy = h / 2.0f;

    float panelW = std::min(static_cast<float>(w) * 0.72f, 760.0f * ui);
    float panelH = 440.0f * ui;
    float px = cx - panelW * 0.5f;
    float py = cy - panelH * 0.5f;

    glColor4f(0.02f, 0.025f, 0.020f, 0.45f);
    glBegin(GL_QUADS);
    glVertex2f(0, 0); glVertex2f(w, 0);
    glVertex2f(w, h); glVertex2f(0, h);
    glEnd();

    glColor4f(0.035f, 0.045f, 0.040f, 0.93f);
    glBegin(GL_QUADS);
    glVertex2f(px, py); glVertex2f(px + panelW, py);
    glVertex2f(px + panelW, py + panelH); glVertex2f(px, py + panelH);
    glEnd();

    glColor4f(0.72f, 0.68f, 0.58f, 0.55f);
    glBegin(GL_LINE_LOOP);
    glVertex2f(px, py); glVertex2f(px + panelW, py);
    glVertex2f(px + panelW, py + panelH); glVertex2f(px, py + panelH);
    glEnd();

    std::string title = "SCOREBOARD";
    float titlePixel = 3.2f * ui;
    float titleW = measureText(title, titlePixel);
    drawText(cx - titleW * 0.5f, py + panelH - 62.0f * ui, title, titlePixel,
             0.94f, 0.92f, 0.86f, 0.96f);

    std::string sub = "ROUND " + std::to_string(_game->getRound()) +
                      "     TIME " + formatTime(_game->getTimeLeft());
    float subPixel = 1.6f * ui;
    float subW = measureText(sub, subPixel);
    drawText(cx - subW * 0.5f, py + panelH - 88.0f * ui, sub, subPixel,
             0.72f, 0.70f, 0.64f, 0.8f);

    glColor4f(0.75f, 0.70f, 0.58f, 0.35f);
    glBegin(GL_QUADS);
    glVertex2f(px + 28.0f * ui, py + panelH - 106.0f * ui);
    glVertex2f(px + panelW - 28.0f * ui, py + panelH - 106.0f * ui);
    glVertex2f(px + panelW - 28.0f * ui, py + panelH - 104.0f * ui);
    glVertex2f(px + 28.0f * ui, py + panelH - 104.0f * ui);
    glEnd();

    char accuracy[16];
    snprintf(accuracy, sizeof(accuracy), "%d%%",
             static_cast<int>(std::round(_game->getAccuracy())));
    char shots[24];
    snprintf(shots, sizeof(shots), "%d / %d", _game->getShotsHit(), _game->getShotsFired());
    std::string enemies = std::to_string(_game->getEnemiesAlive()) + " / " +
                          std::to_string(_game->getEnemyTotal());
    std::string deaths = std::to_string(_game->getDeathCount());

    const char* labels[6] = {
        "KILLS",
        "HEADSHOT KILLS",
        "DEATHS",
        "ACCURACY",
        "SHOTS HIT",
        "ENEMIES LEFT"
    };
    std::string values[6] = {
        std::to_string(_game->getKillCount()),
        std::to_string(_game->getHeadshotKillCount()),
        deaths,
        accuracy,
        shots,
        enemies
    };

    float rowPixel = 2.0f * ui;
    float rowH = 30.0f * ui;
    float rowY = py + panelH - 142.0f * ui;
    for (int i = 0; i < 6; i++) {
        float y = rowY - i * rowH;
        drawText(px + 40.0f * ui, y, labels[i], rowPixel,
                 0.82f, 0.80f, 0.74f, 0.9f);
        float vw = measureText(values[i], rowPixel);
        drawText(px + panelW - 40.0f * ui - vw, y, values[i], rowPixel,
                 0.96f, 0.94f, 0.88f, 0.95f);
    }

    std::string footer = "HOLD TAB TO VIEW";
    float footerPixel = 1.4f * ui;
    float footerW = measureText(footer, footerPixel);
    drawText(cx - footerW * 0.5f, py + 30.0f * ui, footer, footerPixel,
             0.65f, 0.64f, 0.58f, 0.7f);
}

void GameHUD::drawDeathScreen(float ui) {
    int w, h;
    glfwGetFramebufferSize(_game->getApp()->getWindow(), &w, &h);
    float cx = w / 2.0f;
    float cy = h / 2.0f;

    glColor4f(0.03f, 0.02f, 0.02f, 0.55f);
    glBegin(GL_QUADS);
    glVertex2f(0, 0); glVertex2f(w, 0);
    glVertex2f(w, h); glVertex2f(0, h);
    glEnd();

    std::string title = "YOU DIED";
    float titlePixel = 7.5f * ui;
    float titleW = measureText(title, titlePixel);
    drawText(cx - titleW * 0.5f, cy + 24.0f * ui, title, titlePixel,
             0.92f, 0.28f, 0.22f, 0.95f);

    float pulse = 0.55f + 0.45f * fabsf(sinf(static_cast<float>(glfwGetTime()) * 2.4f));
    std::string prompt = "PRESS SPACE TO RESTART";
    float promptPixel = 2.2f * ui;
    float promptW = measureText(prompt, promptPixel);
    drawText(cx - promptW * 0.5f, cy - 42.0f * ui, prompt, promptPixel,
             0.90f, 0.88f, 0.82f, pulse);

    std::string round = "ROUND " + std::to_string(_game->getRound());
    float roundPixel = 1.8f * ui;
    float roundW = measureText(round, roundPixel);
    drawText(cx - roundW * 0.5f, cy - 8.0f * ui, round, roundPixel,
             0.72f, 0.70f, 0.65f, 0.8f);
}

void GameHUD::drawRoundBanner(float ui) {
    int w, h;
    glfwGetFramebufferSize(_game->getApp()->getWindow(), &w, &h);
    float cx = w / 2.0f;
    float cy = h / 2.0f;

    float bandH = 64.0f * ui;
    glColor4f(0.03f, 0.03f, 0.025f, 0.55f);
    glBegin(GL_QUADS);
    glVertex2f(0, cy - bandH * 0.5f);
    glVertex2f(w, cy - bandH * 0.5f);
    glVertex2f(w, cy + bandH * 0.5f);
    glVertex2f(0, cy + bandH * 0.5f);
    glEnd();

    bool lost = _game->getRoundState() == RoundState::Lost;
    bool bombWin = _game->isWonByBomb();
    bool bombDefused = _game->isBombDefused();
    std::string title = lost
        ? (bombDefused ? "BOMB DEFUSED" : "TIME UP")
        : (bombWin ? "TARGET DESTROYED" : "ROUND WON");
    float titlePixel = 6.0f * ui;
    float titleW = measureText(title, titlePixel);
    drawText(cx - titleW * 0.5f, cy + 6.0f * ui, title, titlePixel,
             lost ? 1.0f : 1.0f,
             lost ? 0.28f : 0.82f,
             lost ? 0.22f : 0.30f, 0.95f);

    int secondsLeft = std::max(0, static_cast<int>(std::ceil(3.0f - _game->getRoundTimer())));
    std::string next = "NEXT ROUND IN " + std::to_string(secondsLeft);
    float nextPixel = 1.8f * ui;
    float nextW = measureText(next, nextPixel);
    drawText(cx - nextW * 0.5f, cy - 26.0f * ui, next, nextPixel,
             0.88f, 0.86f, 0.80f, 0.85f);
}
