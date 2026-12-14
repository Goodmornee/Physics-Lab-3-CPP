#include "Benchmark.h"
#include "Display.h"
#include "Physics.h"
#include <algorithm>
#include <deque>
#include <iostream>
#include <numeric>
#include <string>

void play() {
    sf::RenderWindow window(sf::VideoMode({940,720}), L"Практическая работа № 3 — столкновения в 2D",
                            sf::Style::Titlebar | sf::Style::Close);
    window.setFramerateLimit(60);
    window.setKeyRepeatEnabled(false);
    Display display{window};
    Mode mode = Discrete;
    bool paused = false;
    int displayedSteps = 0;
    using Key = sf::Keyboard::Scancode;
    bool holdingN = false;
    Clock::time_point nextStep;
    Scene scene(true);
    std::deque<double> timings;
    double accumulator = 0;
    auto last = Clock::now();
    while (window.isOpen()) {
        auto now = Clock::now();
        double frameTime = std::min(0.25, std::chrono::duration<double>(now-last).count());
        last = now;
        int steps = 0;
        while (auto event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>()) return;
            if (event->is<sf::Event::FocusLost>()) holdingN = false;
            if (auto released = event->getIf<sf::Event::KeyReleased>()) {
                if (released->scancode == Key::N) holdingN = false;
            }
            auto key = event->getIf<sf::Event::KeyPressed>();
            if (!key) continue;
            auto code = key->scancode;
            if (code == Key::Escape) return;
            if (code == Key::Num1 || code == Key::Num2 || code == Key::Num3 || code == Key::R) {
                if (code == Key::Num1) mode = Discrete;
                if (code == Key::Num2) mode = CCD;
                if (code == Key::Num3) mode = MultiRate;
                scene.reset();
                holdingN = false;
                accumulator = frameTime = 0;
                timings.clear();
                steps = 0;
                displayedSteps = 0;
            } else if (code == Key::Space) {
                paused = !paused;
                holdingN = false;
                frameTime = 0;
            } else if (code == Key::N && paused && window.hasFocus()) {
                ++steps;
                holdingN = true;
                nextStep = now + std::chrono::milliseconds(300);
            }
        }
        // Первый шаг уже сделан по нажатию. Не накапливаем повторы при задержке кадра.
        if (holdingN) {
            if (!window.hasFocus() || !sf::Keyboard::isKeyPressed(Key::N)) {
                holdingN = false;
            } else if (now >= nextStep) {
                ++steps;
                nextStep += std::chrono::milliseconds(100);
                if (nextStep <= now) nextStep = now + std::chrono::milliseconds(100);
            }
        }
        auto start = Clock::now();
        for (int i = 0; i < steps; ++i) step(scene, mode);
        if (!paused) {
            accumulator += frameTime;
            while (accumulator >= DT) {
                step(scene, mode);
                accumulator -= DT;
                ++steps;
            }
        }
        if (steps || !paused) {
            timings.push_back(elapsedMs(start));
            // На паузе сохраняем показание до следующего шага или сброса.
            displayedSteps = steps;
            if (timings.size() > 120) timings.pop_front();
        }
        double ms = timings.empty() ? 0 : std::accumulate(timings.begin(), timings.end(), 0.0) / timings.size();
        display.draw(scene, mode, paused, ms, displayedSteps);
        window.display();
    }
}

int main(int argc, char** argv) {
    if (argc == 1) play();
    else if (argc == 2 && std::string(argv[1]) == "--benchmark") benchmark();
    else {
        std::cerr << "Usage: PhysicsLab3.exe [--benchmark]\n";
        return 2;
    }
    return 0;
}
