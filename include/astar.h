#pragma once

#include "types.h"
#include "grid.h"
#include <vector>

class EMCMap; 
class HistoryMap; // <--- ПРЕДВАРИТЕЛЬНОЕ ОБЪЯВЛЕНИЕ

struct PathResult {
    std::vector<Point> path;
    bool found = false;
    double total_cost = 0.0;
    int nodes_explored = 0;
};

struct AStarConfig {
    double planar_step_cost = 1.0;
    double via_cost = 20.0; 
    double lambda2 = 10.0; 
};

class AStar {
public:
    explicit AStar(const Grid* grid);
    AStar(const Grid* grid, const AStarConfig& cfg);
    
    PathResult findPath(Point start, Point goal, int net_id = -1);
    
    void setEMCMap(const EMCMap* emc) { emc_ = emc; }
    void setHistoryMap(const HistoryMap* hist) { hist_ = hist; }
    const std::vector<Point>& getExploredNodes() const { return explored_; }
    
    AStarConfig getConfig() const { return config_; }
    void setConfig(const AStarConfig& cfg) { config_ = cfg; }

private:
    const Grid* grid_;
    AStarConfig config_;
    const EMCMap* emc_ = nullptr;
    const HistoryMap* hist_ = nullptr;
    std::vector<Point> explored_;

    double heuristic(Point a, Point b) const;
    double stepCost(Point from, Point to) const;
};