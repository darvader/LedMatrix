#include "ScoreboardEffects.h"
#include "../util/Colors.h"
#include <math.h>

namespace {
constexpr float TWO_PI_F = 6.2831853f;
constexpr uint16_t ROCKET_MAX_LIFE_MS = 3000;
}

ScoreboardEffects::ScoreboardEffects(IDisplay* display)
    : display_(display), particles_{}, scale_(1),
      fireworksLeftMs_(0), nextRocketMs_(0), fireworksRainbow_(false),
      confettiLeftMs_(0), nextConfettiMs_(0) {
    reset();
}

void ScoreboardEffects::reset() {
    scale_ = display_->width() >= 128 ? 2 : 1;
    for (Particle& p : particles_) p.kind = Kind::Free;
    fireworksLeftMs_ = 0;
    nextRocketMs_ = 0;
    confettiLeftMs_ = 0;
    nextConfettiMs_ = 0;
}

ScoreboardEffects::Particle* ScoreboardEffects::spawn() {
    for (Particle& p : particles_) {
        if (p.kind == Kind::Free) return &p;
    }
    return nullptr; // pool exhausted: drop the particle
}

void ScoreboardEffects::burst(float x, float y, const uint16_t* palette, uint8_t paletteSize,
                              uint8_t count, float speed) {
    for (uint8_t i = 0; i < count; ++i) {
        Particle* p = spawn();
        if (!p) return;
        const float angle = TWO_PI_F * i / count + random(-30, 31) / 100.0f;
        const float v = speed * scale_ * random(50, 101) / 100.0f;
        p->x = x;
        p->y = y;
        p->vx = cosf(angle) * v;
        p->vy = sinf(angle) * v - 10.0f * scale_; // slight upward kick
        p->color = palette[random(paletteSize)];
        p->maxLife = p->life = random(350, 651);
        p->kind = Kind::Spark;
        p->front = true;
        p->rainbow = false;
    }
}

void ScoreboardEffects::fireworks(unsigned long durationMs, bool rainbow) {
    fireworksLeftMs_ = durationMs;
    fireworksRainbow_ = rainbow;
    nextRocketMs_ = 0;
}

void ScoreboardEffects::confetti(unsigned long durationMs) {
    confettiLeftMs_ = durationMs;
    nextConfettiMs_ = 0;
}

void ScoreboardEffects::launchRocket() {
    Particle* p = spawn();
    if (!p) return;
    const int16_t w = display_->width();
    p->x = random(w / 8, w - w / 8);
    p->y = display_->height();
    p->vx = random(-8, 9) * scale_;
    p->vy = -static_cast<float>(random(30, 41) * scale_);
    p->color = myYELLOW;
    p->maxLife = p->life = ROCKET_MAX_LIFE_MS;
    p->kind = Kind::Rocket;
    p->front = false;
    p->rainbow = fireworksRainbow_;
}

void ScoreboardEffects::explode(const Particle& rocket) {
    const uint8_t count = scale_ == 2 ? 18 : 10;
    const uint8_t hue = random(256);
    for (uint8_t i = 0; i < count; ++i) {
        Particle* p = spawn();
        if (!p) return;
        const float angle = TWO_PI_F * i / count + random(-15, 16) / 100.0f;
        const float v = 18.0f * scale_ * random(70, 101) / 100.0f;
        p->x = rocket.x;
        p->y = rocket.y;
        p->vx = cosf(angle) * v;
        p->vy = sinf(angle) * v;
        p->color = rocket.rainbow ? hsvTo565(hue + i * 256 / count, 255, 255)
                                  : hsvTo565(hue + random(-12, 13), random(170, 256), 255);
        p->maxLife = p->life = random(700, 1101);
        p->kind = Kind::Spark;
        p->front = false;
        p->rainbow = false;
    }
}

void ScoreboardEffects::update(unsigned long dtMs) {
    if (dtMs > 100) dtMs = 100; // avoid jumps after a stall
    const float s = dtMs / 1000.0f;
    const int16_t w = display_->width();
    const int16_t h = display_->height();

    if (fireworksLeftMs_ > 0) {
        fireworksLeftMs_ = fireworksLeftMs_ > dtMs ? fireworksLeftMs_ - dtMs : 0;
        if (nextRocketMs_ <= dtMs) {
            launchRocket();
            nextRocketMs_ = random(250, 651);
        } else {
            nextRocketMs_ -= dtMs;
        }
    }

    if (confettiLeftMs_ > 0) {
        confettiLeftMs_ = confettiLeftMs_ > dtMs ? confettiLeftMs_ - dtMs : 0;
        if (nextConfettiMs_ <= dtMs) {
            for (uint8_t i = 0; i < scale_; ++i) {
                Particle* p = spawn();
                if (!p) break;
                p->x = random(w);
                p->y = 0;
                p->vx = random(-4, 5);
                p->vy = random(8, 16) * scale_;
                p->color = hsvTo565(random(256), 255, 255);
                p->maxLife = p->life = 10000;
                p->kind = Kind::Confetti;
                p->front = true;
                p->rainbow = false;
            }
            nextConfettiMs_ = random(30, 71);
        } else {
            nextConfettiMs_ -= dtMs;
        }
    }

    for (Particle& p : particles_) {
        if (p.kind == Kind::Free) continue;
        if (p.life <= dtMs) {
            if (p.kind == Kind::Rocket) explode(p);
            p.kind = Kind::Free;
            continue;
        }
        p.life -= dtMs;

        switch (p.kind) {
            case Kind::Spark:
                p.vy += 25.0f * scale_ * s;
                p.vx *= 0.98f;
                p.x += p.vx * s;
                p.y += p.vy * s;
                break;
            case Kind::Rocket:
                p.vy += 30.0f * scale_ * s;
                p.x += p.vx * s;
                p.y += p.vy * s;
                if (p.vy >= -5.0f * scale_) {
                    explode(p);
                    p.kind = Kind::Free;
                    continue;
                }
                break;
            case Kind::Confetti:
                p.x += (p.vx + sinf(p.y * 0.2f + (p.color & 7)) * 6.0f * scale_) * s;
                p.y += p.vy * s;
                break;
            case Kind::Free:
                break;
        }

        if (p.x < -4 || p.x > w + 4 || p.y > h + 4 || (p.kind != Kind::Rocket && p.y < -h)) {
            p.kind = Kind::Free;
        }
    }
}

void ScoreboardEffects::drawParticle(const Particle& p) {
    const int16_t x = static_cast<int16_t>(p.x);
    const int16_t y = static_cast<int16_t>(p.y);
    switch (p.kind) {
        case Kind::Spark: {
            // Stay bright for the first half of the life, then fade out.
            uint32_t level = 2UL * p.life * 255 / p.maxLife;
            if (level > 255) level = 255;
            const uint16_t c = dim565(p.color, level);
            if (scale_ == 2 && level > 200) {
                display_->fillRect(x, y, 2, 2, c);
            } else {
                display_->drawPixel(x, y, c);
            }
            break;
        }
        case Kind::Rocket:
            display_->drawPixel(x, y, myWHITE);
            for (uint8_t i = 1; i <= 2 * scale_; ++i) {
                display_->drawPixel(x, y + i, dim565(myOrange, 200 / i));
            }
            break;
        case Kind::Confetti:
            if (scale_ == 2) {
                // Flip between a horizontal and a vertical sliver as it tumbles.
                if ((y / 3) % 2) display_->fillRect(x, y, 2, 1, p.color);
                else display_->fillRect(x, y, 1, 2, p.color);
            } else {
                display_->drawPixel(x, y, p.color);
            }
            break;
        case Kind::Free:
            break;
    }
}

void ScoreboardEffects::drawBack() {
    for (const Particle& p : particles_) {
        if (p.kind != Kind::Free && !p.front) drawParticle(p);
    }
}

void ScoreboardEffects::drawFront() {
    for (const Particle& p : particles_) {
        if (p.kind != Kind::Free && p.front) drawParticle(p);
    }
}

bool ScoreboardEffects::active() const {
    if (fireworksLeftMs_ > 0 || confettiLeftMs_ > 0) return true;
    for (const Particle& p : particles_) {
        if (p.kind != Kind::Free) return true;
    }
    return false;
}
