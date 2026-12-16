#include <iostream>
#include <chrono>
#include <fstream>
#include <string>
#include <nlohmann/json.hpp>

#include "types.h"
#include "grid.h"
#include "astar.h"
#include "net.h"
#include "router.h"
#include "parallel_router.h"
#include "result_json.h"
#include "emc_model.h"
#include "config.h"

using json = nlohmann::json;

int main(int argc, char** argv) {
    CliOptions cli;
    std::string error;
    int rc = parseCli(argc, argv, cli, error);
    if (rc == 2) { printHelp(argv[0]); return 0; }
    if (rc != 0) { std::cerr << "CLI error: " << error << "\n"; return 1; }

    std::string input_file  = "data/router/router_input.json";
    std::string output_file = "data/router/output.result.json";
    std::string config_file = "data/emc_config.json";
    if (!cli.input_file.empty())  input_file  = cli.input_file;
    if (!cli.output_file.empty()) output_file = cli.output_file;
    if (!cli.config_file.empty()) config_file = cli.config_file;

    RouterParams params;
    std::string cfg_err;
    if (params.loadFromFile(config_file, cfg_err)) {
        std::cout << "Loaded config: " << config_file << "\n";
    } else if (!cfg_err.empty()) {
        std::cerr << "Config error: " << cfg_err << "\n";
        return 1;
    } else if (cli.verbose) {
        std::cout << "Config not found (" << config_file << "), using defaults.\n";
    }

    if (cli.has_threads)  params.num_threads    = cli.threads;
    if (cli.has_zones)    params.num_zones      = cli.zones;
    if (cli.has_lambda2)  params.lambda2        = cli.lambda2;
    if (cli.has_max_iter) params.max_iterations = cli.max_iter;

    std::ifstream f(input_file);
    if (!f) { std::cerr << "Error: cannot open " << input_file << "\n"; return 1; }
    json j; f >> j;

    int w = j["board"]["width"], h = j["board"]["height"], l = j["board"]["layers"];
    double grid_step_mm = j["board"].value("grid_step_mm", 0.25);

    Grid grid(w, h, l);
    for (const auto& obs : j["obstacles"]) {
        Point p(obs[0], obs[1], obs[2]);
        if (grid.isInBounds(p)) grid.setObstacle(p, -1);
    }

    // E2/E6: EMCConfig из RouterParams
    EMCConfig emc_cfg;
    emc_cfg.L_ref  = params.L_ref;
    emc_cfg.r_emc  = params.r_emc;
    emc_cfg.k_c    = params.k_c;
    emc_cfg.k_type = params.k_type;

    EMCMap emc_map(w, h, l);
    emc_map.setConfig(emc_cfg);

    AStarConfig acfg;
    acfg.planar_step_cost = params.planar_step_cost;
    acfg.via_cost         = params.via_cost;
    acfg.lambda2          = params.lambda2;

    AStar astar(&grid, acfg);
    astar.setEMCMap(&emc_map);

    NetManager nm;
    nm.grid_step_mm = grid_step_mm;   // <-- НОВОЕ

    for (const auto& jnet : j["nets"]) {
        Net n;
        n.id = jnet["id"];
        n.name = jnet["name"];
        n.priority = jnet["priority"];
        n.width_mm = jnet.value("width_mm", params.width_signal_mm);

        // E2: класс цепи из JSON
        if (jnet.contains("net_class") && jnet["net_class"].is_string()) {
            std::string cs = jnet["net_class"];
            if (cs == "HF")       n.net_class = NetClass::HF;
            else if (cs == "PWR") n.net_class = NetClass::PWR;
            else                  n.net_class = NetClass::LF;
        }

        for (const auto& jpin : jnet["pins"])
            n.pins.emplace_back(jpin[0], jpin[1], jpin[2]);
        if (jnet.contains("clear_cells"))
            for (const auto& jc : jnet["clear_cells"])
                n.clear_cells.emplace_back(jc[0], jc[1], jc[2]);

        nm.addNet(n);
    }

    if (cli.verbose) {
        std::cout << "Params: lambda2=" << params.lambda2
                  << " via_cost=" << params.via_cost
                  << " threads=" << params.num_threads
                  << " zones=" << params.num_zones
                  << " max_iter=" << params.max_iterations
                  << " mode=" << (cli.iterative ? "iterative" : "parallel")
                  << "\n";
    }

    auto t0 = std::chrono::high_resolution_clock::now();

    std::vector<RouteResult> results;
    if (cli.iterative) {
        Router router(grid, nm, astar, &emc_map);
        results = router.routeIterative(params.max_iterations, params);
    } else {
        ParallelRouter p_router(grid, nm, astar, &emc_map);
        results = p_router.routeParallel(params.num_threads);
    }

    auto t1 = std::chrono::high_resolution_clock::now();
    double ms = std::chrono::duration<double, std::milli>(t1 - t0).count();

    int ok = 0, fail = 0;
    for (const auto& r : results) {
        if (r.success) ok++; else fail++;
        std::cout << "  Net " << r.net_id << " ("
                  << nm.findNet(r.net_id)->name << "): "
                  << (r.success ? "OK" : "FAIL")
                  << "  len=" << r.path.size() << "\n";
    }

    std::cout << "\nTotal Success: " << ok << " / " << results.size() << "\n";
    std::cout << "Runtime: " << ms << " ms\n";

    ResultJSON::write(output_file, grid, nm, results, ms);
    std::cout << "Saved: " << output_file << "\n";

    return 0;
}