#include "astar.h"
#include "emc_model.h"
#include <queue>
#include <unordered_map>
#include <unordered_set>
#include <algorithm>

AStar::AStar(const Grid* grid) : grid_(grid) {}
AStar::AStar(const Grid* grid, const AStarConfig& cfg) : grid_(grid), config_(cfg) {}

double AStar::heuristic(Point a, Point b) const {
    return static_cast<double>(a.manhattan2D(b));
}

double AStar::stepCost(Point from, Point to) const {
    double cost = 0.0;
    if (from.x == to.x && from.y == to.y && from.layer != to.layer) {
        cost = config_.via_cost;
    } else {
        cost = config_.planar_step_cost;
    }
    if (emc_) cost += config_.lambda2 * emc_->getGamma(to);
    if (hist_) cost += hist_->getPenalty(to);
    return cost;
}

PathResult AStar::findPath(Point start, Point goal, int net_id) {
    explored_.clear();
    if (!grid_->isInBounds(start) || !grid_->isInBounds(goal)) return PathResult();

    struct PQItem {
        double f;
        Point pos;
        bool operator>(const PQItem& o) const { return f > o.f; }
    };

    std::priority_queue<PQItem, std::vector<PQItem>, std::greater<PQItem>> open;
    std::unordered_map<Point, double, PointHash> g;
    std::unordered_map<Point, Point,  PointHash> came_from;
    std::unordered_set<Point, PointHash> closed;

    g[start] = 0.0;
    open.push({heuristic(start, goal), start});

    while (!open.empty()) {
        PQItem top = open.top(); open.pop();
        Point current = top.pos;

        if (closed.count(current)) continue;
        closed.insert(current);
        explored_.push_back(current);

        if (current == goal) {
            std::vector<Point> path;
            Point p = goal;
            while (p != start) {
                path.push_back(p);
                p = came_from[p];
            }
            path.push_back(start);
            std::reverse(path.begin(), path.end());
            return {path, true, g[goal], (int)explored_.size()};
        }

        for (Point n : grid_->getNeighbors(current, net_id)) {
            if (closed.count(n)) continue;
            double tg = g[current] + stepCost(current, n);
            auto it = g.find(n);
            if (it == g.end() || tg < it->second) {
                g[n] = tg;
                came_from[n] = current;
                open.push({tg + heuristic(n, goal), n});
            }
        }
    }
    return PathResult();
}