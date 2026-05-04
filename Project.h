#pragma once
// =============================================================================
// Project.h — Defines the Project data model
// =============================================================================
// Each project carries three key attributes:
//   • cost   — budget units consumed if the project is selected
//   • time   — time units consumed if the project is selected
//   • profit — value/impact gained if the project is selected
//
// These three values feed directly into the 2-D knapsack DP formulation.
// =============================================================================

#include <string>
#include <stdexcept>

namespace mcps {

class Project {
public:
    // -------------------------------------------------------------------------
    // Construction
    // -------------------------------------------------------------------------
    Project(std::string name, int cost, int time, int profit)
        : name_(std::move(name)), cost_(cost), time_(time), profit_(profit)
    {
        if (cost_ < 0)
            throw std::invalid_argument("Cost cannot be negative: " + name_);
        if (time_ < 0)
            throw std::invalid_argument("Time cannot be negative: " + name_);
        if (profit_ < 0)
            throw std::invalid_argument("Profit cannot be negative: " + name_);
    }

    // -------------------------------------------------------------------------
    // Accessors (read-only)
    // -------------------------------------------------------------------------
    const std::string& name()   const noexcept { return name_;   }
    int                cost()   const noexcept { return cost_;   }
    int                time()   const noexcept { return time_;   }
    int                profit() const noexcept { return profit_; }

    // -------------------------------------------------------------------------
    // Mutators — allow editing attributes after insertion
    // -------------------------------------------------------------------------
    void setCost(int c) {
        if (c < 0) throw std::invalid_argument("Cost cannot be negative");
        cost_ = c;
    }
    void setTime(int t) {
        if (t < 0) throw std::invalid_argument("Time cannot be negative");
        time_ = t;
    }
    void setProfit(int p) {
        if (p < 0) throw std::invalid_argument("Profit cannot be negative");
        profit_ = p;
    }

    // -------------------------------------------------------------------------
    // Display helpers
    // -------------------------------------------------------------------------
    // Returns a compact single-line summary, useful for table rows.
    std::string summary() const;

private:
    std::string name_;
    int         cost_;
    int         time_;
    int         profit_;
};

} // namespace mcps
