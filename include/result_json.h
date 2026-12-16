#pragma once

#include "router.h"
#include "net.h"
#include "grid.h"
#include <string>
#include <vector>

namespace ResultJSON {
    void write(const std::string& filename,
               const Grid& grid,
               const NetManager& nm,
               const std::vector<RouteResult>& results,
               double runtime_ms = 0.0);
}