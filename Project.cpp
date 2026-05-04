// =============================================================================
// Project.cpp — Implementation of Project helper methods
// =============================================================================

#include "Project.h"
#include <sstream>
#include <iomanip>

namespace mcps {

std::string Project::summary() const {
    std::ostringstream oss;
    oss << std::left  << std::setw(24) << name_
        << std::right << std::setw(8)  << cost_
        << std::setw(8)  << time_
        << std::setw(10) << profit_;
    return oss.str();
}

} // namespace mcps
