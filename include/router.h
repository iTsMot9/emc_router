#pragma once

#include "grid.h"
#include "astar.h"
#include "net.h"
#include "emc_model.h"
#include "config.h"
#include <vector>

struct RouteResult {
    int net_id = -1;
    bool success = false;
    std::vector<Point> path;
    double cost = 0.0;
    std::vector<Point> explored;   // <-- НОВОЕ: explored-ячейки при неудаче
};

class Router {
public:
    Router(Grid& grid, NetManager& nm, AStar& astar, EMCMap* emc = nullptr);

    std::vector<RouteResult> routeAll();
    std::vector<RouteResult> routeIterative(int max_iterations, const RouterParams& params); // <-- новая сигнатура
    RouteResult routeNet(int net_id);

private:
    Grid& grid_;
    NetManager& nm_;
    AStar& astar_;
    EMCMap* emc_;
};