#include "Renderer/Texture.h"

#ifdef __APPLE__
#include <OpenGL/gl.h>
#else
#include <GL/gl.h>
#endif

#include <vector>
#include <array>
#include <cmath>
#include <algorithm>

namespace {

constexpr int kSize = 128;

unsigned int gSeed = 0x2F6E2B1u;

float frand() {
    gSeed ^= gSeed << 13;
    gSeed ^= gSeed >> 17;
    gSeed ^= gSeed << 5;
    return static_cast<float>(gSeed & 0xFFFFFFu) / 16777215.0f;
}

int jitter(int amount) {
    return static_cast<int>((frand() * 2.0f - 1.0f) * amount);
}

std::vector<unsigned char> makeSandstone() {
    std::vector<unsigned char> px(kSize * kSize * 3);
    for (int y = 0; y < kSize; y++) {
        int row = y / 26;
        int offset = (row % 2) * 20;
        for (int x = 0; x < kSize; x++) {
            int localX = (x + offset) % 40;
            int localY = y % 26;
            bool mortar = localX < 3 || localY < 2;
            int blockTone = ((row * 7 + localX / 20) % 3 - 1) * 7;
            int v = 208 + blockTone + jitter(16);
            if (mortar) v -= 70;
            int i = (y * kSize + x) * 3;
            px[i] = static_cast<unsigned char>(std::clamp(v + 8, 0, 255));
            px[i + 1] = static_cast<unsigned char>(std::clamp(v + 3, 0, 255));
            px[i + 2] = static_cast<unsigned char>(std::clamp(v - 5, 0, 255));
        }
    }
    return px;
}

std::vector<unsigned char> makeConcrete() {
    std::vector<unsigned char> px(kSize * kSize * 3);
    for (int y = 0; y < kSize; y++) {
        for (int x = 0; x < kSize; x++) {
            int v = 196 + jitter(18) + static_cast<int>(8 * sinf(x * 0.11f + y * 0.07f));
            int i = (y * kSize + x) * 3;
            px[i] = static_cast<unsigned char>(std::clamp(v, 0, 255));
            px[i + 1] = static_cast<unsigned char>(std::clamp(v, 0, 255));
            px[i + 2] = static_cast<unsigned char>(std::clamp(v - 4, 0, 255));
        }
    }

    // A few dark hairline cracks
    for (int c = 0; c < 7; c++) {
        float x = frand() * kSize;
        float y = frand() * kSize;
        float angle = frand() * 6.2831f;
        for (int step = 0; step < 55; step++) {
            int ix = static_cast<int>(x) & (kSize - 1);
            int iy = static_cast<int>(y) & (kSize - 1);
            int i = (iy * kSize + ix) * 3;
            px[i] = static_cast<unsigned char>(std::max(0, static_cast<int>(px[i]) - 60));
            px[i + 1] = static_cast<unsigned char>(std::max(0, static_cast<int>(px[i + 1]) - 60));
            px[i + 2] = static_cast<unsigned char>(std::max(0, static_cast<int>(px[i + 2]) - 60));
            angle += (frand() - 0.5f) * 0.55f;
            x += cosf(angle) * 1.2f;
            y += sinf(angle) * 1.2f;
        }
    }
    return px;
}

std::vector<unsigned char> makePlaster() {
    std::vector<unsigned char> px(kSize * kSize * 3);
    for (int y = 0; y < kSize; y++) {
        for (int x = 0; x < kSize; x++) {
            int v = 216 + jitter(12);
            // Subtle damp stains
            float stain = sinf(x * 0.045f) * sinf(y * 0.06f);
            if (stain > 0.45f) v -= static_cast<int>((stain - 0.45f) * 55);
            int i = (y * kSize + x) * 3;
            px[i] = static_cast<unsigned char>(std::clamp(v + 4, 0, 255));
            px[i + 1] = static_cast<unsigned char>(std::clamp(v, 0, 255));
            px[i + 2] = static_cast<unsigned char>(std::clamp(v - 8, 0, 255));
        }
    }
    return px;
}

std::vector<unsigned char> makeBrick() {
    std::vector<unsigned char> px(kSize * kSize * 3);
    for (int y = 0; y < kSize; y++) {
        int row = y / 16;
        int offset = (row % 2) * 16;
        for (int x = 0; x < kSize; x++) {
            int localX = (x + offset) % 32;
            int localY = y % 16;
            bool mortar = localX < 3 || localY < 2;
            int tone = ((row * 5 + localX / 16) % 4 - 2) * 6;
            int v = 192 + tone + jitter(14);
            if (mortar) v = 132 + jitter(8);
            int i = (y * kSize + x) * 3;
            px[i] = static_cast<unsigned char>(std::clamp(v + 10, 0, 255));
            px[i + 1] = static_cast<unsigned char>(std::clamp(v - 2, 0, 255));
            px[i + 2] = static_cast<unsigned char>(std::clamp(v - 12, 0, 255));
        }
    }
    return px;
}

std::vector<unsigned char> makeFloor() {
    std::vector<unsigned char> px(kSize * kSize * 3);
    for (int y = 0; y < kSize; y++) {
        for (int x = 0; x < kSize; x++) {
            int v = 198 + jitter(20) + static_cast<int>(10 * sinf(x * 0.18f + y * 0.12f));
            float grit = frand();
            if (grit > 0.965f) v -= 40;
            int i = (y * kSize + x) * 3;
            px[i] = static_cast<unsigned char>(std::clamp(v + 5, 0, 255));
            px[i + 1] = static_cast<unsigned char>(std::clamp(v, 0, 255));
            px[i + 2] = static_cast<unsigned char>(std::clamp(v - 10, 0, 255));
        }
    }
    return px;
}

std::vector<unsigned char> makeWood() {
    std::vector<unsigned char> px(kSize * kSize * 3);
    for (int y = 0; y < kSize; y++) {
        int plank = y / 21;
        for (int x = 0; x < kSize; x++) {
            int localY = y % 21;
            int base = 186 + (plank % 3) * 9;
            // Grain runs along the plank direction
            float grain = sinf(x * 0.10f + plank * 1.7f) * 10.0f +
                          sinf(x * 0.31f + y * 0.05f) * 5.0f;
            int v = base + static_cast<int>(grain) + jitter(8);
            if (localY < 2) v -= 55;
            if (localY > 19) v -= 18;
            int knot = ((x - 70) * (x - 70) + (y - 40) * (y - 40));
            if (knot < 35) v -= 45;
            int i = (y * kSize + x) * 3;
            px[i] = static_cast<unsigned char>(std::clamp(v + 10, 0, 255));
            px[i + 1] = static_cast<unsigned char>(std::clamp(v, 0, 255));
            px[i + 2] = static_cast<unsigned char>(std::clamp(v - 18, 0, 255));
        }
    }
    return px;
}

std::vector<unsigned char> makeMetal() {
    std::vector<unsigned char> px(kSize * kSize * 3);
    for (int y = 0; y < kSize; y++) {
        for (int x = 0; x < kSize; x++) {
            int v = 182 + jitter(7) + static_cast<int>(7 * sinf(y * 0.5f));
            // Occasional rust / scratches
            if (frand() > 0.985f) v -= 35;
            if (frand() > 0.995f) v -= 45;
            int i = (y * kSize + x) * 3;
            px[i] = static_cast<unsigned char>(std::clamp(v, 0, 255));
            px[i + 1] = static_cast<unsigned char>(std::clamp(v, 0, 255));
            px[i + 2] = static_cast<unsigned char>(std::clamp(v + 3, 0, 255));
        }
    }
    return px;
}

std::vector<unsigned char> makeCloth() {
    std::vector<unsigned char> px(kSize * kSize * 3);
    for (int y = 0; y < kSize; y++) {
        for (int x = 0; x < kSize; x++) {
            int v = 202 + jitter(10);
            if (x % 5 == 0 || y % 5 == 0) v -= 22;
            if (x % 5 == 2 && y % 5 == 2) v += 6;
            int i = (y * kSize + x) * 3;
            px[i] = static_cast<unsigned char>(std::clamp(v + 3, 0, 255));
            px[i + 1] = static_cast<unsigned char>(std::clamp(v, 0, 255));
            px[i + 2] = static_cast<unsigned char>(std::clamp(v - 7, 0, 255));
        }
    }
    return px;
}

unsigned int gTextures[8] = {0};
bool gInitialized = false;

unsigned int upload(const std::vector<unsigned char>& data) {
    unsigned int id = 0;
    glGenTextures(1, &id);
    glBindTexture(GL_TEXTURE_2D, id);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, kSize, kSize, 0,
                 GL_RGB, GL_UNSIGNED_BYTE, data.data());
    return id;
}

} // namespace

void Textures::init() {
    if (gInitialized) return;
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    gTextures[static_cast<int>(Id::Sandstone)] = upload(makeSandstone());
    gTextures[static_cast<int>(Id::Concrete)] = upload(makeConcrete());
    gTextures[static_cast<int>(Id::Plaster)] = upload(makePlaster());
    gTextures[static_cast<int>(Id::Brick)] = upload(makeBrick());
    gTextures[static_cast<int>(Id::Floor)] = upload(makeFloor());
    gTextures[static_cast<int>(Id::Wood)] = upload(makeWood());
    gTextures[static_cast<int>(Id::Metal)] = upload(makeMetal());
    gTextures[static_cast<int>(Id::Cloth)] = upload(makeCloth());

    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
    glBindTexture(GL_TEXTURE_2D, 0);
    glDisable(GL_TEXTURE_2D);
    gInitialized = true;
}

unsigned int Textures::get(Id id) {
    return gTextures[static_cast<int>(id)];
}
