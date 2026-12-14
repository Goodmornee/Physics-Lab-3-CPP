#pragma once
#include <chrono>

using Clock = std::chrono::steady_clock;
double elapsedMs(Clock::time_point start);
void benchmark();
