#pragma once

#include "types.h"
#include <vector>
#include <stdexcept>

class Grid {
public:
    Grid(int width, int height, int layers = 1);

    bool isInBounds(Point p) const;
    bool isPassable(Point p, int net_id = -1) const;

    void setObstacle(Point p, int net_id = 1);
    void clearObstacle(Point p);
    void clearAll();

    std::vector<Point> getNeighbors(Point p, int net_id = -1) const;
    std::vector<Point> getAllNeighbors(Point p) const;

    int getWidth() const { return width_; }
    int getHeight() const { return height_; }
    int getLayers() const { return layers_; }

    void print(const std::vector<Point>& marked_points = {}) const;

private:
    int width_;
    int height_;
    int layers_;
    std::vector<std::vector<std::vector<int>>> data_;
};