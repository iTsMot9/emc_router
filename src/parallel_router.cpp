#include "parallel_router.h"
#include <iostream>
#include <algorithm>
#include <chrono>

ParallelRouter::ParallelRouter(Grid& grid, NetManager& nm, AStar& astar, EMCMap* emc)
    : grid_(grid), nm_(nm), astar_(astar), emc_(emc) {}

static bool isNetInZone(const Net* net, int x_min, int x_max) {
    if (net->pins.empty()) return false;
    for (const Point& p : net->pins) {
        if (p.x < x_min || p.x > x_max) return false;
    }
    return true;
}

std::vector<RouteResult> ParallelRouter::routeParallel(int num_threads) {
    std::cout << "=== Parallel Router Starting ===\n";
    
    int w = grid_.getWidth();
    int mid_x = w / 2;

    std::vector<const Net*> left_nets;
    std::vector<const Net*> right_nets;
    std::vector<const Net*> cross_nets;

    for (const auto& n : nm_.getNets()) {
        if (isNetInZone(&n, 0, mid_x)) left_nets.push_back(&n);
        else if (isNetInZone(&n, mid_x + 1, w - 1)) right_nets.push_back(&n);
        else cross_nets.push_back(&n);
    }

    std::cout << "  Left zone nets  : " << left_nets.size() << "\n";
    std::cout << "  Right zone nets : " << right_nets.size() << "\n";
    std::cout << "  Crossing nets   : " << cross_nets.size() << "\n";

    std::vector<RouteResult> final_results;
    
    // Лямбда-функция для трассировки группы цепей
    auto routeGroup = [this](const std::vector<const Net*>& nets) {
        std::vector<RouteResult> res;
        Router local_router(grid_, nm_, astar_, emc_);
        for (const Net* n : nets) {
            // ИСПРАВЛЕНИЕ: Блокируем общие данные, чтобы избежать падения
            std::lock_guard<std::mutex> lock(mtx_);
            res.push_back(local_router.routeNet(n->id));
        }
        return res;
    };

    auto t_start = std::chrono::high_resolution_clock::now();
    
    auto fut_left = std::async(std::launch::async, routeGroup, std::ref(left_nets));
    auto fut_right = std::async(std::launch::async, routeGroup, std::ref(right_nets));

    auto res_left = fut_left.get();
    auto res_right = fut_right.get();

    final_results.insert(final_results.end(), res_left.begin(), res_left.end());
    final_results.insert(final_results.end(), res_right.begin(), res_right.end());

    std::cout << "  Routing crossing nets sequentially...\n";
    Router main_router(grid_, nm_, astar_, emc_);
    for (const Net* n : cross_nets) {
        final_results.push_back(main_router.routeNet(n->id));
    }

    auto t_end = std::chrono::high_resolution_clock::now();
    double ms = std::chrono::duration<double, std::milli>(t_end - t_start).count();
    std::cout << "=== Parallel Routing Finished in " << ms << " ms ===\n";

    return final_results;
}