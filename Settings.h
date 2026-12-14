#pragma once

constexpr int NORMAL_HZ = 60, FAST_HZ = 240;
constexpr double PROJECTILE_SPEED = 2000;
constexpr int WALL_THICKNESS = 10;
constexpr double RESTITUTION = 0.8;

static_assert(NORMAL_HZ > 0 && FAST_HZ >= NORMAL_HZ && FAST_HZ % NORMAL_HZ == 0);
constexpr double DT = 1.0 / NORMAL_HZ, FAST_DT = 1.0 / FAST_HZ;
constexpr int FAST_SUBSTEPS = FAST_HZ / NORMAL_HZ;
constexpr double GRAVITY = 900, REST_SPEED = 35, EPS = 1e-7;
constexpr int POSITION_PASSES = 24, MAX_CCD_CONTACTS = 96;
constexpr int WIDTH = 900, HEIGHT = 550, FLOOR_Y = 510, WALL_X = 130;
constexpr int STACK_SIZE = 4;
