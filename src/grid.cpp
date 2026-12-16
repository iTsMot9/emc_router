#include "grid.h"
#include <iostream>

Grid::Grid(int width, int height, int layers)
    : width_(width), height_(height), layers_(layers) {
    if (width_  <= 0) throw std::invalid_argument("Grid: width must be positive");
    if (height_ <= 0) throw std::invalid_argument("Grid: height must be positive");
    if (layers_ <= 0) throw std::invalid_argument("Grid: layers must be positive");
    data_.assign(layers_,
                 std::vector<std::vector<int>>(height_,
                                               std::vector<int>(width_, 0)));
}

bool Grid::isInBounds(Point p) const {
    return p.x >= 0 && p.x < width_
        && p.y >= 0 && p.y < height_
        && p.layer >= 0 && p.layer < layers_;
}

bool Grid::isPassable(Point p, int net_id) const {
    if (!isInBounds(p)) return false;
    int val = data_[p.layer][p.y][p.x];
    if (val == 0) return true;                    // Пустая ячейка
    if (net_id != -1 && val == net_id + 1) return true; // Своя же трасса
    return false;                                 // Чужое препятствие
}

void Grid::setObstacle(Point p, int net_id) {
    if (!isInBounds(p)) throw std::out_of_range("setObstacle: out of bounds");
    data_[p.layer][p.y][p.x] = net_id; // Сохраняем id препятствия
}

void Grid::clearObstacle(Point p) {
    if (!isInBounds(p)) throw std::out_of_range("clearObstacle: out of bounds");
    data_[p.layer][p.y][p.x] = 0;
}

void Grid::clearAll() {
    for (auto& l : data_) for (auto& r : l) for (auto& c : r) c = 0;
}

std::vector<Point> Grid::getAllNeighbors(Point p) const {
    std::vector<Point> r;
    r.reserve(6);
    if (p.y > 0)           r.emplace_back(p.x, p.y - 1, p.layer);
    if (p.y < height_ - 1) r.emplace_back(p.x, p.y + 1, p.layer);
    if (p.x > 0)           r.emplace_back(p.x - 1, p.y, p.layer);
    if (p.x < width_ - 1)  r.emplace_back(p.x + 1, p.y, p.layer);
    if (p.layer + 1 < layers_) r.emplace_back(p.x, p.y, p.layer + 1);
    if (p.layer > 0)           r.emplace_back(p.x, p.y, p.layer - 1);
    return r;
}

std::vector<Point> Grid::getNeighbors(Point p, int net_id) const {
    std::vector<Point> r;
    r.reserve(6);
    for (const Point& n : getAllNeighbors(p))
        if (isPassable(n, net_id)) r.push_back(n);
    return r;
}

void Grid::print(const std::vector<Point>& marked_points) const {
    for (int y = 0; y < height_; ++y) {
        for (int x = 0; x < width_; ++x) {
            Point p(x, y, 0);
            bool m = false;
            for (const auto& q : marked_points) if (q == p) { m = true; break; }
            char c = m ? '*' : (isPassable(p) ? '.' : '#');
            std::cout << c << ' ';
        }
        std::cout << '\n';
    }
}