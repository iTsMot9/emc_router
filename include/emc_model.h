#pragma once
#include "types.h"
#include <vector>
#include <array>
#include <cmath>
#include <algorithm>

// Хелпер: коэффициент k_type по двум классам цепей.
// Таблица: [HF-HF, HF-LF, HF-PWR, LF-LF, LF-PWR, PWR-PWR]
inline double kTypeCoeff(NetClass a, NetClass b, const std::array<double, 6>& table) {
    int i = static_cast<int>(a);
    int j = static_cast<int>(b);
    static const int index[3][3] = {
        {0, 1, 2},
        {1, 3, 4},
        {2, 4, 5}
    };
    return table[index[i][j]];
}

struct EMCConfig {
    double L_ref = 20.0;
    int r_emc = 5;
    std::array<double, 5> k_c    = {0.35, 0.15, 0.08, 0.05, 0.02};
    std::array<double, 6> k_type = {1.0, 0.5, 0.1, 0.3, 0.05, 0.0};

    double get_k_c(double s_over_w) const {
        if (s_over_w <= 1.0) return k_c[0];
        if (s_over_w <= 2.0) return k_c[1];
        if (s_over_w <= 3.0) return k_c[2];
        if (s_over_w <= 4.0) return k_c[3];
        return k_c[4];
    }
};

struct PlacedSegment {
    Point p1, p2;
    int layer;
    int net_id;
    double w_cells;
    NetClass net_class;   // <-- НОВОЕ
    int dir_sign;         // <-- НОВОЕ: +1/-1 (0 для via)
};

class EMCMap {
public:
    EMCMap(int w, int h, int l);

    void setConfig(const EMCConfig& cfg) { cfg_ = cfg; }
    const EMCConfig& getConfig() const { return cfg_; }

    void addSegment(const Segment& seg, double w_cells, NetClass net_class);
    double getGamma(Point p) const;
    double getMaxGamma() const;
    void reset();

private:
    int w_, h_, l_;
    EMCConfig cfg_;
    std::vector<double> gamma_;
    std::vector<PlacedSegment> placed_segments_;
    int idx(int x, int y, int layer) const { return (layer * h_ + y) * w_ + x; }
};

class HistoryMap {
public:
    HistoryMap(int w, int h, int l);
    void addPenalty(Point p, double val);
    double getPenalty(Point p) const;
    void decay(double factor);
    void reset();

private:
    int w_, h_, l_;
    std::vector<double> history_;
    int idx(int x, int y, int layer) const { return (layer * h_ + y) * w_ + x; }
};