#include "config.h"

#include <fstream>
#include <iostream>
#include <vector>
#include <stdexcept>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

bool RouterParams::loadFromFile(const std::string& path, std::string& error) {
    error.clear();
    std::ifstream f(path);
    if (!f) return false;

    json j;
    try { f >> j; }
    catch (const std::exception& e) {
        error = std::string("JSON parse error: ") + e.what();
        return false;
    }

    try {
        auto getd = [&](const char* k, double& dst) { if (j.contains(k) && j[k].is_number()) dst = j[k].get<double>(); };
        auto geti = [&](const char* k, int& dst)    { if (j.contains(k) && j[k].is_number()) dst = j[k].get<int>(); };
        auto gets = [&](const char* k, std::string& dst) { if (j.contains(k) && j[k].is_string()) dst = j[k].get<std::string>(); };

        getd("planar_step_cost", planar_step_cost);
        getd("via_cost",         via_cost);
        getd("lambda2",          lambda2);
        getd("lambda_L",         lambda_L);
        geti("L_crit_cells",     L_crit_cells);

        getd("L_ref",            L_ref);
        geti("r_emc",            r_emc);
        gets("calibration_mode", calibration_mode);
        getd("gamma_max_threshold", gamma_max_threshold);

        geti("max_iterations",   max_iterations);
        geti("max_ripups",       max_ripups);
        getd("edge_margin_mm",   edge_margin_mm);
        getd("clearance_mm",     clearance_mm);
        gets("sort_strategy",    sort_strategy);

        geti("num_threads",      num_threads);
        geti("num_zones",        num_zones);
        geti("halo_r",           halo_r);
        getd("boundary_penalty", boundary_penalty);

        getd("width_signal_mm",  width_signal_mm);
        getd("width_power_mm",   width_power_mm);

        if (j.contains("k_c") && j["k_c"].is_array() && j["k_c"].size() == 5)
            for (int i = 0; i < 5; ++i) k_c[i] = j["k_c"][i].get<double>();
        if (j.contains("k_type") && j["k_type"].is_array() && j["k_type"].size() == 6)
            for (int i = 0; i < 6; ++i) k_type[i] = j["k_type"][i].get<double>();
    } catch (const std::exception& e) {
        error = std::string("Config field error: ") + e.what();
        return false;
    }

    if (lambda2 < 0.0)      { error = "lambda2 must be >= 0";        return false; }
    if (max_iterations < 1) { error = "max_iterations must be >= 1"; return false; }
    if (num_threads < 1)    { error = "num_threads must be >= 1";    return false; }
    if (num_zones < 1)      { error = "num_zones must be >= 1";      return false; }
    if (r_emc < 1)          { error = "r_emc must be >= 1";          return false; }
    if (L_ref <= 0.0)       { error = "L_ref must be > 0";           return false; }

    return true;
}

void printHelp(const char* prog) {
    std::cout <<
        "EMC Router v2.0\n"
        "\n"
        "Usage:\n"
        "  " << prog << " [options] [input.json [output.json]]\n"
        "\n"
        "Positional arguments:\n"
        "  input.json     Router input JSON  (default: data/router/router_input.json)\n"
        "  output.json    Router output JSON (default: data/router/output.result.json)\n"
        "\n"
        "Options:\n"
        "  --input <path>      Router input JSON\n"
        "  --output <path>     Router output JSON\n"
        "  --config <path>     JSON config file (default: data/emc_config.json)\n"
        "  --threads <N>       Parallel threads (default mode)\n"
        "  --zones <N>         Decomposition zones\n"
        "  --lambda2 <float>   EMC penalty weight\n"
        "  --max-iter <N>      Max iterations (only with --iterative)\n"
        "  --iterative         Use iterative router (single-threaded, with history)\n"
        "  --verbose, -v       Verbose output\n"
        "  --help, -h          Show this help\n"
        "\n"
        "Priority: CLI > config JSON > built-in defaults\n";
}

int parseCli(int argc, char** argv, CliOptions& opts, std::string& error) {
    std::vector<std::string> positional;

    for (int i = 1; i < argc; ++i) {
        std::string a = argv[i];

        auto need = [&](const char* opt) -> std::string {
            if (i + 1 >= argc) { error = std::string("Missing value for ") + opt; return ""; }
            return argv[++i];
        };

        if (a == "--help" || a == "-h") return 2;
        else if (a == "--verbose" || a == "-v") opts.verbose = true;
        else if (a == "--iterative") opts.iterative = true;
        else if (a == "--input")   { opts.input_file = need("--input"); if (error.size()) return 1; }
        else if (a == "--output")  { opts.output_file = need("--output"); if (error.size()) return 1; }
        else if (a == "--config")  { opts.config_file = need("--config"); if (error.size()) return 1; }
        else if (a == "--threads") { std::string v = need("--threads"); if (error.size()) return 1; try { opts.threads = std::stoi(v); opts.has_threads = true; } catch (...) { error = "--threads: invalid int"; return 1; } }
        else if (a == "--zones")   { std::string v = need("--zones");   if (error.size()) return 1; try { opts.zones = std::stoi(v); opts.has_zones = true; } catch (...) { error = "--zones: invalid int"; return 1; } }
        else if (a == "--lambda2") { std::string v = need("--lambda2"); if (error.size()) return 1; try { opts.lambda2 = std::stod(v); opts.has_lambda2 = true; } catch (...) { error = "--lambda2: invalid float"; return 1; } }
        else if (a == "--max-iter"){ std::string v = need("--max-iter"); if (error.size()) return 1; try { opts.max_iter = std::stoi(v); opts.has_max_iter = true; } catch (...) { error = "--max-iter: invalid int"; return 1; } }
        else if (a.size() > 0 && a[0] == '-') { error = "Unknown option: " + a; return 1; }
        else positional.push_back(a);
    }

    if (opts.input_file.empty() && !positional.empty()) { opts.input_file = positional[0]; positional.erase(positional.begin()); }
    if (opts.output_file.empty() && !positional.empty()) { opts.output_file = positional[0]; positional.erase(positional.begin()); }
    if (!positional.empty()) { error = "Unexpected positional argument: " + positional[0]; return 1; }

    return 0;
}