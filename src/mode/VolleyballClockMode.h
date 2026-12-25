#ifndef VOLLEYBALL_CLOCK_MODE_H
#define VOLLEYBALL_CLOCK_MODE_H

#include "IDisplayMode.h"
#include "ScoreboardEffects.h"
#include "../display/IDisplay.h"
#include "../time/TimeService.h"

// Clock over an indoor volleyball hall: two players per side play endless
// rallies (serve, bump, set, spike, dig) in front of a cheering crowd.
class VolleyballClockMode : public IDisplayMode {
public:
    VolleyballClockMode(IDisplay* display, TimeService* timeService);

    void init() override;
    void update() override;
    void cleanup() override;
    uint16_t frameDelayMs() const override { return 20; }

private:
    enum class Pose : uint8_t { Stand, RunA, RunB, Bump, Up, Swing, Dive };

    // What happens when the current ball flight (or wait) ends.
    enum class Next : uint8_t {
        Prepare,    // server tosses the ball
        Toss,       // server hits the serve
        NetHit,     // serve reached the net tape
        NetDrop,    // ball dropped to the floor after hitting the net
        Receive,    // back player bumps to the front player
        Set,        // front player sets for the spike
        Spike,      // attacker spikes into the other court
        LandSpike,  // spike was not dug
        Bounce1,
        Bounce2,
        Rest        // pause, then the next rally starts
    };

    struct Player {
        float x, targetX, homeX, speed;
        Pose pose;
        uint32_t poseUntil;
        uint32_t jumpStart;
        bool jumping;
        float runPhase;
    };

    struct Flight {
        float x0, y0, x1, y1, lift;
        uint32_t start, duration;
    };

    // Rally
    void startRally(uint32_t now, uint8_t team);
    void launch(uint32_t now, float x1, float y1, float apexY, uint32_t durationMs, Next next);
    void wait(uint32_t now, uint32_t durationMs, Next next);
    void arrive(uint32_t now);
    void scorePoint(uint32_t now, uint8_t team);
    void ballPosition(uint32_t now, float& x, float& y) const;
    float clearNet(float x0, float y0, float tx, float ty) const;
    void courtRange(uint8_t team, float& lo, float& hi) const;

    // Players
    void setPose(Player& p, Pose pose, uint32_t now, uint32_t durationMs);
    void jump(Player& p, uint32_t now);
    void updatePlayers(uint32_t now, float seconds);

    // Drawing
    void drawWall();
    void drawCrowd(uint32_t now);
    void drawAdBoard(uint32_t now);
    void drawFloor(uint32_t now);
    void drawNet(uint32_t now);
    void drawPlayer(const Player& p, uint8_t team, uint32_t now);
    // rows: h strings of w chars ('.' empty, 'h' skin, 'd' hair, 'j' jersey, 's' shorts)
    void drawSprite(const char* const* rows, uint8_t w, uint8_t h, int16_t cx, int16_t feetY,
                    uint16_t jersey, uint16_t shorts, bool mirror);
    void drawBall();
    void drawClock();
    void drawPoint(int16_t x, int16_t y, uint16_t color);

    IDisplay* display_;
    TimeService* timeService_;
    ScoreboardEffects effects_;
    bool initialized_;
    uint32_t lastUpdateMs_;

    Player players_[2][2];       // [team][0 = back, 1 = front]
    Flight flight_;
    Next next_;
    float ballX_, ballY_, spin_;
    bool ballVisible_;
    float trailX_[4], trailY_[4];
    uint8_t trailHead_;
    uint32_t lastTrailMs_;

    uint8_t serveTeam_;
    uint8_t possTeam_;           // team that plays the ball on arrival
    uint8_t lastPointTeam_;
    uint8_t digChance_;          // percent
    int8_t bounceDir_;
    bool jumpPending_;
    uint8_t jumpTeam_;
    uint32_t jumpAt_;

    uint32_t netHitMs_;
    bool waveOn_;
    bool waveFromLeft_;
    uint32_t waveMs_;
    bool adFlashOn_;
    uint8_t adFlashTeam_;
    uint32_t adFlashMs_;
};

#endif // VOLLEYBALL_CLOCK_MODE_H
