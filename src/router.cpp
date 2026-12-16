#include "router.h"
#include <algorithm>
#include <set>
#include <cmath>
#include <iostream>
#include <limits>

static bool isLineClear(const Grid& grid, Point a, Point b, int net_id) {
    if (a.layer != b.layer) return false;
    int dx = std::abs(b.x - a.x), sx = a.x < b.x ? 1 : -1;
    int dy = -std::abs(b.y - a.y), sy = a.y < b.y ? 1 : -1;
    int err = dx + dy, e2;
    int x = a.x, y = a.y;
    while (true) {
        if (!grid.isPassable(Point(x, y, a.layer), net_id)) return false;
        if (x == b.x && y == b.y) break;
        e2 = 2 * err;
        if (e2 >= dy) { err += dy; x += sx; }
        if (e2 <= dx) { err += dx; y += sy; }
    }
    return true;
}

static void markSegmentAsObstacle(Grid& grid, Point a, Point b, const std::set<Point>& exempt, int net_id) {
    if (a.layer != b.layer) {
        int start_layer = std::min(a.layer, b.layer);
        int end_layer = std::max(a.layer, b.layer);
        for (int l = start_layer; l <= end_layer; ++l) {
            for (int dy2 = -1; dy2 <= 1; ++dy2) {
                for (int dx2 = -1; dx2 <= 1; ++dx2) {
                    Point cp(a.x + dx2, a.y + dy2, l);
                    if (grid.isInBounds(cp) && !exempt.count(cp)) grid.setObstacle(cp, net_id + 1);
                }
            }
        }
        return;
    }

    int dx = std::abs(b.x - a.x), sx = a.x < b.x ? 1 : -1;
    int dy = -std::abs(b.y - a.y), sy = a.y < b.y ? 1 : -1;
    int err = dx + dy, e2;
    int x = a.x, y = a.y;
    while (true) {
        Point p(x, y, a.layer);
        if (grid.isInBounds(p) && !exempt.count(p)) {
            grid.setObstacle(p, net_id + 1);
            for (int dy2 = -1; dy2 <= 1; ++dy2) {
                for (int dx2 = -1; dx2 <= 1; ++dx2) {
                    Point cp(x + dx2, y + dy2, a.layer);
                    if (grid.isInBounds(cp) && !exempt.count(cp)) grid.setObstacle(cp, net_id + 1);
                }
            }
        }
        if (x == b.x && y == b.y) break;
        e2 = 2 * err;
        if (e2 >= dy) { err += dy; x += sx; }
        if (e2 <= dx) { err += dx; y += sy; }
    }
}

static std::vector<Point> get45Path(const Grid& grid, Point a, Point b, int net_id) {
    std::vector<Point> res;
    int dx = std::abs(b.x - a.x);
    int dy = std::abs(b.y - a.y);
    int sx = (b.x > a.x) ? 1 : -1;
    int sy = (b.y > a.y) ? 1 : -1;

    if (dx == dy || dx == 0 || dy == 0) {
        if (isLineClear(grid, a, b, net_id)) res.push_back(b);
        return res;
    }

    int min_d = std::min(dx, dy);
    Point mid1(a.x + sx * min_d, a.y + sy * min_d, a.layer);
    if (isLineClear(grid, a, mid1, net_id) && isLineClear(grid, mid1, b, net_id)) {
        res.push_back(mid1);
        res.push_back(b);
        return res;
    }

    Point mid2(a.x + sx * (dx - min_d), a.y + sy * (dy - min_d), a.layer);
    if (isLineClear(grid, a, mid2, net_id) && isLineClear(grid, mid2, b, net_id)) {
        res.push_back(mid2);
        res.push_back(b);
        return res;
    }
    return res;
}

static std::vector<Point> smoothPath(const Grid& grid, const std::vector<Point>& path, int net_id) {
    if (path.size() <= 2) return path;
    std::vector<Point> smoothed;
    smoothed.push_back(path[0]);
    int i = 0;
    while (i < (int)path.size() - 1) {
        int farthest = -1;
        for (int j = (int)path.size() - 1; j > i; --j) {
            if (path[i].layer != path[j].layer) continue;
            if (!get45Path(grid, path[i], path[j], net_id).empty()) {
                farthest = j;
                break;
            }
        }
        if (farthest != -1) {
            std::vector<Point> seg = get45Path(grid, path[i], path[farthest], net_id);
            for (Point p : seg) smoothed.push_back(p);
            i = farthest;
        } else {
            smoothed.push_back(path[i + 1]);
            i++;
        }
    }
    return smoothed;
}

Router::Router(Grid& grid, NetManager& nm, AStar& astar, EMCMap* emc)
    : grid_(grid), nm_(nm), astar_(astar), emc_(emc) {}

RouteResult Router::routeNet(int net_id) {
    RouteResult result;
    result.net_id = net_id;
    const Net* net = nm_.findNet(net_id);
    if (!net || net->pins.size() < 2) return result;

    Grid backup = grid_;
    std::vector<Point> ordered_pins = net->pins;

    // --- MST (алгоритм Прима) ---
    std::vector<std::pair<int, int>> edges;
    if (ordered_pins.size() > 2) {
        int n = ordered_pins.size();
        std::vector<double> min_dist(n, std::numeric_limits<double>::max());
        std::vector<int> best_parent(n, -1);
        std::vector<bool> visited(n, false);
        min_dist[0] = 0;

        for (int i = 0; i < n; ++i) {
            int u = -1;
            for (int j = 0; j < n; ++j) {
                if (!visited[j] && (u == -1 || min_dist[j] < min_dist[u])) u = j;
            }
            if (u == -1) break;
            visited[u] = true;
            if (best_parent[u] != -1) edges.push_back({best_parent[u], u});

            for (int v = 0; v < n; ++v) {
                if (!visited[v]) {
                    double dist = ordered_pins[u].manhattan2D(ordered_pins[v]);
                    if (dist < min_dist[v]) { min_dist[v] = dist; best_parent[v] = u; }
                }
            }
        }
    } else {
        edges.push_back({0, 1});
    }

    std::vector<Point> cleared_cells;
    std::set<Point> pin_set(ordered_pins.begin(), ordered_pins.end());

    for (const Point& p : net->clear_cells) {
        if (grid_.isInBounds(p) && !grid_.isPassable(p)) {
            cleared_cells.push_back(p);
            grid_.clearObstacle(p);
        }
    }

    std::vector<Point> full_path;
    double total = 0.0;
    bool success = true;
    std::vector<Point> explored;

    for (const auto& edge : edges) {
        Point start_p = ordered_pins[edge.first];
        Point end_p = ordered_pins[edge.second];

        PathResult pr = astar_.findPath(start_p, end_p, net->id);
        if (!pr.found) {
            // E4: сохраняем explored-ячейки для HistoryMap
            const auto& ex = astar_.getExploredNodes();
            explored.insert(explored.end(), ex.begin(), ex.end());
            success = false;
            break;
        }

        total += pr.total_cost;
        std::vector<Point> segment_path = smoothPath(grid_, pr.path, net->id);
        if (full_path.empty()) full_path = segment_path;
        else full_path.insert(full_path.end(), segment_path.begin() + 1, segment_path.end());
    }

    if (!success) {
        grid_ = backup;
        result.explored = std::move(explored);
        return result;
    }

    for (const Point& p : cleared_cells) grid_.setObstacle(p, -1);

    nm_.commitRoute(net_id, full_path);

    for (size_t i = 0; i + 1 < full_path.size(); ++i) {
        markSegmentAsObstacle(grid_, full_path[i], full_path[i + 1], pin_set, net->id);
        if (emc_) {
            Segment seg(full_path[i], full_path[i + 1], net_id);
            double w_cells = net->width_mm / nm_.grid_step_mm;  // E6: реальный шаг сетки
            emc_->addSegment(seg, w_cells, net->net_class);      // E2: класс цепи
        }
    }

    result.success = true;
    result.path = std::move(full_path);
    result.cost = total;
    return result;
}

std::vector<RouteResult> Router::routeAll() {
    std::vector<const Net*> sorted;
    for (const auto& n : nm_.getNets()) sorted.push_back(&n);
    std::sort(sorted.begin(), sorted.end(),
              [](const Net* a, const Net* b) { return a->priority > b->priority; });

    std::vector<RouteResult> results;
    results.reserve(sorted.size());
    for (const Net* n : sorted) results.push_back(routeNet(n->id));
    return results;
}

std::vector<RouteResult> Router::routeIterative(int max_iterations, const RouterParams& params) {
    Grid base_grid = grid_;
    HistoryMap history(grid_.getWidth(), grid_.getHeight(), grid_.getLayers());
    astar_.setHistoryMap(&history);

    std::vector<RouteResult> best_results;
    int best_fails = 999999;
    double best_gamma = 1e9;
    double best_len = 1e18;

    AStarConfig base_cfg = astar_.getConfig();
    double lambda2 = base_cfg.lambda2;

    for (int iter = 1; iter <= max_iterations; ++iter) {
        std::cout << "  [Iteration " << iter << "] (lambda2=" << lambda2 << ") ";

        grid_ = base_grid;
        if (emc_) emc_->reset();
        nm_.clearRoutes();
        history.decay(0.8);

        auto results = routeAll();

        int fails = 0;
        for (const auto& r : results) if (!r.success) fails++;
        double gamma_max = emc_ ? emc_->getMaxGamma() : 0.0;
        double total_len = 0.0;
        for (const auto& r : results) total_len += r.cost;

        std::cout << "routed " << (results.size() - fails) << "/" << results.size()
                  << " gamma_max=" << gamma_max
                  << " len=" << total_len << "\n";

        // Update best (лексикографически: fails -> gamma -> length)
        bool better = false;
        if (fails < best_fails) better = true;
        else if (fails == best_fails && gamma_max < best_gamma) better = true;
        else if (fails == best_fails && gamma_max == best_gamma && total_len < best_len) better = true;

        if (better) {
            best_fails = fails;
            best_gamma = gamma_max;
            best_len = total_len;
            best_results = results;
        }

        // Критерий сходимости
        if (fails == 0 && gamma_max < params.gamma_max_threshold) {
            std::cout << "  Converged.\n";
            break;
        }

        // E4: штрафуем explored-ячейки упавших цепей
        for (const auto& r : results) {
            if (!r.success) {
                for (const Point& p : r.explored) {
                    history.addPenalty(p, 0.5);
                }
            }
        }

        // E5: калибровка lambda2
        if (params.calibration_mode == "auto") {
            if (fails > 0) lambda2 *= 1.3;
            else if (gamma_max > params.gamma_max_threshold) lambda2 *= 1.2;
            else if (gamma_max < params.gamma_max_threshold * 0.5) lambda2 *= 0.9;
        } else {
            // manual: повышаем только при неудаче
            if (fails > 0) lambda2 *= 1.5;
        }

        AStarConfig new_cfg = base_cfg;
        new_cfg.lambda2 = lambda2;
        astar_.setConfig(new_cfg);
    }

    return best_results;
}