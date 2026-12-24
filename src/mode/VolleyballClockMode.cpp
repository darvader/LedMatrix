#include "VolleyballClockMode.h"
#include "../app/Config.h"
#include "../util/Colors.h"
#include <math.h>

namespace {
constexpr float PI_F = 3.14159265f;
constexpr int16_t W = MATRIX_WIDTH;
constexpr int16_t H = MATRIX_HEIGHT;
constexpr int16_t NET_X = MATRIX_WIDTH / 2;

#ifdef ESP32
constexpr uint8_t S = 2;                 // sprite and effect scale
constexpr int16_t BOX_X = 12, BOX_Y = 2, BOX_W = 104, BOX_H = 19;
constexpr int16_t CLOCK_X = 17, CLOCK_Y = 4;
constexpr uint8_t CLOCK_SIZE = 2;
constexpr int16_t CABLE_L = 24, CABLE_R = 103;
constexpr int16_t CROWD_Y = 22, CROWD_PITCH = 3, SEAT_SPACING = 4;
constexpr uint8_t CROWD_ROWS = 3;
constexpr int16_t AD_Y = 32, AD_H = 3, AD_SEG = 20;
constexpr int16_t WALL_BOTTOM = 36;
constexpr int16_t NET_TOP = 37, NET_MESH_BOTTOM = 45, NET_HALF = 2;
constexpr int16_t FLOOR_Y = 56;
constexpr int16_t FEET_Y = 55;
constexpr int16_t HAND_Y = 37, BUMP_Y = 47, SET_Y = 37, SPIKE_Y = 25;
constexpr int16_t JUMP_H = 12;
constexpr int16_t MIN_APEX_Y = 24;       // keeps the ball below the clock box
constexpr int16_t BALL_REST_Y = 53;
constexpr uint8_t BURST_COUNT = 12;
#else
constexpr uint8_t S = 1;
constexpr int16_t BOX_X = 7, BOX_Y = 0, BOX_W = 51, BOX_H = 10;
constexpr int16_t CLOCK_X = 9, CLOCK_Y = 1;
constexpr uint8_t CLOCK_SIZE = 1;
constexpr int16_t CABLE_L = -1, CABLE_R = -1;
constexpr int16_t CROWD_Y = 11, CROWD_PITCH = 2, SEAT_SPACING = 2;
constexpr uint8_t CROWD_ROWS = 2;
constexpr int16_t AD_Y = 15, AD_H = 1, AD_SEG = 10;
constexpr int16_t WALL_BOTTOM = 17;
constexpr int16_t NET_TOP = 19, NET_MESH_BOTTOM = 23, NET_HALF = 1;
constexpr int16_t FLOOR_Y = 29;
constexpr int16_t FEET_Y = 28;
constexpr int16_t HAND_Y = 20, BUMP_Y = 25, SET_Y = 20, SPIKE_Y = 14;
constexpr int16_t JUMP_H = 6;
constexpr int16_t MIN_APEX_Y = 11;
constexpr int16_t BALL_REST_Y = 28;
constexpr uint8_t BURST_COUNT = 7;
#endif

constexpr uint32_t JUMP_MS = 600;
constexpr float RUN_SPEED = 40.0f * S;   // px/s
constexpr float DIVE_SPEED = 90.0f * S;
constexpr float WAVE_SPEED = 90.0f * S;
constexpr float NO_APEX = 10000.0f;      // straight flight

const uint16_t SKIN = color565(225, 170, 125);
const uint16_t HAIR = color565(70, 40, 20);
const uint16_t SKIN_TONES[3] = {color565(225, 170, 125), color565(180, 120, 80), color565(110, 70, 45)};
const uint16_t BALL_YELLOW = color565(255, 210, 0);
const uint16_t BALL_BLUE = color565(0, 90, 255);

// Sprites face right (towards the net for the left team), 5x8 unless noted.
const char* const SPR_STAND[8] = {".dd..", ".hh..", "jjjj.", "hjjh.", ".jj..", ".ss..", ".h.h.", ".h.h."};
const char* const SPR_RUN_A[8] = {".dd..", ".hh..", "jjjj.", "hjj.h", ".jj..", ".ss..", "h..h.", "h...h"};
const char* const SPR_RUN_B[8] = {".dd..", ".hh..", ".jjj.", ".jjh.", ".jj..", ".ss..", ".hh..", ".h.h."};
const char* const SPR_BUMP[8]  = {".....", ".dd..", ".hh..", "jjjj.", ".jjhh", ".ss..", "h..h.", "h...h"};
const char* const SPR_UP[8]    = {"...h.", ".ddh.", ".hhh.", ".jjj.", ".jj..", ".ss..", ".h.h.", ".h.h."};
const char* const SPR_SWING[8] = {"....h", ".dd.h", ".hhh.", ".jjj.", ".jj..", ".ss..", "h..h.", "....."};
const char* const SPR_DIVE[3]  = {"......d.", "hhsjjjhh", "hhsjjj.."}; // 8x3, lying flat

uint32_t hash32(uint32_t v) {
    v ^= v >> 16;
    v *= 0x7feb352dU;
    v ^= v >> 15;
    v *= 0x846ca68bU;
    v ^= v >> 16;
    return v;
}

float dirOf(uint8_t team) { return team == 0 ? 1.0f : -1.0f; }
}

VolleyballClockMode::VolleyballClockMode(IDisplay* display, TimeService* timeService)
    : display_(display), timeService_(timeService), effects_(display),
      initialized_(false), lastUpdateMs_(0), players_{}, flight_{}, next_(Next::Rest),
      ballX_(NET_X), ballY_(BALL_REST_Y), spin_(0), ballVisible_(false),
      trailX_{}, trailY_{}, trailHead_(0), lastTrailMs_(0),
      serveTeam_(0), possTeam_(0), lastPointTeam_(0), digChance_(75), bounceDir_(1),
      jumpPending_(false), jumpTeam_(0), jumpAt_(0), netHitMs_(0),
      waveOn_(false), waveFromLeft_(true), waveMs_(0),
      adFlashOn_(false), adFlashTeam_(0), adFlashMs_(0) {}

void VolleyballClockMode::init() {
    const uint32_t now = millis();
    for (uint8_t team = 0; team < 2; ++team) {
        const float back = team == 0 ? W * 0.17f : W * 0.83f;
        const float front = team == 0 ? W * 0.36f : W * 0.64f;
        for (uint8_t i = 0; i < 2; ++i) {
            Player& p = players_[team][i];
            p.homeX = p.x = p.targetX = i == 0 ? back : front;
            p.speed = RUN_SPEED;
            p.pose = Pose::Stand;
            p.poseUntil = 0;
            p.jumping = false;
            p.jumpStart = 0;
            p.runPhase = 0;
        }
    }
    effects_.reset();
    ballX_ = NET_X;
    ballY_ = BALL_REST_Y;
    for (uint8_t i = 0; i < 4; ++i) {
        trailX_[i] = -10;
        trailY_[i] = -10;
    }
    jumpPending_ = false;
    waveOn_ = false;
    adFlashOn_ = false;
    netHitMs_ = 0;
    lastUpdateMs_ = now;
    startRally(now, random(2));

    // Clear the old mode in both buffers before the first frame.
    display_->clearScreen();
    display_->showBuffer();
    display_->clearScreen();
    display_->setFont();
    display_->setTextWrap(false);
    initialized_ = true;
}

void VolleyballClockMode::cleanup() {
    initialized_ = false;
    effects_.reset();
}

// ---------------------------------------------------------------------------
// Rally

void VolleyballClockMode::startRally(uint32_t now, uint8_t team) {
    serveTeam_ = team;
    for (uint8_t t = 0; t < 2; ++t) {
        for (Player& p : players_[t]) {
            p.targetX = p.homeX;
            p.speed = RUN_SPEED;
        }
    }
    players_[team][0].targetX = team == 0 ? W * 0.06f : W * 0.94f;
    ballVisible_ = false;
    wait(now, 1300, Next::Prepare);
}

void VolleyballClockMode::launch(uint32_t now, float x1, float y1, float apexY,
                                 uint32_t durationMs, Next next) {
    flight_.x0 = ballX_;
    flight_.y0 = ballY_;
    flight_.x1 = x1;
    flight_.y1 = y1;
    const float low = ballY_ < y1 ? ballY_ : y1;
    if (apexY < MIN_APEX_Y) apexY = MIN_APEX_Y;
    // The parabola never rises above apexY, so the ball stays out of the clock box.
    flight_.lift = apexY < low ? low - apexY : 0.0f;
    flight_.start = now;
    flight_.duration = durationMs;
    next_ = next;
}

void VolleyballClockMode::wait(uint32_t now, uint32_t durationMs, Next next) {
    launch(now, ballX_, ballY_, NO_APEX, durationMs, next);
}

void VolleyballClockMode::ballPosition(uint32_t now, float& x, float& y) const {
    float t = (now - flight_.start) / static_cast<float>(flight_.duration);
    if (t > 1.0f) t = 1.0f;
    x = flight_.x0 + (flight_.x1 - flight_.x0) * t;
    y = flight_.y0 + (flight_.y1 - flight_.y0) * t - 4.0f * flight_.lift * t * (1.0f - t);
}

void VolleyballClockMode::courtRange(uint8_t team, float& lo, float& hi) const {
    if (team == 0) {
        lo = W * 0.06f;
        hi = NET_X - 12.0f * S;
    } else {
        lo = NET_X + 12.0f * S;
        hi = W * 0.94f;
    }
}

// Push a straight spike target back until the line clears the net tape.
float VolleyballClockMode::clearNet(float x0, float y0, float tx, float ty) const {
    const float limit = NET_TOP - 2.0f - S;
    const float dxNet = fabsf(NET_X - x0);
    const float total = fabsf(tx - x0);
    if (total < 1.0f || limit <= y0) return tx;
    const float yAtNet = y0 + (ty - y0) * dxNet / total;
    if (yAtNet <= limit) return tx;
    const float needed = dxNet * (ty - y0) / (limit - y0);
    return x0 + (tx > x0 ? needed : -needed);
}

void VolleyballClockMode::arrive(uint32_t now) {
    ballX_ = flight_.x1;
    ballY_ = flight_.y1;

    switch (next_) {
        case Next::Prepare: {
            Player& server = players_[serveTeam_][0];
            ballVisible_ = true;
            ballX_ = server.x + dirOf(serveTeam_) * S;
            ballY_ = HAND_Y;
            setPose(server, Pose::Up, now, 750);
            launch(now, ballX_, HAND_Y, HAND_Y - 13.0f * S, 750, Next::Toss);
            break;
        }
        case Next::Toss: {
            Player& server = players_[serveTeam_][0];
            setPose(server, Pose::Swing, now, 300);
            server.targetX = server.homeX;
            const uint8_t receiver = 1 - serveTeam_;
            if (random(100) < 10) {
                // Into the tape.
                const float x = NET_X - dirOf(serveTeam_) * (NET_HALF + 2.0f * S);
                launch(now, x, NET_TOP + S, MIN_APEX_Y + 4.0f * S, 900, Next::NetHit);
            } else {
                const float rx = receiver == 0 ? random(W * 8 / 100, W * 30 / 100)
                                               : random(W * 70 / 100, W * 92 / 100);
                players_[receiver][0].targetX = rx;
                possTeam_ = receiver;
                digChance_ = 75;
                launch(now, rx, BUMP_Y, MIN_APEX_Y + random(0, 5 * S + 1), 1400, Next::Receive);
            }
            break;
        }
        case Next::NetHit:
            netHitMs_ = now;
            launch(now, ballX_ - dirOf(serveTeam_) * 3.0f * S, BALL_REST_Y, NO_APEX, 450, Next::NetDrop);
            break;
        case Next::NetDrop:
            scorePoint(now, 1 - serveTeam_);
            break;
        case Next::Receive: {
            Player& back = players_[possTeam_][0];
            Player& front = players_[possTeam_][1];
            back.speed = RUN_SPEED;
            setPose(back, Pose::Bump, now, 350);
            front.targetX = front.homeX;
            for (Player& p : players_[1 - possTeam_]) {
                p.targetX = p.homeX;
                p.speed = RUN_SPEED;
            }
            launch(now, front.homeX, SET_Y, MIN_APEX_Y + 3.0f * S + random(0, 4 * S + 1), 1000, Next::Set);
            break;
        }
        case Next::Set: {
            const float d = dirOf(possTeam_);
            Player& front = players_[possTeam_][1];
            Player& attacker = players_[possTeam_][0];
            setPose(front, Pose::Up, now, 350);
            front.targetX = front.homeX - d * 6.0f * S; // make room for the attacker
            attacker.targetX = NET_X - d * 7.0f * S;
            launch(now, NET_X - d * 5.0f * S, SPIKE_Y, SPIKE_Y - 4.0f * S, 800, Next::Spike);
            jumpPending_ = true;
            jumpTeam_ = possTeam_;
            jumpAt_ = now + 800 - JUMP_MS / 2;
            break;
        }
        case Next::Spike: {
            Player& attacker = players_[possTeam_][0];
            setPose(attacker, Pose::Swing, now, 300);
            attacker.targetX = attacker.homeX;
            const uint8_t opp = 1 - possTeam_;
            Player& defender = players_[opp][0];
            float lo, hi;
            courtRange(opp, lo, hi);
            const bool dig = random(100) < digChance_;
            float tx;
            if (dig) {
                tx = defender.x + random(-8 * S, 8 * S + 1);
            } else {
                // Aim away from the defender.
                tx = lo;
                float best = -1;
                for (uint8_t i = 0; i < 4; ++i) {
                    const float c = random(static_cast<long>(lo), static_cast<long>(hi) + 1);
                    if (fabsf(c - defender.x) > best) {
                        best = fabsf(c - defender.x);
                        tx = c;
                    }
                }
            }
            const float ty = dig ? BUMP_Y : BALL_REST_Y;
            tx = clearNet(ballX_, ballY_, tx, ty);
            if (tx < lo) tx = lo;
            if (tx > hi) tx = hi;
            defender.targetX = tx;
            if (dig) {
                defender.speed = DIVE_SPEED;
                if (digChance_ > 37) digChance_ -= 12;
                launch(now, tx, ty, NO_APEX, 330, Next::Receive);
            } else {
                defender.speed = DIVE_SPEED;
                setPose(defender, Pose::Dive, now + 120, 900);
                launch(now, tx, ty, NO_APEX, 380, Next::LandSpike);
            }
            possTeam_ = opp;
            break;
        }
        case Next::LandSpike:
            scorePoint(now, 1 - possTeam_);
            break;
        case Next::Bounce1: {
            float x = ballX_ + bounceDir_ * 4.0f * S;
            if (x < 2) x = 2;
            if (x > W - 3) x = W - 3;
            launch(now, x, BALL_REST_Y, BALL_REST_Y - 3.0f * S, 280, Next::Bounce2);
            break;
        }
        case Next::Bounce2:
            wait(now, 1500, Next::Rest);
            break;
        case Next::Rest:
            startRally(now, lastPointTeam_);
            break;
    }
}

void VolleyballClockMode::scorePoint(uint32_t now, uint8_t team) {
    lastPointTeam_ = team;
    const uint16_t teamColor = team == 0 ? TEAM_LEFT_COLOR : TEAM_RIGHT_COLOR;
    const uint16_t palette[] = {color565(220, 150, 80), teamColor, myWHITE};
    effects_.burst(ballX_, FLOOR_Y, palette, 3, BURST_COUNT, 25.0f);

    waveOn_ = true;
    waveFromLeft_ = team == 0;
    waveMs_ = now;
    adFlashOn_ = true;
    adFlashTeam_ = team;
    adFlashMs_ = now;

    // The scoring team celebrates.
    for (Player& p : players_[team]) {
        setPose(p, Pose::Up, now, 900);
        jump(p, now);
    }

    bounceDir_ = flight_.x1 >= flight_.x0 ? 1 : -1;
    float x = ballX_ + bounceDir_ * 8.0f * S;
    if (x < 2) x = 2;
    if (x > W - 3) x = W - 3;
    launch(now, x, BALL_REST_Y, BALL_REST_Y - 7.0f * S, 450, Next::Bounce1);
}

// ---------------------------------------------------------------------------
// Players

void VolleyballClockMode::setPose(Player& p, Pose pose, uint32_t now, uint32_t durationMs) {
    p.pose = pose;
    p.poseUntil = now + durationMs;
}

void VolleyballClockMode::jump(Player& p, uint32_t now) {
    p.jumping = true;
    p.jumpStart = now;
}

void VolleyballClockMode::updatePlayers(uint32_t now, float seconds) {
    if (jumpPending_ && (int32_t)(now - jumpAt_) >= 0) {
        jumpPending_ = false;
        Player& attacker = players_[jumpTeam_][0];
        jump(attacker, now);
        setPose(attacker, Pose::Up, now, JUMP_MS / 2);
    }
    for (uint8_t team = 0; team < 2; ++team) {
        for (Player& p : players_[team]) {
            const float diff = p.targetX - p.x;
            const float step = p.speed * seconds;
            if (fabsf(diff) <= step) {
                p.x = p.targetX;
            } else {
                p.x += diff > 0 ? step : -step;
                p.runPhase += seconds * 12.0f;
            }
            if (p.jumping && now - p.jumpStart >= JUMP_MS) p.jumping = false;
        }
    }
}

// ---------------------------------------------------------------------------
// Frame

void VolleyballClockMode::update() {
    if (!initialized_) init();

    const uint32_t now = millis();
    uint32_t elapsedMs = now - lastUpdateMs_;
    lastUpdateMs_ = now;
    if (elapsedMs > 100) elapsedMs = 100;
    const float seconds = elapsedMs / 1000.0f;

    if (now - flight_.start >= flight_.duration) {
        arrive(now);
    } else {
        ballPosition(now, ballX_, ballY_);
    }
    if (ballVisible_) spin_ += seconds * 14.0f;
    updatePlayers(now, seconds);
    effects_.update(elapsedMs);

    if (ballVisible_ && now - lastTrailMs_ >= 30) {
        lastTrailMs_ = now;
        trailHead_ = (trailHead_ + 1) % 4;
        trailX_[trailHead_] = ballX_;
        trailY_[trailHead_] = ballY_;
    }

    display_->showBuffer();
    display_->clearScreen();
    drawWall();
    drawCrowd(now);
    drawAdBoard(now);
    drawFloor(now);
    drawNet(now);
    for (uint8_t team = 0; team < 2; ++team) {
        for (const Player& p : players_[team]) drawPlayer(p, team, now);
    }
    drawBall();
    effects_.drawFront();
    drawClock();
}

// ---------------------------------------------------------------------------
// Drawing

void VolleyballClockMode::drawPoint(int16_t x, int16_t y, uint16_t color) {
    if (x >= 0 && x < W && y >= 0 && y < H) display_->drawPixel(x, y, color);
}

void VolleyballClockMode::drawWall() {
    for (int16_t y = 0; y < WALL_BOTTOM; ++y) {
        display_->fillRect(0, y, W, 1,
                           color565(8 + y * 18 / WALL_BOTTOM, 10 + y * 20 / WALL_BOTTOM,
                                    24 + y * 30 / WALL_BOTTOM));
    }
#ifdef ESP32
    // Two hall lamps in the ceiling corners.
    const uint16_t lamp = color565(255, 230, 170);
    const uint16_t glow = color565(60, 55, 40);
    const int16_t lampX[2] = {3, W - 6};
    for (int16_t x : lampX) {
        display_->fillRect(x, 0, 3, 2, lamp);
        display_->fillRect(x - 1, 2, 5, 1, glow);
    }
#endif
}

void VolleyballClockMode::drawCrowd(uint32_t now) {
    const float waveDurationMs = (W + 20) * 1000.0f / WAVE_SPEED;
    const uint32_t waveAge = now - waveMs_;
    if (waveOn_ && waveAge > waveDurationMs) waveOn_ = false;
    const float waveFront = waveFromLeft_ ? waveAge * WAVE_SPEED / 1000.0f - 10
                                          : W + 10 - waveAge * WAVE_SPEED / 1000.0f;

    for (uint8_t row = 0; row < CROWD_ROWS; ++row) {
        const int16_t y = CROWD_Y + row * CROWD_PITCH;
        const int16_t start = (row % 2) * (SEAT_SPACING / 2);
        for (int16_t x = start; x < W; x += SEAT_SPACING) {
            const uint32_t h = hash32(x * 7 + row * 131 + 1);
            uint16_t jersey;
            switch (h % 10) {
                case 0: case 1: case 2: case 3: jersey = TEAM_LEFT_COLOR; break;
                case 4: case 5: case 6: case 7: jersey = TEAM_RIGHT_COLOR; break;
                case 8: jersey = color565(200, 200, 200); break;
                default: jersey = hsvTo565((h >> 8) & 0xFF, 255, 220); break;
            }
            jersey = dim565(jersey, 150);

            int16_t lift = 0;
            bool armsUp = false;
            if (waveOn_ && fabsf(x - waveFront) < 5.0f * S) {
                lift = 1;
                armsUp = true;
            } else if (sinf(now * 0.004f + (h & 0xFF) * 0.0245f) > 0.97f) {
                lift = 1; // occasional cheer
            }
#ifdef ESP32
            const uint16_t skin = dim565(SKIN_TONES[(h >> 4) % 3], 170);
            display_->fillRect(x, y - lift, 2, 2, skin);
            display_->fillRect(x, y + 2 - lift, 2, 1, jersey);
            if (armsUp) {
                drawPoint(x - 1, y - 2, skin);
                drawPoint(x + 2, y - 2, skin);
            }
#else
            (void)armsUp;
            drawPoint(x, y - lift, jersey);
#endif
        }
    }
}

void VolleyballClockMode::drawAdBoard(uint32_t now) {
    if (adFlashOn_) {
        const uint32_t age = now - adFlashMs_;
        if (age > 900) {
            adFlashOn_ = false;
        } else if ((age / 150) % 2 == 0) {
            display_->fillRect(0, AD_Y, W, AD_H, adFlashTeam_ == 0 ? TEAM_LEFT_COLOR : TEAM_RIGHT_COLOR);
            return;
        }
    }
    const uint32_t scroll = static_cast<uint32_t>(now * 0.012f * S);
    const int16_t shift = scroll % AD_SEG;
    const uint32_t first = scroll / AD_SEG;
    for (int16_t k = 0; k <= W / AD_SEG + 1; ++k) {
        const int16_t x = k * AD_SEG - shift;
        const uint8_t hue = static_cast<uint8_t>((first + k) * 37);
        display_->fillRect(x + 1, AD_Y, AD_SEG - 1, AD_H, hsvTo565(hue, 220, 80));
#ifdef ESP32
        // A row of brighter dots reads like lettering on the board.
        const uint16_t text = hsvTo565(hue, 90, 210);
        for (int16_t dx = 3; dx < AD_SEG - 2; dx += 3) drawPoint(x + dx, AD_Y + 1, text);
#endif
    }
}

void VolleyballClockMode::drawFloor(uint32_t now) {
    const uint16_t seam = color565(110, 60, 25);
    for (int16_t py = FLOOR_Y; py < H; py += S) {
        const int16_t i = (py - FLOOR_Y) / S;
        display_->fillRect(0, py, W, S, i % 2 ? color565(150, 88, 40) : color565(170, 100, 45));
    }
    // A slow sheen glides along the polished floor.
    const int16_t sheenX = static_cast<int16_t>((now / 30) % (W + 30)) - 15;
    display_->fillRect(sheenX, FLOOR_Y, 6 * S, H - FLOOR_Y, color565(195, 130, 65));
    for (int16_t py = FLOOR_Y; py < H; py += S) {
        const int16_t i = (py - FLOOR_Y) / S;
        for (int16_t sx = (i * 7 * S) % (16 * S); sx < W; sx += 16 * S) {
            display_->fillRect(sx, py, 1, S, seam);
        }
    }
    // Court lines.
    display_->fillRect(W * 4 / 100, FLOOR_Y, 2 * S, 1, myWHITE);
    display_->fillRect(W * 96 / 100 - 2 * S, FLOOR_Y, 2 * S, 1, myWHITE);

    // Ball shadow: wider and darker the closer the ball is to the floor.
    if (ballVisible_) {
        const float height = BALL_REST_Y - ballY_;
        int16_t w = static_cast<int16_t>(4 * S - height / 8.0f);
        if (w < S) w = S;
        display_->fillRect(static_cast<int16_t>(ballX_) - w / 2, FLOOR_Y, w, 1, color565(80, 45, 18));
    }
}

void VolleyballClockMode::drawNet(uint32_t now) {
    int16_t wobble = 0;
    if (netHitMs_ != 0 && now - netHitMs_ < 400) wobble = ((now - netHitMs_) / 60) % 2 ? 1 : -1;

    display_->fillRect(NET_X - 1, NET_TOP, S, FLOOR_Y - NET_TOP, color565(90, 90, 100)); // post
    const uint16_t mesh = color565(150, 150, 165);
    for (int16_t y = NET_TOP + 1; y < NET_MESH_BOTTOM; ++y) {
        for (int16_t x = NET_X - NET_HALF; x < NET_X + NET_HALF; ++x) {
            if (((x + y) & 1) == 0) drawPoint(x + wobble, y, mesh);
        }
    }
    display_->fillRect(NET_X - NET_HALF, NET_MESH_BOTTOM, 2 * NET_HALF, 1, color565(160, 160, 170));
    display_->fillRect(NET_X - NET_HALF + wobble, NET_TOP, 2 * NET_HALF, 1, myWHITE);
    // Antenna with red and white stripes.
    for (int16_t i = 1; i <= 3 * S; ++i) {
        drawPoint(NET_X - NET_HALF + wobble, NET_TOP - i, (i / S) % 2 ? myRED : myWHITE);
    }
}

void VolleyballClockMode::drawSprite(const char* const* rows, uint8_t w, uint8_t h, int16_t cx,
                                     int16_t feetY, uint16_t jersey, uint16_t shorts, bool mirror) {
    const int16_t x0 = cx - (w * S) / 2;
    const int16_t y0 = feetY - h * S + 1;
    for (uint8_t row = 0; row < h; ++row) {
        for (uint8_t col = 0; col < w; ++col) {
            uint16_t color;
            switch (rows[row][col]) {
                case 'h': color = SKIN; break;
                case 'd': color = HAIR; break;
                case 'j': color = jersey; break;
                case 's': color = shorts; break;
                default: continue;
            }
            const uint8_t c = mirror ? w - 1 - col : col;
            display_->fillRect(x0 + c * S, y0 + row * S, S, S, color);
        }
    }
}

void VolleyballClockMode::drawPlayer(const Player& p, uint8_t team, uint32_t now) {
    const uint16_t jersey = team == 0 ? TEAM_LEFT_COLOR : TEAM_RIGHT_COLOR;
    const uint16_t shorts = team == 0 ? color565(200, 200, 215) : color565(40, 40, 80);
    bool mirror = team == 1;
    const int16_t cx = static_cast<int16_t>(roundf(p.x));

    int16_t feetY = FEET_Y;
    if (p.jumping) {
        const float t = (now - p.jumpStart) / static_cast<float>(JUMP_MS);
        feetY -= static_cast<int16_t>(roundf(JUMP_H * sinf(PI_F * t)));
    }

    Pose pose = Pose::Stand;
    if ((int32_t)(p.poseUntil - now) > 0 && (p.pose != Pose::Dive || (int32_t)(p.poseUntil - now) < 900)) {
        pose = p.pose;
    } else if (fabsf(p.targetX - p.x) > 0.5f) {
        pose = static_cast<int>(p.runPhase) % 2 ? Pose::RunB : Pose::RunA;
        mirror = p.targetX < p.x; // face the running direction
    } else if (p.jumping) {
        pose = Pose::Up;
    }

    switch (pose) {
        case Pose::Stand: drawSprite(SPR_STAND, 5, 8, cx, feetY, jersey, shorts, mirror); break;
        case Pose::RunA:  drawSprite(SPR_RUN_A, 5, 8, cx, feetY, jersey, shorts, mirror); break;
        case Pose::RunB:  drawSprite(SPR_RUN_B, 5, 8, cx, feetY, jersey, shorts, mirror); break;
        case Pose::Bump:  drawSprite(SPR_BUMP, 5, 8, cx, feetY, jersey, shorts, mirror); break;
        case Pose::Up:    drawSprite(SPR_UP, 5, 8, cx, feetY, jersey, shorts, mirror); break;
        case Pose::Swing: drawSprite(SPR_SWING, 5, 8, cx, feetY, jersey, shorts, mirror); break;
        case Pose::Dive:
            drawSprite(SPR_DIVE, 8, 3, cx, FEET_Y, jersey, shorts, p.targetX < p.x);
            break;
    }
}

void VolleyballClockMode::drawBall() {
    if (!ballVisible_) return;
    // Fading trail, oldest first.
    for (uint8_t i = 1; i < 4; ++i) {
        const uint8_t idx = (trailHead_ + i) % 4;
        drawPoint(static_cast<int16_t>(trailX_[idx]), static_cast<int16_t>(trailY_[idx]),
                  dim565(BALL_YELLOW, 25 + i * 25));
    }
    const int16_t bx = static_cast<int16_t>(roundf(ballX_));
    const int16_t by = static_cast<int16_t>(roundf(ballY_));
#ifdef ESP32
    display_->fillCircle(bx, by, 2, BALL_YELLOW);
    const int16_t sx = static_cast<int16_t>(roundf(cosf(spin_) * 1.4f));
    const int16_t sy = static_cast<int16_t>(roundf(sinf(spin_) * 1.4f));
    drawPoint(bx + sx, by + sy, BALL_BLUE);
    drawPoint(bx - sx, by - sy, BALL_BLUE);
    drawPoint(bx, by, myWHITE);
#else
    const int16_t px[4] = {-1, 0, 0, -1};
    const int16_t py[4] = {-1, -1, 0, 0};
    const uint8_t seam = static_cast<uint8_t>(spin_) % 4;
    for (uint8_t i = 0; i < 4; ++i) {
        drawPoint(bx + px[i], by + py[i], i == seam ? BALL_BLUE : BALL_YELLOW);
    }
#endif
}

void VolleyballClockMode::drawClock() {
    // A scoreboard box hanging from the ceiling.
    if (CABLE_L >= 0) {
        display_->drawFastVLine(CABLE_L, 0, BOX_Y, color565(80, 80, 90));
        display_->drawFastVLine(CABLE_R, 0, BOX_Y, color565(80, 80, 90));
    }
    display_->fillRect(BOX_X, BOX_Y, BOX_W, BOX_H, myBLACK);
    display_->drawRect(BOX_X, BOX_Y, BOX_W, BOX_H, color565(50, 50, 70));

    int h, m, s;
    timeService_->getLocalTime(h, m, s);
    display_->setFont();
    display_->setTextSize(CLOCK_SIZE);
    display_->setTextColor(myWHITE);
    display_->setCursor(CLOCK_X, CLOCK_Y);
    display_->printf("%02d:%02d:%02d", h, m, s);
}
