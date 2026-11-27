#include "ScoreboardMode.h"
#include <Fonts/Picopixel.h>
#include <math.h>

namespace {
constexpr float PI_F = 3.14159265f;

// Layout. The positions match the original scoreboard so the plain look is unchanged.
#ifdef ESP32
constexpr uint8_t SCORE_SIZE = 4;
constexpr int16_t SCORE_Y = 1;
constexpr int16_t LEFT_X = 3;
constexpr int16_t COLON_X = 51;
constexpr int16_t RIGHT_X = 75;
constexpr int16_t DIGITS_W = 46;     // two glyphs, without trailing spacing
constexpr int16_t DIGITS_H = 28;     // 7 glyph rows * size 4
constexpr int16_t POP_PX = 3;
constexpr uint8_t SETS_SIZE = 2;
constexpr int16_t SET_L_X = 2, SET_R_X = 116, SET_Y = 31;
constexpr int16_t BALL_L_X = 17, BALL_R_X = 110, BALL_Y = 38, BALL_R = 4;
constexpr int16_t BALL_ARC = 14;
constexpr float BALL_BOUNCE = 2.0f;
constexpr uint8_t TICKER_SIZE = 2;
constexpr int16_t TICKER_ADV = 12;
constexpr int16_t TICKER_Y = MATRIX_HEIGHT - 16;
constexpr int16_t BANNER_ADV = 11;   // 1 px tighter than normal so MATCH POINT fits
constexpr int16_t BAR_Y = MATRIX_HEIGHT - 16, BAR_H = 16;
constexpr int16_t FLAME_Y = 32;
constexpr uint8_t FLAME_H = 3;
constexpr uint8_t PX = 2;            // effect pixel size
constexpr uint8_t BURST_COUNT = 14;
constexpr float BURST_SPEED = 30.0f;
constexpr int16_t BORDER_SPACING = 6;
// Overlay box
constexpr uint8_t OVL_SIZE = 3;
constexpr int16_t OVL_ADV = 18;
constexpr int16_t OVL_X = 8, OVL_Y = 16, OVL_W = 112, OVL_H = 30;
constexpr int16_t OVL_TEXT_Y = 20;
constexpr int16_t ARROW_IN = 4, ARROW_W = 12, ARROW_HALF = 8;
#else
constexpr uint8_t SCORE_SIZE = 2;
constexpr int16_t SCORE_Y = 0;
constexpr int16_t LEFT_X = 3;
constexpr int16_t COLON_X = 27;
constexpr int16_t RIGHT_X = 39;
constexpr int16_t DIGITS_W = 22;
constexpr int16_t DIGITS_H = 14;
constexpr int16_t POP_PX = 2;
constexpr uint8_t SETS_SIZE = 1;
constexpr int16_t SET_L_X = 0, SET_R_X = MATRIX_WIDTH - 6, SET_Y = 15;
constexpr int16_t BALL_L_X = 11, BALL_R_X = 51, BALL_Y = 18, BALL_R = 3;
constexpr int16_t BALL_ARC = 6;
constexpr float BALL_BOUNCE = 1.0f;
constexpr uint8_t TICKER_SIZE = 1;
constexpr int16_t TICKER_ADV = 6;
constexpr int16_t TICKER_Y = MATRIX_HEIGHT - 7;
constexpr int16_t BANNER_ADV = 6;
constexpr int16_t BAR_Y = MATRIX_HEIGHT - 8, BAR_H = 8;
constexpr int16_t FLAME_Y = 15;
constexpr uint8_t FLAME_H = 3;
constexpr uint8_t PX = 1;
constexpr uint8_t BURST_COUNT = 8;
constexpr float BURST_SPEED = 25.0f;
constexpr int16_t BORDER_SPACING = 4;
constexpr uint8_t OVL_SIZE = 2;
constexpr int16_t OVL_ADV = 12;
constexpr int16_t OVL_X = 1, OVL_Y = 5, OVL_W = 62, OVL_H = 21;
constexpr int16_t OVL_TEXT_Y = 8;
constexpr int16_t ARROW_IN = 2, ARROW_W = 4, ARROW_HALF = 4;
#endif

constexpr unsigned long FLASH_MS = 600;
constexpr unsigned long BALL_FLIGHT_MS = 450;
constexpr unsigned long TIMEOUT_MS = 30000;
constexpr unsigned long SET_FIREWORKS_MS = 4000;
constexpr unsigned long SET_OVERLAY_MS = 3000;
constexpr unsigned long MATCH_FIREWORKS_MS = 8000;
constexpr unsigned long MATCH_OVERLAY_MS = 7000;
constexpr unsigned long OVERLAY_GROW_MS = 200;
constexpr float BANNER_SCROLL_PX_PER_MS = 0.03f;

const uint16_t LEFT_ACCENT = color565(0, 170, 255);
const uint16_t RIGHT_ACCENT = color565(255, 140, 0);
const uint16_t SET_POINT_COLOR = myOrange;
const uint16_t MATCH_POINT_COLOR = myRED;

uint16_t blend565(uint16_t a, uint16_t b, uint8_t t) {
    const int ar = (a >> 11) & 0x1F, ag = (a >> 5) & 0x3F, ab = a & 0x1F;
    const int br = (b >> 11) & 0x1F, bg = (b >> 5) & 0x3F, bb = b & 0x1F;
    const int r = ar + (br - ar) * t / 255;
    const int g = ag + (bg - ag) * t / 255;
    const int bl = ab + (bb - ab) * t / 255;
    return (r << 11) | (g << 5) | bl;
}

// 0..255 triangle-ish pulse from a sine, period in ms.
uint8_t pulse(unsigned long now, unsigned long periodMs) {
    const float s = sinf(2.0f * PI_F * (now % periodMs) / periodMs);
    return static_cast<uint8_t>(127.5f + 127.5f * s);
}

uint16_t accentFor(bool left) { return left ? LEFT_ACCENT : RIGHT_ACCENT; }

struct DemoStep {
    ScoreState state;
    bool silent;            // jump straight to the state without effects
    unsigned long holdMs;   // time before the next step
};

const DemoStep DEMO_STEPS[] = {
    {{20, 21, 1, 1, false}, true, 1200},
    {{21, 21, 1, 1, true}, false, 900},    // point left, serve flies left
    {{22, 21, 1, 1, true}, false, 900},
    {{23, 21, 1, 1, true}, false, 1500},   // third in a row: on fire
    {{23, 22, 1, 1, false}, false, 1500},  // point right, serve flies right
    {{24, 22, 1, 1, true}, false, 3500},   // set point left
    {{0, 0, 2, 1, true}, false, 5000},     // set won left
    {{14, 13, 2, 2, true}, true, 3500},    // tie-break: match point left
    {{0, 0, 3, 2, true}, false, 9000},     // match won left
};
constexpr uint8_t DEMO_STEP_COUNT = sizeof(DEMO_STEPS) / sizeof(DEMO_STEPS[0]);
}

ScoreboardMode::ScoreboardMode(IDisplay* display, TimeService* timeService)
    : display_(display), timeService_(timeService), effects_(display),
      score_{0, 0, 0, 0, false}, scrollX_(0), bannerScrollX_(0),
      timeoutStart_(0), timeoutOn_(false),
      effectsEnabled_(true), lastFrameMs_(0), frameDtMs_(0),
      flashSide_(-1), flashStart_(0), setPulseSide_(-1), setPulseUntil_(0),
      ballX_(BALL_R_X), ballY_(BALL_Y), ballFromX_(BALL_R_X), ballFromY_(BALL_Y),
      ballFlightStart_(0), ballFlying_(false),
      streakSide_(-1), streakCount_(0),
      overlay_(Overlay::None), overlayStart_(0), overlayUntil_(0),
      demoStep_(0), demoNextMs_(0), demoSaved_{0, 0, 0, 0, false} {
    strcpy(scrollingText_, "VSV Jena 90 e.V. : Gastmannschaft");
}

void ScoreboardMode::init() {
    scrollX_ = 0;
    bannerScrollX_ = 0;
    effects_.reset();
    flashSide_ = -1;
    setPulseSide_ = -1;
    ballFlying_ = false;
    ballX_ = score_.leftServes ? BALL_L_X : BALL_R_X;
    ballY_ = BALL_Y;
    overlay_ = Overlay::None;
    lastFrameMs_ = millis();
}

void ScoreboardMode::cleanup() {
    if (demoStep_ > 0) {
        score_ = demoSaved_;
        demoStep_ = 0;
    }
    effects_.reset();
    overlay_ = Overlay::None;
}

// ---------------------------------------------------------------------------
// Score input

void ScoreboardMode::setPointsLeft(int pts) {
    if (demoStep_ > 0) cleanup();
    ScoreState n = score_;
    n.pl = pts;
    applyScore(n);
}

void ScoreboardMode::setPointsRight(int pts) {
    if (demoStep_ > 0) cleanup();
    ScoreState n = score_;
    n.pr = pts;
    applyScore(n);
}

void ScoreboardMode::setSetsLeft(int sets) {
    if (demoStep_ > 0) cleanup();
    ScoreState n = score_;
    n.sl = sets;
    applyScore(n);
}

void ScoreboardMode::setSetsRight(int sets) {
    if (demoStep_ > 0) cleanup();
    ScoreState n = score_;
    n.sr = sets;
    applyScore(n);
}

void ScoreboardMode::setTeamLeftServes(bool serves) {
    if (demoStep_ > 0) cleanup();
    ScoreState n = score_;
    n.leftServes = serves;
    applyScore(n);
}

void ScoreboardMode::updateScore(const char* packet) {
    if (demoStep_ > 0) cleanup();
    ScoreState n;
    n.pl = static_cast<uint8_t>(packet[12]);
    n.pr = static_cast<uint8_t>(packet[13]);
    n.sl = static_cast<uint8_t>(packet[14]);
    n.sr = static_cast<uint8_t>(packet[15]);
    n.leftServes = packet[16];
    applyScore(n);
}

void ScoreboardMode::applyScore(const ScoreState& next) {
    const ScoreEvent event = classifyScoreChange(score_, next);
    if (fx()) react(event, score_, next);
    score_ = next;
}

void ScoreboardMode::react(ScoreEvent event, const ScoreState& prev, const ScoreState& next) {
    const unsigned long now = millis();

    if (prev.leftServes != next.leftServes) {
        ballFromX_ = ballX_;
        ballFromY_ = ballY_;
        ballFlightStart_ = now;
        ballFlying_ = true;
    }

    switch (event) {
        case ScoreEvent::PointLeft:
        case ScoreEvent::PointRight: {
            const bool left = event == ScoreEvent::PointLeft;
            const int8_t side = left ? 0 : 1;
            flashSide_ = side;
            flashStart_ = now;
            if (streakSide_ == side) {
                if (streakCount_ < 255) ++streakCount_;
            } else {
                streakSide_ = side;
                streakCount_ = 1;
            }
            const uint16_t palette[] = {accentFor(left), myWHITE, myYELLOW};
            const int16_t cx = (left ? LEFT_X : RIGHT_X) + DIGITS_W / 2;
            effects_.burst(cx, SCORE_Y + DIGITS_H / 2, palette, 3, BURST_COUNT, BURST_SPEED);
            break;
        }
        case ScoreEvent::SetLeft:
        case ScoreEvent::SetRight: {
            const bool left = event == ScoreEvent::SetLeft;
            streakSide_ = -1;
            streakCount_ = 0;
            flashSide_ = -1;
            effects_.fireworks(SET_FIREWORKS_MS, false);
            overlay_ = left ? Overlay::SetLeft : Overlay::SetRight;
            overlayStart_ = now;
            overlayUntil_ = now + SET_OVERLAY_MS;
            setPulseSide_ = left ? 0 : 1;
            setPulseUntil_ = now + SET_FIREWORKS_MS;
            break;
        }
        case ScoreEvent::MatchLeft:
        case ScoreEvent::MatchRight: {
            const bool left = event == ScoreEvent::MatchLeft;
            streakSide_ = -1;
            streakCount_ = 0;
            flashSide_ = -1;
            timeoutOn_ = false;
            effects_.fireworks(MATCH_FIREWORKS_MS, true);
            effects_.confetti(MATCH_OVERLAY_MS);
            overlay_ = left ? Overlay::WinLeft : Overlay::WinRight;
            overlayStart_ = now;
            overlayUntil_ = now + MATCH_OVERLAY_MS;
            setPulseSide_ = left ? 0 : 1;
            setPulseUntil_ = now + MATCH_FIREWORKS_MS;
            break;
        }
        case ScoreEvent::Correction:
            streakSide_ = -1;
            streakCount_ = 0;
            break;
        case ScoreEvent::None:
            break;
    }
}

void ScoreboardMode::updateScrollingText(const char* packet) {
    int j = 0;
    for (int i = 11; packet[i] != 0 && j < (int)sizeof(scrollingText_) - 1; i++) {
        scrollingText_[j++] = packet[i];
    }
    scrollingText_[j] = 0;
}

void ScoreboardMode::startTimeout() {
    timeoutStart_ = millis();
    timeoutOn_ = true;
}

void ScoreboardMode::setEffectsEnabled(bool enabled) {
    effectsEnabled_ = enabled;
    if (!enabled) {
        effects_.reset();
        overlay_ = Overlay::None;
        flashSide_ = -1;
        ballFlying_ = false;
    }
}

// ---------------------------------------------------------------------------
// Demo

void ScoreboardMode::startDemo() {
    if (demoStep_ == 0) demoSaved_ = score_;
    timeoutOn_ = false;
    demoStep_ = 1;
    demoNextMs_ = millis();
}

void ScoreboardMode::runDemo(unsigned long now) {
    if (demoStep_ == 0 || (long)(now - demoNextMs_) < 0) return;

    if (demoStep_ > DEMO_STEP_COUNT) {
        // Done: put the real score back without any celebration.
        score_ = demoSaved_;
        demoStep_ = 0;
        overlay_ = Overlay::None;
        streakSide_ = -1;
        streakCount_ = 0;
        return;
    }

    const DemoStep& step = DEMO_STEPS[demoStep_ - 1];
    if (step.silent) {
        score_ = step.state;
        streakSide_ = -1;
        streakCount_ = 0;
    } else {
        applyScore(step.state);
    }
    demoNextMs_ = now + step.holdMs;
    ++demoStep_;
}

// ---------------------------------------------------------------------------
// Rendering

void ScoreboardMode::update() {
    const unsigned long now = millis();
    const unsigned long dt = now - lastFrameMs_;
    frameDtMs_ = dt < 100 ? dt : 100;
    lastFrameMs_ = now;
    runDemo(now);

    display_->showBuffer();
    display_->clearScreen();
    display_->setFont();

    if (timeoutOn_ && now - timeoutStart_ >= TIMEOUT_MS) timeoutOn_ = false;

    if (!fx()) {
        showScore(now);
        showServeBall(now);
        if (timeoutOn_) showTimeout(now);
        else showScrollingText(now);
        showTime();
        return;
    }

    effects_.update(dt);
    const Pressure pressure = scorePressure(score_);
    const bool match = pressure == Pressure::MatchPointLeft || pressure == Pressure::MatchPointRight;

    if (pressure != Pressure::None) {
        drawBorder(now, match ? MATCH_POINT_COLOR : SET_POINT_COLOR);
    }
    effects_.drawBack();
    showScore(now);
    showServeBall(now);
    showTime();
    if (timeoutOn_) {
        showTimeout(now);
    } else if (pressure != Pressure::None) {
        showPressureBanner(now, match);
    } else {
        bannerScrollX_ = 0;
        showScrollingText(now);
    }
    effects_.drawFront();
    showOverlay(now);
}

void ScoreboardMode::drawSpaced(const char* text, int16_t x, int16_t y, uint8_t size,
                                int16_t advance, uint16_t color, uint8_t baseHue,
                                uint8_t hueStep) {
    char glyph[2] = {0, 0};
    display_->setTextSize(size);
    if (hueStep == 0) display_->setTextColor(color);
    for (int i = 0; text[i] != 0; ++i) {
        const int16_t cx = x + i * advance;
        if (cx >= MATRIX_WIDTH) break;
        if (cx <= -advance) continue;
        if (hueStep != 0) display_->setTextColor(hsvTo565(baseHue + i * hueStep, 255, 255));
        glyph[0] = text[i];
        display_->setCursor(cx, y);
        display_->print(glyph);
    }
}

void ScoreboardMode::drawBorder(unsigned long now, uint16_t color) {
    const int16_t w = MATRIX_WIDTH, h = MATRIX_HEIGHT;
    const int16_t perimeter = 2 * (w + h) - 4;
    const int16_t offset = (now / 40) % BORDER_SPACING;
    const uint16_t trail = dim565(color, 70);
    for (int16_t i = 0; i < perimeter; ++i) {
        const int16_t phase = (i + offset) % BORDER_SPACING;
        if (phase > 1) continue;
        int16_t p = i, x, y;
        if (p < w) { x = p; y = 0; }
        else if ((p -= w) < h - 1) { x = w - 1; y = 1 + p; }
        else if ((p -= h - 1) < w - 1) { x = w - 2 - p; y = h - 1; }
        else { p -= w - 1; x = 0; y = h - 2 - p; }
        display_->drawPixel(x, y, phase == 0 ? color : trail);
    }
}

void ScoreboardMode::drawStreakFlames(bool left) {
    const int16_t x0 = left ? LEFT_X : RIGHT_X;
    const unsigned long tick = millis() / 60;
    for (int16_t x = x0; x < x0 + DIGITS_W; x += PX) {
        uint32_t v = static_cast<uint32_t>(x) * 2654435761u ^ static_cast<uint32_t>(tick) * 40503u;
        v ^= v >> 13;
        const uint8_t height = 1 + (v % FLAME_H);
        for (uint8_t j = 0; j < height; ++j) {
            const uint16_t c = j == 0 ? myYELLOW : (j == height - 1 ? myRED : myOrange);
            display_->fillRect(x, FLAME_Y - (j + 1) * PX, PX, PX, c);
        }
    }
}

void ScoreboardMode::showScore(unsigned long now) {
    if (!fx()) {
        display_->setTextSize(SCORE_SIZE);
        display_->setCursor(LEFT_X, SCORE_Y);
        display_->setTextColor(myWHITE);
        display_->printf("%02d:%02d", score_.pl, score_.pr);
        display_->setTextSize(SETS_SIZE);
        display_->setTextColor(myRED);
        display_->setCursor(SET_L_X, SET_Y);
        display_->print(score_.sl);
        display_->setCursor(SET_R_X, SET_Y);
        display_->print(score_.sr);
        return;
    }

    const Pressure pressure = scorePressure(score_);
    const bool flashing = flashSide_ >= 0 && now - flashStart_ < FLASH_MS;
    if (!flashing) flashSide_ = -1;

    // Glow behind the digits that just scored.
    if (flashing) {
        const float t = (now - flashStart_) / static_cast<float>(FLASH_MS);
        const bool left = flashSide_ == 0;
        display_->fillRect((left ? LEFT_X : RIGHT_X) - 2, SCORE_Y - 1, DIGITS_W + 4, DIGITS_H + 3,
                           dim565(accentFor(left), static_cast<uint8_t>(110 * (1.0f - t))));
    }
    if (streakSide_ >= 0 && streakCount_ >= 3) drawStreakFlames(streakSide_ == 0);

    display_->setTextSize(SCORE_SIZE);
    for (int8_t side = 0; side < 2; ++side) {
        const bool left = side == 0;
        uint16_t color = myWHITE;
        int16_t y = SCORE_Y;
        if (flashing && flashSide_ == side) {
            const float t = (now - flashStart_) / static_cast<float>(FLASH_MS);
            color = ((now - flashStart_) / 100) % 2 ? myWHITE : accentFor(left);
            const float popT = t * 2.5f < 1.0f ? t * 2.5f : 1.0f;
            y -= static_cast<int16_t>(roundf(POP_PX * sinf(PI_F * popT)));
        } else if ((left && (pressure == Pressure::SetPointLeft || pressure == Pressure::MatchPointLeft)) ||
                   (!left && (pressure == Pressure::SetPointRight || pressure == Pressure::MatchPointRight))) {
            const bool match = pressure == Pressure::MatchPointLeft || pressure == Pressure::MatchPointRight;
            color = blend565(myWHITE, match ? MATCH_POINT_COLOR : SET_POINT_COLOR, pulse(now, 900));
        }
        display_->setTextColor(color);
        display_->setCursor(left ? LEFT_X : RIGHT_X, y);
        display_->printf("%02d", left ? score_.pl : score_.pr);
    }
    display_->setTextColor(dim565(myWHITE, 150 + pulse(now, 2000) * 105 / 255));
    display_->setCursor(COLON_X, SCORE_Y);
    display_->print(":");

    const bool setPulse = setPulseSide_ >= 0 && (long)(setPulseUntil_ - now) > 0;
    display_->setTextSize(SETS_SIZE);
    for (int8_t side = 0; side < 2; ++side) {
        uint16_t color = myRED;
        if (setPulse && setPulseSide_ == side) color = (now / 150) % 2 ? myWHITE : myYELLOW;
        display_->setTextColor(color);
        display_->setCursor(side == 0 ? SET_L_X : SET_R_X, SET_Y);
        display_->print(side == 0 ? score_.sl : score_.sr);
    }
}

void ScoreboardMode::showServeBall(unsigned long now) {
    const float targetX = score_.leftServes ? BALL_L_X : BALL_R_X;
    if (!fx()) {
        display_->fillCircle(static_cast<int16_t>(targetX), BALL_Y, BALL_R, myYELLOW);
        ballX_ = targetX;
        ballY_ = BALL_Y;
        return;
    }

    float x = targetX, y = BALL_Y;
    if (ballFlying_) {
        float t = (now - ballFlightStart_) / static_cast<float>(BALL_FLIGHT_MS);
        if (t >= 1.0f) {
            ballFlying_ = false;
        } else {
            const float e = t * t * (3.0f - 2.0f * t); // smoothstep
            x = ballFromX_ + (targetX - ballFromX_) * e;
            y = ballFromY_ + (BALL_Y - ballFromY_) * e - BALL_ARC * sinf(PI_F * t);
        }
    }
    if (!ballFlying_) {
        y -= fabsf(sinf(now / 250.0f)) * BALL_BOUNCE;
    }
    ballX_ = x;
    ballY_ = y;
    const int16_t bx = static_cast<int16_t>(roundf(x));
    const int16_t by = static_cast<int16_t>(roundf(y));
    display_->fillCircle(bx, by, BALL_R, myYELLOW);
    display_->drawPixel(bx - 1, by - BALL_R / 2, myWHITE); // highlight
}

void ScoreboardMode::showTime() {
    int h, m, s;
    timeService_->getLocalTime(h, m, s);

    display_->setTextSize(1);
    display_->setTextColor(myMAGENTA);
#ifdef ESP32
    display_->setCursor(40, 33);
#else
    display_->setFont(&Picopixel);
    display_->setCursor(18, 20);
#endif
    display_->printf("%02d:%02d:%02d", h, m, s);
    display_->setFont();
}

void ScoreboardMode::showScrollingText(unsigned long now) {
    const int len = strlen(scrollingText_);
    if (!fx()) {
        display_->setTextColor(myGREEN);
        display_->setTextSize(TICKER_SIZE);
        display_->setCursor(MATRIX_WIDTH + 1 - (int)scrollX_, TICKER_Y);
        display_->print(scrollingText_);
    } else {
        // Rainbow gradient that slowly drifts along the text.
        drawSpaced(scrollingText_, MATRIX_WIDTH + 1 - (int)scrollX_, TICKER_Y, TICKER_SIZE,
                   TICKER_ADV, myGREEN, static_cast<uint8_t>(now / 20), 10);
    }
    scrollX_ += 1.0f;
    if (scrollX_ > len * TICKER_ADV + MATRIX_WIDTH) {
        scrollX_ = 0;
    }
}

void ScoreboardMode::showPressureBanner(unsigned long now, bool match) {
    const char* text = match ? "MATCH POINT" : "SET POINT";
    const int16_t width = strlen(text) * BANNER_ADV;
    const uint16_t color = dim565(match ? MATCH_POINT_COLOR : SET_POINT_COLOR,
                                  110 + pulse(now, match ? 500 : 900) * 145 / 255);
    int16_t x;
    if (width <= MATRIX_WIDTH) {
        x = (MATRIX_WIDTH - width) / 2 + 1;
    } else {
        bannerScrollX_ += frameDtMs_ * BANNER_SCROLL_PX_PER_MS;
        if (bannerScrollX_ > width + MATRIX_WIDTH) bannerScrollX_ = 0;
        x = MATRIX_WIDTH - static_cast<int16_t>(bannerScrollX_);
    }
    drawSpaced(text, x, TICKER_Y, TICKER_SIZE, BANNER_ADV, color);
}

void ScoreboardMode::showTimeout(unsigned long now) {
    const unsigned long elapsed = now - timeoutStart_;
    const int secsLeft = (TIMEOUT_MS - elapsed + 999) / 1000;

    if (!fx()) {
        const int w = elapsed / (float)TIMEOUT_MS * MATRIX_WIDTH;
        display_->fillRect(0, MATRIX_HEIGHT - 8, w, 8, timeoutColor);
        display_->setTextSize(1);
        display_->setTextColor(myOrange);
#ifdef ESP32
        display_->setCursor(40, MATRIX_HEIGHT - 7);
#else
        display_->setCursor(4, MATRIX_HEIGHT - 7);
#endif
        display_->printf("T-Out:%ds", 30 - (int)(elapsed / 1000));
        return;
    }

    // Remaining time shrinks from green through yellow to red, blinking at the end.
    const float frac = 1.0f - elapsed / static_cast<float>(TIMEOUT_MS);
    const bool visible = TIMEOUT_MS - elapsed > 5000 || (now / 250) % 2 == 0;
    if (visible) {
        const int16_t w = static_cast<int16_t>(frac * MATRIX_WIDTH);
        display_->fillRect(0, BAR_Y, w, BAR_H, hsvTo565(static_cast<uint8_t>(85 * frac), 255, 120));
    }

    char text[16];
#ifdef ESP32
    snprintf(text, sizeof(text), "TIMEOUT %ds", secsLeft);
#else
    snprintf(text, sizeof(text), "T-OUT %ds", secsLeft);
#endif
    const int16_t width = strlen(text) * BANNER_ADV;
    drawSpaced(text, (MATRIX_WIDTH - width) / 2 + 1, TICKER_Y, TICKER_SIZE, BANNER_ADV, myWHITE);
}

void ScoreboardMode::showOverlay(unsigned long now) {
    if (overlay_ == Overlay::None) return;
    if ((long)(overlayUntil_ - now) <= 0) {
        overlay_ = Overlay::None;
        return;
    }

    const bool win = overlay_ == Overlay::WinLeft || overlay_ == Overlay::WinRight;
    const bool left = overlay_ == Overlay::SetLeft || overlay_ == Overlay::WinLeft;
    const unsigned long age = now - overlayStart_;
    const uint16_t frame = win ? hsvTo565(static_cast<uint8_t>(now / 8), 255, 255) : accentFor(left);

    // Box pops open from the centre.
    if (age < OVERLAY_GROW_MS) {
        const int16_t w = OVL_W * age / OVERLAY_GROW_MS;
        display_->fillRect(OVL_X + (OVL_W - w) / 2, OVL_Y, w, OVL_H, myBLACK);
        display_->drawRect(OVL_X + (OVL_W - w) / 2, OVL_Y, w, OVL_H, frame);
        return;
    }
    display_->fillRect(OVL_X, OVL_Y, OVL_W, OVL_H, myBLACK);
    display_->drawRect(OVL_X, OVL_Y, OVL_W, OVL_H, frame);

    // Arrow towards the winning side.
    const int16_t cy = OVL_Y + OVL_H / 2;
    const uint16_t arrowColor = accentFor(left);
    if (left) {
        const int16_t tip = OVL_X + ARROW_IN;
        display_->fillTriangle(tip, cy, tip + ARROW_W, cy - ARROW_HALF, tip + ARROW_W, cy + ARROW_HALF, arrowColor);
    } else {
        const int16_t tip = OVL_X + OVL_W - 1 - ARROW_IN;
        display_->fillTriangle(tip, cy, tip - ARROW_W, cy - ARROW_HALF, tip - ARROW_W, cy + ARROW_HALF, arrowColor);
    }

    const char* text = win ? "WIN!" : "SET!";
    const int16_t width = 4 * OVL_ADV;
    const int16_t x = (MATRIX_WIDTH - width) / 2 + 1;
    if (win) {
        drawSpaced(text, x, OVL_TEXT_Y, OVL_SIZE, OVL_ADV, myWHITE,
                   static_cast<uint8_t>(now / 6), 40);
    } else {
        drawSpaced(text, x, OVL_TEXT_Y, OVL_SIZE, OVL_ADV,
                   (now / 200) % 2 ? myWHITE : accentFor(left));
    }
}
