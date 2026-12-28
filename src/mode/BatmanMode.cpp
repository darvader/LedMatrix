#include "BatmanMode.h"
#include "../app/Config.h"
#include "../util/Colors.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

namespace {
constexpr float TWO_PI_F = 6.2831853f;

struct Point {
    int8_t x, y;
};
struct Tower {
    uint8_t x, w, top;
};

#ifdef ESP32
constexpr int16_t OVAL_X = 64, OVAL_Y = 26, OVAL_RX = 49, OVAL_RY = 25;
constexpr int16_t CLOCK_X = 41, CLOCK_Y = 23;
constexpr uint8_t SPEED_SCALE = 2;

// Right half of the bat, relative to the centre of the oval: head, ear,
// shoulder, wing, scalloped lower edge, tail. The left half is mirrored.
constexpr Point BAT[] = {
    {0, -12}, {2, -12}, {4, -18}, {6, -10}, {8, -7}, {13, -7}, {16, -10}, {17, -17},
    {24, -17}, {31, -14}, {37, -9}, {41, -2}, {42, 6},
    {38, 4}, {34, 5}, {31, 8}, {29, 13},
    {25, 9}, {20, 8}, {16, 10}, {13, 16},
    {10, 11}, {6, 11}, {3, 14}, {0, 20}
};

constexpr int16_t STREET_Y = 62;
constexpr Tower TOWERS[] = {
    {0, 9, 30}, {9, 7, 37}, {16, 8, 42}, {24, 10, 48}, {34, 9, 52}, {43, 12, 55}, {55, 9, 53},
    {64, 11, 56}, {75, 9, 52}, {84, 10, 49}, {94, 8, 44}, {102, 9, 38}, {111, 8, 35}, {119, 9, 30}
};
constexpr int16_t LAMP_X = 4, LAMP_Y = 28;

// Batman hangs on a rope and swings just below the oval.
constexpr int16_t PIVOT_Y = -20;
constexpr float ROPE = 77.0f, SWING = 1.22f;
constexpr float CAR_SPEED = 36.0f, BATARANG_SPEED = 85.0f;
constexpr int16_t BATARANG_Y = 41;
#else
constexpr int16_t OVAL_X = 31, OVAL_Y = 13, OVAL_RX = 31, OVAL_RY = 13;
constexpr int16_t CLOCK_X = 8, CLOCK_Y = 10;
constexpr uint8_t SPEED_SCALE = 1;

constexpr Point BAT[] = {
    {0, -7}, {1, -7}, {2, -10}, {3, -6}, {4, -5}, {8, -5}, {9, -9},
    {15, -9}, {21, -7}, {25, -4}, {27, 0}, {27, 3},
    {24, 5}, {21, 6}, {20, 8}, {17, 5}, {13, 5}, {11, 6}, {9, 9},
    {7, 6}, {4, 6}, {2, 7}, {0, 11}
};

constexpr int16_t STREET_Y = 32;
constexpr Tower TOWERS[] = {
    {0, 5, 21}, {5, 4, 24}, {9, 6, 26}, {15, 5, 28}, {20, 7, 29}, {27, 6, 28},
    {33, 7, 29}, {40, 6, 28}, {46, 7, 27}, {53, 5, 25}, {58, 6, 21}
};
constexpr int16_t LAMP_X = 2, LAMP_Y = 20;

constexpr int16_t PIVOT_Y = -12;
constexpr float ROPE = 41.0f, SWING = 1.10f;
constexpr float CAR_SPEED = 19.0f, BATARANG_SPEED = 40.0f;
constexpr int16_t BATARANG_Y = 20;
#endif

constexpr uint8_t BAT_POINTS = sizeof(BAT) / sizeof(BAT[0]);

constexpr uint16_t rgb(uint8_t r, uint8_t g, uint8_t b) {
    return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
}

constexpr uint16_t BAT_YELLOW = rgb(255, 195, 0);
constexpr uint16_t FLASH = rgb(205, 215, 255);
constexpr uint16_t JOKER_PURPLE = rgb(170, 20, 255);
constexpr uint16_t JOKER_GREEN = rgb(30, 230, 30);

// Lightning flickers: on, short gap, on again.
constexpr uint32_t BOLT_MS = 420;

constexpr uint32_t FLARE_MS = 2200;

// Phases of the Bat-Signal: search, lock on to the symbol, shine, fade out.
constexpr uint32_t SIGNAL_SEARCH = 4500, SIGNAL_LOCKED = 5500, SIGNAL_FADE = 11000, SIGNAL_END = 12000;
constexpr uint32_t VANISH_MS = 1800;
constexpr uint32_t SWING_MS = 5200;
constexpr uint32_t LAUGH_MS = 6000, HA_MS = 420;

// Sprites face right. Each character is a colour, see spriteColor().
#ifdef ESP32
constexpr uint8_t CAR_W = 24, CAR_H = 8;
const char* const CAR[CAR_H] = {
    "H.......................",
    "HH.......HHHH...........",
    "HKH....HHcccHHH.........",
    "HKKHHHHKccccKKKHHHHH....",
    "KKKKKKKKKKKKKKKKKKKKHHH.",
    "KKKwwwKKKKKKKKKKwwwKKKKl",
    ".KwwwwwKKKKKKKKwwwwwKKK.",
    "...www..........www....."
};
constexpr int16_t WHEEL_COLS[2] = {4, 17};
constexpr int16_t EXHAUST_ROW = 4, LIGHT_ROW = 5;

constexpr uint8_t HERO_W = 10, HERO_H = 11;
const char* const HERO[HERO_H] = {
    ".........g",
    ".....k.k.g",
    ".....kkk.g",
    "..kkkkwfgg",
    ".kkkkkgggg",
    "kkkkkgggg.",
    "kkkkgggg..",
    "kkk.yyyy..",
    "kk..gggg..",
    "k...gg.ggk",
    "....kk..kk"
};

constexpr uint8_t GARGOYLE_W = 8, GARGOYLE_H = 6;
const char* const GARGOYLE[GARGOYLE_H] = {
    "..s.....",
    ".ss..s.s",
    "sss..sss",
    ".ssssses",
    "..sssss.",
    ".ss.s.s."
};
#else
constexpr uint8_t CAR_W = 13, CAR_H = 5;
const char* const CAR[CAR_H] = {
    "H............",
    "HH..HcH......",
    "HKHHccKHHH...",
    "KKwKKKKKKwKKl",
    ".www....www.."
};
constexpr int16_t EXHAUST_ROW = 3, LIGHT_ROW = 3;

constexpr uint8_t HERO_W = 6, HERO_H = 5;
const char* const HERO[HERO_H] = {
    "..k.kg",
    ".kkwfg",
    "kkkggg",
    "kk.yy.",
    "k.gg.g"
};
#endif

constexpr uint8_t SWARM_W = 7, SWARM_H = 3;
const char* const SWARM_BAT[2][SWARM_H] = {
    {
        "vv...vv",
        ".vvvvv.",
        "...v..."
    },
    {
        "...v...",
        ".vvvvv.",
        "vv...vv"
    }
};

uint16_t spriteColor(char c) {
    switch (c) {
        case 'H': return rgb(105, 115, 165);  // car body, lit edges
        case 'K': return rgb(28, 32, 62);     // car body
        case 'c': return rgb(40, 150, 200);   // cockpit
        case 'w': return rgb(120, 120, 130);  // wheels, eyes
        case 'l': return rgb(255, 245, 190);  // headlight
        case 'k': return rgb(45, 60, 175);    // cape and cowl
        case 'g': return rgb(125, 125, 140);  // suit
        case 'y': return rgb(255, 195, 0);    // belt
        case 'f': return rgb(235, 150, 100);  // skin
        case 's': return rgb(48, 50, 66);     // stone
        case 'e': return rgb(255, 20, 0);     // glowing eye
        default:  return rgb(110, 75, 165);   // 'v': small bats
    }
}

// Small repeatable pseudo random number for windows and lightning.
uint16_t hash(uint16_t a, uint16_t b) {
    uint32_t h = a * 7919u + b * 104729u + 12345u;
    h ^= h >> 7;
    h *= 2654435761u;
    return h >> 16;
}
}

BatmanMode::BatmanMode(IDisplay* display, TimeService* timeService)
    : display_(display), timeService_(timeService),
      oval_{}, ovalHalf_{}, drops_{}, stars_{}, bats_{} {}

void BatmanMode::init() {
    static_assert(SCENE_W == MATRIX_WIDTH && SCENE_H == MATRIX_HEIGHT,
                  "scene arrays must cover the full display");
    sceneMs_ = 0;
    buildOval();
    for (Drop& drop : drops_) {
        drop.x = random(SCENE_W + SCENE_H / 3);
        drop.y = random(SCENE_H);
        drop.speed = random(28, 46) * SPEED_SCALE;
    }
    for (Pixel& star : stars_) {
        // Not behind the time, which has no symbol around it at first.
        do {
            star.x = random(SCENE_W);
            star.y = random(LAMP_Y);
        } while (star.x >= CLOCK_X - 1 && star.x <= CLOCK_X + 47 && star.y >= CLOCK_Y - 1 && star.y <= CLOCK_Y + 7);
    }
    for (Bat& bat : bats_) bat.active = false;
    batWaitMs_ = 9000;

    lastSecond_ = -1;
    secondMs_ = 0;
    flareMs_ = 0;
    reveal_ = 0;
    boltSeed_ = 0;
    boltWaitMs_ = random(8000, 15000);
    scene_ = Scene::None;
    nextScene_ = Scene::Signal;
    sceneWaitMs_ = 3000;

    lastUpdateMs_ = millis();
    // Clear the old mode in both buffers before the first frame.
    display_->clearScreen();
    display_->showBuffer();
    display_->clearScreen();
    display_->setFont();
    display_->setTextWrap(false);
    initialized_ = true;
}

void BatmanMode::cleanup() {
    initialized_ = false;
}

void BatmanMode::update() {
    if (!initialized_) init();

    const uint32_t now = millis();
    uint32_t dtMs = now - lastUpdateMs_;
    lastUpdateMs_ = now;
    // Network activity or switching the display off must not cause large jumps.
    if (dtMs > 100) dtMs = 100;
    sceneMs_ += dtMs;

    int h24, m, s;
    timeService_->getLocalTime(h24, m, s);
    updateScene(dtMs);
    updateSymbol(dtMs, s);

    display_->showBuffer();
    display_->clearScreen();
    // Everything drawn before the symbol disappears behind it.
    drawStars();
    updateLightning(dtMs);
    if (scene_ == Scene::Signal) drawSignal();
    drawSkyline();
    updateRain(dtMs);
    updateBats(dtMs);
    if (scene_ == Scene::Batman) drawRope();
    if (reveal_ > 0) {
        drawHalo();
        drawSymbol();
    }
    if (scene_ == Scene::Batmobile) drawBatmobile();
    if (scene_ == Scene::Batman) drawBatman();
    if (scene_ == Scene::Joker) {
        drawLaughter();
        drawBatarang();
    }
    drawClock(h24, m, s);
}

// --- Helpers ---------------------------------------------------------------

float BatmanMode::wave(uint32_t periodMs, float phase) const {
    return sinf(TWO_PI_F * (sceneMs_ % periodMs) / periodMs + phase);
}

void BatmanMode::drawPoint(int16_t x, int16_t y, uint16_t color) {
    if (x >= 0 && x < MATRIX_WIDTH && y >= 0 && y < MATRIX_HEIGHT) {
        display_->drawPixel(x, y, color);
    }
}

void BatmanMode::drawLine(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint16_t color) {
    const int16_t dx = abs(x1 - x0), dy = -abs(y1 - y0);
    const int16_t sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1;
    int16_t error = dx + dy;
    while (true) {
        drawPoint(x0, y0, color);
        if (x0 == x1 && y0 == y1) return;
        const int16_t twice = 2 * error;
        if (twice >= dy) { error += dy; x0 += sx; }
        if (twice <= dx) { error += dx; y0 += sy; }
    }
}

void BatmanMode::drawSprite(const char* const* rows, uint8_t w, uint8_t h,
                            int16_t x, int16_t y, bool mirror) {
    for (uint8_t row = 0; row < h; ++row) {
        for (uint8_t col = 0; col < w; ++col) {
            const char c = rows[row][col];
            if (c == '.') continue;
            drawPoint(x + (mirror ? w - 1 - col : col), y + row, spriteColor(c));
        }
    }
}

// --- Symbol ----------------------------------------------------------------

// Walk around the oval once and keep every pixel of the line in order.
void BatmanMode::buildOval() {
    constexpr uint16_t STEPS = 720;
    memset(ovalHalf_, 0, sizeof(ovalHalf_));
    ovalCount_ = 0;
    for (uint16_t i = 0; i < STEPS; ++i) {
        const float angle = TWO_PI_F * i / STEPS;
        const uint8_t x = static_cast<uint8_t>(OVAL_X + static_cast<int16_t>(roundf(OVAL_RX * sinf(angle))));
        const uint8_t y = static_cast<uint8_t>(OVAL_Y - static_cast<int16_t>(roundf(OVAL_RY * cosf(angle))));
        if (ovalCount_ > 0 && oval_[ovalCount_ - 1].x == x && oval_[ovalCount_ - 1].y == y) continue;
        if (ovalCount_ > 1) {
            // Drop corner pixels, so that the line is one pixel wide everywhere.
            const Pixel& before = oval_[ovalCount_ - 2];
            if (abs(before.x - x) <= 1 && abs(before.y - y) <= 1) --ovalCount_;
        }
        if (ovalCount_ == OVAL_MAX) break;
        oval_[ovalCount_++] = {x, y};
    }
    if (ovalCount_ > 1 && oval_[ovalCount_ - 1].x == oval_[0].x && oval_[ovalCount_ - 1].y == oval_[0].y) {
        --ovalCount_;
    }
    for (uint16_t i = 0; i < ovalCount_; ++i) {
        const uint8_t half = abs(oval_[i].x - OVAL_X);
        if (half > ovalHalf_[oval_[i].y]) ovalHalf_[oval_[i].y] = half;
    }
}

// The Bat-Signal brings the symbol, and it leaves again after Batman.
bool BatmanMode::symbolCalled() const {
    if (scene_ == Scene::Signal) return sceneAgeMs_ >= SIGNAL_SEARCH;
    return scene_ == Scene::Batman || nextScene_ != Scene::Signal;
}

bool BatmanMode::insideOval(int16_t x, int16_t y) const {
    return y >= OVAL_Y - OVAL_RY && y <= OVAL_Y + OVAL_RY && abs(x - OVAL_X) <= ovalHalf_[y];
}

void BatmanMode::updateSymbol(uint32_t dtMs, uint8_t second) {
    if (symbolCalled()) {
        reveal_ = fminf(1.0f, reveal_ + dtMs / static_cast<float>(SIGNAL_LOCKED - SIGNAL_SEARCH));
    } else {
        reveal_ = fmaxf(0.0f, reveal_ - dtMs / static_cast<float>(VANISH_MS));
    }
    if (second != lastSecond_) {
        // A new minute: the symbol flares up and sends out its bats.
        if (lastSecond_ >= 0 && second < lastSecond_ && reveal_ >= 1) {
            flareMs_ = FLARE_MS;
            releaseBats(BATS);
        }
        lastSecond_ = second;
        secondMs_ = 0;
    } else {
        secondMs_ += dtMs;
    }
    flareMs_ = flareMs_ > dtMs ? flareMs_ - dtMs : 0;

    const float progress = (second + (secondMs_ < 1000 ? secondMs_ / 1000.0f : 1.0f)) / 60.0f;
    head_ = static_cast<uint16_t>(progress * ovalCount_) % ovalCount_;

    // The outline breathes, and shines while the Bat-Signal or the flare is on.
    float light = flareMs_ / static_cast<float>(FLARE_MS);
    const float signal = signalLock();
    if (signal > light) light = signal;
    const float idle = 140 + 25 * wave(5200);
    glow_ = static_cast<uint8_t>(idle + (255 - idle) * light);
    halo_ = static_cast<uint8_t>(light * (100 + 20 * wave(700)));
}

uint16_t BatmanMode::symbolColor(int16_t x, uint16_t index) const {
    if (flashing()) return FLASH;
    if (scene_ == Scene::Joker && !batarangPassed(x)) {
        const uint16_t color = (index / 7 + sceneMs_ / 160) % 2 == 0 ? JOKER_PURPLE : JOKER_GREEN;
        // He sneaks in: the colours take over within the first second.
        const uint16_t threshold = sceneAgeMs_ / 4;
        if (hash(index, 77) % 256 < threshold) return dim565(color, 175 + hash(index, sceneMs_ / 90) % 80);
    }
    return dim565(BAT_YELLOW, glow_);
}

// Light around the oval. The inner half is erased again by drawSymbol().
void BatmanMode::drawHalo() {
    if (halo_ < 12) return;
    for (int8_t distance = 2; distance >= 1; --distance) {
        const uint16_t color = dim565(BAT_YELLOW, distance == 1 ? halo_ : halo_ / 3);
        for (uint16_t i = 0; i < ovalCount_; ++i) {
            const int16_t x = oval_[i].x, y = oval_[i].y;
            drawPoint(x + (x < OVAL_X ? -distance : distance), y, color);
            drawPoint(x, y + (y < OVAL_Y ? -distance : distance), color);
        }
    }
}

void BatmanMode::drawSymbol() {
    const uint8_t strength = static_cast<uint8_t>(255 * reveal_);
    // While it fades in or out, the city and the searchlight show through.
    if (reveal_ >= 1) {
        for (int16_t y = OVAL_Y - OVAL_RY; y <= OVAL_Y + OVAL_RY; ++y) {
            display_->fillRect(OVAL_X - ovalHalf_[y], y, 2 * ovalHalf_[y] + 1, 1, myBLACK);
        }
    }

    constexpr uint16_t TRAIL = 9 * SPEED_SCALE;
    for (uint16_t i = 0; i < ovalCount_; ++i) {
        uint16_t color = symbolColor(oval_[i].x, i);
        // A bright spark runs around once a minute, like a second hand.
        const uint16_t behind = (head_ + ovalCount_ - i) % ovalCount_;
        if (behind < TRAIL) {
            const uint8_t level = 255 - 200 * behind / TRAIL;
            color = behind < SPEED_SCALE ? rgb(255, 255, 235) : dim565(rgb(255, 240, 130), level > 150 ? level : 150);
        }
        drawPoint(oval_[i].x, oval_[i].y, dim565(color, strength));
    }

    for (uint8_t i = 0; i + 1 < BAT_POINTS; ++i) {
        for (int8_t side = -1; side <= 1; side += 2) {
            drawEdge(OVAL_X + side * BAT[i].x, OVAL_Y + BAT[i].y,
                     OVAL_X + side * BAT[i + 1].x, OVAL_Y + BAT[i + 1].y);
        }
    }
}

// Line of the bat. Each pixel gets its own colour from symbolColor().
void BatmanMode::drawEdge(int16_t x0, int16_t y0, int16_t x1, int16_t y1) {
    const uint8_t strength = static_cast<uint8_t>(255 * reveal_);
    const int16_t steps = abs(x1 - x0) > abs(y1 - y0) ? abs(x1 - x0) : abs(y1 - y0);
    for (int16_t i = 0; i <= steps; ++i) {
        const float t = static_cast<float>(i) / steps;
        // Round away from the centre line, so that both halves look the same.
        const int16_t x = OVAL_X + static_cast<int16_t>(roundf((x0 - OVAL_X) + (x1 - x0) * t));
        const int16_t y = static_cast<int16_t>(floorf(y0 + (y1 - y0) * t + 0.5f));
        drawPoint(x, y, dim565(symbolColor(x, abs(x - OVAL_X) + y), strength));
    }
}

void BatmanMode::drawClock(int h24, int m, int s) {
    display_->setTextSize(1);
    display_->setTextColor(rgb(255, 238, 205));
    display_->setCursor(CLOCK_X, CLOCK_Y);
    display_->printf("%02d %02d %02d", h24, m, s);
    display_->setTextColor(BAT_YELLOW);
    for (uint8_t i = 0; i < 2; ++i) {
        display_->setCursor(CLOCK_X + 12 + i * 18, CLOCK_Y);
        display_->print(":");
    }
}

// --- Gotham City -----------------------------------------------------------

void BatmanMode::drawStars() {
    for (uint8_t i = 0; i < STARS; ++i) {
        const uint8_t level = 60 + 45 * wave(2100 + i * 370, i * 1.3f);
        drawPoint(stars_[i].x, stars_[i].y, rgb(level, level, level + level / 3));
    }
}

void BatmanMode::drawSkyline() {
    const bool flash = flashing();
    const uint16_t edge = flash ? rgb(150, 160, 205) : rgb(36, 42, 78);
    for (const Tower& tower : TOWERS) {
        const int16_t bottom = STREET_Y;
        // Neighbours share a wall, so that it stays one pixel wide.
        const int16_t right = tower.x + tower.w < SCENE_W ? tower.x + tower.w : SCENE_W - 1;
        const int16_t width = right - tower.x + 1;
        display_->fillRect(tower.x + 1, tower.top, width - 1, bottom - tower.top, myBLACK);
        display_->fillRect(tower.x, tower.top, width, 1, edge);
        display_->drawFastVLine(tower.x, tower.top, bottom - tower.top, edge);
        display_->drawFastVLine(right, tower.top, bottom - tower.top, edge);

        for (int16_t y = tower.top + 2; y < bottom - 1; y += SPEED_SCALE + 1) {
            for (int16_t x = tower.x + 2; x < right - 1; x += 2) {
                // Somebody switches the light on or off now and then.
                const uint16_t id = hash(x, y);
                const uint32_t period = 9000 + id % 14000;
                if (hash(id, (sceneMs_ + id * 7u) / period) % 100 < 36) {
                    drawPoint(x, y, id % 5 == 0 ? rgb(60, 85, 110) : rgb(130, 85, 18));
                }
            }
        }
    }
#ifdef ESP32
    // Antenna with a red warning light, and a gargoyle watching the city.
    display_->drawFastVLine(12, 31, 6, edge);
    if (sceneMs_ % 1800 < 900) drawPoint(12, 30, rgb(230, 10, 10));
    drawSprite(GARGOYLE, GARGOYLE_W, GARGOYLE_H, 120, 30 - GARGOYLE_H, true);
    display_->fillRect(0, STREET_Y, MATRIX_WIDTH, 1, rgb(38, 38, 48));
#endif
}

void BatmanMode::updateRain(uint32_t dtMs) {
    const float seconds = dtMs / 1000.0f;
    const uint16_t color = flashing() ? rgb(120, 130, 170) : rgb(34, 46, 74);
    for (Drop& drop : drops_) {
        drop.y += drop.speed * seconds;
        drop.x -= drop.speed * seconds * 0.3f;
        if (drop.y > STREET_Y) {
            drop.y = -random(8);
            drop.x = random(SCENE_W + SCENE_H / 3);
        }
        for (uint8_t i = 0; i < SPEED_SCALE + 1; ++i) {
            drawPoint(static_cast<int16_t>(floorf(drop.x + i * 0.3f)),
                      static_cast<int16_t>(floorf(drop.y)) - i, color);
        }
    }
}

bool BatmanMode::flashing() const {
    return boltSeed_ != 0 && (boltAgeMs_ < 110 || (boltAgeMs_ > 190 && boltAgeMs_ < 300));
}

void BatmanMode::updateLightning(uint32_t dtMs) {
    if (boltSeed_ == 0) {
        if (dtMs < boltWaitMs_) {
            boltWaitMs_ -= dtMs;
            return;
        }
        boltSeed_ = random(1, 30000);
        boltAgeMs_ = 0;
    } else {
        boltAgeMs_ += dtMs;
        if (boltAgeMs_ >= BOLT_MS) {
            boltSeed_ = 0;
            boltWaitMs_ = random(20000, 40000);
            return;
        }
    }
    drawBolt();
}

void BatmanMode::drawBolt() {
    const uint16_t color = flashing() ? rgb(225, 230, 255) : rgb(70, 75, 130);
    // It strikes beside the oval, on the left or on the right.
    const int8_t side = boltSeed_ % 2 == 0 ? 1 : -1;
    int16_t x = side > 0 ? SCENE_W - 5 * SPEED_SCALE : 5 * SPEED_SCALE;
    int16_t y = 0;
    for (uint8_t i = 0; y < LAMP_Y; ++i) {
        const int16_t nextY = y + 2 * SPEED_SCALE + hash(boltSeed_, i) % 3;
        const int16_t reach = 1 + hash(boltSeed_, i + 40) % (2 * SPEED_SCALE);
        const int16_t nextX = x + (i % 2 == 0 ? side : -side) * reach;
        drawLine(x, y, nextX, nextY, color);
        if (i == 2) {
            drawLine(nextX, nextY, nextX - side * 3 * SPEED_SCALE, nextY + 3 * SPEED_SCALE, dim565(color, 130));
        }
        x = nextX;
        y = nextY;
    }
}

// --- Bats ------------------------------------------------------------------

void BatmanMode::releaseBats(uint8_t count) {
    for (Bat& bat : bats_) {
        if (count == 0) return;
        if (bat.active) continue;
        const float angle = random(628) / 100.0f;
        bat.x = OVAL_X + cosf(angle) * OVAL_RX * 0.8f;
        bat.y = OVAL_Y + sinf(angle) * OVAL_RY * 0.8f;
        const float speed = random(9, 17) * SPEED_SCALE;
        bat.vx = cosf(angle) * speed;
        bat.vy = sinf(angle) * speed * 0.6f - 2.0f * SPEED_SCALE;
        bat.active = true;
        --count;
    }
}

void BatmanMode::updateBats(uint32_t dtMs) {
    if (dtMs >= batWaitMs_) {
        if (reveal_ >= 1) releaseBats(2);
        batWaitMs_ = random(8000, 16000);
    } else {
        batWaitMs_ -= dtMs;
    }
    const float seconds = dtMs / 1000.0f;
    for (uint8_t i = 0; i < BATS; ++i) {
        Bat& bat = bats_[i];
        if (!bat.active) continue;
        bat.x += bat.vx * seconds;
        bat.y += (bat.vy + 5.0f * SPEED_SCALE * wave(900, i * 1.1f)) * seconds;
        if (bat.x < -SWARM_W || bat.x > SCENE_W + SWARM_W || bat.y < -SWARM_H || bat.y > SCENE_H + SWARM_H) {
            bat.active = false;
            continue;
        }
        drawSprite(SWARM_BAT[(sceneMs_ / 110 + i) % 2], SWARM_W, SWARM_H,
                   static_cast<int16_t>(floorf(bat.x)) - SWARM_W / 2, static_cast<int16_t>(floorf(bat.y)) - 1, false);
    }
}

// --- Passing scenes --------------------------------------------------------

void BatmanMode::startScene() {
    scene_ = nextScene_;
    sceneAgeMs_ = 0;
    // The searchlight stands on the left; the gargoyle sits on the right.
    sceneDir_ = scene_ == Scene::Signal || random(2) == 0 ? 1 : -1;
    sceneX_ = sceneDir_ > 0 ? -4 : SCENE_W + 3;
    switch (scene_) {
        case Scene::Signal:    nextScene_ = Scene::Batmobile; break;
        case Scene::Batmobile: nextScene_ = Scene::Joker; break;
        case Scene::Joker:     nextScene_ = Scene::Batman; break;
        default:               nextScene_ = Scene::Signal; break;
    }
}

void BatmanMode::endScene() {
    scene_ = Scene::None;
    sceneWaitMs_ = random(5000, 10001);
}

void BatmanMode::updateScene(uint32_t dtMs) {
    if (scene_ == Scene::None) {
        if (dtMs < sceneWaitMs_) {
            sceneWaitMs_ -= dtMs;
            return;
        }
        startScene();
    }
    sceneAgeMs_ += dtMs;
    const float seconds = dtMs / 1000.0f;
    int16_t tail = 0;

    switch (scene_) {
        case Scene::Signal:
            if (sceneAgeMs_ >= SIGNAL_END) endScene();
            return;
        case Scene::Batman:
            if (sceneAgeMs_ >= SWING_MS) endScene();
            return;
        case Scene::Batmobile:
            sceneX_ += sceneDir_ * CAR_SPEED * seconds;
            tail = CAR_W + 8 * SPEED_SCALE;  // with the jet flame
            break;
        default:
            // The batarang ends the Joker's fun.
            if (sceneAgeMs_ > LAUGH_MS) sceneX_ += sceneDir_ * BATARANG_SPEED * seconds;
            tail = 8;
            break;
    }
    if (sceneX_ > SCENE_W + tail || sceneX_ < -tail) endScene();
}

// How much the Bat-Signal lights up the symbol, 0..1.
float BatmanMode::signalLock() const {
    if (scene_ != Scene::Signal || sceneAgeMs_ < SIGNAL_SEARCH || sceneAgeMs_ >= SIGNAL_END) return 0;
    if (sceneAgeMs_ < SIGNAL_LOCKED) {
        return (sceneAgeMs_ - SIGNAL_SEARCH) / static_cast<float>(SIGNAL_LOCKED - SIGNAL_SEARCH);
    }
    if (sceneAgeMs_ < SIGNAL_FADE) return 1;
    return (SIGNAL_END - sceneAgeMs_) / static_cast<float>(SIGNAL_END - SIGNAL_FADE);
}

void BatmanMode::drawSignal() {
    // Angles from straight up towards the symbol. The beam searches the sky
    // first and then opens up until it covers the whole oval.
    const float lock = sceneAgeMs_ < SIGNAL_LOCKED ? signalLock() : 1.0f;
    const float centre = 0.42f + 0.62f * sinf(sceneAgeMs_ * 0.0021f - 1.2f);
    const float from = (centre - 0.13f) * (1 - lock) + 0.95f * lock;
    const float to = (centre + 0.13f) * (1 - lock) + 1.95f * lock;
    const int32_t fromSin = sinf(from) * 256, fromCos = cosf(from) * 256;
    const int32_t toSin = sinf(to) * 256, toCos = cosf(to) * 256;
    const float fade = sceneAgeMs_ < 500 ? sceneAgeMs_ / 500.0f
                     : (sceneAgeMs_ > SIGNAL_FADE ? signalLock() : 1.0f);

    const int16_t reveal = static_cast<int16_t>(256 * reveal_);
    for (int16_t y = 0; y < OVAL_Y + OVAL_RY; ++y) {
        const int16_t up = LAMP_Y - y;
        for (int16_t x = 0; x < SCENE_W; ++x) {
            const int16_t side = x - LAMP_X;
            if (side * fromCos < up * fromSin || side * toCos > up * toSin) continue;
            const int16_t distance = abs(side) + abs(up);
            int16_t level = 120 - distance * (2 / SPEED_SCALE);
            // The light gives way to the symbol.
            if (reveal > 0 && insideOval(x, y)) level = level * (256 - reveal) / 256;
            // Darker levels would turn green or red in 16 bit colour.
            if (level < 25) continue;
            display_->drawPixel(x, y, dim565(rgb(255, 225, 120), static_cast<uint8_t>(level * fade)));
        }
    }
    display_->fillRect(LAMP_X - 1, LAMP_Y, 3, 2, rgb(120, 120, 135));
    drawPoint(LAMP_X + 1, LAMP_Y, rgb(255, 250, 215));
}

void BatmanMode::drawBatmobile() {
    const bool mirror = sceneDir_ < 0;
    const int16_t front = static_cast<int16_t>(floorf(sceneX_));
    const int16_t top = STREET_Y - CAR_H;
    // Column "back" pixels behind the nose, for something w pixels wide.
    const auto left = [&](int16_t back, int16_t w) -> int16_t {
        return mirror ? front + back : front - back - w + 1;
    };

    // Headlight cone on the street ahead.
    for (int16_t i = 1; i <= 8 * SPEED_SCALE; ++i) {
        const uint16_t light = dim565(rgb(255, 235, 150), 110 - 95 * i / (8 * SPEED_SCALE));
        const int16_t spread = i / 5;
        for (int16_t dy = -spread; dy <= spread; ++dy) {
            const int16_t y = top + LIGHT_ROW + dy;
            if (y < STREET_Y) drawPoint(left(-i, 1), y, light);
        }
    }
    drawSprite(CAR, CAR_W, CAR_H, left(0, CAR_W), top, mirror);

    // Jet flame, a different length every few frames.
    const uint8_t length = 2 * SPEED_SCALE + hash(sceneMs_ / 50, 5) % (3 * SPEED_SCALE);
    for (uint8_t i = 0; i < length; ++i) {
        const uint16_t color = i < length / 3 ? rgb(255, 245, 170)
                             : (i < 2 * length / 3 ? rgb(255, 140, 0) : rgb(190, 30, 0));
        drawPoint(left(CAR_W + i, 1), top + EXHAUST_ROW, color);
#ifdef ESP32
        if (i < length / 2) drawPoint(left(CAR_W + i, 1), top + EXHAUST_ROW + 1, rgb(255, 110, 0));
#endif
    }
#ifdef ESP32
    // One dark spoke per wheel makes them turn.
    const uint8_t turn = sceneMs_ / 60 % 4;
    const int8_t dx = turn == 0 ? 1 : (turn == 2 ? -1 : 0);
    const int8_t dy = turn == 1 ? 1 : (turn == 3 ? -1 : 0);
    for (const int16_t col : WHEEL_COLS) {
        const int16_t hub = left(CAR_W - 1 - col, 1);
        drawPoint(hub, top + 6, myBLACK);
        drawPoint(hub + dx, top + 6 + dy, myBLACK);
    }
#endif
}

// Batman swings like a pendulum: slow outside the display, fast at the bottom.
void BatmanMode::batmanPosition(int16_t& x, int16_t& y) const {
    const float angle = -SWING * cosf(PI * sceneAgeMs_ / SWING_MS) * sceneDir_;
    x = OVAL_X + static_cast<int16_t>(roundf(ROPE * sinf(angle)));
    y = PIVOT_Y + static_cast<int16_t>(roundf(ROPE * cosf(angle)));
}

void BatmanMode::drawRope() {
    int16_t x, y;
    batmanPosition(x, y);
    drawLine(x + sceneDir_ * (HERO_W - 1 - HERO_W / 2), y - HERO_H / 2, OVAL_X, PIVOT_Y, rgb(95, 95, 110));
}

void BatmanMode::drawBatman() {
    int16_t x, y;
    batmanPosition(x, y);
    const bool mirror = sceneDir_ < 0;
    const int16_t spriteX = mirror ? x - (HERO_W - 1 - HERO_W / 2) : x - HERO_W / 2;
    drawSprite(HERO, HERO_W, HERO_H, spriteX, y - HERO_H / 2, mirror);
}

// The batarang restores everything it has flown past.
bool BatmanMode::batarangPassed(int16_t x) const {
    return sceneDir_ > 0 ? x < sceneX_ : x > sceneX_;
}

void BatmanMode::drawLaughter() {
#ifdef ESP32
    static const Pixel SPOTS[] = {{1, 1}, {105, 48}, {105, 1}, {1, 48}};
    constexpr uint8_t SIZE = 2;
#else
    static const Pixel SPOTS[] = {{2, 25}, {50, 25}};
    constexpr uint8_t SIZE = 1;
#endif
    constexpr uint8_t COUNT = sizeof(SPOTS) / sizeof(SPOTS[0]);
    display_->setTextSize(SIZE);
    for (uint8_t i = 0; i < COUNT; ++i) {
        const uint32_t from = 900 + i * HA_MS;
        if (sceneAgeMs_ < from || batarangPassed(SPOTS[i].x + 6 * SIZE)) continue;
        // Each "HA" shakes with laughter, one after the other.
        const uint32_t beat = (sceneAgeMs_ - from) / 90;
        const bool shaking = beat % (COUNT * 4) < 5;
        const int16_t shake = shaking && beat % 2 == 1 ? 1 : 0;
        const int16_t x = SPOTS[i].x, y = SPOTS[i].y - (SPOTS[i].y > 0 ? shake : 0);
        display_->fillRect(x - 1, y - 1 + shake, 11 * SIZE + 2, 7 * SIZE + 1, myBLACK);
        const uint16_t color = i % 2 == 0 ? JOKER_GREEN : JOKER_PURPLE;
        display_->setTextColor(shaking ? color : dim565(color, 170));
        display_->setCursor(x, y);
        display_->print("HA");
    }
}

void BatmanMode::drawBatarang() {
    if (sceneAgeMs_ <= LAUGH_MS) return;
    const int16_t x = static_cast<int16_t>(floorf(sceneX_));
    const uint16_t steel = rgb(215, 225, 250);
    // Spinning: wide, slanted, edge on, slanted the other way.
    const int8_t reach = SPEED_SCALE + 1;
    const uint8_t turn = sceneMs_ / 45 % 4;
    const int8_t dx = turn == 2 ? 0 : reach;
    const int8_t dy = turn == 0 ? 0 : (turn == 3 ? -reach : reach);
    drawLine(x - dx, BATARANG_Y - dy, x + dx, BATARANG_Y + dy, steel);
    drawPoint(x, BATARANG_Y - 1, steel);
    for (uint8_t i = 1; i <= 5 * SPEED_SCALE; ++i) {
        drawPoint(x - sceneDir_ * (reach + i), BATARANG_Y, dim565(steel, 130 - 11 * i));
    }
}
