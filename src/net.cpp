#include "net.h"
#include <algorithm>
#include <stdexcept>

void NetManager::addNet(const Net& net) {
    if (net.id < 0) throw std::invalid_argument("Net id must be >= 0");
    nets_.push_back(net);
}

const Net* NetManager::findNet(int id) const {
    for (const auto& n : nets_) if (n.id == id) return &n;
    return nullptr;
}

std::vector<Segment> NetManager::pathToSegments(const std::vector<Point>& path, int net_id) {
    std::vector<Segment> segs;
    if (path.size() < 2) return segs;

    size_t start = 0;
    for (size_t i = 1; i < path.size(); ++i) {
        bool break_here = (i + 1 >= path.size());
        if (!break_here) {
            Direction d1 = directionFromTo(path[i-1], path[i]);
            Direction d2 = directionFromTo(path[i],   path[i+1]);
            break_here = (d1 != d2);
        }
        if (break_here) {
            segs.emplace_back(path[start], path[i], net_id);
            start = i;
        }
    }
    return segs;
}

void NetManager::commitRoute(int net_id, const std::vector<Point>& path) {
    auto segs = pathToSegments(path, net_id);
    segments_.insert(segments_.end(), segs.begin(), segs.end());
}

double NetManager::totalWireLength() const {
    double t = 0;
    for (const auto& s : segments_) t += s.length();
    return t;
}

void NetManager::clear() { nets_.clear(); segments_.clear(); }