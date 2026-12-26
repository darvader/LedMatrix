#include "SilvesterMode.h"
#include "../app/Config.h"
#include "../util/Colors.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

namespace {
constexpr float TWO_PI_F = 6.2831853f;

#ifdef ESP32
constexpr int16_t S = 2;                     // scale of speeds and distances
constexpr uint8_t CLOCK_SIZE = 2;
constexpr int16_t CLOCK_X = 17, CLOCK_Y = 1;
constexpr int16_t LABEL_Y = 20;
constexpr int16_t STREET_Y = 58;             // first row below the buildings
constexpr int16_t COLUMN_X = 14, TOWER_X = 113;
constexpr int16_t RING_Y = 39, RING_R = 22;
constexpr int16_t BOTTLE_X = 26, GLASS_X = 95;
constexpr int16_t RUG_X = 20;
constexpr uint8_t SPARKS = 40, TRAIL = 4;
#else
constexpr int16_t S = 1;
constexpr uint8_t CLOCK_SIZE = 1;
constexpr int16_t CLOCK_X = 8, CLOCK_Y = 0;
constexpr int16_t LABEL_Y = 10;
constexpr int16_t STREET_Y = 29;
constexpr int16_t COLUMN_X = 5, TOWER_X = 58;
constexpr int16_t RING_Y = 20, RING_R = 11;
constexpr int16_t BOTTLE_X = 12, GLASS_X = 49;
constexpr int16_t RUG_X = 9;
constexpr uint8_t SPARKS = 20, TRAIL = 3;
#endif
constexpr int16_t MID_X = MATRIX_WIDTH / 2;

constexpr uint16_t rgb(uint8_t r, uint8_t g, uint8_t b) {
    return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
}

constexpr uint16_t GOLD = rgb(255, 180, 30);
constexpr uint16_t WARM_WHITE = rgb(255, 238, 205);
constexpr uint16_t SPARK_WHITE = rgb(255, 255, 220);

constexpr int32_t RISE_MS = 950;
constexpr uint16_t GLOW_MS = 700;

// Seconds: the last minute counts down on 31 December.
constexpr uint32_t REAL_COUNT_S = 60;

constexpr uint32_t POP_AT = 2600, POUR_AT = 3600, FULL_AT = 6400, CLINK_AT = 7300;
constexpr uint32_t SINK_AT = 11000, CHAMPAGNE_END = 11600;
constexpr float WALK_SPEED = 14.0f * S;
constexpr float SCROLL_SPEED = 13.0f * S + 8.0f;
constexpr uint32_t PROCEDURE_AT = 1500;
const char PROCEDURE[] = "SAME PROCEDURE AS EVERY YEAR!";

// Sprites face right. Each character is a colour, see spriteColor().
#ifdef ESP32
constexpr uint8_t PIG_W = 16, PIG_H = 8, PIG_LEGS = 2;
const char* const PIG[PIG_H] = {
    "..........pp.pp.",
    ".n.pppppppppppp.",
    "n.ppppppppppepep",
    ".npppppppppppnnn",
    "..pppppppppppnen",
    "..pppppppppppppp",
    "..ppppppppppppp.",
    "...pppppppppp..."
};
const char* const PIG_LEG[2] = {"...pp.p..pp.p...", "...p.pp..p.pp..."};

constexpr uint8_t CLOVER_W = 7, CLOVER_H = 9;
const char* const CLOVER[CLOVER_H] = {
    ".ll.ll.",
    "lll.lll",
    "lll.lll",
    "...G...",
    "lll.lll",
    "lll.lll",
    ".llGll.",
    "...G...",
    "..G...."
};

constexpr uint8_t BOTTLE_W = 9, BOTTLE_H = 19, NECK = 3;
const char* const BOTTLE[BOTTLE_H] = {
    "...yyy...",
    "...yyy...",
    "...yyy...",
    "...GGG...",
    "...GGG...",
    "...GGG...",
    "..GGGGG..",
    ".GGGGGGG.",
    "GGGGGGGGG",
    "GlGGGGGGG",
    "GlGGGGGGG",
    "GyyyyyyyG",
    "GwwwwwwwG",
    "GwwyyywwG",
    "GwwwwwwwG",
    "GyyyyyyyG",
    "GlGGGGGGG",
    "GGGGGGGGG",
    "GGGGGGGGG"
};
constexpr uint8_t GLASS_W = 7, GLASS_H = 13, GLASS_FILL = 7;
const char* const GLASS[GLASS_H] = {
    "g.....g",
    "g.....g",
    "g.....g",
    "g.....g",
    "g.....g",
    "g.....g",
    "g.....g",
    ".g...g.",
    "..ggg..",
    "...g...",
    "...g...",
    "...g...",
    "..ggg.."
};

constexpr uint8_t BUTLER_W = 11, BUTLER_H = 10, BUTLER_LEGS = 4;
const char* const BUTLER[BUTLER_H] = {
    "..hhh......",
    ".hhfff.....",
    "..ffff.....",
    "..fff......",
    ".bwwb......",
    "bbwbbb.....",
    "bbwwbbbffff",
    "bbbbb......",
    ".bbbb......",
    ".bbbb......"
};
const char* const BUTLER_LEG[2][BUTLER_LEGS] = {
    {
        ".bb.bb.....",
        ".b...b.....",
        "bb...b.....",
        "n....nn...."
    },
    {
        "..bbb......",
        "..bb.......",
        "..bb.......",
        "..nnn......"
    }
};
constexpr int16_t TRAY_ROW = 5;

constexpr uint8_t RUG_W = 16, RUG_H = 5;
const char* const RUG[RUG_H] = {
    "...........o..o.",
    "...........oooo.",
    "oko.okok.oooeoeo",
    "okokokokokoooowo",
    "o..o....o..oowwo"
};

constexpr uint8_t QUADRIGA_W = 11, QUADRIGA_H = 5;
const char* const QUADRIGA[QUADRIGA_H] = {
    "....a......",
    "...aa......",
    "...aa.a.a..",
    "..aaaaaaaa.",
    "..a.a.a.a.."
};
#else
constexpr uint8_t PIG_W = 9, PIG_H = 5, PIG_LEGS = 1;
const char* const PIG[PIG_H] = {
    "......p.p",
    "n.ppppppp",
    ".npppepep",
    ".ppppppnn",
    ".ppppppp."
};
const char* const PIG_LEG[2] = {"..p.p.p..", "..pp..pp."};

constexpr uint8_t CLOVER_W = 5, CLOVER_H = 5;
const char* const CLOVER[CLOVER_H] = {
    "ll.ll",
    "ll.ll",
    "..G..",
    "ll.ll",
    "ll.ll"
};

constexpr uint8_t BOTTLE_W = 5, BOTTLE_H = 10, NECK = 1;
const char* const BOTTLE[BOTTLE_H] = {
    "..y..",
    "..y..",
    "..G..",
    ".GGG.",
    "GlGGG",
    "GGGGG",
    "yyyyy",
    "wwwww",
    "yyyyy",
    "GGGGG"
};
constexpr uint8_t GLASS_W = 5, GLASS_H = 8, GLASS_FILL = 4;
const char* const GLASS[GLASS_H] = {
    "g...g",
    "g...g",
    "g...g",
    "g...g",
    ".ggg.",
    "..g..",
    "..g..",
    ".ggg."
};

constexpr uint8_t BUTLER_W = 7, BUTLER_H = 5, BUTLER_LEGS = 2;
const char* const BUTLER[BUTLER_H] = {
    ".hh....",
    ".ff....",
    "bwbb...",
    "bwbbfff",
    "bbb...."
};
const char* const BUTLER_LEG[2][BUTLER_LEGS] = {
    {
        "b.b....",
        "n.nn..."
    },
    {
        ".b.....",
        ".nn...."
    }
};
constexpr int16_t TRAY_ROW = 2;

constexpr uint8_t RUG_W = 9, RUG_H = 3;
const char* const RUG[RUG_H] = {
    ".....o.o.",
    "okokooeoe",
    "okokoooww"
};

constexpr uint8_t QUADRIGA_W = 5, QUADRIGA_H = 2;
const char* const QUADRIGA[QUADRIGA_H] = {
    ".a...",
    ".aaaa"
};
#endif

uint16_t spriteColor(char c) {
    switch (c) {
        case 'p': return rgb(255, 125, 150);  // pig
        case 'n': return rgb(205, 60, 90);    // snout, tail, shoes
        case 'e': return rgb(40, 10, 10);     // eyes
        case 'l': return rgb(40, 215, 50);    // clover
        case 'G': return rgb(0, 100, 30);     // stem, bottle
        case 'y': return rgb(255, 180, 20);   // foil
        case 'w': return rgb(225, 215, 195);  // label, shirt, teeth
        case 'g': return rgb(120, 150, 175);  // glass
        case 'h': return rgb(170, 170, 180);  // hair
        case 'f': return rgb(235, 160, 115);  // skin, tray
        case 'b': return rgb(65, 65, 125);    // tailcoat
        case 'o': return rgb(255, 125, 10);   // tiger
        case 'a': return rgb(50, 175, 125);   // copper of the quadriga
        default:  return rgb(75, 25, 0);      // 'k': stripes
    }
}

// Small repeatable pseudo random number for sparks and people.
uint16_t hash(uint16_t a, uint16_t b) {
    uint32_t h = a * 7919u + b * 104729u + 12345u;
    h ^= h >> 7;
    h *= 2654435761u;
    return h >> 16;
}

int16_t textWidth(const char* text, uint8_t size) {
    return (static_cast<int16_t>(strlen(text)) * 6 - 1) * size;
}

int32_t burstMs(bool lasting) {
    return lasting ? 2900 : 1800;
}
}

SilvesterMode::SilvesterMode(IDisplay* display, TimeService* timeService)
    : display_(display), timeService_(timeService), sin_{}, fireworks_{} {}

void SilvesterMode::init() {
    sceneMs_ = 0;
    for (uint8_t i = 0; i < 64; ++i) {
        sin_[i] = static_cast<int8_t>(roundf(127 * sinf(TWO_PI_F * i / 64)));
    }
    for (Firework& f : fireworks_) f.active = false;
    launchWaitMs_ = 400;
    glowMs_ = 0;
    secondMs_ = 0;
    celebrated_ = false;
    moment_ = NewYearCountdown();
    scene_ = Scene::None;
    nextScene_ = Scene::Pig;
    sceneWaitMs_ = 6000;

    lastUpdateMs_ = millis();
    // Clear the old mode in both buffers before the first frame.
    display_->clearScreen();
    display_->showBuffer();
    display_->clearScreen();
    display_->setFont();
    display_->setTextWrap(false);
    initialized_ = true;
}

void SilvesterMode::cleanup() {
    initialized_ = false;
}

void SilvesterMode::update() {
    if (!initialized_) init();

    const uint32_t now = millis();
    uint32_t dtMs = now - lastUpdateMs_;
    lastUpdateMs_ = now;
    // Network activity or switching the display off must not cause large jumps.
    if (dtMs > 100) dtMs = 100;
    sceneMs_ += dtMs;

    readClock(dtMs);
    updateScene(dtMs);

    display_->showBuffer();
    display_->clearScreen();
    updateFireworks(dtMs);
    const bool free = !counting() && !headline();
    if (free) drawCity();
    switch (scene_) {
        case Scene::Pig:       drawPig(); break;
        case Scene::Champagne: drawChampagne(); break;
        case Scene::Butler:    drawButler(); break;
        default: break;
    }
    drawCrowd();
    if (counting()) drawCountdown();
    if (headline()) drawHeadline();
    if (free && scene_ == Scene::None) drawTimeLeft();
    drawClock();
}

// --- Helpers ---------------------------------------------------------------

float SilvesterMode::wave(uint32_t periodMs, float phase) const {
    return sinf(TWO_PI_F * (sceneMs_ % periodMs) / periodMs + phase);
}

void SilvesterMode::drawPoint(int16_t x, int16_t y, uint16_t color) {
    if (x >= 0 && x < MATRIX_WIDTH && y >= 0 && y < MATRIX_HEIGHT) {
        display_->drawPixel(x, y, color);
    }
}

void SilvesterMode::drawBox(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color) {
    for (int16_t row = 0; row < h; ++row) {
        for (int16_t col = 0; col < w; ++col) drawPoint(x + col, y + row, color);
    }
}

void SilvesterMode::drawSprite(const char* const* rows, uint8_t w, uint8_t h,
                               int16_t x, int16_t y, bool mirror, uint8_t level) {
    for (uint8_t row = 0; row < h; ++row) {
        for (uint8_t col = 0; col < w; ++col) {
            const char c = rows[row][col];
            if (c == '.') continue;
            drawPoint(x + (mirror ? w - 1 - col : col), y + row, dim565(spriteColor(c), level));
        }
    }
}

// Text with a black edge stays readable in front of the fireworks.
void SilvesterMode::drawText(const char* text, int16_t x, int16_t y, uint8_t size, uint16_t color) {
    static const int8_t EDGE[4][2] = {{-1, 0}, {1, 0}, {0, -1}, {0, 1}};
    display_->setTextSize(size);
    display_->setTextColor(myBLACK);
    for (const auto& edge : EDGE) {
        display_->setCursor(x + edge[0], y + edge[1]);
        display_->print(text);
    }
    display_->setTextColor(color);
    display_->setCursor(x, y);
    display_->print(text);
}

void SilvesterMode::drawLabel(const char* text, uint16_t color) {
    drawText(text, MID_X - textWidth(text, 1) / 2, LABEL_Y, 1, color);
}

// --- Time ------------------------------------------------------------------

void SilvesterMode::readClock(uint32_t dtMs) {
    const time_t local = timeService_->getLocalEpoch();
    const uint8_t s = second(local);
    secondMs_ = s != second_ ? 0 : secondMs_ + dtMs;
    hour_ = hour(local);
    minute_ = minute(local);
    second_ = s;
    moment_ = NewYearCountdown::at(year(local), month(local), day(local),
                                   hour_ * 3600ul + minute_ * 60ul + second_);
    if (celebrating() && !celebrated_) salute();
    celebrated_ = celebrating();
}

bool SilvesterMode::counting() const {
    return moment_.before <= (moment_.real ? REAL_COUNT_S : NewYearCountdown::REHEARSAL_COUNT_S);
}

// The year in big digits: at the beginning, and again in between.
bool SilvesterMode::headline() const {
    return celebrating() && (moment_.after < 18 || moment_.after % 30 < 10);
}

void SilvesterMode::drawClock() {
    char text[12];
    snprintf(text, sizeof(text), "%02u %02u %02u", hour_, minute_, second_);
#ifndef ESP32
    // There is only room for one line, so that both take turns.
    if (moment_.real && !counting() && second_ % 16 >= 11) return;
#endif
    drawText(text, CLOCK_X, CLOCK_Y, CLOCK_SIZE,
             celebrating() ? hsvTo565(sceneMs_ / 24, 110, 255) : WARM_WHITE);
    display_->setTextColor(GOLD);
    for (uint8_t i = 0; i < 2; ++i) {
        display_->setCursor(CLOCK_X + (12 + i * 18) * CLOCK_SIZE, CLOCK_Y);
        display_->print(":");
    }
}

// All day long on 31 December: how long the old year still lasts.
void SilvesterMode::drawTimeLeft() {
    if (!moment_.real) return;
    const unsigned h = moment_.before / 3600, m = moment_.before / 60 % 60, s = moment_.before % 60;
    char text[24];
#ifdef ESP32
    snprintf(text, sizeof(text), "%u in %02u:%02u:%02u", moment_.year, h, m, s);
    drawLabel(text, rgb(90, 200, 255));
#else
    if (second_ % 16 < 11) return;
    snprintf(text, sizeof(text), "-%02u:%02u:%02u", h, m, s);
    drawText(text, CLOCK_X - 3, CLOCK_Y, 1, rgb(90, 200, 255));
#endif
}

void SilvesterMode::drawCountdown() {
    const uint32_t left = moment_.before;
    const float part = secondMs_ < 1000 ? secondMs_ / 1000.0f : 1.0f;
    // Green, yellow and finally red.
    const uint8_t hue = left > 10 ? 130 : static_cast<uint8_t>((left - 1) * 9);
    const uint16_t color = hsvTo565(hue, 255, 255);
    const bool wide = left > 9;

    // The ring runs empty once a second.
    if (S == 2 || !wide) {
        const uint8_t steps = S == 1 ? 64 : RING_R * 6;
        const uint8_t gone = static_cast<uint8_t>(ceilf(part * steps));
        for (uint8_t i = 0; i < steps; ++i) {
            // The table is fine enough for the small ring and much faster.
            const float angle = TWO_PI_F * i / steps;
            const float side = S == 1 ? sine(i) : sinf(angle);
            const float up = S == 1 ? cosine(i) : cosf(angle);
            const bool on = i >= gone;
            const int16_t x = MID_X + static_cast<int16_t>(roundf(RING_R * side));
            const int16_t y = RING_Y - static_cast<int16_t>(roundf(RING_R * up));
            drawPoint(x, y, on ? color : dim565(color, 45));
        }
    }

    // Each number pops up large and settles down.
    uint8_t size = wide ? S + 1 : 2 * S;
    if (secondMs_ < 110 && left <= 10) ++size;
    char text[4];
    snprintf(text, sizeof(text), "%u", static_cast<unsigned>(left % 100));
    drawText(text, MID_X - textWidth(text, size) / 2, RING_Y - 7 * size / 2, size,
             secondMs_ < 110 ? SPARK_WHITE : color);
}

void SilvesterMode::drawHeadline() {
    char digits[8];
    snprintf(digits, sizeof(digits), "%04u", moment_.year);
    constexpr uint8_t SIZE = 2 * S;
    constexpr int16_t TOP = 9 * S + 1;
    const int16_t left = MID_X - (23 * SIZE) / 2;
    for (uint8_t i = 0; i < 4; ++i) {
        const char digit[2] = {digits[i], 0};
        // The digits hop one after the other while the colours run through.
        const float hop = wave(1400, -0.8f * i);
        const int16_t y = TOP - (hop > 0.6f ? S / 2 : 0);
        drawText(digit, left + i * 6 * SIZE, y, SIZE, hsvTo565(sceneMs_ / 12 + i * 28, 235, 255));
    }
    // Glitter on the digits.
    for (uint8_t i = 0; i < 4 * S; ++i) {
        const uint16_t spot = hash(sceneMs_ / 90, i);
        drawPoint(left + spot % (23 * SIZE), TOP + (spot >> 8) % (7 * SIZE), SPARK_WHITE);
    }
#ifdef ESP32
    static const char GREETING[] = "HAPPY NEW YEAR";
    drawText(GREETING, MID_X - textWidth(GREETING, 1) / 2, 49, 1, GOLD);
#else
    const char* word = sceneMs_ / 1500 % 2 == 0 ? "HAPPY" : "NEW YEAR";
    drawText(word, MID_X - textWidth(word, 1) / 2, 24, 1, GOLD);
#endif
}

// --- Fireworks -------------------------------------------------------------

SilvesterMode::Firework* SilvesterMode::launch(int16_t x, int16_t y) {
    for (Firework& f : fireworks_) {
        if (f.active) continue;
        f.active = true;
        f.x = x;
        f.y = y;
        f.fromX = x + random(-7 * S, 7 * S + 1);
        f.fromY = STREET_Y;
        f.ageMs = -RISE_MS;
        f.seed = random(1, 30000);
        f.shell = static_cast<Shell>(random(static_cast<int>(Shell::Count)));
        f.hue = random(256);
        f.radius = random(7 * S, 12 * S + 1);
        return &f;
    }
    return nullptr;
}

// Midnight: everything goes off at once.
void SilvesterMode::salute() {
    for (Firework& f : fireworks_) f.active = false;
    constexpr uint8_t SHOTS = FIREWORKS - 1;
    for (uint8_t i = 0; i < SHOTS; ++i) {
        Firework* f = launch(MATRIX_WIDTH * (2 * i + 1) / (2 * SHOTS), random(9 * S, 15 * S));
        if (f != nullptr) f->ageMs = -120 * i;
    }
    launchWaitMs_ = 900;
}

void SilvesterMode::updateFireworks(uint32_t dtMs) {
    // Everybody holds their breath during the last seconds.
    const bool hush = counting() && moment_.before <= 10;
    if (dtMs < launchWaitMs_) {
        launchWaitMs_ -= dtMs;
    } else if (!hush) {
        launch(random(6 * S, MATRIX_WIDTH - 6 * S), random(5 * S, 15 * S));
        launchWaitMs_ = celebrating() ? random(150, 400) : random(600, 1900);
    }
    glowMs_ = glowMs_ > dtMs ? glowMs_ - dtMs : 0;

    for (Firework& f : fireworks_) {
        if (!f.active) continue;
        const bool rising = f.ageMs < 0;
        f.ageMs += dtMs;
        if (f.ageMs < 0) {
            drawRocket(f);
            continue;
        }
        if (rising) {
            glowColor_ = f.shell == Shell::Willow || f.shell == Shell::Palm ? GOLD : hsvTo565(f.hue, 220, 255);
            glowMs_ = GLOW_MS;
        }
        if (f.ageMs >= burstMs(f.shell == Shell::Willow || f.shell == Shell::Palm)) {
            f.active = false;
            continue;
        }
        drawBurst(f);
    }
}

void SilvesterMode::drawRocket(const Firework& f) {
    for (uint8_t i = 0; i < 4 * S; ++i) {
        const int32_t age = f.ageMs + RISE_MS - i * 22;
        if (age < 0) return;
        // It slows down on its way up.
        const float rest = 1.0f - static_cast<float>(age) / RISE_MS;
        const float way = 1.0f - rest * rest;
        const int16_t x = f.fromX + static_cast<int16_t>((f.x - f.fromX) * way);
        const int16_t y = f.fromY + static_cast<int16_t>((f.y - f.fromY) * way);
        const int16_t shake = i > 1 ? hash(f.seed + i, sceneMs_ / 40) % 3 - 1 : 0;
        drawPoint(x + shake, y, i == 0 ? SPARK_WHITE : dim565(rgb(255, 150, 40), 210 - 190 * i / (4 * S)));
    }
}

// Whole numbers only for the sparks: the ESP8266 calculates floats in software,
// and long calculations delay the refresh of its LEDs.
void SilvesterMode::drawBurst(const Firework& f) {
    const bool lasting = f.shell == Shell::Willow || f.shell == Shell::Palm;
    const int32_t lifeMs = burstMs(lasting);
    const uint8_t sparks = f.shell == Shell::Palm ? 9 : (f.shell == Shell::Ring ? SPARKS * 2 / 3 : SPARKS);
    const uint8_t trail = lasting ? TRAIL + 2 : (f.shell == Shell::Heart ? 1 : TRAIL);

    // Way and fall of all sparks in 1/256 pixels at the moments that form the trail.
    int32_t way[TRAIL + 2], fall[TRAIL + 2];
    uint8_t visible = 0;
    for (; visible < trail; ++visible) {
        const float t = (f.ageMs - visible * 55) / 1000.0f;
        if (t < 0) break;
        way[visible] = static_cast<int32_t>(256 * f.radius * (1.0f - expf(-3.4f * t)));
        fall[visible] = static_cast<int32_t>(256 * (lasting ? 1.6f : 1.1f) * S * t * t);
    }
    if (visible == 0) return;

    // Full brightness for the first 45 percent of the life, then fading out.
    int32_t bright = 255 * 100 * (lifeMs - f.ageMs) / (55 * lifeMs);
    if (bright > 255) bright = 255;
    const bool glitter = f.ageMs * 5 > lifeMs * 2;
    for (uint8_t i = 0; i < sparks; ++i) {
        const uint16_t chance = hash(f.seed, i);
        uint8_t angle = i * 64 / sparks;
        int32_t speed = 90 + (chance >> 8) * 166 / 256;  // of 256
        uint16_t color = 0;

        switch (f.shell) {
            case Shell::Ring:    speed = 256; break;
            case Shell::Palm:    speed = 243; angle += chance % 3; color = GOLD; break;
            case Shell::Willow:  angle += chance % 5; color = rgb(255, 165, 45); break;
            case Shell::TwoTone:
                speed = i % 2 == 0 ? 256 : 128;
                if (i % 2 != 0) color = hsvTo565(f.hue + 110, 235, 255);
                break;
            case Shell::Heart:   color = rgb(255, 25, 60); break;
            default:             angle += chance % 4; break;
        }

        int32_t level = bright;
        if (f.ageMs < 130) {
            color = SPARK_WHITE;
        } else if (glitter && (f.shell == Shell::Crackle || chance % 5 == 0)) {
            // Glittering remains.
            if (hash(chance, sceneMs_ / 60) % 3 != 0) continue;
            if (f.shell == Shell::Crackle) color = SPARK_WHITE;
            level = bright < 128 ? bright * 2 : 255;
        }
        if (color == 0) color = hsvTo565(f.hue + chance % 14, 235, 255);

        // Direction, 127 = full speed.
        int32_t dx, dy;
        const auto sin64 = [this](uint8_t a) -> int32_t { return sin_[a & 63]; };
        if (f.shell == Shell::Heart) {
            const int32_t s = sin64(angle);
            dx = s * s * s / (127 * 127);
            dy = -(13 * sin64(angle + 16) - 5 * sin64(2 * angle + 16) -
                   2 * sin64(3 * angle + 16) - sin64(4 * angle + 16)) / 16;
        } else {
            dx = sin64(angle + 16) * speed / 256;
            dy = sin64(angle) * speed / 256;
        }

        for (int8_t k = visible - 1; k >= 0; --k) {
            const int32_t fade = k == 0 ? level : level * (trail - k) * 6 / (trail * 10);
            const uint16_t shade = dim565(color, static_cast<uint8_t>(fade));
            if (shade == 0) continue;
            // Divided by 127 * 256 and rounded; the shift also works below zero.
            drawPoint(f.x + ((dx * way[k] + (1 << 14)) >> 15),
                      f.y + ((dy * way[k] + fall[k] * 128 + (1 << 14)) >> 15), shade);
        }
    }
}

// Colour of something in the city with the light of the last burst on it.
uint16_t SilvesterMode::lit(uint16_t base) const {
    if (glowMs_ == 0) return base;
    const uint16_t light = dim565(glowColor_, 90 * glowMs_ / GLOW_MS);
    const uint16_t r = (base >> 11) + (light >> 11);
    const uint16_t g = (base >> 5 & 0x3F) + (light >> 5 & 0x3F);
    const uint16_t b = (base & 0x1F) + (light & 0x1F);
    return (r > 31 ? 31 : r) << 11 | (g > 63 ? 63 : g) << 5 | (b > 31 ? 31 : b);
}

// --- Berlin ----------------------------------------------------------------

void SilvesterMode::drawCity() {
    const uint16_t stone = lit(rgb(150, 98, 38)), shade = lit(rgb(72, 46, 18));

    // Brandenburg Gate with six columns.
    constexpr int16_t PILLAR_H = 6 * S + (S - 1), BEAM_Y = STREET_Y - PILLAR_H - S;
    constexpr int16_t HALF = 9 * S, ATTIC = 6 * S;
    drawBox(MID_X - HALF - 1, BEAM_Y - 2 * S + 1, 2 * HALF + 3, STREET_Y - BEAM_Y + 2 * S - 1, myBLACK);
    for (int8_t side = -1; side <= 1; side += 2) {
        for (uint8_t i = 0; i < 3; ++i) {
            const int16_t x = MID_X + side * (2 * S + i * 3 * S);
            drawBox(side < 0 ? x - S + 1 : x, STREET_Y - PILLAR_H, S, PILLAR_H, stone);
        }
    }
    drawBox(MID_X - HALF, BEAM_Y, 2 * HALF + 1, S, stone);
    drawBox(MID_X - ATTIC, BEAM_Y - (2 * S - 1), 2 * ATTIC + 1, 2 * S - 1, shade);
    drawSprite(QUADRIGA, QUADRIGA_W, QUADRIGA_H, MID_X - QUADRIGA_W / 2, BEAM_Y - (2 * S - 1) - QUADRIGA_H);

    // Victory Column with its golden angel.
    const uint16_t pale = lit(rgb(80, 74, 66));
    drawBox(COLUMN_X, STREET_Y - 9 * S, S, 9 * S, pale);
    drawBox(COLUMN_X - S, STREET_Y - S, 3 * S, S, pale);
    drawBox(COLUMN_X, STREET_Y - 11 * S, S, 2 * S, lit(rgb(200, 140, 10)));
    drawPoint(COLUMN_X - 1, STREET_Y - 11 * S + 1, lit(rgb(200, 140, 10)));
    drawPoint(COLUMN_X + S, STREET_Y - 11 * S + 1, lit(rgb(200, 140, 10)));

    // Television tower with a red warning light.
    const uint16_t steel = lit(rgb(60, 66, 84));
    constexpr int16_t BALL_Y = STREET_Y - 12 * S;
    drawBox(TOWER_X, BALL_Y - 5 * S, 1, STREET_Y - BALL_Y + 5 * S, steel);
#ifdef ESP32
    drawBox(TOWER_X - 1, BALL_Y + 3, 3, STREET_Y - BALL_Y - 3, steel);
    drawBox(TOWER_X - 2, BALL_Y - 2, 5, 5, steel);
    drawBox(TOWER_X - 3, BALL_Y - 1, 7, 3, steel);
    for (int8_t i = -2; i <= 2; i += 2) drawPoint(TOWER_X + i, BALL_Y, rgb(230, 190, 90));
#else
    drawBox(TOWER_X - 1, BALL_Y, 3, 2, steel);
#endif
    if (sceneMs_ % 1600 < 800) drawPoint(TOWER_X, BALL_Y - 5 * S, rgb(230, 10, 10));
}

void SilvesterMode::drawCrowd() {
    constexpr int16_t STEP = 2 * S + 2;
    // The small display needs the space for the greeting.
    if (S == 1 && headline()) return;
    const bool excited = celebrating() || counting();
    for (uint8_t i = 0; i * STEP < MATRIX_WIDTH; ++i) {
        const uint16_t who = hash(i, 9);
        const int16_t x = i * STEP + who % 2;
        if (counting() && abs(x - MID_X) < RING_R + 4) continue;
        const uint16_t period = excited ? 480 : 1700 + who % 900;
        const float beat = sine(sceneMs_ % period * 64 / period + (excited ? i * 7 : who));
        const int16_t y = STREET_Y + S - (beat > (excited ? 0.0f : 0.75f) ? 1 : 0);
        const uint16_t skin = lit(rgb(105, 62, 42));
        const uint16_t coat = lit(hsvTo565(who >> 4, 190, 78));
        drawBox(x, y, S, S, skin);
        drawBox(x - 1, y + S, S + 2, MATRIX_HEIGHT - y - S, coat);

        if (i % 4 == 1) {
            // Sparkler in the raised hand.
            const int16_t handX = x + S + 1, tipY = y - 2 * S + 1;
            for (int16_t row = tipY; row < y + S; ++row) drawPoint(handX, row, row < y ? rgb(90, 90, 100) : skin);
            for (uint8_t k = 0; k < 2 + S; ++k) {
                const uint16_t spark = hash(sceneMs_ / 50 + i * 31, k);
                drawPoint(handX + spark % (2 * S + 1) - S, tipY + (spark >> 6) % (2 * S + 1) - S, rgb(255, 200, 90));
            }
            drawPoint(handX, tipY, SPARK_WHITE);
        } else if (excited && beat > 0) {
            drawPoint(x - 1, y, skin);
            drawPoint(x + S, y, skin);
        }
    }
}

// --- Passing scenes --------------------------------------------------------

void SilvesterMode::startScene() {
    scene_ = nextScene_;
    sceneAgeMs_ = 0;
    corkGone_ = false;
    switch (scene_) {
        case Scene::Pig:       nextScene_ = Scene::Champagne; break;
        case Scene::Champagne: nextScene_ = Scene::Butler; break;
        default:               nextScene_ = Scene::Pig; break;
    }
}

void SilvesterMode::endScene() {
    scene_ = Scene::None;
    sceneWaitMs_ = random(6000, 12001);
}

void SilvesterMode::updateScene(uint32_t dtMs) {
    if (counting() || celebrating()) {
        if (scene_ != Scene::None) endScene();
        return;
    }
    if (scene_ == Scene::None) {
        if (dtMs < sceneWaitMs_) {
            sceneWaitMs_ -= dtMs;
            return;
        }
        startScene();
    }
    sceneAgeMs_ += dtMs;
    const float walked = WALK_SPEED * sceneAgeMs_ / 1000.0f;
    switch (scene_) {
        case Scene::Pig:
            if (walked > MATRIX_WIDTH + PIG_W + 12 * S) endScene();
            break;
        case Scene::Champagne:
            if (sceneAgeMs_ >= CHAMPAGNE_END) endScene();
            break;
        default:
            // There and back again.
            if (walked > 2 * (MATRIX_WIDTH + 2 * BUTLER_W)) endScene();
            break;
    }
}

// The lucky pig leaves clovers behind that float up into the sky.
void SilvesterMode::drawPig() {
    const float walked = WALK_SPEED * sceneAgeMs_ / 1000.0f;
    const int16_t x = static_cast<int16_t>(walked) - PIG_W;
    constexpr int16_t GAP = 14 * S;
    for (int16_t spot = GAP / 2; spot < MATRIX_WIDTH; spot += GAP) {
        const float since = (x - spot) / WALK_SPEED;
        if (since < 0 || since > 2.4f) continue;
        const uint8_t level = 255 - static_cast<uint8_t>(since * 100);
        const int16_t sway = static_cast<int16_t>(roundf(S * wave(1300, spot)));
        drawSprite(CLOVER, CLOVER_W, CLOVER_H, spot + sway,
                   STREET_Y - CLOVER_H - 2 * S - static_cast<int16_t>(since * 6 * S), false, level);
    }

    const uint8_t step = sceneAgeMs_ / 170 % 2;
    const int16_t top = STREET_Y - PIG_H - PIG_LEGS - step * (S - 1);
    // Solid body: nothing behind it shines through.
    drawSprite(PIG, PIG_W, PIG_H, x, top);
    for (uint8_t i = 0; i < PIG_LEGS; ++i) drawSprite(&PIG_LEG[step], PIG_W, 1, x, STREET_Y - PIG_LEGS + i);
    drawLabel("GOOD LUCK!", rgb(60, 235, 70));
}

void SilvesterMode::drawGlass(int16_t x, int16_t y, float full) {
    const int16_t surface = GLASS_FILL - static_cast<int16_t>(full * (GLASS_FILL - 1));
    for (int16_t row = surface; row < GLASS_FILL; ++row) {
        drawBox(x + 1, y + row, GLASS_W - 2, 1, row == surface ? rgb(255, 235, 170) : rgb(205, 140, 20));
    }
    const int16_t depth = GLASS_FILL - surface;
    if (depth > 0) {
        // Rising bubbles.
        for (uint8_t i = 0; i < S; ++i) {
            const int16_t up = (sceneMs_ / 110 + i * 3) % depth;
            drawPoint(x + 1 + hash(x + i, sceneMs_ / (110 * depth)) % (GLASS_W - 2), y + GLASS_FILL - 1 - up, SPARK_WHITE);
        }
    }
    drawSprite(GLASS, GLASS_W, GLASS_H, x, y);
}

void SilvesterMode::drawChampagne() {
    // Bottle and glasses rise out of the crowd and sink back at the end.
    float hidden = 0;
    if (sceneAgeMs_ < 600) hidden = 1 - sceneAgeMs_ / 600.0f;
    if (sceneAgeMs_ > SINK_AT) hidden = static_cast<float>(sceneAgeMs_ - SINK_AT) / (CHAMPAGNE_END - SINK_AT);
    const int16_t sunk = static_cast<int16_t>(hidden * (BOTTLE_H + 3));

    const bool shaking = sceneAgeMs_ > 1200 && sceneAgeMs_ < POP_AT;
    const int16_t bottleX = BOTTLE_X + (shaking ? static_cast<int16_t>(sceneAgeMs_ / 60 % 2) : 0);
    const int16_t bottleY = STREET_Y - BOTTLE_H + sunk;
    const int16_t mouthX = BOTTLE_X + BOTTLE_W / 2;
    drawBox(bottleX, bottleY + BOTTLE_H / 2, BOTTLE_W, BOTTLE_H - BOTTLE_H / 2, myBLACK);
    drawSprite(BOTTLE, BOTTLE_W, BOTTLE_H, bottleX, bottleY);

    if (sceneAgeMs_ < POP_AT) {
        drawBox(bottleX + (BOTTLE_W - NECK) / 2, bottleY - S, NECK, S, rgb(190, 125, 70));
    } else if (!corkGone_) {
        // The cork flies off and turns into a firework.
        corkGone_ = true;
        Firework* f = launch(mouthX + 6 * S, 9 * S);
        if (f != nullptr) {
            f->fromX = mouthX;
            f->fromY = bottleY;
            f->shell = Shell::Crackle;
        }
    }

    // Foam sprays out and calms down.
    if (sceneAgeMs_ >= POP_AT && sceneAgeMs_ < FULL_AT) {
        const float power = 1.0f - static_cast<float>(sceneAgeMs_ - POP_AT) / (FULL_AT - POP_AT);
        for (uint8_t i = 0; i < 11 * S; ++i) {
            const uint32_t clock = sceneAgeMs_ - POP_AT + i * 53;
            const uint16_t chance = hash(clock / 600, i);
            const float t = (clock % 600) / 600.0f;
            const float side = (chance % 200 - 100) / 100.0f;
            const float up = (0.5f + (chance >> 9) / 128.0f) * power;
            drawPoint(mouthX + static_cast<int16_t>(roundf(side * 6 * S * t)),
                      bottleY - 1 - static_cast<int16_t>(roundf((22 * up * t - 16 * t * t) * S)),
                      t < 0.4f ? SPARK_WHITE : rgb(230, 190, 100));
        }
    }

    float full = 0;
    if (sceneAgeMs_ > POUR_AT) full = static_cast<float>(sceneAgeMs_ - POUR_AT) / (FULL_AT - POUR_AT);
    if (full > 1) full = 1;
    // The glasses swing together and touch.
    int16_t apart = 3 * S;
    if (sceneAgeMs_ > CLINK_AT - 300) {
        const uint32_t since = sceneAgeMs_ - (CLINK_AT - 300);
        apart = since < 300 ? 3 * S - 3 * S * static_cast<int16_t>(since) / 300 : (since < 900 ? 0 : S);
    }
    const int16_t glassY = STREET_Y - GLASS_H - 2 * S + sunk;
    drawGlass(GLASS_X - GLASS_W - apart, glassY, full);
    drawGlass(GLASS_X + 1 + apart, glassY, full);
    if (sceneAgeMs_ >= CLINK_AT && sceneAgeMs_ < CLINK_AT + 450) {
        const int16_t reach = 1 + (sceneAgeMs_ - CLINK_AT) * 3 * S / 450;
        for (int8_t dx = -1; dx <= 1; ++dx) {
            drawPoint(GLASS_X + dx * reach, glassY - 1 - reach, SPARK_WHITE);
            drawPoint(GLASS_X + dx * reach, glassY - 1, SPARK_WHITE);
        }
    }
    if (sceneAgeMs_ >= CLINK_AT) drawLabel("CHEERS!", GOLD);
}

// "Dinner for One": the butler stumbles over the tiger rug, there and back.
void SilvesterMode::drawButler() {
    drawSprite(RUG, RUG_W, RUG_H, RUG_X, STREET_Y - RUG_H);

    constexpr int16_t LAP = MATRIX_WIDTH + 2 * BUTLER_W;
    const int16_t walked = static_cast<int16_t>(WALK_SPEED * sceneAgeMs_ / 1000.0f);
    const bool back = walked >= LAP;
    const int16_t x = back ? MATRIX_WIDTH + BUTLER_W - (walked - LAP) : walked - BUTLER_W;

    // Way across the rug, 0..1.
    const float over = static_cast<float>(x + BUTLER_W / 2 - (RUG_X - 2)) / (RUG_W + 4);
    const bool tripping = over > 0 && over < 1;
    const int16_t lift = tripping ? static_cast<int16_t>(roundf(5 * S * 4 * over * (1 - over))) : 0;
    const uint8_t step = tripping ? sceneAgeMs_ / 70 % 2 : sceneAgeMs_ / 190 % 2;
    const int16_t legsY = STREET_Y - BUTLER_LEGS - lift;
    // The upper body falls forward.
    const int16_t lean = tripping ? (back ? -S : S) : 0;
    const int16_t bodyY = legsY - BUTLER_H + (tripping ? S - 1 : 0);
    drawSprite(BUTLER_LEG[step], BUTLER_W, BUTLER_LEGS, x, legsY, back);
    drawSprite(BUTLER, BUTLER_W, BUTLER_H, x + lean, bodyY, back);

    // The glass hops off the tray and lands on it again.
    const int16_t hop = tripping ? static_cast<int16_t>(roundf(7 * S * 4 * over * (1 - over))) : 0;
    const int16_t glassX = x + lean + (back ? S - 1 : BUTLER_W - 2 * S + 1);
    const int16_t glassY = bodyY + TRAY_ROW - (S - 1) - hop;
    drawBox(glassX, glassY, S - 1 > 0 ? S : 1, S, rgb(255, 60, 60));

    if (sceneAgeMs_ >= PROCEDURE_AT) {
        const int16_t left = MATRIX_WIDTH -
            static_cast<int16_t>(SCROLL_SPEED * (sceneAgeMs_ - PROCEDURE_AT) / 1000.0f);
        if (left > -textWidth(PROCEDURE, 1)) drawText(PROCEDURE, left, LABEL_Y, 1, rgb(255, 215, 120));
    }
}
