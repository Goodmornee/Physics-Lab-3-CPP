#include "Physics.h"
#include <algorithm>
#include <cmath>
#include <limits>

void advance(Body& b, double dt) {
    b.x += b.vx * dt;
    b.y += b.vy * dt;
}

void advanceShot(Scene& s, double dt) {
    if (s.record) s.distance += std::hypot(s.shot.vx, s.shot.vy) * dt;
    advance(s.shot, dt);
}

void advanceAll(Scene& s, double dt) {
    for (auto& b : s.normal) advance(b, dt);
    advanceShot(s, dt);
}

std::optional<Overlap> overlap(const Body& a, const Body& b) {
    double dx = std::min(a.x + a.w - b.x, b.x + b.w - a.x);
    double dy = std::min(a.y + a.h - b.y, b.y + b.h - a.y);
    if (dx <= EPS || dy <= EPS) return {};
    if (dx < dy) return Overlap{dx, {a.centerX() < b.centerX() ? -1.0 : 1.0, 0}};
    return Overlap{dy, {0, a.centerY() < b.centerY() ? -1.0 : 1.0}};
}

void bounce(Scene& s, Body& a, Body& b, Normal n, std::optional<double> time = {}) {
    double vn = (a.vx - b.vx) * n.x + (a.vy - b.vy) * n.y;
    if (vn >= -EPS) return; // Тела уже расходятся или покоятся.
    bool projectile = &a == &s.shot;
    double e = projectile || -vn >= REST_SPEED ? RESTITUTION : 0;
    // В CCD слабый отскок от пола может повторяться из-за прибавки g·dt.
    // Если скорость отскока ниже порога покоя, гасим её при контакте.
    if (time && !projectile && b.invMass == 0 && b.y == FLOOR_Y &&
        n.y < 0 && -vn * e < REST_SPEED)
        e = 0;
    double impulse = -(1 + e) * vn / (a.invMass + b.invMass);
    bool wallHit = projectile && &b == &s.wall && s.result == Waiting;
    if (wallHit && s.record) {
        s.entrySpeed = a.vx;
        s.contactX = a.centerX();
        s.contactTime = time;
    }
    a.vx += impulse * a.invMass * n.x;
    a.vy += impulse * a.invMass * n.y;
    b.vx -= impulse * b.invMass * n.x;
    b.vy -= impulse * b.invMass * n.y;
    if (wallHit) {
        s.result = Hit;
        s.hitSpeed = a.vx;
    }
}

bool resolve(Scene& s, Body& a, Body& b) {
    auto contact = overlap(a, b);
    if (!contact) return false;
    // Делим поправку по кратчайшей оси пропорционально обратным массам.
    Normal n = contact->n;
    double correction = contact->depth / (a.invMass + b.invMass);
    a.x += correction * a.invMass * n.x;
    a.y += correction * a.invMass * n.y;
    b.x -= correction * b.invMass * n.x;
    b.y -= correction * b.invMass * n.y;
    bounce(s, a, b, n);
    return true;
}

void solveOverlaps(Scene& s, const Pairs& pairs) {
    for (int pass = 0; pass < POSITION_PASSES; ++pass) {
        bool changed = false;
        for (auto [a,b] : pairs)
            if (resolve(s, *a, *b)) changed = true;
        if (!changed) break;
    }
}

struct Interval { double enter, exit; };
Interval axisTimes(double aMin, double aMax, double bMin, double bMax, double v) {
    constexpr double inf = std::numeric_limits<double>::infinity();
    if (std::abs(v) <= EPS) {
        if (aMax <= bMin + EPS || aMin >= bMax - EPS) return {inf, -inf};
        return {-inf, inf};
    }
    double t1 = (bMin - aMax) / v, t2 = (bMax - aMin) / v;
    return {std::min(t1,t2), std::max(t1,t2)};
}

struct Contact { double time; Normal n; };
std::optional<Contact> sweptAABB(const Body& a, const Body& b, double remaining) {
    // В системе отсчёта B ищем общий интервал перекрытия проекций.
    double vx = a.vx - b.vx, vy = a.vy - b.vy;
    auto x = axisTimes(a.x, a.x + a.w, b.x, b.x + b.w, vx);
    auto y = axisTimes(a.y, a.y + a.h, b.y, b.y + b.h, vy);
    double enter = std::max(x.enter, y.enter);
    double exit = std::min(x.exit, y.exit);
    if (enter < -EPS || enter > remaining || exit <= std::max(0.0, enter)) return {};
    Normal n = x.enter > y.enter ? Normal{vx > 0 ? -1.0 : 1.0, 0}
                                 : Normal{0, vy > 0 ? -1.0 : 1.0};
    return Contact{std::max(0.0, enter), n};
}

void stepCCD(Scene& s) {
    solveOverlaps(s, s.pairs);
    double remaining = DT;
    for (int i = 0; i < MAX_CCD_CONTACTS; ++i) {
        std::optional<Contact> nearest;
        Pair pair{};
        for (auto p : s.pairs) {
            auto c = sweptAABB(*p.a, *p.b, remaining);
            if (c && (!nearest || c->time < nearest->time)) {
                nearest = c;
                pair = p;
            }
        }
        if (!nearest) {
            advanceAll(s, remaining);
            return;
        }
        advanceAll(s, nearest->time);
        bounce(s, *pair.a, *pair.b, nearest->n, DT - remaining + nearest->time);
        remaining -= nearest->time;
        if (remaining <= 0) return;
    }
    ++s.limitSteps; // При исчерпании лимита пропускаем остаток шага.
}

void stepMultiRate(Scene& s) {
    auto start = s.normal;
    for (auto& b : s.normal) advance(b, DT);
    solveOverlaps(s, s.normalPairs);
    for (int k = 1; k <= FAST_SUBSTEPS; ++k) {
        advanceShot(s, FAST_DT);
        solveOverlaps(s, s.fastStatic);
        if (s.record && s.contactX && !s.hitSubstep) s.hitSubstep = k;
        double fraction = double(k) / FAST_SUBSTEPS;
        for (size_t i = 0; i < s.normal.size(); ++i) {
            Body& b = s.normal[i];
            double x = start[i].x + (b.x - start[i].x) * fraction;
            double y = start[i].y + (b.y - start[i].y) * fraction;
            Body temp{x, y, b.w, b.h, b.vx, b.vy, b.invMass};
            // Переносим поправку и импульс с временного AABB на конец шага.
            if (resolve(s, s.shot, temp)) {
                b.x += temp.x - x;
                b.y += temp.y - y;
                b.vx = temp.vx;
                b.vy = temp.vy;
            }
        }
        if (s.record) s.trail.push_back(s.shot.centerX());
    }
}

void step(Scene& s, Mode mode) {
    Body& shot = s.shot;
    double previousX = shot.x;
    s.record = s.capture && s.result == Waiting;
    if (s.record) {
        s.trail = {shot.centerX()};
        s.distance = 0;
        s.entrySpeed = shot.vx;
    }
    // Полуявный Эйлер. Сначала меняем скорость, затем координаты.
    for (auto& b : s.normal) b.vy += GRAVITY * DT;
    if (mode == CCD) {
        stepCCD(s);
        solveOverlaps(s, s.pairs);
    } else if (mode == MultiRate) {
        stepMultiRate(s);
    } else {
        advanceAll(s, DT);
        solveOverlaps(s, s.pairs);
    }
    const auto& wall = s.wall;
    bool crossed = previousX + shot.w <= wall.x && shot.x >= wall.x + wall.w;
    bool sameLane = shot.y < wall.y + wall.h && shot.y + shot.h > wall.y;
    if (s.result == Waiting && crossed && sameLane) s.result = Tunneling;
    if (s.record && mode != MultiRate) {
        if (mode == CCD && s.contactX) s.trail.push_back(*s.contactX);
        s.trail.push_back(shot.centerX());
    }
}
