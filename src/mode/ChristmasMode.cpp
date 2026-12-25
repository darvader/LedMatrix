#include "ChristmasMode.h"
#include "../app/Config.h"
#include "../util/Colors.h"
#include <math.h>
#include <string.h>

namespace {
constexpr float TWO_PI_F = 6.2831853f;

#ifdef ESP32
// Clock: text position and the black box, which has a candy cane frame around it.
constexpr int16_t CLOCK_X = 40, CLOCK_Y = 28;
constexpr int16_t BOX_X = 38, BOX_Y = 26, BOX_W = 51, BOX_H = 11;
constexpr int16_t FRAME = 1;
constexpr uint8_t CAP_MAX = 3;

constexpr int16_t GROUND_Y = 58;
constexpr int16_t TREE_X = 18, TREE_TOP = 22, TREE_H = 34, TREE_TIERS = 4;
constexpr float TREE_SLOPE = 0.28f, TREE_FLARE = 0.5f;
constexpr uint8_t TREE_LIGHTS = 28;
constexpr int16_t MOON_X = 117, MOON_Y = 14, MOON_R = 6;
constexpr int16_t SNOWMAN_X = 101;
constexpr int16_t SMOKE_X = 84, SMOKE_Y = 41, SMOKE_RISE = 22;
constexpr uint8_t REINDEER = 3;
constexpr float SANTA_SPEED = 26.0f, TRAIN_SPEED = 18.0f;
constexpr uint8_t GIFT_SIZE = 5;
constexpr uint8_t WAGONS = 3;
constexpr uint8_t SPEED_SCALE = 2;
#else
constexpr int16_t CLOCK_X = 10, CLOCK_Y = 11;
constexpr int16_t BOX_X = 9, BOX_Y = 10, BOX_W = 49, BOX_H = 9;
constexpr int16_t FRAME = 0;
constexpr uint8_t CAP_MAX = 2;

constexpr int16_t GROUND_Y = 29;
constexpr int16_t TREE_X = 5, TREE_TOP = 15, TREE_H = 13, TREE_TIERS = 3;
constexpr float TREE_SLOPE = 0.2f, TREE_FLARE = 0.6f;
constexpr uint8_t TREE_LIGHTS = 9;
constexpr int16_t MOON_X = 60, MOON_Y = 5, MOON_R = 2;
constexpr int16_t SNOWMAN_X = 56;
constexpr uint8_t REINDEER = 2;
constexpr float SANTA_SPEED = 17.0f, TRAIN_SPEED = 11.0f;
constexpr uint8_t GIFT_SIZE = 3;
constexpr uint8_t WAGONS = 2;
constexpr uint8_t SPEED_SCALE = 1;
#endif

constexpr int16_t CAP_X = BOX_X - FRAME;
constexpr int16_t CAP_Y = BOX_Y - FRAME;

constexpr uint16_t rgb(uint8_t r, uint8_t g, uint8_t b) {
    return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
}

// Lights on the tree and the garland, also used for wrapping paper and wagons.
constexpr uint16_t LIGHTS[5] = {
    rgb(255, 20, 10), rgb(255, 170, 0), rgb(20, 220, 40), rgb(30, 90, 255), rgb(255, 40, 160)
};
// Large snow areas stay well below full white so that they do not outshine the clock.
constexpr uint16_t SNOW_TOP = rgb(150, 170, 205);
constexpr uint16_t SNOW_BODY = rgb(70, 88, 128);
constexpr uint16_t SNOW_CAP = rgb(200, 215, 240);
constexpr uint16_t HILL_TOP = rgb(44, 58, 96);

// Sprites face right. Each character is a colour, see spriteColor().
constexpr uint8_t SLEIGH_W = 15, SLEIGH_H = 9;
const char* const SLEIGH[SLEIGH_H] = {
    "....wrrr.......",
    ".....wwww......",
    ".tt...fff......",
    "tttt..www....y.",
    "ttttrrwwrr...y.",
    "SSttrrrrrff.SS.",
    "SSSSSSSSSSSSS..",
    ".ySySySySySy...",
    "yyyyyyyyyyyyyy."
};
constexpr uint8_t DEER_W = 11, DEER_H = 9;
const char* const DEER[2][DEER_H] = {
    {
        ".......a.a.",
        ".......aaa.",
        "........dd.",
        "........ddd",
        "w.ddddddd..",
        ".dddddddd..",
        ".ddddddd...",
        "d.d....d.d.",
        "d.......d.d"
    },
    {
        ".......a.a.",
        ".......aaa.",
        "........dd.",
        "........ddd",
        "w.ddddddd..",
        ".dddddddd..",
        ".ddddddd...",
        "..dd..dd...",
        "...d..d...."
    }
};
// Distance from one reindeer to the next, and from the sleigh to the last one.
constexpr int16_t DEER_PITCH = DEER_W + 1;
constexpr int16_t SANTA_LENGTH = SLEIGH_W + 1 + REINDEER * DEER_PITCH;

#ifdef ESP32
constexpr uint8_t SNOWMAN_W = 13, SNOWMAN_H = 22;
const char* const SNOWMAN[SNOWMAN_H] = {
    "....hhhhh....",
    "....hhhhh....",
    "....rrrrr....",
    "..hhhhhhhhh..",
    "....WWWWs....",
    "...WWWWWWs...",
    "...WkWWkWs...",
    "...WWoooss...",
    "...WWWWWWs...",
    "....kWkWs....",
    "...ggggggg...",
    "..WWggWWWss..",
    ".WWWggkWWWss.",
    ".WWWggWWWWss.",
    ".WWWWWkWWWss.",
    "..WWWWWWWss..",
    ".WWWWWWWWWss.",
    "WWWWWWkWWWWss",
    "WWWWWWWWWWWss",
    "WWWWWWWWWWWss",
    ".WWWWWWWWWss.",
    "..WWWWWWsss.."
};
constexpr int16_t EYE_ROW = 6, EYE_L = 4, EYE_R = 7, ARM_ROW = 13;

constexpr uint8_t LOCO_W = 14, LOCO_H = 9;
const char* const LOCO[LOCO_H] = {
    "yyyyyy...eee..",
    ".rbbr.....e...",
    ".rbbr.....e...",
    ".rrrrrrrrrrrr.",
    ".rrrryrrryrrry",
    ".rrrryrrryrrr.",
    "ggggggggggggg.",
    ".eee.eee.eee.o",
    ".eee.eee.eee.."
};
constexpr int16_t CHIMNEY_COL = 10;
constexpr int16_t WAGON_W = 10, WAGON_BODY_H = 3, WHEEL = 2;
#else
constexpr uint8_t SNOWMAN_W = 7, SNOWMAN_H = 11;
const char* const SNOWMAN[SNOWMAN_H] = {
    "..hhh..",
    ".hhhhh.",
    "..WWs..",
    "..kWk..",
    "..Woo..",
    ".ggggg.",
    ".WgWWs.",
    "WWWkWWs",
    "WWWWWWs",
    "WWWkWWs",
    ".WWWss."
};
constexpr int16_t EYE_ROW = 3, EYE_L = 2, EYE_R = 4, ARM_ROW = 7;

constexpr uint8_t LOCO_W = 9, LOCO_H = 6;
const char* const LOCO[LOCO_H] = {
    "yyy...e..",
    "rbr...e..",
    "rrrrrrrr.",
    "rryrryrry",
    "gggggggg.",
    ".e..e..e."
};
constexpr int16_t CHIMNEY_COL = 6;
constexpr int16_t WAGON_W = 6, WAGON_BODY_H = 2, WHEEL = 1;
#endif
constexpr int16_t WAGON_PITCH = WAGON_W + 1;
constexpr int16_t TRAIN_LENGTH = LOCO_W + WAGONS * WAGON_PITCH;

const char GREETING[] = "MERRY CHRISTMAS";
constexpr uint8_t GREETING_LENGTH = sizeof(GREETING) - 1;
constexpr int16_t GREETING_WIDTH = GREETING_LENGTH * 6 - 1;
constexpr uint32_t LETTER_IN_MS = 130, LETTER_OUT_MS = 60, GREETING_HOLD_MS = 7000;

uint16_t spriteColor(char c) {
    switch (c) {
        case 'r': return rgb(240, 15, 15);    // Santa's coat, engine, hat band
        case 'S': return rgb(120, 0, 40);     // sleigh
        case 'w': return rgb(235, 235, 235);  // fur, beard
        case 'f': return rgb(235, 150, 100);  // skin
        case 't': return rgb(130, 75, 25);    // gift sack
        case 'y': return rgb(240, 175, 20);   // gold trim
        case 'a': return rgb(190, 145, 80);   // antlers
        case 'd': return rgb(135, 75, 30);    // reindeer
        case 'h': return rgb(75, 55, 110);    // top hat
        case 'W': return rgb(190, 205, 230);  // snowman
        case 's': return rgb(115, 135, 175);  // snowman in shade
        case 'o': return rgb(255, 110, 0);    // carrot, buffer
        case 'g': return rgb(10, 150, 45);    // scarf, engine frame
        case 'e': return rgb(85, 85, 100);    // iron
        case 'b': return rgb(255, 200, 80);   // lit window
        default:  return 0;                   // 'k': coal
    }
}

int16_t treeHalfWidth(int16_t row) {
    const int16_t inTier = row % ((TREE_H + TREE_TIERS - 1) / TREE_TIERS);
    return static_cast<int16_t>(row * TREE_SLOPE + inTier * TREE_FLARE + 0.5f);
}

float randomPhase() {
    return random(628) / 100.0f;
}
}

ChristmasMode::ChristmasMode(IDisplay* display, TimeService* timeService)
    : display_(display), timeService_(timeService),
      flakes_{}, stars_{}, gifts_{}, ground_{}, hill_{}, cap_{} {}

void ChristmasMode::init() {
    static_assert(SCENE_W == MATRIX_WIDTH, "scene arrays must cover the full width");
    sceneMs_ = 0;
    wind_ = 0;
    for (int16_t x = 0; x < MATRIX_WIDTH; ++x) {
        const float at = x * 128.0f / MATRIX_WIDTH;
        ground_[x] = GROUND_Y + static_cast<int16_t>(roundf(sinf(at * 0.09f + 1.0f) * 0.5f * SPEED_SCALE));
        hill_[x] = GROUND_Y - static_cast<int16_t>(roundf((4.0f + 2.5f * sinf(at * 0.06f) +
                                                         1.5f * sinf(at * 0.13f + 2.0f)) * SPEED_SCALE));
    }
    for (uint8_t i = 0; i < FLAKES; ++i) {
        flakes_[i].layer = i % 3;
        resetFlake(flakes_[i], true);
    }
    for (Star& star : stars_) {
        star.x = random(MATRIX_WIDTH);
        star.y = random(2, BOX_Y + BOX_H);
        star.period = random(1500, 5000);
        star.phase = randomPhase();
    }
    for (Gift& gift : gifts_) gift.state = GiftState::Free;

    memset(cap_, 0, sizeof(cap_));
    capTotal_ = 0;
    slide_ = -1;
    shootDir_ = 0;
    shootWaitMs_ = random(5000, 9000);
    scene_ = Scene::None;
    nextScene_ = Scene::Santa;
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

void ChristmasMode::cleanup() {
    initialized_ = false;
}

void ChristmasMode::update() {
    if (!initialized_) init();

    const uint32_t now = millis();
    uint32_t dtMs = now - lastUpdateMs_;
    lastUpdateMs_ = now;
    // Network activity or switching the display off must not cause large jumps.
    if (dtMs > 100) dtMs = 100;
    sceneMs_ += dtMs;
    // Two slow waves make a light breeze with the odd gust.
    wind_ = (wave(17000) + 0.6f * wave(7300, 1.0f)) * 2.5f * SPEED_SCALE;

    updateSnow(dtMs);
    updateCapSlide(dtMs);

    display_->showBuffer();
    display_->clearScreen();
    drawSky();
    updateShootingStar(dtMs);
    drawSnow(0, 0);
    updateScene(dtMs);
    if (scene_ == Scene::Santa) drawSanta();
    if (scene_ == Scene::Greeting) drawGreeting();
    drawGround();
    drawTree();
    updateGifts(dtMs);
    drawSnowman();
    if (scene_ == Scene::Train) drawTrain();
    drawSnow(1, 2);
    drawGarland();
    drawClock();
}

// --- Helpers ---------------------------------------------------------------

float ChristmasMode::wave(uint32_t periodMs, float phase) const {
    return sinf(TWO_PI_F * (sceneMs_ % periodMs) / periodMs + phase);
}

void ChristmasMode::drawPoint(int16_t x, int16_t y, uint16_t color) {
    if (x >= 0 && x < MATRIX_WIDTH && y >= 0 && y < MATRIX_HEIGHT) {
        display_->drawPixel(x, y, color);
    }
}

// Bright pixel with a dim cross around it.
void ChristmasMode::drawGlow(int16_t x, int16_t y, uint16_t color) {
    const uint16_t halo = dim565(color, 70);
    drawPoint(x - 1, y, halo);
    drawPoint(x + 1, y, halo);
    drawPoint(x, y - 1, halo);
    drawPoint(x, y + 1, halo);
    drawPoint(x, y, color);
}

void ChristmasMode::drawSprite(const char* const* rows, uint8_t w, uint8_t h,
                               int16_t x, int16_t y, bool mirror) {
    for (uint8_t row = 0; row < h; ++row) {
        for (uint8_t col = 0; col < w; ++col) {
            const char c = rows[row][col];
            if (c == '.') continue;
            drawPoint(x + (mirror ? w - 1 - col : col), y + row, spriteColor(c));
        }
    }
}

// Colour of one bulb. All strings of lights change their pattern every 9 s.
uint16_t ChristmasMode::lightColor(uint8_t index, uint32_t offsetMs) const {
    const uint32_t t = sceneMs_ + offsetMs;
    const uint16_t color = LIGHTS[index % 5];
    switch ((t / 9000) % 4) {
        case 0:  // every bulb twinkles on its own
            return dim565(color, 150 + 105 * wave(1100 + index % 7 * 230, index * 1.7f));
        case 1:  // running light
            return dim565(color, (index + t / 200) % 4 == 0 ? 255 : 75);
        case 2:  // two circuits taking turns
            return dim565(color, (index + t / 700) % 2 == 0 ? 255 : 45);
        default: // rainbow wave
            return hsvTo565(index * 18 + t / 14, 235, 230);
    }
}

// --- Sky -------------------------------------------------------------------

void ChristmasMode::drawSky() {
    // The sky stays black: a lit background costs a lot of power on four panels.
    for (uint8_t i = 0; i < STARS; ++i) {
        const Star& star = stars_[i];
        float twinkle = 0.5f + 0.5f * wave(star.period, star.phase);
        twinkle *= twinkle;
        const uint8_t glow = static_cast<uint8_t>(40 + 200 * twinkle);
        drawPoint(star.x, star.y, rgb(glow * 7 / 8, glow * 7 / 8, glow));
    }
    // On the small panel the greeting scrolls right across the moon.
    if (SPEED_SCALE == 1 && scene_ == Scene::Greeting) return;
    display_->fillCircle(MOON_X, MOON_Y, MOON_R, rgb(195, 180, 125));
#ifdef ESP32
    const uint16_t crater = rgb(145, 132, 90);
    display_->fillRect(MOON_X - 3, MOON_Y - 2, 2, 2, crater);
    display_->fillRect(MOON_X + 1, MOON_Y + 1, 3, 2, crater);
    drawPoint(MOON_X + 2, MOON_Y - 3, crater);
    drawPoint(MOON_X - 2, MOON_Y + 3, crater);
#endif
}

void ChristmasMode::updateShootingStar(uint32_t dtMs) {
    if (shootDir_ == 0) {
        if (dtMs < shootWaitMs_) {
            shootWaitMs_ -= dtMs;
            return;
        }
        shootDir_ = random(2) == 0 ? 1 : -1;
        shootX_ = random(MATRIX_WIDTH / 4, MATRIX_WIDTH * 3 / 4);
        shootY_ = random(1, 4) * SPEED_SCALE;
    }
    const float step = dtMs / 1000.0f * 38.0f * SPEED_SCALE;
    shootX_ += shootDir_ * step;
    shootY_ += step * 0.3f;
    const uint8_t tail = 7 * SPEED_SCALE;
    if (shootX_ < -tail || shootX_ > MATRIX_WIDTH + tail || shootY_ > BOX_Y + BOX_H) {
        shootDir_ = 0;
        shootWaitMs_ = random(9000, 20000);
        return;
    }
    for (uint8_t i = 0; i < tail; ++i) {
        drawPoint(static_cast<int16_t>(shootX_) - shootDir_ * i,
                  static_cast<int16_t>(shootY_ - i * 0.3f),
                  dim565(rgb(230, 235, 255), 255 - 235 * i / tail));
    }
}

// --- Village ---------------------------------------------------------------

void ChristmasMode::drawGround() {
    for (int16_t x = 0; x < MATRIX_WIDTH; ++x) {
        display_->drawPixel(x, hill_[x], HILL_TOP);  // only the ridge, the hills stay dark
    }
#ifdef ESP32
    drawSmoke();
    drawHouse(44, 17, 10, 8, rgb(95, 45, 20), 0);
    drawHouse(70, 17, 9, 8, rgb(75, 30, 50), 3);
    // Street lamp between the houses.
    display_->drawFastVLine(65, GROUND_Y - 11, 12, rgb(50, 50, 65));
    const uint16_t lamp = dim565(rgb(255, 190, 70), 225 + 30 * wave(900));
    drawGlow(65, GROUND_Y - 12, lamp);
#else
    drawHouse(22, 13, 5, 4, rgb(95, 45, 20), 0);
    drawHouse(40, 11, 4, 4, rgb(75, 30, 50), 3);
#endif
    for (int16_t x = 0; x < MATRIX_WIDTH; ++x) {
        display_->drawFastVLine(x, ground_[x], MATRIX_HEIGHT - ground_[x], SNOW_BODY);
        display_->drawPixel(x, ground_[x], SNOW_TOP);
    }
    // Ice crystals glint in the snow, each one at a new place every time.
    for (uint8_t i = 0; i < 3 * SPEED_SCALE; ++i) {
        const uint32_t t = sceneMs_ + i * 370;
        const uint16_t x = (t / 1300 * 47 + i * 29) % MATRIX_WIDTH;
        const float glint = sinf(PI * (t % 1300) / 1300.0f);
        const int16_t y = ground_[x] + 1 + i % (MATRIX_HEIGHT - GROUND_Y - 2);
        drawPoint(x, y, rgb(70 + 170 * glint, 88 + 155 * glint, 128 + 127 * glint));
    }
}

void ChristmasMode::drawHouse(int16_t x, int16_t w, int16_t wallH, int16_t roofH,
                              uint16_t wall, uint8_t seed) {
    const int16_t wallY = GROUND_Y - wallH + 1;
    const int16_t centre = x + w / 2;
    // Chimney on the right side of the roof, with a little snow on it.
    const int16_t chimneyX = x + w - 1 - w / 4;
    display_->fillRect(chimneyX, wallY - roofH + 1, SPEED_SCALE, roofH, rgb(85, 35, 25));
    display_->fillRect(chimneyX, wallY - roofH, SPEED_SCALE, 1, SNOW_CAP);

    display_->fillRect(x, wallY, w, wallH, wall);
    for (int16_t row = 0; row < roofH; ++row) {
        const int16_t half = (w / 2 + 1) * (row + 1) / roofH;
        const int16_t y = wallY - roofH + row;
        display_->fillRect(centre - half, y, 2 * half + 1, 1, SNOW_TOP);
        // Tiles show where the snow has slid down a bit.
        if (row > roofH / 2) {
            display_->fillRect(centre - half + 2, y, 2 * half - 3, 1, rgb(105, 25, 20));
        }
    }
    // Fairy lights along the eaves.
    for (int16_t i = 0; i * 2 < w + 2; ++i) {
        drawPoint(x - 1 + i * 2, wallY, lightColor(i, 3000 * seed));
    }

    // Warm windows, flickering like candle light.
    const uint8_t size = SPEED_SCALE == 2 ? 4 : 2;
    const int16_t windowY = wallY + 1 + SPEED_SCALE / 2;
    const int16_t inset = SPEED_SCALE == 2 ? 2 : 1;
    for (uint8_t i = 0; i < 2; ++i) {
        const float flicker = 0.84f + 0.1f * wave(1900 + 400 * i, seed + i) + 0.06f * wave(310, seed + 2 * i);
        const uint16_t glow = rgb(255 * flicker, 175 * flicker, 50 * flicker);
        const int16_t wx = i == 0 ? x + inset : x + w - inset - size;
        display_->fillRect(wx, windowY, size, size, glow);
#ifdef ESP32
        display_->fillRect(wx, windowY + size, size, 1, SNOW_CAP);
#endif
    }
    const int16_t doorH = wallH - 2 * SPEED_SCALE;
    display_->fillRect(centre - SPEED_SCALE / 2, GROUND_Y - doorH + 1, SPEED_SCALE * 2 - 1, doorH,
                       seed == 0 ? rgb(15, 85, 35) : rgb(130, 25, 20));
#ifdef ESP32
    // Wreath on the door.
    drawPoint(centre, GROUND_Y - doorH + 3, rgb(240, 175, 20));
#endif
}

void ChristmasMode::drawSmoke() {
#ifdef ESP32
    constexpr uint8_t PUFFS = 7;
    constexpr uint32_t RISE_MS = 6500;
    for (uint8_t i = 0; i < PUFFS; ++i) {
        const float t = ((sceneMs_ + i * RISE_MS / PUFFS) % RISE_MS) / static_cast<float>(RISE_MS);
        const int16_t x = SMOKE_X + t * 13.0f + 1.5f * sinf(t * 9.0f + i);
        const int16_t y = SMOKE_Y - t * SMOKE_RISE;
        const uint8_t level = 95 * (1.0f - t);
        const uint8_t size = t < 0.25f ? 1 : (t < 0.6f ? 2 : 3);
        display_->fillRect(x, y - size, size, size, rgb(level, level, level + level / 4));
    }
#endif
}

void ChristmasMode::drawTree() {
    const uint16_t green = rgb(0, 82, 26);
    const uint16_t needles = rgb(12, 122, 40);
    const uint16_t shade = rgb(0, 52, 20);
    const int16_t trunkY = TREE_TOP + TREE_H;
    display_->fillRect(TREE_X - SPEED_SCALE + 1, trunkY, SPEED_SCALE * 2 - 1,
                       GROUND_Y - trunkY + 1, rgb(90, 50, 20));

    for (int16_t row = 0; row < TREE_H; ++row) {
        const int16_t y = TREE_TOP + row;
        const int16_t half = treeHalfWidth(row);
        const bool lastOfTier = row + 1 == TREE_H || treeHalfWidth(row + 1) < half;
        for (int16_t dx = -half; dx <= half; ++dx) {
            // A fixed pattern of lighter and darker needles; shaded on the right.
            const uint8_t grain = (dx * 5 + row * 7 + dx * row) & 7;
            uint16_t color = grain < 2 ? needles : (dx > half / 2 || grain == 7 ? shade : green);
            if (lastOfTier && (dx == -half || dx == half || (SPEED_SCALE == 2 && grain < 3))) {
                color = SNOW_CAP;
            }
            drawPoint(TREE_X + dx, y, color);
        }
    }

    for (uint8_t i = 0; i < TREE_LIGHTS; ++i) {
        // The golden angle spreads the lights evenly without visible rows.
        const int16_t row = 3 + i * (TREE_H - 4) / TREE_LIGHTS;
        const int16_t x = TREE_X + static_cast<int16_t>(roundf(treeHalfWidth(row) * 0.85f * sinf(i * 2.4f)));
        drawPoint(x, TREE_TOP + row, lightColor(i, 4500));
    }

    // The star on top slowly breathes.
    const float pulse = 0.5f + 0.5f * wave(2600);
    const int16_t starY = TREE_TOP - 1;
    const uint16_t gold = rgb(255, 205, 60);
#ifdef ESP32
    const uint16_t ray = dim565(gold, 50 + 150 * pulse);
    for (int8_t d = -3; d <= 3; ++d) {
        drawPoint(TREE_X + d, starY - 1, ray);
        drawPoint(TREE_X, starY - 1 + d, ray);
    }
    const uint16_t diagonal = dim565(gold, 30 + 130 * (1.0f - pulse));
    for (int8_t d = -1; d <= 1; d += 2) {
        drawPoint(TREE_X + 2 * d, starY - 3, diagonal);
        drawPoint(TREE_X + 2 * d, starY + 1, diagonal);
    }
    display_->fillRect(TREE_X - 1, starY - 2, 3, 3, gold);
    drawPoint(TREE_X, starY - 1, rgb(255, 250, 210));

    drawGift(TREE_X - 12, GROUND_Y + 1, 7, LIGHTS[3]);
    drawGift(TREE_X + 5, GROUND_Y + 2, 5, LIGHTS[0]);
    drawGift(TREE_X + 11, GROUND_Y + 1, 6, LIGHTS[4]);
#else
    drawGlow(TREE_X, starY, dim565(gold, 170 + 85 * pulse));
    drawGift(TREE_X + 6, GROUND_Y + 1, 3, LIGHTS[0]);
#endif
}

void ChristmasMode::drawSnowman() {
    // Waves now and then, and always while Santa is passing.
    const bool waving = scene_ == Scene::Santa || sceneMs_ % 11000 < 2200;
    const int16_t top = GROUND_Y + SPEED_SCALE - SNOWMAN_H;
    const uint16_t wood = rgb(110, 65, 25);
    const int16_t armY = top + ARM_ROW;
    const int16_t reach = 2 * SPEED_SCALE + 1;
    const int16_t lift = waving ? static_cast<int16_t>(roundf((1.6f + 0.9f * wave(700)) * SPEED_SCALE)) : -SPEED_SCALE;

    display_->drawLine(SNOWMAN_X + 1, armY, SNOWMAN_X + 1 - reach, armY + SPEED_SCALE, wood);
    const int16_t shoulder = SNOWMAN_X + SNOWMAN_W - 2;
    display_->drawLine(shoulder, armY, shoulder + reach, armY - lift, wood);

    drawSprite(SNOWMAN, SNOWMAN_W, SNOWMAN_H, SNOWMAN_X, top, false);
    if (sceneMs_ % 4300 < 160) {
        drawPoint(SNOWMAN_X + EYE_L, top + EYE_ROW, spriteColor('W'));
        drawPoint(SNOWMAN_X + EYE_R, top + EYE_ROW, spriteColor('W'));
    }
}

void ChristmasMode::drawGarland() {
#ifdef ESP32
    constexpr int16_t SPAN = 32;
    for (int16_t x = 0; x < MATRIX_WIDTH; ++x) {
        const int16_t y = static_cast<int16_t>(roundf(3.0f * sinf(PI * (x % SPAN) / SPAN)));
        display_->drawPixel(x, y, rgb(0, 60, 25));
        if (x % 8 == 4) {
            const uint16_t color = lightColor(x / 8, 0);
            display_->fillRect(x, y + 1, 2, 2, color);
        }
    }
#else
    for (int16_t x = 2; x < MATRIX_WIDTH; x += 5) {
        display_->drawPixel(x, 0, lightColor(x / 5, 0));
    }
#endif
}

void ChristmasMode::drawClock() {
#ifdef ESP32
    // Candy cane frame with slowly turning stripes.
    const int16_t w = BOX_W + 2, h = BOX_H + 2;
    const uint16_t shift = sceneMs_ / 220;
    const uint16_t red = rgb(225, 10, 20), white = rgb(200, 200, 200);
    for (int16_t i = 0; i < w; ++i) {
        display_->drawPixel(CAP_X + i, CAP_Y, (i + shift) % 6 < 3 ? red : white);
        display_->drawPixel(CAP_X + i, CAP_Y + h - 1, (2 * w + h - i + shift) % 6 < 3 ? red : white);
    }
    for (int16_t i = 1; i < h - 1; ++i) {
        display_->drawPixel(CAP_X + w - 1, CAP_Y + i, (w + i + shift) % 6 < 3 ? red : white);
        display_->drawPixel(CAP_X, CAP_Y + i, (2 * w + 2 * h - i + shift) % 6 < 3 ? red : white);
    }
    // Icicles of different lengths hang below it.
    for (int16_t i = 2; i < w - 2; i += 3) {
        const uint8_t length = (i * 5) % 7 % 4;
        for (uint8_t d = 0; d < length; ++d) {
            display_->drawPixel(CAP_X + i, CAP_Y + h + d, rgb(110 - d * 25, 150 - d * 30, 200 - d * 30));
        }
    }
#endif
    display_->fillRect(BOX_X, BOX_Y, BOX_W, BOX_H, myBLACK);
    for (uint8_t i = 0; i < CAP_W; ++i) {
        if (cap_[i] > 0) display_->drawFastVLine(CAP_X + i, CAP_Y - cap_[i], cap_[i], SNOW_CAP);
    }

    int h24, m, s;
    timeService_->getLocalTime(h24, m, s);
    display_->setTextSize(1);
    display_->setTextColor(rgb(255, 205, 70));
    display_->setCursor(CLOCK_X, CLOCK_Y);
    display_->printf("%02d %02d %02d", h24, m, s);
    // The colons swap between red and green every second.
    for (uint8_t i = 0; i < 2; ++i) {
        display_->setTextColor((s + i) % 2 == 0 ? rgb(255, 30, 20) : rgb(30, 220, 50));
        display_->setCursor(CLOCK_X + 12 + i * 18, CLOCK_Y);
        display_->print(":");
    }
}

// --- Snow ------------------------------------------------------------------

void ChristmasMode::resetFlake(Flake& flake, bool anywhere) {
    // Start a bit outside as well, because the wind carries flakes sideways.
    flake.x = random(-4 * SPEED_SCALE, MATRIX_WIDTH + 4 * SPEED_SCALE);
    flake.y = anywhere ? random(GROUND_Y) : -1 - random(6);
    flake.speed = (3.5f + 2.2f * flake.layer + random(100) / 60.0f) * SPEED_SCALE;
    flake.phase = randomPhase();
}

void ChristmasMode::updateSnow(uint32_t dtMs) {
    const float seconds = dtMs / 1000.0f;
    for (Flake& flake : flakes_) {
        const float previousY = flake.y;
        flake.phase = fmodf(flake.phase + seconds * 1.8f, TWO_PI_F);
        flake.x += (wind_ * (0.6f + 0.4f * flake.layer) + sinf(flake.phase) * 1.5f * SPEED_SCALE) * seconds;
        flake.y += flake.speed * seconds;

        const int16_t x = static_cast<int16_t>(floorf(flake.x));
        const bool onScreen = x >= 0 && x < MATRIX_WIDTH;
        if (flake.y >= (onScreen ? ground_[x] : GROUND_Y) ||
            (flake.layer == 2 && settleOnClock(flake, previousY))) {
            resetFlake(flake, false);
        }
    }
}

bool ChristmasMode::settleOnClock(const Flake& flake, float previousY) {
    int16_t col = static_cast<int16_t>(floorf(flake.x)) - CAP_X;
    if (slide_ >= 0 || col < 0 || col >= CAP_W) return false;
    const int16_t surface = CAP_Y - cap_[col];
    if (previousY >= surface || flake.y < surface) return false;

    // Roll down to a lower neighbour, so that the snow forms a soft pile.
    if (col > 0 && cap_[col - 1] < cap_[col]) --col;
    else if (col < CAP_W - 1 && cap_[col + 1] < cap_[col]) ++col;
    // Rounded ends: the outer columns stay lower than the middle.
    const uint8_t edge = col < CAP_W - 1 - col ? col : CAP_W - 1 - col;
    const uint8_t limit = edge + 1 < CAP_MAX ? edge + 1 : CAP_MAX;
    if (cap_[col] < limit) {
        ++cap_[col];
        ++capTotal_;
        if (capTotal_ >= CAP_W * CAP_MAX * 4 / 5) {
            slide_ = 0;
            slideMs_ = 0;
        }
    }
    return true;
}

void ChristmasMode::drawSnow(uint8_t firstLayer, uint8_t lastLayer) {
    static const uint16_t SHADES[3] = {rgb(60, 70, 100), rgb(125, 138, 165), rgb(230, 235, 245)};
    for (const Flake& flake : flakes_) {
        if (flake.layer < firstLayer || flake.layer > lastLayer) continue;
        drawPoint(static_cast<int16_t>(floorf(flake.x)), static_cast<int16_t>(floorf(flake.y)),
                  SHADES[flake.layer]);
    }
}

// A full snow cap slides off the clock, from the middle to both ends.
void ChristmasMode::updateCapSlide(uint32_t dtMs) {
    if (slide_ < 0) return;
    constexpr uint32_t STEP_MS = 45;
    slideMs_ += dtMs;
    while (slideMs_ >= STEP_MS && slide_ >= 0) {
        slideMs_ -= STEP_MS;
        const int16_t left = CAP_W / 2 - slide_;
        const int16_t right = CAP_W / 2 + slide_;
        cap_[left] = 0;
        cap_[right] = 0;
        ++slide_;
        // Borrow snowflakes as clumps that drop over the ends.
        if (slide_ % 3 == 0) {
            for (int8_t side = -1; side <= 1; side += 2) {
                Flake& clump = flakes_[(nextClump_++ * 3 + 1) % FLAKES];
                clump.x = side < 0 ? CAP_X - 1 - random(3) : CAP_X + CAP_W + random(3);
                clump.y = CAP_Y - 1;
                clump.speed = 14.0f * SPEED_SCALE;
            }
        }
        if (left == 0) {
            slide_ = -1;
            capTotal_ = 0;
        }
    }
}

// --- Passing scenes --------------------------------------------------------

void ChristmasMode::startScene() {
    scene_ = nextScene_;
    sceneAgeMs_ = 0;
    sceneDir_ = random(2) == 0 ? 1 : -1;
    switch (scene_) {
        case Scene::Santa:
            nextScene_ = Scene::Greeting;
            sceneX_ = sceneDir_ > 0 ? 0 : MATRIX_WIDTH - 1;
            // On the small panel the sleigh just fits above the clock.
            sceneY_ = SPEED_SCALE == 2 ? random(8, 13) : 1;
            giftsDropped_ = 0;
            break;
        case Scene::Greeting:
            nextScene_ = Scene::Train;
            sceneX_ = MATRIX_WIDTH;
            break;
        default:
            nextScene_ = Scene::Santa;
            sceneX_ = sceneDir_ > 0 ? 0 : MATRIX_WIDTH - 1;
            break;
    }
}

void ChristmasMode::endScene() {
    scene_ = Scene::None;
    sceneWaitMs_ = random(5000, 10001);
}

void ChristmasMode::updateScene(uint32_t dtMs) {
    if (scene_ == Scene::None) {
        if (dtMs < sceneWaitMs_) {
            sceneWaitMs_ -= dtMs;
            return;
        }
        startScene();
    }
    sceneAgeMs_ += dtMs;
    const float seconds = dtMs / 1000.0f;

    if (scene_ == Scene::Greeting) {
        if (SPEED_SCALE == 2) {
            if (sceneAgeMs_ > GREETING_LENGTH * (LETTER_IN_MS + LETTER_OUT_MS) + GREETING_HOLD_MS) endScene();
        } else {
            sceneX_ -= 16.0f * seconds;
            if (sceneX_ < -GREETING_WIDTH) endScene();
        }
        return;
    }

    const bool santa = scene_ == Scene::Santa;
    sceneX_ += sceneDir_ * seconds * (santa ? SANTA_SPEED : TRAIN_SPEED);
    // Santa drops his presents at even distances over the village.
    if (santa && giftsDropped_ < GIFTS) {
        const float sleighX = sceneX_ - sceneDir_ * (SANTA_LENGTH - SLEIGH_W / 2);
        const float travelled = sceneDir_ > 0 ? sleighX : MATRIX_WIDTH - sleighX;
        if (travelled > MATRIX_WIDTH * (2 * giftsDropped_ + 2) / (2 * GIFTS + 2)) {
            dropGift(sleighX, sceneY_ + SLEIGH_H);
            ++giftsDropped_;
        }
    }
    // The tail includes the sparkles and the steam.
    const int16_t length = (santa ? SANTA_LENGTH : TRAIN_LENGTH) + 14;
    if (sceneX_ > MATRIX_WIDTH + length || sceneX_ < -length) endScene();
}

void ChristmasMode::drawSanta() {
    const bool mirror = sceneDir_ < 0;
    // Column "back" pixels behind the leader's nose, for a sprite of width w.
    const int16_t nose = static_cast<int16_t>(floorf(sceneX_));
    const auto spriteX = [&](int16_t back, int16_t w) -> int16_t {
        return mirror ? nose + back : nose - back - w + 1;
    };
    const auto bob = [&](uint8_t i) -> int16_t {
        return SPEED_SCALE == 2 ? static_cast<int16_t>(roundf(wave(1700, -0.7f * i))) : 0;
    };

    const int16_t sleighBack = REINDEER * DEER_PITCH;
    const int16_t sleighY = sceneY_ + bob(REINDEER);
    // Stardust trails behind the runners.
    for (uint8_t i = 0; i < 6 * SPEED_SCALE; ++i) {
        const int16_t back = sleighBack + SLEIGH_W + 1 + i;
        const int16_t y = sleighY + SLEIGH_H - 2 +
                          static_cast<int16_t>(roundf(sinf(sceneMs_ * 0.004f + i * 1.9f) * (1 + i / 4)));
        const uint8_t level = (230 - i * 200 / (6 * SPEED_SCALE)) * ((sceneMs_ / 90 + i * 5) % 3 + 1) / 3;
        drawPoint(spriteX(back, 1), y, dim565(i % 3 == 0 ? rgb(255, 255, 220) : rgb(255, 190, 50), level));
    }

    // Reins from the sleigh to the first reindeer.
    const uint16_t reins = rgb(130, 90, 20);
    display_->drawLine(spriteX(sleighBack + 3, 1), sleighY + 4, spriteX(5, 1), sceneY_ + bob(0) + 4, reins);
    drawSprite(SLEIGH, SLEIGH_W, SLEIGH_H, spriteX(sleighBack, SLEIGH_W), sleighY, mirror);
    for (uint8_t i = 0; i < REINDEER; ++i) {
        const uint8_t frame = (sceneMs_ / 160 + i) % 2;
        drawSprite(DEER[frame], DEER_W, DEER_H, spriteX(i * DEER_PITCH, DEER_W), sceneY_ + bob(i), mirror);
    }
    // Rudolph leads the way.
    drawGlow(nose, sceneY_ + bob(0) + 3, dim565(rgb(255, 0, 0), 190 + 65 * wave(600)));
}

void ChristmasMode::drawGreeting() {
    static const uint16_t COLORS[4] = {
        rgb(255, 40, 30), rgb(255, 200, 50), rgb(40, 225, 60), rgb(235, 235, 235)
    };
    // Letters light up one by one on the large panel; the small one scrolls them.
    const bool scrolls = SPEED_SCALE == 1;
    const uint32_t fadeStart = GREETING_LENGTH * LETTER_IN_MS + GREETING_HOLD_MS;
    display_->setTextSize(1);
    for (uint8_t i = 0; i < GREETING_LENGTH; ++i) {
        if (GREETING[i] == ' ') continue;
        int16_t x, y;
        bool sparkle = false;
        if (scrolls) {
            x = static_cast<int16_t>(floorf(sceneX_)) + i * 6;
            y = 1;
            if (x < -5 || x >= MATRIX_WIDTH) continue;
        } else {
            const uint32_t from = i * LETTER_IN_MS;
            if (sceneAgeMs_ < from || sceneAgeMs_ > fadeStart + i * LETTER_OUT_MS) continue;
            x = (MATRIX_WIDTH - GREETING_WIDTH) / 2 + i * 6;
            y = 9 + static_cast<int16_t>(roundf(wave(2400, -0.5f * i)));
            sparkle = sceneAgeMs_ - from < 160;
        }
        const char letter[2] = {GREETING[i], 0};
        const uint16_t color = dim565(COLORS[i % 4], 205 + 50 * wave(1300, i * 2.1f));
        display_->setTextColor(sparkle ? rgb(255, 255, 255) : color);
        display_->setCursor(x, y);
        display_->print(letter);
    }
}

void ChristmasMode::drawTrain() {
    const bool mirror = sceneDir_ < 0;
    const int16_t front = static_cast<int16_t>(floorf(sceneX_));
    const int16_t bottom = MATRIX_HEIGHT - 2;  // the rails are on the last row
    const auto left = [&](int16_t back, int16_t w) -> int16_t {
        return mirror ? front + back : front - back - w + 1;
    };
    display_->fillRect(0, MATRIX_HEIGHT - 1, MATRIX_WIDTH, 1, rgb(60, 45, 40));

    const int16_t locoTop = bottom - LOCO_H + 1;
    // Steam rises from the chimney and stays behind.
    for (uint8_t i = 0; i < 4; ++i) {
        const float t = ((sceneMs_ + i * 400) % 1600) / 1600.0f;
        const int16_t back = LOCO_W - 1 - CHIMNEY_COL + static_cast<int16_t>(t * 6 * SPEED_SCALE);
        const uint8_t size = SPEED_SCALE == 2 && t > 0.3f ? 2 : 1;
        const uint8_t level = 190 * (1.0f - t);
        display_->fillRect(left(back, size), locoTop - 1 - static_cast<int16_t>(t * 4 * SPEED_SCALE), size, size,
                           rgb(level, level, level + 20));
    }

    drawSprite(LOCO, LOCO_W, LOCO_H, left(0, LOCO_W), locoTop, mirror);
    const uint8_t turn = sceneMs_ / 130 % 4;
#ifdef ESP32
    // One bright spoke per wheel makes them turn.
    for (uint8_t i = 0; i < 3; ++i) {
        const int16_t dx = turn == 1 || turn == 2 ? 1 : 0;
        drawPoint(left(LOCO_W - 2 - i * 4 - dx, 1), bottom - (turn >= 2 ? 1 : 0), rgb(210, 210, 220));
    }
#endif

    for (uint8_t i = 0; i < WAGONS; ++i) {
        const int16_t x = left(LOCO_W + 1 + i * WAGON_PITCH, WAGON_W);
        const int16_t bodyY = bottom - WHEEL - WAGON_BODY_H + 1;
        // Coupling, cargo, body, wheels.
        drawPoint(left(LOCO_W + i * WAGON_PITCH, 1), bottom - WHEEL, rgb(85, 85, 100));
#ifdef ESP32
        drawGift(x + 1, bodyY - 1, 4, LIGHTS[(i + 1) % 5]);
        drawGift(x + 6, bodyY - 1, 3, LIGHTS[(i + 3) % 5]);
#else
        drawGift(x + 1 + i, bodyY - 1, 3, LIGHTS[(i + 1) % 5]);
#endif
        display_->fillRect(x, bodyY, WAGON_W, WAGON_BODY_H, i % 2 == 0 ? rgb(10, 120, 45) : rgb(25, 60, 190));
        display_->fillRect(x, bodyY, WAGON_W, 1, rgb(240, 175, 20));
        for (uint8_t wheel = 0; wheel < 2; ++wheel) {
            const int16_t wx = wheel == 0 ? x + 1 : x + WAGON_W - 1 - WHEEL;
            display_->fillRect(wx, bottom - WHEEL + 1, WHEEL, WHEEL, rgb(85, 85, 100));
            if (WHEEL > 1) {
                drawPoint(wx + (turn == 1 || turn == 2 ? 1 : 0), bottom - (turn >= 2 ? 1 : 0), rgb(210, 210, 220));
            }
        }
    }
}

// --- Presents --------------------------------------------------------------

void ChristmasMode::dropGift(float x, float y) {
    for (Gift& gift : gifts_) {
        if (gift.state != GiftState::Free) continue;
        gift.x = x;
        gift.y = y;
        gift.phase = randomPhase();
        gift.color = LIGHTS[random(5)];
        gift.state = GiftState::Falling;
        return;
    }
}

void ChristmasMode::updateGifts(uint32_t dtMs) {
    const float seconds = dtMs / 1000.0f;
    for (Gift& gift : gifts_) {
        if (gift.state == GiftState::Free) continue;
        if (gift.state == GiftState::Falling) {
            gift.y += 5.0f * SPEED_SCALE * seconds;
            gift.phase = fmodf(gift.phase + seconds * 2.0f, TWO_PI_F);
            gift.x += sinf(gift.phase) * 2.0f * SPEED_SCALE * seconds;
            if (gift.y >= GROUND_Y + 1) {
                gift.y = GROUND_Y + 1;
                gift.restMs = 15000;
                gift.state = GiftState::Landed;
            }
        } else if (dtMs >= gift.restMs) {
            gift.state = GiftState::Free;
            continue;
        } else {
            gift.restMs -= dtMs;
            // Blink before somebody picks it up.
            if (gift.restMs < 1200 && gift.restMs / 150 % 2 == 0) continue;
        }

        const int16_t x = static_cast<int16_t>(floorf(gift.x)) - GIFT_SIZE / 2;
        const int16_t bottom = static_cast<int16_t>(floorf(gift.y));
        if (gift.state == GiftState::Falling) {
            // Parachute with alternating panels and two cords.
            const int16_t half = GIFT_SIZE / 2 + 1;
            const int16_t centre = x + GIFT_SIZE / 2;
            const int16_t top = bottom - GIFT_SIZE - 2 * SPEED_SCALE - 1;
            for (int16_t dx = -half; dx <= half; ++dx) {
                const uint16_t panel = dx & 1 ? rgb(230, 25, 25) : rgb(225, 225, 225);
                drawPoint(centre + dx, top + 1, panel);
                if (dx > -half && dx < half) drawPoint(centre + dx, top, panel);
            }
            for (int8_t side = -1; side <= 1; side += 2) {
                display_->drawLine(centre + side * half, top + 2, centre + side, bottom - GIFT_SIZE, rgb(100, 100, 115));
            }
        }
        drawGift(x, bottom, GIFT_SIZE, gift.color);
    }
}

void ChristmasMode::drawGift(int16_t x, int16_t bottomY, uint8_t size, uint16_t color) {
    const int16_t top = bottomY - size + 1;
    const int16_t middle = x + size / 2;
    const uint16_t ribbon = color == LIGHTS[1] ? rgb(230, 20, 20) : rgb(255, 215, 70);
    display_->fillRect(x, top, size, size, dim565(color, 205));
    display_->drawFastVLine(middle, top, size, ribbon);
    if (size > 3) {
        display_->fillRect(x, top + size / 2, size, 1, ribbon);
        // Bow on top.
        drawPoint(middle - 1, top - 1, ribbon);
        drawPoint(middle + 1, top - 1, ribbon);
    }
}
