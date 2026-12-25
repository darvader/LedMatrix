#ifndef SCOREBOARD_EFFECTS_H
#define SCOREBOARD_EFFECTS_H

#include <Arduino.h>
#include "../display/IDisplay.h"

// Small fixed-size particle system for the scoreboard: sparkle bursts,
// fireworks and confetti. All motion is time based (px/s) because the
// scoreboard renders as fast as it can.
class ScoreboardEffects {
public:
    explicit ScoreboardEffects(IDisplay* display);

    void reset();

    // Sparkle burst at (x, y) with colours picked from the palette.
    void burst(float x, float y, const uint16_t* palette, uint8_t paletteSize,
               uint8_t count, float speed);
    // Launch rockets for durationMs. Rainbow sparks when rainbow is true.
    void fireworks(unsigned long durationMs, bool rainbow);
    // Coloured pixels falling from the top for durationMs.
    void confetti(unsigned long durationMs);

    void update(unsigned long dtMs);
    void drawBack();   // fireworks, behind the score
    void drawFront();  // bursts and confetti, over the score
    bool active() const;

private:
    enum class Kind : uint8_t { Free, Spark, Rocket, Confetti };

    struct Particle {
        float x, y, vx, vy;
        uint16_t color;
        uint16_t life;     // remaining ms
        uint16_t maxLife;
        Kind kind;
        bool front;
        bool rainbow;      // rocket only: explode into rainbow sparks
    };

#ifdef ESP32
    static constexpr uint8_t MAX_PARTICLES = 72;
#else
    static constexpr uint8_t MAX_PARTICLES = 36;
#endif

    Particle* spawn();
    void launchRocket();
    void explode(const Particle& rocket);
    void drawParticle(const Particle& p);

    IDisplay* display_;
    Particle particles_[MAX_PARTICLES];
    uint8_t scale_;

    unsigned long fireworksLeftMs_;
    unsigned long nextRocketMs_;
    bool fireworksRainbow_;
    unsigned long confettiLeftMs_;
    unsigned long nextConfettiMs_;
};

#endif // SCOREBOARD_EFFECTS_H
