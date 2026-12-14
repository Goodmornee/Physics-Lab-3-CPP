#pragma once
#include "Scene.h"
#include <SFML/Graphics.hpp>
#include <string>

class Display {
public:
    explicit Display(sf::RenderTarget& target);
    void draw(const Scene& s, Mode mode, bool paused, double ms, int steps);

private:
    sf::RenderTarget& screen;
    sf::Font font;
    static const sf::Color INK;

    void text(const std::wstring& str, int x, int y, sf::Color color = INK, bool title = false);
    void rect(int x, int y, int w, int h, sf::Color color, int border = 0);
    void circle(int x, int y, int r, sf::Color color);
    void arrow(int from, int to, int y);
    void trajectory(const Scene& s, Mode mode);
    void projectilePanel(const Scene& s, Mode mode);
    void blocks(const Scene& s);
};
