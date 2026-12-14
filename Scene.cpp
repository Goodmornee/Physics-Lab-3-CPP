#include "Scene.h"

Scene::Scene(bool captureStep) : capture(captureStep) {
    reset();
    // Адреса тел при сбросе не меняются. Пары создаём один раз.
    for (size_t i = 0; i < normal.size(); ++i) {
        for (size_t j = i + 1; j < normal.size(); ++j)
            normalPairs.push_back({&normal[i], &normal[j]});
        for (auto& b : fixed) normalPairs.push_back({&normal[i], &b});
        normalPairs.push_back({&normal[i], &wall});
    }
    for (auto& b : fixed) fastStatic.push_back({&shot, &b});
    fastStatic.push_back({&shot, &wall});
    pairs = normalPairs;
    pairs.insert(pairs.end(), fastStatic.begin(), fastStatic.end());
    for (auto& b : normal) pairs.push_back({&shot, &b});
}

void Scene::reset() {
    // Первые четыре блока образуют стопку.
    normal = {{
        {325,450,20,20}, {325,429,20,20}, {325,407,20,20}, {325,384,20,20},
        {75,365,20,20,72}, {135,408,20,20,-24}, {420,334,20,20,57},
        {550,384,20,20,-50}, {715,350,20,20,60}, {805,408,20,20,-55}
    }};
    shot = {110,172,6,6,PROJECTILE_SPEED};
    fixed = {{
        {315,470,40,40,0,0,0}, {490,470,40,40,0,0,0}, {660,470,40,40,0,0,0},
        {0,FLOOR_Y,WIDTH,HEIGHT-FLOOR_Y,0,0,0},
        {-20,230,20,HEIGHT-230,0,0,0}, {WIDTH,230,20,HEIGHT-230,0,0,0}
    }};
    wall = {WALL_X,145,WALL_THICKNESS,60,0,0,0};
    result = Waiting;
    hitSpeed = 0;
    limitSteps = 0;
    record = false;
    trail = {shot.centerX()};
    distance = 0;
    entrySpeed = PROJECTILE_SPEED;
    contactX.reset();
    contactTime.reset();
    hitSubstep = 0;
}
