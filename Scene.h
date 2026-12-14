#pragma once
#include "Settings.h"
#include <array>
#include <optional>
#include <vector>

enum Mode { Discrete, CCD, MultiRate };
enum Result { Waiting, Hit, Tunneling };

struct Body {
    double x, y;
    int w, h;
    double vx = 0, vy = 0, invMass = 1;

    double centerX() const { return x + w / 2.0; }
    double centerY() const { return y + h / 2.0; }
};

struct Pair { Body *a, *b; };
using Pairs = std::vector<Pair>;

class Scene {
public:
    explicit Scene(bool captureStep = false);
    void reset();

    std::array<Body, 10> normal;
    Body shot;
    std::array<Body, 6> fixed;
    Body wall;
    Pairs normalPairs, fastStatic, pairs;
    Result result = Waiting;
    double hitSpeed = 0;
    int limitSteps = 0;

    // Данные для схемы движения снаряда.
    bool capture, record = false;
    std::vector<double> trail;
    double distance = 0, entrySpeed = PROJECTILE_SPEED;
    std::optional<double> contactX, contactTime;
    int hitSubstep = 0;

    // Пары указывают на тела именно этой сцены.
    Scene(const Scene&) = delete;
    Scene& operator=(const Scene&) = delete;
};
