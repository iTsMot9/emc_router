#include "result_json.h"
#include <fstream>
#include <iomanip>
#include <stdexcept>

namespace ResultJSON {

static std::string esc(const std::string& s) {
    std::string out;
    out.reserve(s.size());
    for (char c : s) {
        if (c == '"' || c == '\\') out += '\\';
        out += c;
    }
    return out;
}

void write(const std::string& filename,
           const Grid& grid,
           const NetManager& nm,
           const std::vector<RouteResult>& results,
           double runtime_ms)
{
    std::ofstream f(filename);
    if (!f) throw std::runtime_error("Cannot write " + filename);
    f << std::fixed << std::setprecision(4);

    f << "{\n";
    f << "  \"board\": {\"width\": " << grid.getWidth()
      << ", \"height\": " << grid.getHeight()
      << ", \"layers\": " << grid.getLayers() << "},\n";

    f << "  \"nets\": [\n";
    const auto& nets = nm.getNets();
    for (size_t i = 0; i < nets.size(); ++i) {
        const Net& n = nets[i];
        f << "    {\"id\": " << n.id << ", \"name\": \"" << esc(n.name)
          << "\", \"priority\": " << n.priority << ",\n      \"pins\": [";
        for (size_t j = 0; j < n.pins.size(); ++j) {
            if (j) f << ", ";
            f << "[" << n.pins[j].x << "," << n.pins[j].y << "," << n.pins[j].layer << "]";
        }
        f << "],\n";

        const RouteResult* rr = nullptr;
        for (const auto& r : results) if (r.net_id == n.id) { rr = &r; break; }

        f << "      \"width_mm\": " << n.width_mm << ",\n";

        if (rr && rr->success) {
            f << "      \"routed\": true,\n";
            f << "      \"path_length\": " << rr->path.size() << ",\n";
            f << "      \"cost\": " << rr->cost << ",\n";
            f << "      \"path\": [";
            for (size_t j = 0; j < rr->path.size(); ++j) {
                if (j) f << ", ";
                f << "[" << rr->path[j].x << "," << rr->path[j].y << ","
                  << rr->path[j].layer << "]";
            }
            f << "]\n";
        } else {
            f << "      \"routed\": false\n";
        }
        f << "    }" << (i + 1 < nets.size() ? "," : "") << "\n";
    }
    f << "  ],\n";

    f << "  \"segments\": [\n";
    const auto& segs = nm.getSegments();
    for (size_t i = 0; i < segs.size(); ++i) {
        const Segment& s = segs[i];
        f << "    {\"net_id\": " << s.net_id
          << ", \"p1\": [" << s.p1.x << "," << s.p1.y << "," << s.p1.layer << "]"
          << ", \"p2\": [" << s.p2.x << "," << s.p2.y << "," << s.p2.layer << "]"
          << ", \"is_via\": " << (s.is_via() ? "true" : "false") << "}"
          << (i + 1 < segs.size() ? "," : "") << "\n";
    }
    f << "  ],\n";

    int ok = 0, fail = 0;
    for (const auto& r : results) (r.success ? ok : fail)++;

    f << "  \"metrics\": {\n";
    f << "    \"nets_total\": " << results.size() << ",\n";
    f << "    \"nets_routed\": " << ok << ",\n";
    f << "    \"nets_failed\": " << fail << ",\n";
    f << "    \"total_wire_length\": " << nm.totalWireLength() << ",\n";
    f << "    \"runtime_ms\": " << runtime_ms << "\n";
    f << "  }\n";
    f << "}\n";
}

}  // namespace ResultJSON