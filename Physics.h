#pragma once
#include "Scene.h"

struct Normal { double x, y; };
struct Overlap { double depth; Normal n; };

std::optional<Overlap> overlap(const Body& a, const Body& b);
void step(Scene& s, Mode mode);
