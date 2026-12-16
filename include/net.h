#pragma once

#include "types.h"
#include <vector>
#include <string>

class NetManager {
public:
    double grid_step_mm = 0.25;   // <-- НОВОЕ: шаг сетки в мм (для перевода width_mm -> cells)

    void addNet(const Net& net);
    const std::vector<Net>& getNets() const { return nets_; }
    const Net* findNet(int id) const;

    void commitRoute(int net_id, const std::vector<Point>& path);
    const std::vector<Segment>& getSegments() const { return segments_; }
    void clearRoutes() { segments_.clear(); }

    static std::vector<Segment> pathToSegments(const std::vector<Point>& path, int net_id);

    double totalWireLength() const;
    void clear();

private:
    std::vector<Net> nets_;
    std::vector<Segment> segments_;
};