#include "Benchmark.h"
#include "Physics.h"
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <iostream>

const char* const names[] = {"Discrete", "CCD", "Multi-rate"};

double elapsedMs(Clock::time_point start) {
    return std::chrono::duration<double, std::milli>(Clock::now() - start).count();
}

struct Trial {
    double ms = 0, depth = 0, speed = 0;
    bool unstable = false;
};

Trial runTrial(Scene& s, Mode mode, int steps) {
    Trial t;
    for (int i = 0; i < steps; ++i) {
        auto start = Clock::now();
        step(s, mode);
        t.ms += elapsedMs(start);
        // Пары построены по возрастанию индексов, стопка идёт первой.
        for (auto [a,b] : s.normalPairs) {
            if (a == &s.normal[STACK_SIZE]) break;
            auto c = overlap(*a, *b);
            if (c) t.depth = std::max(t.depth, c->depth);
        }
        for (int j = 0; j < STACK_SIZE; ++j) {
            const Body& b = s.normal[j];
            double speed = std::hypot(b.vx, b.vy);
            if (!std::isfinite(b.x) || !std::isfinite(b.y) || !std::isfinite(speed)
                || std::max({std::abs(b.x), std::abs(b.y), speed}) > 10000)
                t.unstable = true;
            if (i >= steps - 2 * NORMAL_HZ) t.speed = std::max(t.speed, speed);
        }
    }
    return t;
}

bool sameBody(const Body& a, const Body& b) {
    return a.x == b.x && a.y == b.y && a.vx == b.vx && a.vy == b.vy;
}

void benchmark() {
    int steps = 10 * NORMAL_HZ;
    std::cout << "Two runs per mode, " << steps << " outer steps per run\n";
    for (Mode mode : {Discrete, CCD, MultiRate}) {
        Scene a, b;
        Trial first = runTrial(a, mode, steps);
        Trial second = runTrial(b, mode, steps);
        bool deterministic = a.result == b.result && a.hitSpeed == b.hitSpeed
            && sameBody(a.shot, b.shot)
            && std::equal(a.normal.begin(), a.normal.end(), b.normal.begin(), sameBody);
        std::cout << "\n" << names[mode] << ": " << std::fixed << std::setprecision(3)
                  << (first.ms + second.ms) / (2 * steps) << " ms/frame\n  Wall: ";
        if (a.result == Hit)
            std::cout << "Hit, vx after contact = " << std::setprecision(1) << a.hitSpeed << " px/s";
        else
            std::cout << (a.result == Tunneling ? "Tunneling" : "No result");
        std::cout << "\n";
        if (mode == MultiRate)
            std::cout << "  Normal steps: " << steps << ", fast substeps: "
                      << steps * FAST_SUBSTEPS << " per run\n";
        if (mode == CCD)
            std::cout << "  Steps reaching contact limit: run 1 = " << a.limitSteps << " of "
                      << steps << ", run 2 = " << b.limitSteps << " of " << steps << "\n";
        std::cout << std::setprecision(6) << "  Stack: max penetration " << first.depth
                  << " px, max speed in last 2 s " << first.speed << " px/s, numerical instability: "
                  << (first.unstable || second.unstable ? "yes" : "no")
                  << "\n  Deterministic: " << (deterministic ? "yes" : "no") << "\n";
    }
}
