#pragma once

#include "grid.h"
#include "astar.h"
#include "net.h"
#include "router.h"
#include "emc_model.h"
#include <vector>
#include <future>
#include <mutex> // <--- ДОБАВЛЕНО

class ParallelRouter {
public:
    ParallelRouter(Grid& grid, NetManager& nm, AStar& astar, EMCMap* emc);

    std::vector<RouteResult> routeParallel(int num_threads = 2);

private:
    Grid& grid_;
    NetManager& nm_;
    AStar& astar_;
    EMCMap* emc_;
    std::mutex mtx_; // <--- ДОБАВЛЕНО: защита общих данных
};