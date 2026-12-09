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
    float leftX;
    float leftW;
    float leftTop;
    float leftBottom;
    float rightX;
    float rightW;
    float tabY;
    float tabH;
    float tabW;
    float tabGap;
    float cardTop;
    float cardW;
    float cardH;
    float cardGap;
    float charX;
    float charY;
    float charW;
    float charH;
    float charGap;
    float enterX;
    float enterY;
    float enterW;
    float enterH;
};

int startMenuTabCount(int tab) {
    return tab == 0 ? 4 : 3;
}

StartMenuLayout computeStartMenuLayout(int w, int h, float ui) {
    StartMenuLayout layout{};
    float margin = 40.0f * ui;

    layout.leftX = margin;
    layout.leftBottom = 104.0f * ui;
    layout.leftTop = h - 92.0f * ui;
    layout.leftW = std::clamp(w * 0.42f,
                              340.0f * ui,
                              std::min(820.0f * ui, w * 0.5f));

    layout.rightX = layout.leftX + layout.leftW + 26.0f * ui;
    layout.rightW = std::max(280.0f * ui, w - layout.rightX - margin);

    layout.tabGap = 16.0f * ui;
    layout.tabH = 36.0f * ui;
    layout.tabY = layout.leftTop - 38.0f * ui;
    layout.tabW = (layout.rightW - layout.tabGap * 4.0f) / 5.0f;

    layout.cardGap = 12.0f * ui;
    layout.cardTop = layout.tabY - 24.0f * ui;
    float gridBottom = layout.leftBottom + 10.0f * ui;
    layout.cardH = std::max(96.0f * ui,
                            (layout.cardTop - gridBottom - layout.cardGap) * 0.5f);
    layout.cardW = (layout.rightW - layout.cardGap) * 0.5f;

    layout.charGap = 8.0f * ui;
    layout.charW = (layout.leftW - 44.0f * ui - layout.charGap * 2.0f) / 3.0f;
    layout.charX = layout.leftX + 22.0f * ui;
    layout.charH = 40.0f * ui;
    layout.charY = layout.leftBottom + 18.0f * ui;

    layout.enterW = std::min(420.0f * ui, w * 0.46f);
    layout.enterH = 48.0f * ui;
    layout.enterX = (w - layout.enterW) * 0.5f;
    layout.enterY = 26.0f * ui;
    return layout;
}
} // namespace

int GameHUD::hitTestStartMenu(float x, float y) const {
    int w, h;
    glfwGetFramebufferSize(_game->getApp()->getWindow(), &w, &h);
    float ui = h / 720.0f;
    StartMenuLayout layout = computeStartMenuLayout(w, h, ui);

    for (int i = 0; i < 3; i++) {
        float left = layout.charX + i * (layout.charW + layout.charGap);
        if (x >= left && x <= left + layout.charW &&
            y >= layout.charY && y <= layout.charY + layout.charH) {
            return 60 + i;
        }
    }

    for (int i = 0; i < 5; i++) {
        float left = layout.rightX + i * (layout.tabW + layout.tabGap);
        if (x >= left && x <= left + layout.tabW &&
            y >= layout.tabY && y <= layout.tabY + layout.tabH) {
            return 70 + i;
        }
    }

    int tab = _game->getMenuTab();
    int count = startMenuTabCount(tab);
    for (int i = 0; i < count; i++) {
        bool wide = count == 3 && i == 2;
        int col = i % 2;
        int row = i / 2;
        float left = wide ? layout.rightX
                          : layout.rightX + col * (layout.cardW + layout.cardGap);
        float cardW = wide ? layout.rightW : layout.cardW;
        float top = layout.cardTop - row * (layout.cardH + layout.cardGap);
        if (x >= left && x <= left + cardW &&
            y >= top - layout.cardH && y <= top) {
            return 100 + tab * 10 + i;
        }
    }

    if (x >= layout.enterX && x <= layout.enterX + layout.enterW &&
        y >= layout.enterY && y <= layout.enterY + layout.enterH) {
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

void GameHUD::addKillFeed(const std::string& weaponName, bool headshot,
                          const std::string& victimType) {
    KillFeedEntry entry;
    entry.text = (headshot ? "HEADSHOT   " : "") + std::string("YOU   ") +
                 weaponName + "   " + victimType;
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
        if (_game->isBuyMenuOpen()) {
            drawBuyMenu(ui);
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
    glm::vec3 accent = _game->getAccentColor();
    drawText(tx, y + 35.0f * ui, op.name, 1.35f * ui,
             accent.r, accent.g, accent.b, 0.85f);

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

    // Available weapon slots, current one highlighted in the outfit accent.
    float slotPixel = 1.25f * ui;
    float slotX = right - nameW - 16.0f * ui;
    glm::vec3 accent = _game->getAccentColor();
    for (int i = 6; i >= 0; --i) {
        if (!ws->isAvailable(i)) continue;
        std::string key = (i == 0 || i == 6) ? "1" : std::to_string(i + 1);
        float keyW = measureText(key, slotPixel);
        slotX -= keyW;
        bool current = ws->getWeaponIndex() == i;
        drawText(slotX, baseY + 46.0f * ui, key, slotPixel,
                 current ? accent.r : 0.52f,
                 current ? accent.g : 0.52f,
                 current ? accent.b : 0.50f,
                 current ? 0.95f : 0.62f);
        slotX -= 10.0f * ui;
    }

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

    std::string money = "$ " + std::to_string(_game->getMoney());
    float moneyPixel = 1.7f * ui;
    float moneyW = measureText(money, moneyPixel);
    drawText(right - moneyW, baseY + 100.0f * ui, money, moneyPixel,
             0.88f, 0.78f, 0.32f, 0.90f);

    float popupTimer = _game->getMoneyPopupTimer();
    if (popupTimer > 0.0f) {
        std::string popup = "+$" + std::to_string(_game->getMoneyPopupAmount());
        float popupPixel = 1.55f * ui;
        float popupW = measureText(popup, popupPixel);
        float fade = std::clamp(popupTimer / 0.6f, 0.0f, 1.0f);
        drawText(right - moneyW - 12.0f * ui - popupW, baseY + 101.0f * ui,
                 popup, popupPixel, 0.52f, 0.92f, 0.45f, 0.92f * fade);
    }

    if (_game->isInBuyZone() && !_game->isBuyMenuOpen()) {
        std::string buyHint = "B BUY";
        float buyPixel = 1.35f * ui;
        float buyW = measureText(buyHint, buyPixel);
        drawText(right - buyW, baseY + 118.0f * ui, buyHint, buyPixel,
                 0.86f, 0.82f, 0.48f, 0.82f);
    }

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

    bool buyPhase = _game->isBuyPhaseActive();
    std::string timer = formatTime(buyPhase ? _game->getBuyPhaseTimer()
                                            : _game->getTimeLeft());
    float timePixel = 3.0f * ui;
    float timeW = measureText(timer, timePixel);
    bool lowTime = !buyPhase && _game->getTimeLeft() <= 20.0f;
    drawText(cx - timeW * 0.5f, h - 44.0f * ui, timer, timePixel,
             buyPhase ? 0.96f : (lowTime ? 1.0f : 0.94f),
             buyPhase ? 0.78f : (lowTime ? 0.28f : 0.92f),
             buyPhase ? 0.28f : (lowTime ? 0.22f : 0.86f), 0.95f);

    std::string line = buyPhase
        ? "BUY PHASE  //  PRESS B TO OPEN BUY MENU"
        : "ROUND " + std::to_string(_game->getRound()) +
          "    KILLS " + std::to_string(_game->getKillCount()) +
          " / " + std::to_string(_game->getEnemyTotal());
    float small = 1.6f * ui;
    float lineW = measureText(line, small);
    drawText(cx - lineW * 0.5f, h - 64.0f * ui, line, small,
             buyPhase ? 0.92f : 0.82f,
             buyPhase ? 0.76f : 0.80f,
             buyPhase ? 0.30f : 0.74f,
             buyPhase ? 0.92f : 0.72f);

    if (buyPhase) {
        std::string buyLine = "BUY ARMOR, UTILITY OR A PRIMARY WEAPON";
        float buyPixel = 1.45f * ui;
        float buyW = measureText(buyLine, buyPixel);
        drawText(cx - buyW * 0.5f, h - 86.0f * ui, buyLine, buyPixel,
                 0.72f, 0.70f, 0.58f, 0.82f);
    } else if (_game->isBombPlanted()) {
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
    std::string objectiveLine = "ELIMINATE " + std::to_string(_game->getEnemyTotal()) +
                                " TERRORISTS OR PLANT C4 AT A/B (HOLD F)";
    std::string lines[3] = {
        "WASD MOVE     LMB FIRE     R RELOAD",
        weaponLine,
        objectiveLine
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
    int tab = _game->getMenuTab();
    int hover = _game->getMenuHover();
    const OperatorInfo& op = _game->getOperatorInfo(_game->getSelectedOperatorIndex());
    glm::vec3 accent = _game->getAccentColor();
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

    auto vgrad = [&](float x, float y, float qw, float qh,
                     float r0, float g0, float b0, float a0,
                     float r1, float g1, float b1, float a1) {
        const int bands = 12;
        glBegin(GL_QUADS);
        for (int i = 0; i < bands; i++) {
            float t0 = static_cast<float>(i) / bands;
            float t1 = static_cast<float>(i + 1) / bands;
            float y0 = y + qh * t0;
            float y1 = y + qh * t1;
            glColor4f(r0, g0, b0, a0);
            glVertex2f(x, y0); glVertex2f(x + qw, y0);
            glColor4f(r1, g1, b1, a1);
            glVertex2f(x + qw, y1); glVertex2f(x, y1);
        }
        glEnd();
    };

    auto border = [&](float x, float y, float qw, float qh, float t,
                      float r, float g, float b, float a) {
        quad(x, y, qw, t, r, g, b, a);
        quad(x, y + qh - t, qw, t, r, g, b, a);
        quad(x, y, t, qh, r, g, b, a);
        quad(x + qw - t, y, t, qh, r, g, b, a);
    };

    auto corner = [&](float x, float y, float qw, float qh, float len, float t,
                      float r, float g, float b, float a) {
        quad(x, y, len, t, r, g, b, a);
        quad(x, y, t, len, r, g, b, a);
        quad(x + qw - len, y, len, t, r, g, b, a);
        quad(x + qw - t, y, t, len, r, g, b, a);
        quad(x, y + qh - t, len, t, r, g, b, a);
        quad(x, y + qh - len, t, len, r, g, b, a);
        quad(x + qw - len, y + qh - t, len, t, r, g, b, a);
        quad(x + qw - t, y + qh - len, t, len, r, g, b, a);
    };

    auto disc = [&](float x, float y, float radius, float r, float g, float b, float a) {
        glColor4f(r, g, b, a);
        glBegin(GL_TRIANGLE_FAN);
        glVertex2f(x, y);
        for (int i = 0; i <= 28; i++) {
            float angle = static_cast<float>(i) / 28.0f * 2.0f * M_PI;
            glVertex2f(x + cosf(angle) * radius, y + sinf(angle) * radius);
        }
        glEnd();
    };

    auto ring = [&](float x, float y, float radius, float t,
                    float r, float g, float b, float a) {
        glColor4f(r, g, b, a);
        glLineWidth(t);
        glBegin(GL_LINE_LOOP);
        for (int i = 0; i < 48; i++) {
            float angle = static_cast<float>(i) / 48.0f * 2.0f * M_PI;
            glVertex2f(x + cosf(angle) * radius, y + sinf(angle) * radius);
        }
        glEnd();
    };

    auto chip = [&](float x, float y, const std::string& text, float pixel,
                    float r, float g, float b) -> float {
        float tw = measureText(text, pixel);
        float hgt = 7.0f * pixel + 9.0f * ui;
        quad(x, y, tw + 16.0f * ui, hgt, 0.055f, 0.065f, 0.058f, 0.88f);
        border(x, y, tw + 16.0f * ui, hgt, 1.0f * ui, 0.55f, 0.53f, 0.44f, 0.22f);
        drawText(x + 8.0f * ui, y + 4.5f * ui, text, pixel, r, g, b, 0.94f);
        return tw + 16.0f * ui;
    };

    auto gunGlyph = [&](float x, float y, int kind) {
        float s = 1.9f * ui;
        float len = kind == 3 ? 96.0f : kind == 4 ? 58.0f : 76.0f;
        float bw = kind == 2 ? 7.0f : 4.0f;
        quad(x - 22.0f * s, y + 1.0f * s, 22.0f * s, 7.0f * s,
             0.095f, 0.105f, 0.098f, 0.94f);
        quad(x, y, len * s, 9.0f * s, 0.135f, 0.150f, 0.138f, 0.96f);
        quad(x + len * s, y + 2.0f * s, (kind == 3 ? 38.0f : 22.0f) * s,
             bw * s, 0.095f, 0.105f, 0.098f, 0.94f);
        quad(x + 16.0f * s, y - 12.0f * s, 9.0f * s, 13.0f * s,
             0.100f, 0.112f, 0.104f, 0.94f);
        if (kind == 3) {
            quad(x + 20.0f * s, y + 12.0f * s, 26.0f * s, 5.0f * s,
                 0.100f, 0.112f, 0.104f, 0.94f);
        }
        quad(x, y + 10.0f * s, len * s, 1.6f * s,
             accent.r, accent.g, accent.b, 0.55f);
    };

    auto reticle = [&](float x, float y, float size, const glm::vec3& c) {
        glColor4f(c.r, c.g, c.b, 0.92f);
        glLineWidth(1.6f * ui);
        glBegin(GL_LINES);
        glVertex2f(x - size, y); glVertex2f(x - size * 0.36f, y);
        glVertex2f(x + size * 0.36f, y); glVertex2f(x + size, y);
        glVertex2f(x, y - size); glVertex2f(x, y - size * 0.36f);
        glVertex2f(x, y + size * 0.36f); glVertex2f(x, y + size);
        glEnd();
        disc(x, y, 1.6f * ui, c.r, c.g, c.b, 0.92f);
    };

    // === Backdrop ===
    quad(0, 0, w, h, 0.008f, 0.011f, 0.012f, 0.50f);
    vgrad(0, 0, layout.leftX + layout.leftW + 34.0f * ui, h,
          0.020f, 0.025f, 0.022f, 0.22f,
          0.012f, 0.015f, 0.014f, 0.04f);
    vgrad(layout.rightX - 24.0f * ui, 0,
          w - (layout.rightX - 24.0f * ui), h,
          0.008f, 0.010f, 0.010f, 0.08f,
          0.004f, 0.006f, 0.006f, 0.42f);

    // === Header ===
    float headBase = h - 56.0f * ui;
    float logoPixel = 5.0f * ui;
    drawText(layout.leftX, headBase, "CS3D", logoPixel,
             0.95f, 0.93f, 0.87f, 0.98f);
    float logoW = measureText("CS3D", logoPixel);
    quad(layout.leftX, headBase - 6.0f * ui, logoW, 2.0f * ui,
         accent.r, accent.g, accent.b, 0.90f);
    drawText(layout.leftX + logoW + 20.0f * ui, headBase + 10.0f * ui,
             "TACTICAL OPERATOR HUB", 1.15f * ui,
             0.62f, 0.60f, 0.54f, 0.86f);

    std::string fullscreen = "F11 FULLSCREEN";
    float fsW = measureText(fullscreen, 1.1f * ui);
    drawText(layout.rightX + layout.rightW - fsW, headBase + 10.0f * ui,
             fullscreen, 1.1f * ui, 0.58f, 0.56f, 0.50f, 0.72f);
    quad(layout.leftX, h - 80.0f * ui, w - layout.leftX * 2.0f, 1.0f * ui,
         0.62f, 0.60f, 0.52f, 0.18f);

    // === Character column ===
    float panelH = layout.leftTop - layout.leftBottom;
    vgrad(layout.leftX, layout.leftBottom, layout.leftW, panelH,
          0.017f, 0.022f, 0.020f, 0.90f,
          0.037f, 0.043f, 0.037f, 0.90f);
    border(layout.leftX, layout.leftBottom, layout.leftW, panelH, 1.0f * ui,
           0.76f, 0.72f, 0.60f, 0.18f);
    corner(layout.leftX, layout.leftBottom, layout.leftW, panelH, 18.0f * ui,
           1.5f * ui, accent.r, accent.g, accent.b, 0.30f);
    quad(layout.leftX, layout.leftBottom, 3.0f * ui, panelH,
         accent.r, accent.g, accent.b, 0.55f);

    drawText(layout.leftX + 22.0f * ui, layout.leftTop - 28.0f * ui,
             "CHARACTER", 1.35f * ui,
             focus == 0 ? accent.r : 0.82f,
             focus == 0 ? accent.g : 0.80f,
             focus == 0 ? accent.b : 0.72f, 0.96f);
    std::string opIndex = "01 / OPERATOR";
    float opIndexW = measureText(opIndex, 1.0f * ui);
    drawText(layout.leftX + layout.leftW - 22.0f * ui - opIndexW,
             layout.leftTop - 28.0f * ui, opIndex, 1.0f * ui,
             0.52f, 0.50f, 0.44f, 0.72f);
    quad(layout.leftX + 22.0f * ui, layout.leftTop - 38.0f * ui,
         layout.leftW - 44.0f * ui, 1.0f * ui, 0.60f, 0.58f, 0.50f, 0.16f);

    float statsY = layout.charY + layout.charH + 18.0f * ui;
    float roleY = statsY + 24.0f * ui;
    float nameY = roleY + 34.0f * ui;
    float portraitBottom = nameY + 18.0f * ui;
    float portraitTop = layout.leftTop - 60.0f * ui;
    float pcy = (portraitBottom + portraitTop) * 0.5f;
    float pr = std::min(layout.leftW * 0.22f,
                        (portraitTop - portraitBottom) * 0.42f);
    float pcx = layout.leftX + layout.leftW * 0.5f;

    disc(pcx, pcy, pr + 18.0f * ui, accent.r, accent.g, accent.b, 0.055f);
    disc(pcx, pcy, pr, 0.014f, 0.020f, 0.018f, 0.98f);
    ring(pcx, pcy, pr, 1.4f * ui, accent.r, accent.g, accent.b, 0.28f);

    glColor4f(0.10f, 0.12f, 0.11f, 0.95f);
    glBegin(GL_QUADS);
    glVertex2f(pcx - pr * 1.10f, pcy - pr * 0.58f);
    glVertex2f(pcx + pr * 1.10f, pcy - pr * 0.58f);
    glVertex2f(pcx + pr * 0.72f, pcy + pr * 0.26f);
    glVertex2f(pcx - pr * 0.72f, pcy + pr * 0.26f);
    glEnd();
    quad(pcx - pr * 0.52f, pcy - pr * 0.40f, pr * 1.04f, pr * 0.68f,
         accent.r * 0.16f, accent.g * 0.16f, accent.b * 0.16f, 0.96f);
    quad(pcx - pr * 0.44f, pcy - pr * 0.34f, pr * 0.88f, pr * 0.30f,
         0.05f, 0.062f, 0.056f, 0.95f);
    quad(pcx - pr * 0.10f, pcy - pr * 0.34f, pr * 0.06f, pr * 0.62f,
         accent.r, accent.g, accent.b, 0.24f);
    disc(pcx, pcy + pr * 0.48f, pr * 0.40f, 0.19f, 0.165f, 0.135f, 0.98f);
    quad(pcx - pr * 0.44f, pcy + pr * 0.56f, pr * 0.88f, pr * 0.17f,
         accent.r * 0.80f, accent.g * 0.80f, accent.b * 0.80f, 0.95f);
    quad(pcx - pr * 0.31f, pcy + pr * 0.44f, pr * 0.62f, pr * 0.10f,
         0.015f, 0.024f, 0.022f, 0.98f);
    quad(pcx - pr * 0.42f, pcy + pr * 0.34f, pr * 0.84f, pr * 0.045f,
         0.06f, 0.075f, 0.068f, 0.95f);
    corner(pcx - pr - 18.0f * ui, pcy - pr - 18.0f * ui,
           (pr + 18.0f * ui) * 2.0f, (pr + 18.0f * ui) * 2.0f,
           15.0f * ui, 1.5f * ui, accent.r, accent.g, accent.b, 0.36f);

    float namePixel = 2.8f * ui;
    float plateY = statsY - 10.0f * ui;
    float plateH = (nameY + 24.0f * ui) - plateY;
    quad(layout.leftX + 18.0f * ui, plateY,
         layout.leftW - 36.0f * ui, plateH,
         0.010f, 0.014f, 0.012f, 0.58f);
    border(layout.leftX + 18.0f * ui, plateY,
           layout.leftW - 36.0f * ui, plateH, 1.0f * ui,
           accent.r, accent.g, accent.b, 0.18f);
    float nameW = measureText(op.name, namePixel);
    drawText(pcx - nameW * 0.5f, nameY, op.name, namePixel,
             0.96f, 0.94f, 0.88f, 0.98f);
    float roleW = measureText(op.role, 1.15f * ui);
    drawText(pcx - roleW * 0.5f, roleY, op.role, 1.15f * ui,
             0.68f, 0.66f, 0.58f, 0.86f);

    char hpText[24];
    char spdText[24];
    snprintf(hpText, sizeof(hpText), "HP %d", op.maxHealth);
    snprintf(spdText, sizeof(spdText), "SPD %d", op.speedPercent);
    float chipPixel = 0.82f * ui;
    float hpW = measureText(hpText, chipPixel) + 16.0f * ui;
    float spdW = measureText(spdText, chipPixel) + 16.0f * ui;
    float chipsTotal = hpW + 8.0f * ui + spdW;
    chip(pcx - chipsTotal * 0.5f, statsY, hpText, chipPixel,
         accent.r, accent.g, accent.b);
    chip(pcx - chipsTotal * 0.5f + hpW + 8.0f * ui, statsY, spdText, chipPixel,
         0.86f, 0.84f, 0.76f);

    for (int i = 0; i < 3; i++) {
        const OperatorInfo& oi = _game->getOperatorInfo(i);
        float x = layout.charX + i * (layout.charW + layout.charGap);
        bool selected = _game->getSelectedOperatorIndex() == i;
        bool isHover = hover == 60 + i;
        if (selected) {
            vgrad(x, layout.charY, layout.charW, layout.charH,
                  accent.r * 0.35f, accent.g * 0.35f, accent.b * 0.35f, 0.95f,
                  accent.r * 0.18f, accent.g * 0.18f, accent.b * 0.18f, 0.95f);
            border(x, layout.charY, layout.charW, layout.charH, 1.6f * ui,
                   accent.r, accent.g, accent.b, 0.95f);
            quad(x, layout.charY, 3.0f * ui, layout.charH,
                 accent.r, accent.g, accent.b, 0.95f);
        } else {
            quad(x, layout.charY, layout.charW, layout.charH,
                 0.030f, 0.036f, 0.032f, 0.90f);
            border(x, layout.charY, layout.charW, layout.charH, 1.0f * ui,
                   accent.r, accent.g, accent.b, isHover ? 0.50f : 0.18f);
        }
        float nw = measureText(oi.name, 1.0f * ui);
        drawText(x + (layout.charW - nw) * 0.5f, layout.charY + 12.0f * ui,
                 oi.name, 1.0f * ui,
                 selected ? accent.r : 0.84f,
                 selected ? accent.g : 0.82f,
                 selected ? accent.b : 0.74f, 0.96f);
        float rw = measureText(oi.role, 0.76f * ui);
        drawText(x + (layout.charW - rw) * 0.5f, layout.charY + 25.0f * ui,
                 oi.role, 0.76f * ui,
                 selected ? accent.r : 0.56f,
                 selected ? accent.g : 0.54f,
                 selected ? accent.b : 0.48f, 0.86f);
    }

    // === Configuration column ===
    vgrad(layout.rightX, layout.leftBottom, layout.rightW, panelH,
          0.017f, 0.021f, 0.019f, 0.90f,
          0.033f, 0.038f, 0.033f, 0.90f);
    border(layout.rightX, layout.leftBottom, layout.rightW, panelH, 1.0f * ui,
           0.76f, 0.72f, 0.60f, 0.18f);
    corner(layout.rightX, layout.leftBottom, layout.rightW, panelH, 18.0f * ui,
           1.5f * ui, accent.r, accent.g, accent.b, 0.30f);

    const char* tabs[5] = {"WEAPONS", "OUTFIT", "PERIPHERALS", "SCENE", "DIFFICULTY"};
    for (int i = 0; i < 5; i++) {
        float x = layout.rightX + i * (layout.tabW + layout.tabGap);
        bool active = tab == i;
        bool isHover = hover == 70 + i;
        float tw = measureText(tabs[i], 1.02f * ui);
        drawText(x, layout.tabY + 10.0f * ui, tabs[i], 1.02f * ui,
                 active ? accent.r : (isHover ? 0.86f : 0.64f),
                 active ? accent.g : (isHover ? 0.84f : 0.62f),
                 active ? accent.b : (isHover ? 0.76f : 0.54f),
                 active ? 0.98f : 0.86f);
        if (active) {
            quad(x, layout.tabY + 2.0f * ui, tw, 2.2f * ui,
                 accent.r, accent.g, accent.b, 0.95f);
        } else if (isHover || focus == 1) {
            quad(x, layout.tabY + 2.0f * ui, tw, 1.0f * ui,
                 accent.r, accent.g, accent.b, isHover ? 0.45f : 0.16f);
        }
    }
    quad(layout.rightX, layout.tabY - 6.0f * ui, layout.rightW, 1.0f * ui,
         0.60f, 0.58f, 0.50f, 0.16f);

    int optionCount = tab == 0 ? _game->getLoadoutCount() : 3;
    int selectedOption = tab == 0 ? _game->getSelectedLoadoutIndex()
                       : tab == 1 ? _game->getSelectedOutfitIndex()
                       : tab == 2 ? _game->getSelectedPeripheralIndex()
                       : tab == 3 ? _game->getSelectedSceneIndex()
                                  : _game->getSelectedDifficultyIndex();

    for (int i = 0; i < optionCount; i++) {
        bool wide = optionCount == 3 && i == 2;
        int col = i % 2;
        int row = i / 2;
        float cardX = wide ? layout.rightX
                           : layout.rightX + col * (layout.cardW + layout.cardGap);
        float cardW = wide ? layout.rightW : layout.cardW;
        float cardTop = layout.cardTop - row * (layout.cardH + layout.cardGap);
        float cardY = cardTop - layout.cardH;
        bool selected = selectedOption == i;
        bool isHover = hover == 100 + tab * 10 + i;

        quad(cardX + 3.0f * ui, cardY - 3.0f * ui, cardW, layout.cardH,
             0.002f, 0.004f, 0.004f, 0.45f);
        vgrad(cardX, cardY, cardW, layout.cardH,
              0.026f, 0.031f, 0.028f, 0.92f,
              selected ? 0.085f : 0.050f,
              selected ? 0.080f : 0.054f,
              selected ? 0.065f : 0.046f, 0.94f);
        if (selected) {
            quad(cardX, cardY, cardW, layout.cardH,
                 accent.r, accent.g, accent.b, 0.055f);
        }

        if (tab == 3) {
            const SceneInfo& scene = _game->getSceneInfo(i);
            for (int band = 0; band < 10; band++) {
                float t0 = static_cast<float>(band) / 10.0f;
                float t1 = static_cast<float>(band + 1) / 10.0f;
                glm::vec3 c0 = glm::mix(scene.skyHorizon, scene.skyTop,
                                        std::min(1.0f, t0 * 1.3f));
                glm::vec3 c1 = glm::mix(scene.skyHorizon, scene.skyTop,
                                        std::min(1.0f, t1 * 1.3f));
                quad(cardX, cardY + layout.cardH * t0, cardW,
                     layout.cardH * (t1 - t0), c0.r, c0.g, c0.b, 0.78f);
            }
            float ox = cardX + cardW * scene.orbX;
            float oy = cardY + layout.cardH * scene.orbY;
            disc(ox, oy, 11.0f * ui, scene.orbColor.r, scene.orbColor.g,
                 scene.orbColor.b, 0.70f);
            quad(cardX, cardY, cardW, layout.cardH * 0.54f,
                 0.010f, 0.014f, 0.016f, 0.70f);
            quad(cardX, cardY + layout.cardH * 0.50f, cardW, 1.0f * ui,
                 0.62f, 0.60f, 0.52f, 0.30f);
        }

        if (selected) {
            quad(cardX, cardTop - 3.0f * ui, cardW, 3.0f * ui,
                 accent.r, accent.g, accent.b, 0.95f);
            quad(cardX, cardY, 3.0f * ui, layout.cardH,
                 accent.r, accent.g, accent.b, 0.75f);
            border(cardX, cardY, cardW, layout.cardH, 2.0f * ui,
                   accent.r, accent.g, accent.b, 0.92f);
            corner(cardX, cardY, cardW, layout.cardH, 16.0f * ui,
                   1.5f * ui, accent.r, accent.g, accent.b, 0.55f);
        } else if (isHover) {
            border(cardX, cardY, cardW, layout.cardH, 1.3f * ui,
                   accent.r, accent.g, accent.b, 0.52f);
            corner(cardX, cardY, cardW, layout.cardH, 16.0f * ui,
                   1.3f * ui, accent.r, accent.g, accent.b, 0.32f);
        } else {
            border(cardX, cardY, cardW, layout.cardH, 1.0f * ui,
                   0.76f, 0.72f, 0.60f, 0.14f);
        }

        char num[4];
        snprintf(num, sizeof(num), "%02d", i + 1);
        drawText(cardX + 14.0f * ui, cardTop - 22.0f * ui, num, 0.95f * ui,
                 accent.r, accent.g, accent.b, 0.80f);
        if (selected) {
            std::string active = "SELECTED";
            float aw = measureText(active, 0.78f * ui);
            drawText(cardX + cardW - 14.0f * ui - aw, cardTop - 22.0f * ui,
                     active, 0.78f * ui, accent.r, accent.g, accent.b, 0.90f);
        }
        quad(cardX + 14.0f * ui, cardTop - 30.0f * ui, cardW - 28.0f * ui,
             1.0f * ui, 0.60f, 0.58f, 0.50f, 0.16f);

        float chipY = cardY + 16.0f * ui;
        if (tab == 0) {
            const LoadoutInfo& kit = _game->getLoadoutInfo(i);
            drawText(cardX + 14.0f * ui, cardTop - 52.0f * ui, kit.name,
                     1.5f * ui, selected ? accent.r : 0.92f,
                     selected ? accent.g : 0.90f,
                     selected ? accent.b : 0.82f, 0.96f);
            drawText(cardX + 14.0f * ui, cardTop - 70.0f * ui, kit.weapon,
                     1.12f * ui, 0.90f, 0.88f, 0.80f, 0.92f);
            drawText(cardX + 14.0f * ui, cardTop - 86.0f * ui, kit.role,
                     0.86f * ui, 0.58f, 0.56f, 0.50f, 0.80f);
            quad(cardX + 16.0f * ui, cardY + 90.0f * ui,
                 cardW - 32.0f * ui, 46.0f * ui,
                 accent.r, accent.g, accent.b, 0.035f);
            gunGlyph(cardX + 30.0f * ui,
                     cardY + layout.cardH * 0.44f, kit.primaryIndex);
            char frag[16]; char flash[16]; char smoke[16]; char armor[16];
            snprintf(frag, sizeof(frag), "FRAG %d", kit.grenades);
            snprintf(flash, sizeof(flash), "FLASH %d", kit.flashes);
            snprintf(smoke, sizeof(smoke), "SMOKE %d", kit.smokes);
            snprintf(armor, sizeof(armor), "ARMOR %d", kit.armor);
            float cp = 0.78f * ui;
            float x0 = cardX + 14.0f * ui;
            float w0 = chip(x0, chipY, frag, cp, 0.84f, 0.82f, 0.74f);
            chip(x0 + w0 + 6.0f * ui, chipY, flash, cp, 0.84f, 0.82f, 0.74f);
            chip(x0, chipY + 18.0f * ui, smoke, cp, 0.84f, 0.82f, 0.74f);
            chip(x0 + w0 + 6.0f * ui, chipY + 18.0f * ui, armor, cp,
                 0.84f, 0.82f, 0.74f);
        } else if (tab == 1) {
            const OutfitInfo& outfit = _game->getOutfitInfo(i);
            drawText(cardX + 14.0f * ui, cardTop - 52.0f * ui, outfit.name,
                     1.5f * ui, selected ? accent.r : 0.92f,
                     selected ? accent.g : 0.90f,
                     selected ? accent.b : 0.82f, 0.96f);
            drawText(cardX + 14.0f * ui, cardTop - 70.0f * ui, outfit.tagline,
                     0.88f * ui, 0.60f, 0.58f, 0.51f, 0.84f);
            float sx = cardX + cardW - 104.0f * ui;
            float sy = cardY + 54.0f * ui;
            float sh = layout.cardH - 120.0f * ui;
            vgrad(sx, sy, 74.0f * ui, sh,
                  outfit.accent.r * 0.85f, outfit.accent.g * 0.85f,
                  outfit.accent.b * 0.85f, 0.96f,
                  outfit.accent.r * 0.22f, outfit.accent.g * 0.22f,
                  outfit.accent.b * 0.22f, 0.96f);
            quad(sx + 8.0f * ui, sy + 10.0f * ui, 58.0f * ui, 10.0f * ui,
                 0.92f, 0.90f, 0.84f, 0.16f);
            chip(cardX + 14.0f * ui, chipY, "COSMETIC ACCENT", 0.78f * ui,
                 0.84f, 0.82f, 0.74f);
        } else if (tab == 2) {
            const PeripheralInfo& p = _game->getPeripheralInfo(i);
            drawText(cardX + 14.0f * ui, cardTop - 52.0f * ui, p.name,
                     1.4f * ui, selected ? accent.r : 0.92f,
                     selected ? accent.g : 0.90f,
                     selected ? accent.b : 0.82f, 0.96f);
            drawText(cardX + 14.0f * ui, cardTop - 70.0f * ui, p.tagline,
                     0.88f * ui, 0.60f, 0.58f, 0.51f, 0.84f);
            char sens[32];
            snprintf(sens, sizeof(sens), "SENS %.2f", p.sensitivity);
            chip(cardX + 14.0f * ui, chipY, sens, 0.78f * ui,
                 0.84f, 0.82f, 0.74f);
            chip(cardX + 14.0f * ui, chipY + 18.0f * ui, "MOUSE + RETICLE",
                 0.74f * ui, 0.62f, 0.62f, 0.54f);
            float rx = cardX + cardW - 96.0f * ui;
            float ry = cardY + layout.cardH * 0.52f;
            disc(rx, ry, 42.0f * ui, 0.020f, 0.028f, 0.024f, 0.96f);
            ring(rx, ry, 42.0f * ui, 1.0f * ui, 0.62f, 0.60f, 0.52f, 0.20f);
            reticle(rx, ry, 26.0f * ui, _game->getCrosshairColor());
        } else if (tab == 3) {
            const SceneInfo& scene = _game->getSceneInfo(i);
            drawText(cardX + 14.0f * ui, cardTop - 48.0f * ui, scene.name,
                     1.45f * ui, 0.97f, 0.95f, 0.88f, 0.98f);
            drawText(cardX + 14.0f * ui, cardY + 18.0f * ui, scene.tagline,
                     0.82f * ui, 0.86f, 0.84f, 0.76f, 0.92f);
        } else {
            const DifficultyInfo& d = _game->getDifficultyInfo(i);
            drawText(cardX + 14.0f * ui, cardTop - 52.0f * ui, d.name,
                     1.5f * ui, selected ? accent.r : 0.92f,
                     selected ? accent.g : 0.90f,
                     selected ? accent.b : 0.82f, 0.96f);
            drawText(cardX + 14.0f * ui, cardTop - 70.0f * ui, d.tagline,
                     0.88f * ui, 0.60f, 0.58f, 0.51f, 0.84f);
            char hostiles[32];
            char dmg[32];
            snprintf(hostiles, sizeof(hostiles), "%d HOSTILES", d.enemyCount);
            snprintf(dmg, sizeof(dmg), "DMG %d%%",
                     static_cast<int>(d.damageScale * 100.0f));
            chip(cardX + 14.0f * ui, chipY, hostiles, 0.78f * ui,
                 0.84f, 0.82f, 0.74f);
            chip(cardX + 14.0f * ui, chipY + 18.0f * ui, dmg, 0.78f * ui,
                 0.84f, 0.82f, 0.74f);
            float bx = cardX + cardW - 120.0f * ui;
            float by = cardY + layout.cardH * 0.42f;
            for (int b = 0; b < 8; b++) {
                float ratio = static_cast<float>(b + 1) / 8.0f;
                bool lit = ratio <= d.damageScale / 1.5f;
                quad(bx + b * 13.0f * ui, by, 9.0f * ui, 8.0f * ui,
                     lit ? accent.r : 0.12f, lit ? accent.g : 0.13f,
                     lit ? accent.b : 0.12f, lit ? 0.88f : 0.45f);
            }
        }
    }

    // === Enter world ===
    bool enterActive = focus == 2 || hover == 30;
    quad(layout.enterX + 3.0f * ui, layout.enterY - 3.0f * ui,
         layout.enterW, layout.enterH, 0.002f, 0.004f, 0.004f, 0.45f);
    vgrad(layout.enterX, layout.enterY, layout.enterW, layout.enterH,
          enterActive ? accent.r * 0.32f : 0.020f,
          enterActive ? accent.g * 0.32f : 0.024f,
          enterActive ? accent.b * 0.32f : 0.022f, 0.96f,
          enterActive ? accent.r * 0.92f : 0.045f,
          enterActive ? accent.g * 0.92f : 0.050f,
          enterActive ? accent.b * 0.92f : 0.045f, 0.96f);
    border(layout.enterX, layout.enterY, layout.enterW, layout.enterH,
           2.0f * ui, accent.r, accent.g, accent.b, enterActive ? 0.98f : 0.44f);
    corner(layout.enterX, layout.enterY, layout.enterW, layout.enterH,
           16.0f * ui, 1.5f * ui, accent.r, accent.g, accent.b,
           enterActive ? 0.90f : 0.30f);

    std::string enter = "ENTER WORLD";
    float enterPixel = 2.5f * ui;
    float enterW = measureText(enter, enterPixel);
    drawText(cx - enterW * 0.5f, layout.enterY + 16.0f * ui, enter, enterPixel,
             enterActive ? 0.030f : 0.92f,
             enterActive ? 0.032f : 0.90f,
             enterActive ? 0.024f : 0.84f, 0.98f);
    if (layout.enterW > 330.0f * ui) {
        std::string hint = "PRESS ENTER";
        float hp = 0.82f * ui;
        float hw = measureText(hint, hp);
        drawText(layout.enterX + layout.enterW - hw - 16.0f * ui,
                 layout.enterY + 19.0f * ui, hint, hp,
                 enterActive ? 0.06f : 0.58f,
                 enterActive ? 0.06f : 0.56f,
                 enterActive ? 0.05f : 0.50f,
                 enterActive ? 0.85f : 0.72f);
    }

    std::string helper = "TAB CATEGORY   /   ARROWS CHANGE   /   ENTER DEPLOY   /   ESC QUIT";
    float helperPixel = 0.95f * ui;
    float helperW = measureText(helper, helperPixel);
    drawText(cx - helperW * 0.5f, 5.0f * ui, helper, helperPixel,
             0.58f, 0.56f, 0.50f, 0.68f);
}

int GameHUD::hitTestBuyMenu(float x, float y) const {
    int w, h;
    glfwGetFramebufferSize(_game->getApp()->getWindow(), &w, &h);
    float ui = h / 720.0f;
    float panelW = 560.0f * ui;
    float panelH = 390.0f * ui;
    float px = w / 2.0f - panelW * 0.5f;
    float py = h / 2.0f - panelH * 0.5f;
    if (x < px || x > px + panelW || y < py || y > py + panelH) return -1;

    float margin = 28.0f * ui;
    float gap = 12.0f * ui;
    float cardW = (panelW - margin * 2.0f - gap) / 2.0f;
    float cardH = 42.0f * ui;
    float rowGap = 8.0f * ui;
    float gridTop = py + 300.0f * ui;
    float gridLeft = px + margin;

    float gx = x - gridLeft;
    float gy = gridTop - y;
    if (gx < 0.0f || gy < 0.0f) return -1;
    float strideX = cardW + gap;
    float strideY = cardH + rowGap;
    int col = static_cast<int>(gx / strideX);
    int row = static_cast<int>(gy / strideY);
    if (col > 1 || row > 4) return -1;
    if (gx - col * strideX > cardW || gy - row * strideY > cardH) return -1;
    return col * 5 + row;
}

void GameHUD::drawBuyMenu(float ui) {
    int w, h;
    glfwGetFramebufferSize(_game->getApp()->getWindow(), &w, &h);
    float cx = w / 2.0f;
    float cy = h / 2.0f;

    glColor4f(0.02f, 0.025f, 0.020f, 0.76f);
    glBegin(GL_QUADS);
    glVertex2f(0, 0); glVertex2f(w, 0);
    glVertex2f(w, h); glVertex2f(0, h);
    glEnd();

    float panelW = 560.0f * ui;
    float panelH = 390.0f * ui;
    float px = cx - panelW * 0.5f;
    float py = cy - panelH * 0.5f;
    glColor4f(0.035f, 0.045f, 0.038f, 0.94f);
    glBegin(GL_QUADS);
    glVertex2f(px, py); glVertex2f(px + panelW, py);
    glVertex2f(px + panelW, py + panelH); glVertex2f(px, py + panelH);
    glEnd();
    glColor4f(0.78f, 0.70f, 0.42f, 0.75f);
    glLineWidth(1.5f * ui);
    glBegin(GL_LINE_LOOP);
    glVertex2f(px, py); glVertex2f(px + panelW, py);
    glVertex2f(px + panelW, py + panelH); glVertex2f(px, py + panelH);
    glEnd();

    std::string title = "BUY MENU";
    float titlePixel = 3.8f * ui;
    float titleW = measureText(title, titlePixel);
    drawText(cx - titleW * 0.5f, py + panelH - 42.0f * ui, title, titlePixel,
             0.96f, 0.92f, 0.78f, 0.98f);

    std::string sub = "ROUND " + std::to_string(_game->getRound()) +
                      "     BALANCE $" + std::to_string(_game->getMoney());
    float subPixel = 1.55f * ui;
    float subW = measureText(sub, subPixel);
    drawText(cx - subW * 0.5f, py + panelH - 68.0f * ui, sub, subPixel,
             0.72f, 0.72f, 0.62f, 0.88f);

    const char* labels[10] = {
        "1  KEVLAR 100", "2  FRAG GRENADE", "3  FLASHBANG", "4  SMOKE GRENADE",
        "5  AK-47", "6  NOVA", "7  AWP", "8  MP5", "9  M4A1", "0  DEAGLE"
    };
    static const int prices[10] = {650, 300, 200, 300, 2700, 1800, 4750, 1500, 3100, 700};
    const char* tags[10] = {
        "ARMOR", "GRENADE", "GRENADE", "GRENADE", "PRIMARY",
        "PRIMARY", "PRIMARY", "PRIMARY", "PRIMARY", "SIDEARM"
    };
    float margin = 28.0f * ui;
    float gap = 12.0f * ui;
    float cardW = (panelW - margin * 2.0f - gap) / 2.0f;
    float cardH = 42.0f * ui;
    float rowGap = 8.0f * ui;
    float gridTop = py + 300.0f * ui;
    int hover = _game->getBuyMenuHover();
    glm::vec3 accent = _game->getAccentColor();
    int money = _game->getMoney();
    auto* ws = _game->getWeaponSystem();
    auto* player = _game->getPlayer();

    for (int i = 0; i < 10; i++) {
        int col = i / 5;
        int row = i % 5;
        float left = px + margin + col * (cardW + gap);
        float top = gridTop - row * (cardH + rowGap);
        float bottom = top - cardH;

        glColor4f(0.10f, 0.11f, 0.095f, 0.55f);
        glBegin(GL_QUADS);
        glVertex2f(left, bottom); glVertex2f(left + cardW, bottom);
        glVertex2f(left + cardW, top); glVertex2f(left, top);
        glEnd();

        if (i == hover) {
            glColor4f(accent.r, accent.g, accent.b, 0.20f);
            glBegin(GL_QUADS);
            glVertex2f(left, bottom); glVertex2f(left + cardW, bottom);
            glVertex2f(left + cardW, top); glVertex2f(left, top);
            glEnd();
            glColor4f(accent.r, accent.g, accent.b, 0.90f);
            glLineWidth(1.6f * ui);
            glBegin(GL_LINE_LOOP);
            glVertex2f(left, bottom); glVertex2f(left + cardW, bottom);
            glVertex2f(left + cardW, top); glVertex2f(left, top);
            glEnd();
        }

        drawText(left + 10.0f * ui, top - 16.0f * ui, labels[i], 1.32f * ui,
                 0.90f, 0.88f, 0.78f, 0.95f);
        drawText(left + 10.0f * ui, top - 33.0f * ui, tags[i], 1.02f * ui,
                 0.50f, 0.50f, 0.42f, 0.72f);

        bool equipped = ws && ((i >= 4 && i <= 8 && ws->getPrimaryIndex() == i - 3) ||
                               (i == 9 && ws->getPistolIndex() == 6));
        bool armorFull = i == 0 && player && player->getArmor() >= 100;
        bool maxed = (i == 1 && _game->getGrenadeCount() >= 4) ||
                     (i == 2 && _game->getFlashCount() >= 2) ||
                     (i == 3 && _game->getSmokeCount() >= 2);

        std::string right = "$" + std::to_string(prices[i]);
        float rightPixel = 1.32f * ui;
        float rightW = measureText(right, rightPixel);
        float rightX = left + cardW - 10.0f * ui - rightW;
        if (equipped) {
            right = "EQUIPPED";
            rightPixel = 1.15f * ui;
            rightW = measureText(right, rightPixel);
            rightX = left + cardW - 10.0f * ui - rightW;
            drawText(rightX, top - 16.0f * ui, right, rightPixel,
                     accent.r, accent.g, accent.b, 0.95f);
        } else if (armorFull || maxed) {
            right = armorFull ? "FULL" : "MAX";
            rightPixel = 1.32f * ui;
            rightW = measureText(right, rightPixel);
            rightX = left + cardW - 10.0f * ui - rightW;
            drawText(rightX, top - 16.0f * ui, right, rightPixel,
                     0.55f, 0.55f, 0.48f, 0.90f);
        } else {
            bool affordable = money >= prices[i];
            drawText(rightX, top - 16.0f * ui, right, rightPixel,
                     affordable ? 0.92f : 0.78f,
                     affordable ? 0.78f : 0.30f,
                     affordable ? 0.32f : 0.26f, 0.94f);
        }
    }

    glColor4f(0.62f, 0.58f, 0.40f, 0.38f);
    glBegin(GL_QUADS);
    glVertex2f(px + 28.0f * ui, py + 44.0f * ui);
    glVertex2f(px + panelW - 28.0f * ui, py + 44.0f * ui);
    glVertex2f(px + panelW - 28.0f * ui, py + 45.0f * ui);
    glVertex2f(px + 28.0f * ui, py + 45.0f * ui);
    glEnd();

    std::string footer = "CLICK OR 1-9 / 0 TO BUY     B / ESC CLOSE";
    float footerPixel = 1.45f * ui;
    float footerW = measureText(footer, footerPixel);
    drawText(cx - footerW * 0.5f, py + 20.0f * ui, footer, footerPixel,
             0.66f, 0.65f, 0.56f, 0.82f);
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
    float panelH = 470.0f * ui;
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

    const char* shortTypes[5] = {"RIF", "HVY", "SCT", "SNP", "SHG"};
    const char* fullTypes[5] = {"RIFLEMAN", "HEAVY", "SCOUT", "SNIPER", "SHOTGUNNER"};
    int typeCounts[5] = {0, 0, 0, 0, 0};
    for (auto* enemy : _game->getEnemies()) {
        if (enemy->isDead()) continue;
        for (int t = 0; t < 5; t++) {
            if (std::string(enemy->getTypeName()) == fullTypes[t]) typeCounts[t]++;
        }
    }
    std::string mix;
    for (int t = 0; t < 5; t++) {
        if (typeCounts[t] <= 0) continue;
        if (!mix.empty()) mix += "  ";
        mix += std::to_string(typeCounts[t]) + " " + shortTypes[t];
    }
    if (mix.empty()) mix = "CLEAR";

    auto* player = _game->getPlayer();
    std::string armor = player
                            ? std::to_string(player->getArmor()) + " / " +
                                  std::to_string(player->getMaxArmor())
                            : "-";

    const char* labels[9] = {
        "KILLS",
        "HEADSHOT KILLS",
        "DEATHS",
        "ACCURACY",
        "SHOTS HIT",
        "ENEMIES LEFT",
        "ENEMY MIX",
        "BALANCE",
        "ARMOR"
    };
    std::string values[9] = {
        std::to_string(_game->getKillCount()),
        std::to_string(_game->getHeadshotKillCount()),
        deaths,
        accuracy,
        shots,
        enemies,
        mix,
        "$" + std::to_string(_game->getMoney()),
        armor
    };

    float rowPixel = 2.0f * ui;
    float rowH = 29.0f * ui;
    float rowY = py + panelH - 142.0f * ui;
    for (int i = 0; i < 9; i++) {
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

    float bandH = 84.0f * ui;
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

    int reward = _game->getLastRoundReward();
    if (reward > 0) {
        std::string rewardLine = "ROUND REWARD +$" + std::to_string(reward);
        if (lost && _game->getLossStreak() > 1) {
            rewardLine += "   LOSING STREAK x" +
                          std::to_string(_game->getLossStreak());
        }
        float rewardPixel = 1.5f * ui;
        float rewardW = measureText(rewardLine, rewardPixel);
        drawText(cx - rewardW * 0.5f, cy - 46.0f * ui, rewardLine, rewardPixel,
                 0.58f, 0.90f, 0.50f, 0.90f);
    }
}
