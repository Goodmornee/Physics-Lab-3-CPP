#include "Display.h"
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <sstream>

const sf::Color Display::INK(34,36,39);
const sf::Color BACKGROUND(236,233,226), LINE(195,199,196), MUTED(86,96,101);
const sf::Color GRAY(102,107,112), BLOCK(67,140,131);
const sf::Color SHOT(217,120,50), CONTACT(54,131,79);

std::wstring number(double value, int decimals = -1, bool sign = false) {
    std::wostringstream out;
    if (sign) out << std::showpos;
    if (decimals >= 0) out << std::fixed << std::setprecision(decimals);
    out << value;
    return out.str();
}

int rounded(double x) { return static_cast<int>(std::nearbyint(x)); }

Display::Display(sf::RenderTarget& target)
    : screen(target), font("C:/Windows/Fonts/segoeui.ttf") {}

void Display::text(const std::wstring& str, int x, int y, sf::Color color, bool title) {
    sf::Text label(font, str, title ? 17 : 16);
    if (title) label.setStyle(sf::Text::Bold);
    label.setPosition({float(x), float(y)});
    label.setFillColor(color);
    screen.draw(label);
}

void Display::rect(int x, int y, int w, int h, sf::Color color, int border) {
    sf::RectangleShape shape({float(w), float(h)});
    shape.setPosition({float(x), float(y)});
    shape.setFillColor(border ? sf::Color::Transparent : color);
    if (border) {
        shape.setOutlineColor(color);
        shape.setOutlineThickness(-float(border));
    }
    screen.draw(shape);
}

void Display::circle(int x, int y, int r, sf::Color color) {
    sf::CircleShape shape{float(r)};
    shape.setPosition({float(x-r), float(y-r)});
    shape.setFillColor(color);
    screen.draw(shape);
}

void Display::arrow(int from, int to, int y) {
    rect(std::min(from,to), y, std::abs(to-from)+1, 2, SHOT);
    if (std::abs(to-from) >= 16) {
        int d = to > from ? 1 : -1;
        int mid = (from+to)/2;
        sf::ConvexShape head(3);
        head.setPoint(0, {float(mid+5*d), float(y)});
        head.setPoint(1, {float(mid-4*d), float(y-5)});
        head.setPoint(2, {float(mid-4*d), float(y+5)});
        head.setFillColor(SHOT);
        screen.draw(head);
    }
    rect(from-5, y-5, 11, 11, SHOT, 2);
    rect(to-3, y-3, 7, 7, SHOT);
}

void Display::trajectory(const Scene& s, Mode mode) {
    const auto& points = s.trail;
    double left = s.wall.x, right = left + s.wall.w;
    double low = std::min(left, *std::min_element(points.begin(), points.end()));
    double high = std::max(right, *std::max_element(points.begin(), points.end()));
    if (s.contactX) {
        low = std::min(low, *s.contactX);
        high = std::max(high, *s.contactX);
    }
    double scale = std::min(12.0, 536 / std::max(1.0, high-low));
    auto screenX = [&](double x) { return rounded(604 + (x-(low+high)/2)*scale); };
    text(L"Центр снаряда X, px", 20, 171, MUTED);
    rect(643,177,11,11,SHOT,2);
    text(L"Начало", 662, 171, MUTED);
    rect(744,179,7,7,SHOT);
    text(L"Конец", 761, 171, MUTED);
    circle(846,182,5,CONTACT);
    text(L"Контакт", 858, 171, MUTED);
    int rows = std::max(1, int(points.size())-1);
    double height = std::min(31.0, 126.0/rows);
    int top = 266 - rounded(rows*height/2);
    rect(screenX(left), 204, std::max(1, screenX(right)-screenX(left)), 124, GRAY);
    if (points.size() == 1) {
        int y = 266;
        text(L"Старт", 20, y-11);
        text(number(points[0],2), 154, y-11);
        rect(screenX(points[0])-5, y-5, 11, 11, SHOT, 2);
        return;
    }
    for (int i = 1; i <= rows; ++i) {
        int y = rounded(top + (i-0.5)*height);
        if (height >= font.getLineSpacing(16)) {
            std::wstring caption = L"Шаг";
            if (mode == MultiRate) caption = L"Подшаг " + number(i);
            else if (mode == CCD && s.contactX)
                caption = i == 1 ? L"До контакта" : L"После контакта";
            text(caption, 20, y-11);
            text(number(points[i-1],2) + L" → " + number(points[i],2), 154, y-11);
        }
        arrow(screenX(points[i-1]), screenX(points[i]), y);
        if (s.contactX && i == std::max(1, s.hitSubstep)) {
            int center = screenX(*s.contactX);
            int face = screenX(*s.contactX < (left+right)/2 ? left : right);
            rect(std::min(center,face), y, std::abs(center-face)+1, 1, CONTACT);
            circle(face, y, 5, CONTACT);
        }
    }
}

void Display::projectilePanel(const Scene& s, Mode mode) {
    text(L"Снаряд и стенка", 20, 95, INK, true);
    text(L"Толщина " + number(s.wall.w) + L" px", 230,96);
    text(L"Коэф. восстановления " + number(RESTITUTION), 427,96);
    if (s.result == Hit) text(L"Столкновение",722,95,INK,true);
    else if (s.result == Tunneling) text(L"Туннелирование",722,95,INK,true);
    else text(L"Ожидание контакта",722,96,MUTED);
    std::wstring after = s.result == Hit ? number(s.hitSpeed,-1,true) + L" px/с" : L"—";
    text(L"До удара: " + number(s.entrySpeed,-1,true) + L" px/с", 20,130);
    text(L"После: " + after, 230,130);
    text(L"Путь за шаг: " + number(s.distance,2) + L" px", 427,130);
    rect(20,162,WIDTH,1,LINE);
    trajectory(s, mode);
    if (s.contactTime)
        text(L"До контакта: " + number(1000 * *s.contactTime,2)
             + L" мс. После отскока: " + number(1000*(DT-*s.contactTime),2)
             + L" мс.", 20,342,INK);
    else if (s.hitSubstep)
        text(L"Контакт на подшаге " + number(s.hitSubstep)
             + L". Координаты указаны после устранения пересечений.", 20,342,INK);
    else if (s.result == Tunneling)
        text(L"Снаряд прошёл сквозь стенку между проверками.", 20,342,INK);
}

void Display::blocks(const Scene& s) {
    rect(20,378,WIDTH,1,LINE);
    text(L"Блоки и препятствия",20,390,INK,true);
    sf::View view = screen.getDefaultView();
    view.setScissor({{20.f/940,424.f/720},{WIDTH/940.f,278.f/720}});
    screen.setView(view);
    for (auto& b : s.fixed) rect(20+rounded(b.x),152+rounded(b.y),b.w,b.h,GRAY);
    for (auto& b : s.normal) {
        int x = 20+rounded(b.x), y = 152+rounded(b.y);
        rect(x,y,b.w,b.h,BLOCK);
        rect(x,y,b.w,b.h,{48,102,95},1);
    }
    screen.setView(screen.getDefaultView());
}

void Display::draw(const Scene& s, Mode mode, bool paused, double ms, int steps) {
    screen.clear(BACKGROUND);
    const wchar_t* modes[] = {L"1  Discrete", L"2  CCD", L"3  Multi-rate"};
    const int x[] = {20, 140, 230};
    const int width[] = {85, 55, 100};
    for (int i = 0; i < 3; ++i)
        text(modes[i], x[i], 9, i == mode ? INK : MUTED, i == mode);
    if (paused) text(L"Пауза", 365, 9, INK, true);
    text(L"R  Сброс      Пробел  Пауза      N  Шаг в паузе      Esc  Выход", 472,10,MUTED);
    rect(20,40,WIDTH,1,LINE);
    rect(x[mode],38,width[mode],3,BLOCK);

    int substeps = mode == MultiRate ? FAST_SUBSTEPS : 1;
    text(L"Блоки: " + number(NORMAL_HZ) + L" Гц", 20,50);
    text(L"Снаряд: " + number(NORMAL_HZ*substeps) + L" Гц", 230,50);
    text(L"Подшаги за шаг / кадр: " + number(substeps) + L" / " + number(steps*substeps), 427,50);
    text(L"Физика: " + number(ms,3) + L" мс/кадр", 722,50);
    rect(20,81,WIDTH,1,LINE);
    projectilePanel(s,mode);
    blocks(s);
}
