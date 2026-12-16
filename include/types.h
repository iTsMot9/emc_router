#pragma once

#include <cmath>
#include <cstddef>
#include <functional>
#include <string>
#include <vector>
#include <limits>
#include <algorithm>

struct Point {
    int x, y, layer;
    Point() : x(0), y(0), layer(0) {}
    Point(int x_, int y_, int layer_ = 0) : x(x_), y(y_), layer(layer_) {}
    bool operator==(const Point& o) const { return x == o.x && y == o.y && layer == o.layer; }
    bool operator!=(const Point& o) const { return !(*this == o); }
    bool operator<(const Point& o) const {
        if (layer != o.layer) return layer < o.layer;
        if (y != o.y) return y < o.y;
        return x < o.x;
    }
    int manhattan2D(const Point& o) const { return std::abs(x - o.x) + std::abs(y - o.y); }
};

struct PointHash {
    std::size_t operator()(const Point& p) const {
        std::size_t h = std::hash<int>()(p.x);
        h ^= std::hash<int>()(p.y) + 0x9e3779b97f4a7c15ULL + (h << 6) + (h >> 2);
        h ^= std::hash<int>()(p.layer) + 0x9e3779b97f4a7c15ULL + (h << 6) + (h >> 2);
        return h;
    }
};

enum class Direction { UP, DOWN, LEFT, RIGHT, VIA_UP, VIA_DOWN, NONE };

// Класс цепи (для k_type в ЭМС-модели)
enum class NetClass { HF = 0, LF = 1, PWR = 2 };

inline Direction directionFromTo(Point from, Point to) {
    if (from.x == to.x && from.y == to.y) {
        if (to.layer > from.layer) return Direction::VIA_UP;
        if (to.layer < from.layer) return Direction::VIA_DOWN;
        return Direction::NONE;
    }
    if (to.y < from.y) return Direction::UP;
    if (to.y > from.y) return Direction::DOWN;
    if (to.x < from.x) return Direction::LEFT;
    return Direction::RIGHT;
}

struct Segment {
    Point p1, p2;
    int net_id = -1;
    Segment() = default;
    Segment(Point a, Point b, int net = -1) : p1(a), p2(b), net_id(net) {}
    bool is_via() const { return p1.x == p2.x && p1.y == p2.y && p1.layer != p2.layer; }
    int length() const { return is_via() ? 0 : p1.manhattan2D(p2); }
    bool is_horizontal() const { return p1.y == p2.y && p1.x != p2.x; }
    bool is_vertical()   const { return p1.x == p2.x && p1.y != p2.y; }
};

struct Net {
    int id = -1;
    std::string name;
    std::vector<Point> pins;
    int priority = 0;
    double width_mm = 0.25;
    std::vector<Point> clear_cells;
    NetClass net_class = NetClass::LF;   // <-- НОВОЕ
};

namespace Constants { constexpr double EPSILON = 1e-9; }