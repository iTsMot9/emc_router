#pragma once

#include <string>
#include <array>

struct RouterParams {
    double planar_step_cost = 1.0;
    double via_cost = 20.0;
    double lambda2 = 10.0;
    double lambda_L = 0.5;
    int    L_crit_cells = 20;

    double L_ref = 20.0;
    int    r_emc = 5;
    std::array<double, 5> k_c    = {0.35, 0.15, 0.08, 0.05, 0.02};
    std::array<double, 6> k_type = {1.0, 0.5, 0.1, 0.3, 0.05, 0.0};
    std::string calibration_mode = "manual";
    double gamma_max_threshold = 1.0;

    int    max_iterations = 5;
    int    max_ripups = 3;
    double edge_margin_mm = 0.5;
    double clearance_mm = 0.3;
    std::string sort_strategy = "mixed";

    int    num_threads = 2;
    int    num_zones = 2;
    int    halo_r = 5;
    double boundary_penalty = 5.0;

    double width_signal_mm = 0.25;
    double width_power_mm = 0.5;

    bool loadFromFile(const std::string& path, std::string& error);
};

struct CliOptions {
    std::string input_file;
    std::string output_file;
    std::string config_file;
    bool verbose = false;
    bool iterative = false;   // <-- НОВОЕ: --iterative

    bool   has_threads = false; int    threads = 0;
    bool   has_zones = false;   int    zones = 0;
    bool   has_lambda2 = false; double lambda2 = 0.0;
    bool   has_max_iter = false; int   max_iter = 0;
};

int parseCli(int argc, char** argv, CliOptions& opts, std::string& error);
void printHelp(const char* prog);