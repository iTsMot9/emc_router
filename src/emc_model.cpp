#include "emc_model.h"
#include <algorithm>
#include <cmath>

// ================= Геометрия сегмента =================
// type: 0=H, 1=V, 2=D+ (dx==dy), 3=D- (dx==-dy)
struct SegGeom {
    int type = -1;
    int c = 0;        // H: y; V: x; D+: y-x; D-: y+x
    int lo = 0, hi = 0; // интервал по первичной оси (x для H/D, y для V)
    int dir = 0;      // +1/-1 вдоль первичной оси
    int layer = 0;
    bool valid = false;
};

static SegGeom getSegGeom(const Point& p1, const Point& p2) {
    SegGeom g;
    int dx = p2.x - p1.x;
    int dy = p2.y - p1.y;
    if (dx == 0 && dy == 0) return g; // via / нулевой

    if (dy == 0 && dx != 0) {
        g.type = 0; g.c = p1.y; g.lo = std::min(p1.x, p2.x); g.hi = std::max(p1.x, p2.x);
        g.dir = (dx > 0) ? 1 : -1;
    } else if (dx == 0 && dy != 0) {
        g.type = 1; g.c = p1.x; g.lo = std::min(p1.y, p2.y); g.hi = std::max(p1.y, p2.y);
        g.dir = (dy > 0) ? 1 : -1;
    } else if (std::abs(dx) == std::abs(dy)) {
        g.type = (dx == dy) ? 2 : 3;
        g.lo = std::min(p1.x, p2.x); g.hi = std::max(p1.x, p2.x);
        g.dir = (dx > 0) ? 1 : -1;
        g.c = (g.type == 2) ? (p1.y - p1.x) : (p1.y + p1.x);
    } else {
        return g; // не 45/90 — пропускаем
    }
    g.layer = p1.layer;
    g.valid = true;
    return g;
}

// Точка на линии сегмента при заданной первичной координате t
static void pointOnLine(const SegGeom& g, int t, int& x, int& y) {
    if (g.type == 0) { x = t; y = g.c; }
    else if (g.type == 1) { y = t; x = g.c; }
    else if (g.type == 2) { x = t; y = t + g.c; }
    else { x = t; y = g.c - t; } // D-
}

// ================= EMCMap =================

EMCMap::EMCMap(int w, int h, int l) : w_(w), h_(h), l_(l) {
    gamma_.assign(w * h * l, 0.0);
}

double EMCMap::getGamma(Point p) const {
    if (p.x < 0 || p.x >= w_ || p.y < 0 || p.y >= h_ || p.layer < 0 || p.layer >= l_) return 0.0;
    return gamma_[idx(p.x, p.y, p.layer)];
}

double EMCMap::getMaxGamma() const {
    double m = 0.0;
    for (double v : gamma_) if (v > m) m = v;
    return m;
}

void EMCMap::addSegment(const Segment& seg, double w_cells, NetClass net_class) {
    SegGeom g = getSegGeom(seg.p1, seg.p2);
    if (!g.valid) {
        // via или некорректный — регистрируем, но штрафов не даём
        placed_segments_.push_back({seg.p1, seg.p2, seg.p1.layer, seg.net_id, w_cells, net_class, 0});
        return;
    }

    const int r_emc = cfg_.r_emc;

    for (const auto& placed : placed_segments_) {
        if (placed.net_id == seg.net_id) continue;
        if (placed.layer != seg.p1.layer) continue;

        SegGeom pg = getSegGeom(placed.p1, placed.p2);
        if (!pg.valid) continue;
        if (pg.type != g.type) continue; // параллельны только при совпадении типа

        // Расстояние между параллельными линиями
        double s_cells = 0.0;
        if (g.type == 0 || g.type == 1) {
            s_cells = std::abs(g.c - pg.c);
        } else {
            s_cells = std::abs(g.c - pg.c) / std::sqrt(2.0);
        }
        if (s_cells <= 0.0 || s_cells > r_emc) continue;

        // Перекрытие по первичной оси
        int ov_lo = std::max(g.lo, pg.lo);
        int ov_hi = std::min(g.hi, pg.hi);
        if (ov_hi <= ov_lo) continue;

        double L_par_cells = (g.type <= 1)
            ? static_cast<double>(ov_hi - ov_lo)
            : static_cast<double>(ov_hi - ov_lo) * std::sqrt(2.0);

        double s_over_w = s_cells / w_cells;
        double kc = cfg_.get_k_c(s_over_w);
        double k_type = kTypeCoeff(net_class, placed.net_class, cfg_.k_type);

        // Взаимная индуктивность: противоположные направления -> x1.5
        double dir_factor = 1.0;
        if (g.dir != 0 && pg.dir != 0 && g.dir * pg.dir < 0) dir_factor = 1.5;

        double dE = kc * (L_par_cells / cfg_.L_ref) * k_type * dir_factor;

        // Размазываем dE вдоль нового сегмента в окрестности перекрытия
        for (int t = ov_lo - r_emc; t <= ov_hi + r_emc; ++t) {
            int px, py;
            pointOnLine(g, t, px, py);
            for (int dy = -r_emc; dy <= r_emc; ++dy) {
                for (int dx = -r_emc; dx <= r_emc; ++dx) {
                    if (dx*dx + dy*dy > r_emc*r_emc) continue;
                    int nx = px + dx, ny = py + dy;
                    if (nx >= 0 && nx < w_ && ny >= 0 && ny < h_)
                        gamma_[idx(nx, ny, g.layer)] += dE;
                }
            }
        }
    }

    // Регистрируем новый сегмент для будущих сравнений
    placed_segments_.push_back({seg.p1, seg.p2, seg.p1.layer, seg.net_id, w_cells, net_class, g.dir});
}

void EMCMap::reset() {
    std::fill(gamma_.begin(), gamma_.end(), 0.0);
    placed_segments_.clear();
}

// ================= HistoryMap =================

HistoryMap::HistoryMap(int w, int h, int l) : w_(w), h_(h), l_(l) {
    history_.assign(w * h * l, 0.0);
}

void HistoryMap::addPenalty(Point p, double val) {
    if (p.x >= 0 && p.x < w_ && p.y >= 0 && p.y < h_ && p.layer >= 0 && p.layer < l_)
        history_[idx(p.x, p.y, p.layer)] += val;
}

double HistoryMap::getPenalty(Point p) const {
    if (p.x >= 0 && p.x < w_ && p.y >= 0 && p.y < h_ && p.layer >= 0 && p.layer < l_)
        return history_[idx(p.x, p.y, p.layer)];
    return 0.0;
}

void HistoryMap::decay(double factor) {
    for (auto& val : history_) val *= factor;
}

void HistoryMap::reset() {
    std::fill(history_.begin(), history_.end(), 0.0);
}