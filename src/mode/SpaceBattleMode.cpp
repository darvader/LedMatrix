#include "SpaceBattleMode.h"
#include "../app/Config.h"
#include "../util/Colors.h"
#include <math.h>
#include <stdlib.h>

namespace {
constexpr float TWO_PI_F = 6.2831853f;

struct Offset {
    int8_t x, y;
};

#ifdef ESP32
constexpr int16_t S = 2;                       // scale of speeds and distances
constexpr int16_t CLOCK_X = 41, CLOCK_Y = 1;
constexpr int16_t SKY_TOP = 11;                // the scenes play below the clock
constexpr int16_t DESTROYER_L = 62, DESTROYER_Y = 25;
constexpr int16_t CRUISER_L = 44, CRUISER_Y = 56;
constexpr int16_t STATION_X = 100, STATION_Y = 37, STATION_R = 23;
constexpr int16_t FLOOR_Y = 61;
constexpr int16_t DUEL_REACH = 12, HAND_X = 5, HAND_Y = 13, SABER = 16;
constexpr int16_t WINDOW_Y = 34, WINDOW_R = 21;
constexpr Offset CONTACTS[] = {{0, -12}, {0, -5}, {0, 4}, {2, -14}, {-2, -9}, {1, 7}};
constexpr float LENS = 84.0f;
constexpr int16_t HORIZON = 33;
constexpr uint8_t DEBRIS = 70;
#else
constexpr int16_t S = 1;
constexpr int16_t CLOCK_X = 8, CLOCK_Y = 0;
constexpr int16_t SKY_TOP = 9;
constexpr int16_t DESTROYER_L = 32, DESTROYER_Y = 15;
constexpr int16_t CRUISER_L = 22, CRUISER_Y = 29;
constexpr int16_t STATION_X = 51, STATION_Y = 20, STATION_R = 10;
constexpr int16_t FLOOR_Y = 31;
constexpr int16_t DUEL_REACH = 7, HAND_X = 3, HAND_Y = 7, SABER = 8;
constexpr int16_t WINDOW_Y = 19, WINDOW_R = 9;
constexpr Offset CONTACTS[] = {{0, -6}, {0, -3}, {0, 2}, {1, -7}, {-1, -5}, {0, 4}};
constexpr float LENS = 42.0f;
constexpr int16_t HORIZON = 18;
constexpr uint8_t DEBRIS = 26;
#endif
constexpr int16_t MID_X = MATRIX_WIDTH / 2;

constexpr uint16_t rgb(uint8_t r, uint8_t g, uint8_t b) {
    return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
}

constexpr uint16_t LOGO_YELLOW = rgb(255, 205, 20);
constexpr uint16_t INTRO_BLUE = rgb(60, 170, 220);
constexpr uint16_t REBEL_BOLT = rgb(255, 40, 20);
constexpr uint16_t EMPIRE_BOLT = rgb(40, 255, 40);
constexpr uint16_t ENGINE_BLUE = rgb(70, 160, 255);

// Length of each act, in the order of the enum.
constexpr uint32_t ACT_MS[] = {4500, 36000, 19000, 21000, 22000, 14500};

// Moments within the acts.
constexpr uint32_t CHARGE_AT = 9000, BEAM_AT = 10800, BEAM_END = 12300;
constexpr uint32_t TIE_AT = 6000, RESCUE_AT = 13000, COMPUTER_AT = 14500, TORPEDO_AT = 19000;
constexpr uint32_t BLOW_AT = 2600, MESSAGE_AT = 5200;

// Sprites face right. Each character is a colour, see spriteColor().
#ifdef ESP32
constexpr uint8_t XWING_W = 13, XWING_H = 7;
const char* const XWING[XWING_H] = {
    "rWWWWggg.....",
    "..WWW........",
    "eWWWWcW......",
    "eWrrWWWWWWWWr",
    "eWWWWWW......",
    "..WWW........",
    "rWWWWggg....."
};
constexpr uint8_t TIE_W = 9, TIE_H = 9;
const char* const TIE[TIE_H] = {
    "b.......b",
    "b.......b",
    "b..ggg..b",
    "b.gGGGg.b",
    "bbgGkGgbb",
    "b.gGGGg.b",
    "b..ggg..b",
    "b.......b",
    "b.......b"
};
constexpr uint8_t FALCON_W = 15, FALCON_H = 9;
const char* const FALCON[FALCON_H] = {
    "....ggggg......",
    "..ggGGGGGgg....",
    ".gGGGgGGGGGgggg",
    "eGGGGkkGGrGGGg.",
    "eGgGGkkGGGGg...",
    "eGGGGGGGGGGGGg.",
    ".gGGgGGGGGGgggg",
    "..ggGGGGGgg.cc.",
    "....ggggg..gcg."
};
// Seen from behind, for the trench run.
constexpr uint8_t CHASE_W = 17, CHASE_H = 11;
const char* const CHASE[CHASE_H] = {
    "r...............r",
    ".WW...........WW.",
    "...WW.......WW...",
    ".....WeeWeeW.....",
    ".....WeeWeeW.....",
    "......WWWWW......",
    ".....WeeWeeW.....",
    ".....WeeWeeW.....",
    "...WW.......WW...",
    ".WW...........WW.",
    "r...............r"
};
constexpr uint8_t LUKE_W = 8, LUKE_H = 13;
const char* const LUKE[LUKE_H] = {
    "..hhhh..",
    ".hhhhhh.",
    ".hhfff..",
    ".hhfkf..",
    "..hfff..",
    "...ff...",
    "..tttt..",
    ".tttttt.",
    ".tttttt.",
    ".tttttt.",
    ".TTTTT..",
    ".nnynn..",
    ".ttttt.."
};
constexpr uint8_t VADER_W = 9, VADER_H = 14;
const char* const VADER[VADER_H] = {
    "...VVVV..",
    "..VvvvvV.",
    "..vvvvvV.",
    ".Vvvkvkv.",
    ".VvvvGGv.",
    "VVvvvGGv.",
    ".VVVVVV..",
    ".vvvvvvv.",
    "vvvvrvcv.",
    "vvvvGvrv.",
    "vvvvvvvv.",
    "vvvyyyy..",
    "vvvvvvv..",
    "vvvvvvv.."
};
#else
constexpr uint8_t XWING_W = 7, XWING_H = 5;
const char* const XWING[XWING_H] = {
    "rWWgg..",
    ".WW....",
    "eWWcWWr",
    ".WW....",
    "rWWgg.."
};
constexpr uint8_t TIE_W = 5, TIE_H = 5;
const char* const TIE[TIE_H] = {
    "b...b",
    "b.g.b",
    "bgGgb",
    "b.g.b",
    "b...b"
};
constexpr uint8_t FALCON_W = 9, FALCON_H = 5;
const char* const FALCON[FALCON_H] = {
    "..gggg...",
    "eGGGGGggg",
    "eGGkGGg..",
    "eGGGGGggg",
    "..gggcc.."
};
constexpr uint8_t CHASE_W = 9, CHASE_H = 7;
const char* const CHASE[CHASE_H] = {
    "r.......r",
    ".W.....W.",
    "..eWWWe..",
    "...WWW...",
    "..eWWWe..",
    ".W.....W.",
    "r.......r"
};
constexpr uint8_t LUKE_W = 5, LUKE_H = 8;
const char* const LUKE[LUKE_H] = {
    ".hhh.",
    ".hff.",
    ".hff.",
    ".ttt.",
    "tttt.",
    "tttt.",
    ".nyn.",
    ".ttt."
};
constexpr uint8_t VADER_W = 5, VADER_H = 9;
const char* const VADER[VADER_H] = {
    ".VVV.",
    "VvvvV",
    "VvkGv",
    "VVVV.",
    "vvvvv",
    "vvrcv",
    "vvvv.",
    "vyyy.",
    "vvvv."
};
#endif

uint16_t spriteColor(char c) {
    switch (c) {
        case 'W': return rgb(175, 180, 190);  // X-wing hull
        case 'r': return rgb(235, 40, 25);    // red markings, chest lights
        case 'g': return rgb(90, 95, 108);    // grey metal
        case 'G': return rgb(140, 145, 158);  // light grey metal
        case 'b': return rgb(60, 85, 160);    // solar panels
        case 'c': return rgb(80, 190, 255);   // cockpit glass
        case 'e': return rgb(255, 120, 60);   // engine glow
        case 'h': return rgb(190, 125, 40);   // hair
        case 'f': return rgb(235, 160, 110);  // skin
        case 't': return rgb(165, 150, 115);  // tunic
        case 'T': return rgb(120, 105, 75);   // tunic in shade
        case 'n': return rgb(110, 60, 20);    // belt
        case 'y': return rgb(220, 180, 60);   // buckle
        case 'v': return rgb(38, 42, 66);     // black armour
        case 'V': return rgb(95, 102, 140);   // light on the helmet
        default:  return 0;                   // 'k'
    }
}

// Small repeatable pseudo random number for surface details.
uint16_t hash(uint16_t a, uint16_t b) {
    uint32_t h = a * 7919u + b * 104729u + 12345u;
    h ^= h >> 7;
    h *= 2654435761u;
    return h >> 16;
}

uint16_t grey(int16_t level) {
    if (level < 0) level = 0;
    if (level > 200) level = 200;
    return rgb(level, level, level + level / 6);
}
}

SpaceBattleMode::SpaceBattleMode(IDisplay* display, TimeService* timeService)
    : display_(display), timeService_(timeService),
      stars_{}, ships_{}, bolts_{}, blasts_{} {}

void SpaceBattleMode::init() {
    sceneMs_ = 0;
    for (uint8_t i = 0; i < STARS; ++i) {
        stars_[i].x = random(MATRIX_WIDTH);
        stars_[i].y = random(MATRIX_HEIGHT);
        stars_[i].layer = i % 3;
    }
    startAct(Act::Intro);

    lastUpdateMs_ = millis();
    // Clear the old mode in both buffers before the first frame.
    display_->clearScreen();
    display_->showBuffer();
    display_->clearScreen();
    display_->setFont();
    display_->setTextWrap(false);
    initialized_ = true;
}

void SpaceBattleMode::cleanup() {
    initialized_ = false;
}

void SpaceBattleMode::startAct(Act act) {
    act_ = act;
    actMs_ = 0;
    eventDone_ = false;
    waveWaitMs_ = 1200;
    heavyWaitMs_ = 5000;
    waveCount_ = 0;
    for (Ship& ship : ships_) ship.type = ShipType::None;
    for (Bolt& bolt : bolts_) bolt.lifeMs = 0;
    for (Blast& blast : blasts_) blast.size = 0;
    if (act == Act::Duel) {
        duelX_ = duelTarget_ = MID_X;
        lukeFrom_ = lukeTo_ = vaderFrom_ = vaderTo_ = 0.3f;
        contact_ = false;
        strikeMs_ = 0;
        strikeLength_ = 1500;  // they face each other first
        strikeHold_ = 0;
    }
}

void SpaceBattleMode::update() {
    if (!initialized_) init();

    const uint32_t now = millis();
    uint32_t dtMs = now - lastUpdateMs_;
    lastUpdateMs_ = now;
    // Network activity or switching the display off must not cause large jumps.
    if (dtMs > 100) dtMs = 100;
    sceneMs_ += dtMs;
    actMs_ += dtMs;
    if (actMs_ >= ACT_MS[static_cast<uint8_t>(act_)]) {
        startAct(act_ == Act::Explosion ? Act::Intro : static_cast<Act>(static_cast<uint8_t>(act_) + 1));
    }

    display_->showBuffer();
    display_->clearScreen();
    switch (act_) {
        case Act::Intro:
            drawStars(dtMs, 0);
            drawIntro();
            break;
        case Act::Battle:
            drawStars(dtMs, 1.5f);
            updateBattle(dtMs);
            break;
        case Act::Superlaser:
            drawStars(dtMs, 1.0f);
            updateSuperlaser(dtMs);
            break;
        case Act::Duel:
            updateDuel(dtMs);
            break;
        case Act::Trench:
            drawTrench(dtMs);
            break;
        case Act::Explosion:
            drawStars(dtMs, 0);
            drawExplosion();
            break;
    }
    int h24, m, s;
    timeService_->getLocalTime(h24, m, s);
    drawClock(h24, m, s);
}

// --- Helpers ---------------------------------------------------------------

float SpaceBattleMode::wave(uint32_t periodMs, float phase) const {
    return sinf(TWO_PI_F * (sceneMs_ % periodMs) / periodMs + phase);
}

void SpaceBattleMode::drawPoint(int16_t x, int16_t y, uint16_t color) {
    if (x >= 0 && x < MATRIX_WIDTH && y >= 0 && y < MATRIX_HEIGHT) {
        display_->drawPixel(x, y, color);
    }
}

void SpaceBattleMode::drawLine(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint16_t color) {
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

// Filled rectangle, cut off at the edges of the display.
void SpaceBattleMode::drawBox(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color) {
    if (x < 0) { w += x; x = 0; }
    if (y < 0) { h += y; y = 0; }
    if (x + w > MATRIX_WIDTH) w = MATRIX_WIDTH - x;
    if (y + h > MATRIX_HEIGHT) h = MATRIX_HEIGHT - y;
    if (w > 0 && h > 0) display_->fillRect(x, y, w, h, color);
}

void SpaceBattleMode::drawDisc(int16_t cx, int16_t cy, int16_t r, uint16_t color) {
    for (int16_t dy = -r; dy <= r; ++dy) {
        const int16_t half = static_cast<int16_t>(sqrtf(r * r - dy * dy + 0.8f * r));
        drawBox(cx - half, cy + dy, 2 * half + 1, 1, color);
    }
}

void SpaceBattleMode::drawSprite(const Sprite& sprite, int16_t x, int16_t y, bool mirror) {
    for (uint8_t row = 0; row < sprite.h; ++row) {
        for (uint8_t col = 0; col < sprite.w; ++col) {
            const char c = sprite.rows[row][col];
            if (c == '.') continue;
            drawPoint(x + (mirror ? sprite.w - 1 - col : col), y + row, spriteColor(c));
        }
    }
}

void SpaceBattleMode::drawText(const char* text, int16_t x, int16_t y, uint16_t color) {
    display_->setTextSize(1);
    display_->setTextColor(color);
    for (; *text; ++text, x += 6) {
        if (x < -5 || x >= MATRIX_WIDTH || *text == ' ') continue;
        const char letter[2] = {*text, 0};
        display_->setCursor(x, y);
        display_->print(letter);
    }
}

void SpaceBattleMode::drawClock(int h24, int m, int s) {
    display_->fillRect(CLOCK_X - 2, 0, 51, CLOCK_Y + 8, myBLACK);
    display_->setTextSize(1);
    display_->setTextColor(LOGO_YELLOW);
    display_->setCursor(CLOCK_X, CLOCK_Y);
    display_->printf("%02d:%02d:%02d", h24, m, s);
}

void SpaceBattleMode::drawStars(uint32_t dtMs, float speed) {
    static const uint8_t LEVELS[3] = {50, 90, 150};
    for (Star& star : stars_) {
        star.x -= speed * S * (1 + star.layer) * dtMs / 1000.0f;
        if (star.x < 0) {
            star.x += MATRIX_WIDTH;
            star.y = random(MATRIX_HEIGHT);
        }
        drawPoint(static_cast<int16_t>(star.x), star.y, grey(LEVELS[star.layer]));
    }
}

void SpaceBattleMode::drawIntro() {
    const uint32_t end = ACT_MS[0];
    float fade = actMs_ < 700 ? actMs_ / 700.0f : 1.0f;
    if (actMs_ > end - 700) fade = (end - actMs_) / 700.0f;
    const uint16_t color = dim565(INTRO_BLUE, static_cast<uint8_t>(255 * fade));
#ifdef ESP32
    drawText("A long time ago", 19, 18, color);
    drawText("in a galaxy", 31, 31, color);
    drawText("far, far away...", 16, 44, color);
#else
    drawText("A long", 14, 11, color);
    drawText("time ago", 8, 21, color);
#endif
}

// --- Space battle ----------------------------------------------------------

SpaceBattleMode::Sprite SpaceBattleMode::spriteOf(ShipType type) {
    switch (type) {
        case ShipType::Tie:    return {TIE, TIE_W, TIE_H};
        case ShipType::Falcon: return {FALCON, FALCON_W, FALCON_H};
        default:               return {XWING, XWING_W, XWING_H};
    }
}

void SpaceBattleMode::updateBattle(uint32_t dtMs) {
    // The two flagships pass each other during the act.
    const float t = actMs_ / static_cast<float>(ACT_MS[1]);
    const int16_t destroyerX = static_cast<int16_t>(-DESTROYER_L + t * (MATRIX_WIDTH + DESTROYER_L));
    const int16_t cruiserX = static_cast<int16_t>(MATRIX_WIDTH - t * (MATRIX_WIDTH + CRUISER_L));
    drawDestroyer(destroyerX, DESTROYER_Y);
    drawCruiser(cruiserX, CRUISER_Y);

    heavyWaitMs_ -= dtMs;
    if (heavyWaitMs_ <= 0) {
        heavyWaitMs_ = random(260, 900);
        const float dx = destroyerX + random(DESTROYER_L * 2 / 3), cx = cruiserX + random(CRUISER_L);
        if (random(2) == 0) fire(dx, DESTROYER_Y + S, cx, CRUISER_Y - S, true, true);
        else fire(cx, CRUISER_Y - S, dx, DESTROYER_Y + S, false, true);
    }

    waveWaitMs_ -= dtMs;
    if (waveWaitMs_ <= 0 && actMs_ + 4500 < ACT_MS[1]) {
        spawnWave();
        waveWaitMs_ = random(2800, 4600);
    }
    updateShips(dtMs);
    updateBolts(dtMs);
    updateBlasts(dtMs);
}

void SpaceBattleMode::spawnWave() {
    const int16_t low = SKY_TOP + 5 * S, high = MATRIX_HEIGHT - 4 * S;
    const float y = random(low, high);
    const int8_t dir = random(2) == 0 ? 1 : -1;
    const uint8_t kind = waveCount_++ % 4;
    if (kind == 2) {
        // The Falcon with two pursuers.
        spawnShip(ShipType::Falcon, dir, (low + high) / 2, 0);
        spawnShip(ShipType::Tie, dir, y, 14 * S);
        spawnShip(ShipType::Tie, dir, low + high - y, 21 * S);
    } else if (kind == 1) {
        // One fighter hunts another.
        const bool tieHunts = random(2) == 0;
        spawnShip(tieHunts ? ShipType::XWing : ShipType::Tie, dir, y, 0);
        spawnShip(tieHunts ? ShipType::Tie : ShipType::XWing, dir, random(low, high), 15 * S);
    } else {
        // Two squadrons meet head on.
        const uint8_t pairs = S;
        for (uint8_t i = 0; i < pairs; ++i) {
            spawnShip(ShipType::XWing, 1, random(low, high), i * 9 * S);
            spawnShip(ShipType::Tie, -1, random(low, high), i * 8 * S);
        }
    }
}

void SpaceBattleMode::spawnShip(ShipType type, int8_t dir, float y, float behind) {
    for (Ship& ship : ships_) {
        if (ship.type != ShipType::None) continue;
        const float margin = FALCON_W / 2 + 1 + behind;
        ship.x = dir > 0 ? -margin : MATRIX_WIDTH + margin;
        ship.y = y;
        ship.speed = (type == ShipType::Falcon ? 15 : random(13, 18)) * S;
        ship.phase = random(628) / 100.0f;
        ship.reloadMs = random(300, 900);
        ship.type = type;
        ship.dir = dir;
        ship.hits = type == ShipType::Falcon ? 200 : (type == ShipType::XWing ? 2 : 1);
        return;
    }
}

// Nearest enemy in front of the ship, or behind it.
const SpaceBattleMode::Ship* SpaceBattleMode::findTarget(const Ship& ship, bool behind) const {
    const Ship* best = nullptr;
    float nearest = MATRIX_WIDTH;
    for (const Ship& other : ships_) {
        if (other.type == ShipType::None ||
            (other.type == ShipType::Tie) == (ship.type == ShipType::Tie)) continue;
        const float distance = (other.x - ship.x) * ship.dir * (behind ? -1 : 1);
        if (distance <= 4 * S || distance >= nearest) continue;
        nearest = distance;
        best = &other;
    }
    return best;
}

void SpaceBattleMode::updateShips(uint32_t dtMs) {
    const float seconds = dtMs / 1000.0f;
    for (Ship& ship : ships_) {
        if (ship.type == ShipType::None) continue;
        const Sprite sprite = spriteOf(ship.type);
        const Ship* target = findTarget(ship, false);

        // Weave a little, and drift towards the target's line of flight.
        ship.phase = fmodf(ship.phase + seconds * 2.6f, TWO_PI_F);
        ship.x += ship.dir * ship.speed * seconds;
        ship.y += sinf(ship.phase) * 5.0f * S * seconds;
        if (target) {
            const float dy = target->y - ship.y;
            ship.y += (dy > 0 ? 1 : -1) * fminf(fabsf(dy), 4.0f * S * seconds);
        }
        const float top = SKY_TOP + sprite.h / 2, bottom = MATRIX_HEIGHT - 1 - sprite.h / 2;
        if (ship.y < top) ship.y = top;
        if (ship.y > bottom) ship.y = bottom;

        if (ship.dir > 0 ? ship.x > MATRIX_WIDTH + sprite.w : ship.x < -sprite.w) {
            ship.type = ShipType::None;
            continue;
        }

        const bool onScreen = ship.x > 0 && ship.x < MATRIX_WIDTH;
        ship.reloadMs -= ship.reloadMs > 0 ? static_cast<int16_t>(dtMs) : 0;
        if (onScreen && ship.reloadMs <= 0) {
            // The Falcon's gunners can also shoot backwards.
            if (!target && ship.type == ShipType::Falcon) target = findTarget(ship, true);
            if (target && target->x > 0 && target->x < MATRIX_WIDTH &&
                fabsf(target->y - ship.y) < fabsf(target->x - ship.x) * 0.45f) {
                const float side = target->x > ship.x ? 1 : -1;
                fire(ship.x + side * (sprite.w / 2 + 1), ship.y,
                     target->x + target->dir * 3 * S, target->y + random(-3 * S, 3 * S + 1),
                     ship.type == ShipType::Tie, false);
                ship.reloadMs = random(350, 850);
            }
        }
        drawSprite(sprite, static_cast<int16_t>(floorf(ship.x)) - sprite.w / 2,
                   static_cast<int16_t>(floorf(ship.y)) - sprite.h / 2, ship.dir < 0);
    }
}

void SpaceBattleMode::fire(float x, float y, float targetX, float targetY, bool empire, bool heavy) {
    const float dx = targetX - x, dy = targetY - y;
    const float distance = sqrtf(dx * dx + dy * dy);
    if (distance < 1) return;
    for (Bolt& bolt : bolts_) {
        if (bolt.lifeMs > 0) continue;
        const float speed = 48.0f * S;
        bolt.x = x;
        bolt.y = y;
        bolt.vx = dx / distance * speed;
        bolt.vy = dy / distance * speed;
        // Heavy shots end where they were aimed at.
        bolt.lifeMs = heavy ? static_cast<int16_t>(distance / speed * 1000) + 1 : 3000;
        bolt.empire = empire;
        bolt.heavy = heavy;
        return;
    }
}

void SpaceBattleMode::updateBolts(uint32_t dtMs) {
    const float seconds = dtMs / 1000.0f;
    for (Bolt& bolt : bolts_) {
        if (bolt.lifeMs <= 0) continue;
        bolt.x += bolt.vx * seconds;
        bolt.y += bolt.vy * seconds;
        bolt.lifeMs = bolt.lifeMs > static_cast<int16_t>(dtMs) ? bolt.lifeMs - dtMs : 0;
        if (bolt.lifeMs == 0) {
            if (bolt.heavy) addBlast(bolt.x, bolt.y, 2 * S);
            continue;
        }
        if (bolt.x < -4 || bolt.x > MATRIX_WIDTH + 4 || bolt.y < 0 || bolt.y > MATRIX_HEIGHT + 4) {
            bolt.lifeMs = 0;
            continue;
        }
        if (!bolt.heavy) {
            for (Ship& ship : ships_) {
                if (ship.type == ShipType::None || (ship.type == ShipType::Tie) == bolt.empire) continue;
                const Sprite sprite = spriteOf(ship.type);
                if (fabsf(ship.x - bolt.x) > sprite.w / 2 || fabsf(ship.y - bolt.y) > sprite.h / 2) continue;
                bolt.lifeMs = 0;
                if (--ship.hits == 0) {
                    addBlast(ship.x, ship.y, 6 * S);
                    ship.type = ShipType::None;
                } else {
                    addBlast(bolt.x, bolt.y, 2 * S);
                }
                break;
            }
            if (bolt.lifeMs == 0) continue;
        }
        const float length = 0.035f;  // seconds of flight
        drawLine(static_cast<int16_t>(bolt.x), static_cast<int16_t>(bolt.y),
                 static_cast<int16_t>(bolt.x - bolt.vx * length), static_cast<int16_t>(bolt.y - bolt.vy * length),
                 bolt.empire ? EMPIRE_BOLT : REBEL_BOLT);
    }
}

void SpaceBattleMode::addBlast(float x, float y, uint8_t size) {
    Blast* slot = &blasts_[0];
    for (Blast& blast : blasts_) {
        if (blast.size == 0) {
            slot = &blast;
            break;
        }
        if (blast.ageMs > slot->ageMs) slot = &blast;
    }
    *slot = {x, y, 0, size};
}

void SpaceBattleMode::updateBlasts(uint32_t dtMs) {
    for (Blast& blast : blasts_) {
        if (blast.size == 0) continue;
        blast.ageMs += dtMs;
        const uint16_t length = 250 + blast.size * 45;
        if (blast.ageMs >= length) {
            blast.size = 0;
            continue;
        }
        const float t = blast.ageMs / static_cast<float>(length);
        const int16_t cx = static_cast<int16_t>(blast.x), cy = static_cast<int16_t>(blast.y);
        if (t < 0.35f) drawDisc(cx, cy, static_cast<int16_t>(blast.size * (0.2f + t)), rgb(255, 215 - 200 * t, 110 - 300 * t));
        const uint8_t sparks = 4 + blast.size;
        for (uint8_t i = 0; i < sparks; ++i) {
            const float angle = i * TWO_PI_F / sparks + blast.size;
            const float reach = blast.size * sqrtf(t) * (0.55f + (hash(i, blast.size) % 50) / 100.0f);
            const uint16_t color = t < 0.4f ? rgb(255, 225, 120) : (t < 0.7f ? rgb(255, 120, 10) : rgb(150, 25, 0));
            drawPoint(static_cast<int16_t>(roundf(cx + cosf(angle) * reach)),
                      static_cast<int16_t>(roundf(cy + sinf(angle) * reach)), color);
        }
    }
}

// Star Destroyer: a long wedge with the bridge near the stern, bow to the right.
void SpaceBattleMode::drawDestroyer(int16_t x, int16_t y) {
    const int16_t L = DESTROYER_L;
    for (int16_t i = 0; i < L; ++i) {
        const int16_t above = (L - i) * 3 * S / L + 1, below = (L - i) * 3 * S / L;
        drawBox(x + i, y - above, 1, above, grey(82 - i * 20 / L));
        drawBox(x + i, y + 1, 1, below, grey(44));
        drawPoint(x + i, y, grey(22));
        if (hash(i, 3) % 4 == 0) drawPoint(x + i, y - hash(i, 5) % above, rgb(150, 145, 95));
        if (hash(i, 4) % 6 == 0 && below > 1) drawPoint(x + i, y + 1 + hash(i, 6) % below, rgb(110, 105, 70));
    }
    // Terraces, bridge tower and its wide top with two domes.
    const int16_t deck = y - 3 * S;
    drawBox(x + 2 * S, deck - S, 11 * S, S, grey(66));
    drawBox(x + 4 * S, deck - 2 * S, 5 * S, S, grey(78));
    drawBox(x + 5 * S, deck - 3 * S, 2 * S, S, grey(70));
    drawBox(x + 3 * S, deck - 3 * S - 1, 6 * S, S, grey(105));
#ifdef ESP32
    drawPoint(x + 7, deck - 8, grey(120));
    drawPoint(x + 16, deck - 8, grey(120));
#endif
    // Engines.
    const uint8_t glow = 205 + 45 * wave(260);
    for (int8_t i = -1; i <= 1; ++i) {
        drawBox(x - S, y + i * 2 * S, S, S, dim565(ENGINE_BLUE, glow));
        drawPoint(x - S - 1, y + i * 2 * S, dim565(ENGINE_BLUE, glow / 3));
    }
}

// Rebel cruiser: a rounded hull with pods, bow to the left.
void SpaceBattleMode::drawCruiser(int16_t x, int16_t y) {
    const int16_t L = CRUISER_L;
    for (int16_t i = 0; i < L; ++i) {
        const float u = 2.0f * i / (L - 1) - 1;
        const float pods = 1.0f + 0.22f * sinf(i * 0.75f * 2 / S);
        const int16_t half = static_cast<int16_t>(roundf((0.5f + 2.4f * S * sqrtf(1 - u * u)) * pods));
        for (int16_t dy = -half; dy <= half; ++dy) {
            const int16_t light = 86 - dy * 14 / S;
            drawPoint(x + i, y + dy, rgb(light, light * 5 / 6, light * 3 / 4));
        }
        if (hash(i, 9) % 3 == 0) drawPoint(x + i, y + hash(i, 8) % (half + 1), rgb(190, 170, 90));
    }
    const uint8_t glow = 205 + 45 * wave(310, 1);
    drawBox(x + L, y - S, S, 2 * S, dim565(ENGINE_BLUE, glow));
}

// --- Death Star ------------------------------------------------------------

void SpaceBattleMode::drawDeathStar(int16_t cx, int16_t cy, int16_t r) {
    // Dish in the upper left part.
    const int16_t dishX = -r * 38 / 100, dishY = -r * 42 / 100, dishR = r * 27 / 100;
    for (int16_t dy = -r; dy <= r; ++dy) {
        for (int16_t dx = -r; dx <= r; ++dx) {
            if (dx * dx + dy * dy > r * r + r / 2) continue;
            const uint16_t grain = hash(dx + 100, dy + 100);
            // Light comes from the upper left.
            int16_t level = 74 - (dx * 46 + dy * 34) / r + grain % 13;
            if (level < 16) level = 16;
            if (dy == 0) level = 14;                                 // equatorial trench
            else if (dy % (r / 3) == 0) level = level * 3 / 4;       // plating
            uint16_t color = grey(level);
            if (level < 60 && dy != 0 && grain % 23 == 0) color = rgb(170, 150, 80);
            const int16_t ex = dx - dishX, ey = dy - dishY;
            const int16_t dish = ex * ex + ey * ey;
            if (dish <= dishR * dishR) color = grey(dish >= (dishR - 1) * (dishR - 1) ? 120 : 38 + (ex + ey) * 4 / S);
            if (dish == 0) color = grey(130);
            drawPoint(cx + dx, cy + dy, color);
        }
    }
}

void SpaceBattleMode::updateSuperlaser(uint32_t dtMs) {
    // The station comes closer.
    const int16_t r = STATION_R * 3 / 4 + static_cast<int16_t>(STATION_R / 4.0f * actMs_ / ACT_MS[2]);
    drawDeathStar(STATION_X, STATION_Y, r);

    const int16_t cruiserX = -CRUISER_L + static_cast<int16_t>(actMs_ * 4 * S / 1000);
    const int16_t cruiserY = MATRIX_HEIGHT - 6 * S;
    const int16_t hitX = cruiserX + CRUISER_L / 2;
    const bool alive = actMs_ < BEAM_AT + 350;
    if (alive) drawCruiser(cruiserX, cruiserY);

    waveWaitMs_ -= dtMs;
    if (waveWaitMs_ <= 0 && actMs_ + 5000 < ACT_MS[2]) {
        const int16_t low = SKY_TOP + 5 * S, high = MATRIX_HEIGHT - 6 * S;
        spawnShip(ShipType::XWing, 1, random(low, high), 0);
        if (S == 2) spawnShip(ShipType::XWing, 1, random(low, high), 9 * S);
        spawnShip(ShipType::Tie, -1, random(low, high), 0);
        waveWaitMs_ = random(2500, 3800);
    }
    updateShips(dtMs);
    updateBolts(dtMs);

    // Beams from the rim of the dish meet in front of it, then the big one fires.
    if (actMs_ >= CHARGE_AT && actMs_ < BEAM_END) {
        const int16_t dishX = STATION_X - r * 38 / 100, dishY = STATION_Y - r * 42 / 100, dishR = r * 27 / 100;
        const int16_t focusX = dishX - 6 * S, focusY = dishY + 2 * S;
        const float charge = actMs_ < BEAM_AT ? (actMs_ - CHARGE_AT) / static_cast<float>(BEAM_AT - CHARGE_AT) : 1.0f;
        const uint16_t green = dim565(rgb(60, 255, 60), 60 + 195 * charge);
        for (uint8_t i = 0; i < 4 * S; ++i) {
            const float angle = i * TWO_PI_F / (4 * S);
            const int16_t x = dishX + static_cast<int16_t>(roundf(cosf(angle) * dishR));
            const int16_t y = dishY + static_cast<int16_t>(roundf(sinf(angle) * dishR));
            drawLine(x, y, x + static_cast<int16_t>((focusX - x) * charge), y + static_cast<int16_t>((focusY - y) * charge), green);
        }
        if (charge > 0.7f) drawDisc(focusX, focusY, S, rgb(200, 255, 200));
        if (actMs_ >= BEAM_AT) {
            const float reach = fminf(1.0f, (actMs_ - BEAM_AT) / 300.0f);
            const int16_t endX = focusX + static_cast<int16_t>((hitX - focusX) * reach);
            const int16_t endY = focusY + static_cast<int16_t>((cruiserY - focusY) * reach);
            for (int8_t side = -S; side <= S; ++side) {
                drawLine(focusX, focusY + side, endX, endY + side,
                         side == 0 ? rgb(220, 255, 220) : (abs(side) == 1 ? rgb(50, 255, 50) : rgb(0, 90, 0)));
            }
        }
    }
    if (!alive && !eventDone_) {
        eventDone_ = true;
        addBlast(hitX, cruiserY, 13 * S);
        addBlast(hitX - 7 * S, cruiserY, 6 * S);
        addBlast(hitX + 7 * S, cruiserY, 6 * S);
    }
    updateBlasts(dtMs);
}

// --- Duel in the throne room -----------------------------------------------

void SpaceBattleMode::nextStrike() {
    lukeFrom_ = lukeTo_;
    vaderFrom_ = vaderTo_;
    strikeMs_ = 0;
    contact_ = !contact_;
    if (!contact_) {
        // Swing back, one of them high and the other one low.
        lukeTo_ = random(-90, 60) / 100.0f;
        vaderTo_ = random(-90, 60) / 100.0f;
        strikeLength_ = random(200, 480);
        strikeHold_ = random(4) == 0 ? 500 : 0;
        duelTarget_ = random(MID_X - 17 * S, MID_X + 17 * S + 1);
        return;
    }
    const Offset& at = CONTACTS[random(sizeof(CONTACTS) / sizeof(CONTACTS[0]))];
    contactX_ = at.x;
    contactY_ = at.y;
    const float half = DUEL_REACH - HAND_X;
    lukeTo_ = atan2f(half + at.x, -at.y);
    vaderTo_ = atan2f(half - at.x, -at.y);
    strikeLength_ = random(110, 190);
    // Now and then the blades stay locked.
    strikeHold_ = random(6) == 0 ? 1300 : 130;
}

void SpaceBattleMode::updateDuel(uint32_t dtMs) {
    strikeMs_ += dtMs;
    if (strikeMs_ >= strikeLength_ + strikeHold_) nextStrike();

    const float step = 7.0f * S * dtMs / 1000.0f;
    const float distance = duelTarget_ - duelX_;
    const bool walking = fabsf(distance) > 1;
    if (walking) duelX_ += distance > 0 ? step : -step;

    drawThroneRoom();
    const int16_t middle = static_cast<int16_t>(roundf(duelX_));
    drawFighter(false, middle - DUEL_REACH, walking);
    drawFighter(true, middle + DUEL_REACH, walking);

    float t = strikeMs_ < strikeLength_ ? strikeMs_ / static_cast<float>(strikeLength_) : 1.0f;
    t = contact_ ? t * t : t * (2 - t);
    const float luke = lukeFrom_ + (lukeTo_ - lukeFrom_) * t;
    const float vader = vaderFrom_ + (vaderTo_ - vaderFrom_) * t;
    const int16_t handY = FLOOR_Y - HAND_Y;
    drawSaber(middle - DUEL_REACH + HAND_X, handY, luke, S == 2 ? rgb(150, 255, 150) : rgb(40, 255, 40), rgb(0, 130, 10));
    drawSaber(middle + DUEL_REACH - HAND_X, handY, -vader, S == 2 ? rgb(255, 120, 100) : rgb(255, 20, 10), rgb(150, 0, 0));

    if (contact_ && strikeMs_ >= strikeLength_) {
        // Sparks where the blades meet.
        const int16_t x = middle + contactX_, y = handY + contactY_;
        const uint16_t frame = sceneMs_ / 40;
        for (uint8_t i = 0; i < 5 * S; ++i) {
            const int16_t reach = 1 + hash(frame, i) % (3 * S);
            const float angle = hash(i, frame) % 628 / 100.0f;
            drawPoint(x + static_cast<int16_t>(roundf(cosf(angle) * reach)),
                      y + static_cast<int16_t>(roundf(sinf(angle) * reach)), rgb(255, 225, 130));
        }
        drawDisc(x, y, S - 1, rgb(255, 255, 235));
    }
}

// The round window of the throne room, with the battle going on outside.
void SpaceBattleMode::drawThroneRoom() {
    for (uint8_t i = 0; i < STARS / 2; ++i) {
        const float angle = hash(i, 21) % 628 / 100.0f;
        const float reach = hash(i, 22) % 100 / 100.0f * (WINDOW_R - 1);
        drawPoint(MID_X + static_cast<int16_t>(cosf(angle) * reach),
                  WINDOW_Y + static_cast<int16_t>(sinf(angle) * reach), grey(60 + hash(i, 23) % 80));
    }
    // Distant shots and explosions.
    for (uint8_t i = 0; i < 2 * S; ++i) {
        const uint32_t t = sceneMs_ + i * 611;
        const uint16_t round = t / 1500;
        const uint16_t age = t % 1500;
        const int16_t x = MID_X - WINDOW_R * 6 / 10 + hash(round, i) % (WINDOW_R * 12 / 10);
        const int16_t y = WINDOW_Y - WINDOW_R * 5 / 10 + hash(round, i + 9) % (WINDOW_R * 9 / 10);
        const int8_t dir = hash(round, i + 5) % 2 == 0 ? 1 : -1;
        if (age < 350) {
            const int16_t head = dir * (age * 4 * S / 350);
            drawLine(x - dir * 4 * S + head, y, x - dir * 5 * S + head, y, i % 2 == 0 ? rgb(150, 25, 10) : rgb(20, 130, 20));
        } else if (age < 600) {
            drawDisc(x, y, S - 1, rgb(190 - (age - 350) / 2, 110 - (age - 350) / 3, 20));
        }
    }

    const uint16_t frame = rgb(48, 54, 80);
    int16_t lastX = MID_X, lastY = WINDOW_Y - WINDOW_R;
    for (uint8_t i = 1; i <= 32; ++i) {
        const float angle = i * TWO_PI_F / 32;
        const int16_t x = MID_X + static_cast<int16_t>(roundf(sinf(angle) * WINDOW_R));
        const int16_t y = WINDOW_Y - static_cast<int16_t>(roundf(cosf(angle) * WINDOW_R));
        drawLine(lastX, lastY, x, y, frame);
        lastX = x;
        lastY = y;
        if (i % 4 == 0) {
            const float inner = S == 2 ? 0.35f : 0.5f;
            drawLine(MID_X + static_cast<int16_t>(sinf(angle) * WINDOW_R * inner),
                     WINDOW_Y - static_cast<int16_t>(cosf(angle) * WINDOW_R * inner), x, y, rgb(30, 34, 52));
        }
    }
    // Light strips on the walls, and the floor.
    for (uint8_t i = 0; i < 3; ++i) {
        const int16_t x = (3 + i * 8) * S;
        const uint16_t light = dim565(rgb(70, 95, 150), 110 + 40 * wave(3000 + 500 * i, i));
        drawBox(x, SKY_TOP + 2 * S + i * S, 1, FLOOR_Y - SKY_TOP - 8 * S, light);
        drawBox(MATRIX_WIDTH - 1 - x, SKY_TOP + 2 * S + i * S, 1, FLOOR_Y - SKY_TOP - 8 * S, light);
    }
    drawBox(0, FLOOR_Y, MATRIX_WIDTH, 1, rgb(52, 56, 74));
    // The blades reflect on the shiny floor.
#ifdef ESP32
    const int16_t middle = static_cast<int16_t>(duelX_);
    drawBox(middle - DUEL_REACH, FLOOR_Y + 1, DUEL_REACH, 1, rgb(0, 45, 5));
    drawBox(middle + 1, FLOOR_Y + 1, DUEL_REACH, 1, rgb(55, 0, 0));
#endif
}

// Feet stand on the floor at x. Luke faces right, Vader faces left.
void SpaceBattleMode::drawFighter(bool vader, int16_t x, bool walking) {
    const int8_t front = vader ? -1 : 1;
    const Sprite body = vader ? Sprite{VADER, VADER_W, VADER_H} : Sprite{LUKE, LUKE_W, LUKE_H};
    const int16_t legs = 3 * S;
    const int16_t top = FLOOR_Y - legs - body.h;
    const uint16_t cloth = vader ? spriteColor('v') : rgb(105, 95, 75);

    if (vader) {
        // The cape swings behind him.
        const int16_t length = legs + body.h - 4 * S;
        for (int16_t row = 0; row < length; ++row) {
            const int16_t width = 1 + row * 3 * S / length + static_cast<int16_t>(roundf(wave(1500, row * 0.25f) * 0.5f));
            const int16_t back = x + body.w / 2 - 1;
            drawBox(back, FLOOR_Y - length + row, width, 1, rgb(26, 28, 46));
        }
    }
    const float swing = walking ? wave(420, vader ? 1.5f : 0) : 0.6f;
    const int16_t stride = static_cast<int16_t>(roundf(swing * 1.6f * S));
    for (int8_t i = 0; i < S; ++i) {
        drawLine(x + i, FLOOR_Y - legs, x + i + stride + (walking ? 0 : 1), FLOOR_Y - 1, cloth);
        drawLine(x + i - 1, FLOOR_Y - legs, x + i - 1 - stride, FLOOR_Y - 1, cloth);
    }
    drawSprite(body, x - body.w / 2, top, vader);
    // Arm from the shoulder to the hilt.
    drawLine(x + front, top + 4 * S, x + front * HAND_X, FLOOR_Y - HAND_Y, vader ? rgb(70, 76, 108) : spriteColor('t'));
}

void SpaceBattleMode::drawSaber(int16_t x, int16_t y, float angle, uint16_t core, uint16_t glow) {
    const int16_t tipX = x + static_cast<int16_t>(roundf(sinf(angle) * SABER));
    const int16_t tipY = y - static_cast<int16_t>(roundf(cosf(angle) * SABER));
    // On the small panel a halo would hide the fighters.
    if (S == 2) {
        drawLine(x - 1, y, tipX - 1, tipY, glow);
        drawLine(x + 1, y, tipX + 1, tipY, glow);
        drawLine(x, y - 1, tipX, tipY - 1, glow);
        drawLine(x, y + 1, tipX, tipY + 1, glow);
    }
    drawLine(x, y, tipX, tipY, core);
    drawPoint(x, y, rgb(170, 170, 180));
}

// --- Trench run ------------------------------------------------------------

// Panel on a side wall. On a wall the distance from the vanishing point gives
// both the depth and the scale, so each column needs only two multiplications.
void SpaceBattleMode::drawWallPanel(int16_t vx, int16_t vy, int8_t side, float zNear, float zFar,
                                    float top, float bottom, uint16_t color) {
    int16_t from = static_cast<int16_t>(LENS / zFar), to = static_cast<int16_t>(LENS / zNear);
    if (to > MATRIX_WIDTH) to = MATRIX_WIDTH;
    for (int16_t k = from; k < to; ++k) {
        const int16_t y0 = vy + static_cast<int16_t>(top * k);
        const int16_t y1 = vy + static_cast<int16_t>(bottom * k);
        drawBox(vx + side * k, y0, 1, y1 > y0 ? y1 - y0 : 1, color);
    }
}

void SpaceBattleMode::drawTrench(uint32_t dtMs) {
    constexpr uint16_t TRENCH_WALL = rgb(24, 32, 56), TRENCH_FLOOR = rgb(16, 20, 40);
    constexpr float EDGE = -0.42f, GROUND = 0.40f;  // heights relative to half the width
    constexpr uint8_t DEPTH = 9;
    // The camera follows the X-wing, which dodges left and right.
    const float dodge = wave(3700) * 0.7f + wave(2300, 1.0f) * 0.3f;
    const int16_t vx = MID_X - static_cast<int16_t>(dodge * 5 * S);
    const int16_t vy = HORIZON + static_cast<int16_t>(wave(2900, 2.0f) * 1.5f * S);

    for (const Star& star : stars_) {
        drawPoint(static_cast<int16_t>(star.x), star.y, grey(90));
    }
    // Solid walls and floor in dark steel, so that the stars only shine above
    // the trench. It gets lighter towards the camera.
    for (int16_t x = 0; x < MATRIX_WIDTH; ++x) {
        const int16_t k = abs(x - vx);
        const int16_t top = vy + static_cast<int16_t>(EDGE * k), ground = vy + static_cast<int16_t>(GROUND * k);
        const uint8_t level = 130 + 125 * k / MATRIX_WIDTH;
        drawBox(x, top, 1, ground - top + 1, dim565(TRENCH_WALL, level));
    }
    for (int16_t y = vy + 1; y < MATRIX_HEIGHT; ++y) {
        const int16_t half = static_cast<int16_t>((y - vy) / GROUND);
        const uint8_t level = 130 + 125 * (y - vy) / MATRIX_HEIGHT;
        drawBox(vx - half, y, 2 * half + 1, 1, dim565(TRENCH_FLOOR, level));
    }
    const float travelled = actMs_ * 0.0052f;
    const uint16_t first = static_cast<uint16_t>(travelled);
    const float offset = travelled - first;

    // Far to near, so that closer parts cover the ones behind.
    for (int8_t i = DEPTH; i >= 0; --i) {
        const float z = i + 1.0f - offset;
        if (z < 0.35f) continue;
        const float zNear = z > 0.95f ? z - 0.55f : 0.4f;
        const uint16_t id = first + i;
        const int16_t light = static_cast<int16_t>(120 / (z + 0.4f));

        for (int8_t side = -1; side <= 1; side += 2) {
            const uint16_t kind = hash(id, side + 7);
            if (kind % 3 != 0) {
                const float top = EDGE + 0.1f + (kind % 7) * 0.05f;
                drawWallPanel(vx, vy, side, zNear, z, top, top + 0.12f + (kind % 5) * 0.04f, grey(light / 2 + 10));
            }
            if (kind % 4 == 1) {
                drawWallPanel(vx, vy, side, zNear, zNear + (z - zNear) * 0.5f, 0.05f, 0.11f, dim565(rgb(255, 190, 80), 60 + light));
            }
            // Turrets stand on the edge.
            if (kind % 5 == 2) {
                drawWallPanel(vx, vy, side, zNear, z, EDGE - 0.14f, EDGE, grey(light * 3 / 4 + 12));
            }
        }
        // Ribs across the walls and the floor.
        const int16_t k = static_cast<int16_t>(LENS / z);
        const int16_t top = vy + static_cast<int16_t>(EDGE * k), floor = vy + static_cast<int16_t>(GROUND * k);
        const uint16_t rib = grey(light + 14);
        drawBox(vx - k, top, 1, floor - top + 1, rib);
        drawBox(vx + k, top, 1, floor - top + 1, rib);
        drawBox(vx - k, floor, 2 * k + 1, 1, rib);
    }
    const int16_t far = static_cast<int16_t>(LENS / (DEPTH + 1)), near = MATRIX_WIDTH;
    for (int8_t side = -1; side <= 1; side += 2) {
        drawLine(vx + side * far, vy + static_cast<int16_t>(EDGE * far), vx + side * near, vy + static_cast<int16_t>(EDGE * near), grey(125));
        drawLine(vx + side * far, vy + static_cast<int16_t>(GROUND * far), vx + side * near, vy + static_cast<int16_t>(GROUND * near), grey(95));
    }

    // Turret fire rushes past the camera.
    for (uint8_t i = 0; i < 2; ++i) {
        const uint32_t t = sceneMs_ + i * 430;
        const uint16_t shot = t / 860;
        const float z = 8.0f - (t % 860) * 0.009f;
        if (z < 0.6f || hash(shot, i) % 3 == 0) continue;
        const float x = (hash(shot, i + 1) % 2 == 0 ? 1 : -1) * (0.35f + hash(shot, i + 2) % 50 / 100.0f);
        const float y = EDGE + hash(shot, i + 3) % 60 / 100.0f;
        const float k0 = LENS / z, k1 = LENS / (z + 0.7f);
        drawLine(vx + static_cast<int16_t>(x * k0), vy + static_cast<int16_t>(y * k0),
                 vx + static_cast<int16_t>(x * k1), vy + static_cast<int16_t>(y * k1), EMPIRE_BOLT);
    }

    // The exhaust port comes into view at the end of the trench.
    if (actMs_ > COMPUTER_AT) {
        const float close = (actMs_ - COMPUTER_AT) / static_cast<float>(ACT_MS[4] - COMPUTER_AT);
        drawDisc(vx, vy, static_cast<int16_t>(close * 2.6f * S), rgb(255, 120, 30));
        if (close > 0.4f) drawDisc(vx, vy, static_cast<int16_t>(close * 1.2f * S), rgb(255, 235, 170));
    }

    int16_t shipX = MID_X + static_cast<int16_t>(dodge * 13 * S);
    int16_t shipY = HORIZON + 7 * S + static_cast<int16_t>(wave(1900) * 1.5f * S);
    // Vader's fighter is behind him, until the Falcon helps out.
    if (actMs_ > TIE_AT && actMs_ < RESCUE_AT) {
        const float arrive = fminf(1.0f, (actMs_ - TIE_AT) / 1500.0f);
        const int16_t tieX = shipX + static_cast<int16_t>(wave(2600) * 15 * S);
        const int16_t tieY = MATRIX_HEIGHT + 4 * S - static_cast<int16_t>(arrive * 8 * S);
        if (arrive >= 1) {
            const uint16_t age = sceneMs_ % 420;
            if (age < 260) {
                const float t0 = age / 260.0f, t1 = fminf(1.0f, t0 + 0.25f);
                for (int8_t side = -1; side <= 1; side += 2) {
                    const int16_t x0 = tieX + side * S, aimX = vx - x0, aimY = vy - tieY;
                    drawLine(x0 + static_cast<int16_t>(aimX * t0), tieY + static_cast<int16_t>(aimY * t0),
                             x0 + static_cast<int16_t>(aimX * t1), tieY + static_cast<int16_t>(aimY * t1), EMPIRE_BOLT);
                }
            }
        }
        drawSprite({TIE, TIE_W, TIE_H}, tieX - TIE_W / 2, tieY - TIE_H / 2, false);
        if (actMs_ > RESCUE_AT - 220) {
            const float t = (actMs_ - (RESCUE_AT - 220)) / 220.0f;
            const int16_t x = MATRIX_WIDTH - 5 * S + static_cast<int16_t>((tieX - MATRIX_WIDTH + 5 * S) * t);
            const int16_t y = SKY_TOP + 4 * S + static_cast<int16_t>((tieY - SKY_TOP - 4 * S) * t);
            drawLine(x, y, x + 3 * S, y - 2 * S, REBEL_BOLT);
        }
        contactX_ = static_cast<int8_t>(tieX);
        contactY_ = static_cast<int8_t>(tieY);
    }
    if (actMs_ >= RESCUE_AT && !eventDone_) {
        eventDone_ = true;
        addBlast(contactX_, contactY_, 9 * S);
    }
    if (actMs_ > RESCUE_AT - 900 && actMs_ < RESCUE_AT + 2600) {
        const int16_t x = MATRIX_WIDTH + FALCON_W - static_cast<int16_t>((actMs_ - (RESCUE_AT - 900)) * (MATRIX_WIDTH + 2 * FALCON_W) / 3500);
        drawSprite({FALCON, FALCON_W, FALCON_H}, x, SKY_TOP, true);
    }

    // Two torpedoes on their way, and the X-wing pulls up.
    if (actMs_ > TORPEDO_AT) {
        const uint32_t age = actMs_ - TORPEDO_AT;
        if (age < 900) {
            const float t = age / 900.0f;
            for (int8_t side = -1; side <= 1; side += 2) {
                const int16_t x0 = shipX + side * 2 * S;
                drawDisc(x0 + static_cast<int16_t>((vx - x0) * t), shipY + static_cast<int16_t>((vy - shipY) * t),
                         t < 0.5f ? S - 1 : 0, rgb(255, 110, 190));
            }
        } else {
            // Glow from deep inside.
            drawDisc(vx, vy, static_cast<int16_t>((age - 900) * 5 * S / 2100), rgb(255, 225, 140));
        }
        if (age > 500) shipY -= static_cast<int16_t>((age - 500) * (age - 500) / 1000 * 26 * S / 1000);
    }
    drawSprite({CHASE, CHASE_W, CHASE_H}, shipX - CHASE_W / 2, shipY - CHASE_H / 2, false);

    // Targeting computer: brackets close in on the port.
    if (actMs_ > COMPUTER_AT && actMs_ < TORPEDO_AT + 600) {
        const float t = fminf(1.0f, (actMs_ - COMPUTER_AT) / static_cast<float>(TORPEDO_AT - COMPUTER_AT));
        const int16_t w = static_cast<int16_t>((20 - 16 * t) * S), h = static_cast<int16_t>((10 - 7 * t) * S);
        const bool locked = t >= 1;
        const uint16_t color = locked ? (sceneMs_ / 90 % 2 == 0 ? rgb(255, 60, 20) : rgb(110, 20, 0)) : LOGO_YELLOW;
        for (int8_t sx = -1; sx <= 1; sx += 2) {
            for (int8_t sy = -1; sy <= 1; sy += 2) {
                drawLine(vx + sx * w, vy + sy * h, vx + sx * (w - 2 * S), vy + sy * h, color);
                drawLine(vx + sx * w, vy + sy * h, vx + sx * w, vy + sy * (h - S), color);
            }
        }
    }
    updateBlasts(dtMs);
}

// --- The end of the Death Star ---------------------------------------------

void SpaceBattleMode::drawExplosion() {
    const int16_t cy = SKY_TOP + (MATRIX_HEIGHT - SKY_TOP) / 2;
    const int16_t r = 9 * S;
    if (actMs_ < BLOW_AT) {
        drawDeathStar(MID_X, cy, r);
        // Fire breaks through the hull, more and more of it.
        const uint8_t cracks = actMs_ * 9 * S / BLOW_AT;
        for (uint8_t i = 0; i < cracks; ++i) {
            const float angle = hash(i, 61) % 628 / 100.0f;
            const float reach = hash(i, 62) % 90 / 100.0f * r;
            drawDisc(MID_X + static_cast<int16_t>(cosf(angle) * reach), cy + static_cast<int16_t>(sinf(angle) * reach),
                     hash(i, sceneMs_ / 80) % S, i % 2 == 0 ? rgb(255, 170, 40) : rgb(255, 240, 170));
        }
    } else {
        const uint32_t age = actMs_ - BLOW_AT;
        const float seconds = age / 1000.0f;
        // Shock wave: a flat ring that races outwards.
        if (age < 2600) {
            const float rx = r + seconds * 34 * S;
            const uint16_t color = dim565(rgb(255, 200, 120), static_cast<uint8_t>(255 - age * 235 / 2600));
            const uint16_t steps = 90 * S;
            for (uint16_t i = 0; i < steps; ++i) {
                const float angle = i * TWO_PI_F / steps;
                drawPoint(MID_X + static_cast<int16_t>(roundf(cosf(angle) * rx)),
                          cy + static_cast<int16_t>(roundf(sinf(angle) * rx * 0.24f)), color);
            }
        }
        // The fireball stays small enough not to overload the power supply.
        if (age < 900) {
            const float t = age / 900.0f;
            const int16_t size = static_cast<int16_t>(r * (t < 0.2f ? 1.0f + t : 1.2f * (1.25f - t)));
            drawDisc(MID_X, cy, size, rgb(225 - 60 * t, 150 - 120 * t, 50 - 45 * t));
            drawDisc(MID_X, cy, size * 2 / 3, rgb(235, 200 - 130 * t, 110 - 100 * t));
            if (t < 0.5f) drawDisc(MID_X, cy, size / 3, rgb(255, 250, 220));
        }
        if (age < 6500) {
            for (uint8_t i = 0; i < DEBRIS; ++i) {
                const float angle = hash(i, 71) % 628 / 100.0f;
                const float speed = (4 + hash(i, 72) % 26) * S;
                // Fast at first, then slowing down.
                const float reach = speed * 1.7f * (1 - expf(-seconds * 0.9f)) + r * 0.3f;
                const int16_t level = 255 - static_cast<int16_t>(age / 26) - hash(i, 73) % 60;
                if (level < 20) continue;
                const uint16_t color = i % 3 == 0 ? rgb(255, 230, 150) : (i % 3 == 1 ? rgb(255, 130, 20) : rgb(200, 45, 5));
                drawPoint(MID_X + static_cast<int16_t>(cosf(angle) * reach),
                          cy + static_cast<int16_t>(sinf(angle) * reach * 0.8f), dim565(color, level));
            }
        }
    }

    // The heroes get away just in time.
    const float t = actMs_ / 1000.0f;
    drawSprite({XWING, XWING_W, XWING_H}, MID_X - static_cast<int16_t>(t * 9 * S) - XWING_W, cy - 5 * S, true);
    drawSprite({FALCON, FALCON_W, FALCON_H}, MID_X + static_cast<int16_t>(t * 8 * S), cy + 2 * S, false);

    if (actMs_ > MESSAGE_AT) {
        const uint32_t age = actMs_ - MESSAGE_AT, length = ACT_MS[5] - MESSAGE_AT;
#ifdef ESP32
        float fade = age < 900 ? age / 900.0f : 1.0f;
        if (age > length - 900) fade = (length - age) / 900.0f;
        const uint16_t color = dim565(LOGO_YELLOW, static_cast<uint8_t>(255 * fade));
        drawText("MAY THE FORCE", 25, 29, color);
        drawText("BE WITH YOU", 31, 41, color);
#else
        static const char MESSAGE[] = "MAY THE FORCE BE WITH YOU";
        constexpr int16_t WIDTH = (sizeof(MESSAGE) - 1) * 6;
        drawText(MESSAGE, MATRIX_WIDTH - static_cast<int16_t>(age * (MATRIX_WIDTH + WIDTH) / length), 17, LOGO_YELLOW);
#endif
    }
}
