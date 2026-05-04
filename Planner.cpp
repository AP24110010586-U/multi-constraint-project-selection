// =============================================================================
// Planner.cpp — Implementation of the 2-D knapsack solver and helpers
// =============================================================================

#include "Planner.h"

#include <algorithm>
#include <chrono>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <sstream>
#include <stdexcept>
#include <vector>

namespace mcps {

// =============================================================================
// Constructor
// =============================================================================
Planner::Planner(int maxBudget, int maxTime)
    : maxBudget_(maxBudget), maxTime_(maxTime)
{
    if (maxBudget_ < 0) throw std::invalid_argument("maxBudget cannot be negative");
    if (maxTime_   < 0) throw std::invalid_argument("maxTime cannot be negative");
}

// =============================================================================
// Project management
// =============================================================================
void Planner::addProject(const Project& p) { projects_.push_back(p); }
void Planner::addProject(Project&& p)      { projects_.push_back(std::move(p)); }

void Planner::removeProject(std::size_t index) {
    if (index >= projects_.size())
        throw std::out_of_range("Project index out of range: " + std::to_string(index));
    projects_.erase(projects_.begin() + static_cast<std::ptrdiff_t>(index));
}

bool Planner::removeProjectByName(const std::string& name) {
    auto it = std::find_if(projects_.begin(), projects_.end(),
                           [&](const Project& p){ return p.name() == name; });
    if (it == projects_.end()) return false;
    projects_.erase(it);
    return true;
}

void Planner::clearProjects() { projects_.clear(); }

void Planner::setMaxBudget(int b) {
    if (b < 0) throw std::invalid_argument("maxBudget cannot be negative");
    maxBudget_ = b;
}
void Planner::setMaxTime(int t) {
    if (t < 0) throw std::invalid_argument("maxTime cannot be negative");
    maxTime_ = t;
}

// =============================================================================
// 2-D Knapsack DP solver
// =============================================================================
//
// dp[b][t] = best profit using a subset of items considered so far with
//            budget ≤ b AND time ≤ t.
//
// We keep a full 3-D traceback tensor sel[i][b][t] so that we can walk
// backwards to recover exactly which projects were selected.
//
// Iteration is done in REVERSE over (b, t) for each item — the classic
// 0/1 knapsack trick that prevents an item from being counted twice.
//
// =============================================================================
SolveResult Planner::solve() const {
    const int n = static_cast<int>(projects_.size());
    const int B = maxBudget_;
    const int T = maxTime_;

    // -------------------------------------------------------------------------
    // Allocate the DP table: (B+1) x (T+1), initialised to 0
    // -------------------------------------------------------------------------
    // Using a flat vector of size (B+1)*(T+1) for cache-friendliness.
    // Index helper:  dp_idx(b, t) = b*(T+1) + t
    // -------------------------------------------------------------------------
    auto idx = [&](int b, int t) -> int { return b * (T + 1) + t; };
    std::vector<int> dp((B + 1) * (T + 1), 0);

    // Traceback tensor: sel[i] is a flat (B+1)*(T+1) bool array.
    // sel[i][b][t] = true  ↔  project i was selected when solving (b, t).
    std::vector<std::vector<bool>> sel(
        n, std::vector<bool>((B + 1) * (T + 1), false));

    // -------------------------------------------------------------------------
    // Fill the DP table
    // -------------------------------------------------------------------------
    for (int i = 0; i < n; ++i) {
        const int c = projects_[i].cost();    // budget weight
        const int tau = projects_[i].time();  // time weight
        const int p = projects_[i].profit();  // value

        // Iterate in REVERSE to enforce 0/1 (each item at most once).
        for (int b = B; b >= c; --b) {
            for (int t = T; t >= tau; --t) {
                int withItem    = dp[idx(b - c, t - tau)] + p;
                int withoutItem = dp[idx(b, t)];
                if (withItem > withoutItem) {
                    dp[idx(b, t)] = withItem;
                    sel[i][idx(b, t)] = true;
                }
            }
        }
    }

    // -------------------------------------------------------------------------
    // Traceback: reconstruct selected projects
    // -------------------------------------------------------------------------
    SolveResult result;
    result.totalProfit = dp[idx(B, T)];

    int remB = B, remT = T;
    std::vector<bool> chosen(n, false);
    for (int i = n - 1; i >= 0; --i) {
        if (remB >= projects_[i].cost() &&
            remT >= projects_[i].time() &&
            sel[i][idx(remB, remT)])
        {
            chosen[i] = true;
            remB -= projects_[i].cost();
            remT -= projects_[i].time();
        }
    }

    for (int i = 0; i < n; ++i) {
        if (chosen[i]) {
            result.selected.push_back(projects_[i]);
            result.totalCost += projects_[i].cost();
            result.totalTime += projects_[i].time();
        } else {
            result.unselected.push_back(projects_[i]);
        }
    }

    return result;
}

// =============================================================================
// Brute-force solver — enumerate all 2^n subsets
// =============================================================================
NaiveResult Planner::bruteForce() const {
    const int n = static_cast<int>(projects_.size());

    if (n > 25) {
        std::cerr << "[bruteForce] Skipped: n=" << n
                  << " > 25 (would take too long).\n";
        return {};
    }

    auto t0 = std::chrono::high_resolution_clock::now();

    NaiveResult best;
    const long long subsets = 1LL << n;

    for (long long mask = 0; mask < subsets; ++mask) {
        int cost = 0, time = 0, profit = 0;
        for (int i = 0; i < n; ++i) {
            if (mask & (1LL << i)) {
                cost   += projects_[i].cost();
                time   += projects_[i].time();
                profit += projects_[i].profit();
            }
        }
        if (cost <= maxBudget_ && time <= maxTime_ && profit > best.totalProfit) {
            best.totalProfit = profit;
            best.selected.clear();
            for (int i = 0; i < n; ++i)
                if (mask & (1LL << i))
                    best.selected.push_back(projects_[i]);
        }
    }

    auto t1 = std::chrono::high_resolution_clock::now();
    best.elapsedMs =
        std::chrono::duration<double, std::milli>(t1 - t0).count();

    return best;
}

// =============================================================================
// Pretty-print helpers
// =============================================================================

// Horizontal rule helper
static std::string hr(int width, char ch = '-') {
    return std::string(width, ch);
}

void Planner::printProjectTable(std::ostream& os) const {
    os << "\n" << hr(54, '=') << "\n";
    os << "  PROJECT REGISTRY  (" << projects_.size() << " projects)\n";
    os << hr(54, '=') << "\n";
    os << std::left  << std::setw(5)  << "  #"
       << std::left  << std::setw(24) << "Name"
       << std::right << std::setw(8)  << "Cost"
       << std::right << std::setw(8)  << "Time"
       << std::right << std::setw(9)  << "Profit\n";
    os << hr(54, '-') << "\n";
    for (std::size_t i = 0; i < projects_.size(); ++i) {
        os << std::left  << std::setw(5)  << ("  " + std::to_string(i + 1))
           << projects_[i].summary() << "\n";
    }
    os << hr(54, '-') << "\n";
    os << "  Constraints:  Budget = " << maxBudget_
       << "  |  Time = " << maxTime_ << "\n";
    os << hr(54, '=') << "\n\n";
}

void Planner::printResult(const SolveResult& r, std::ostream& os) const {
    os << "\n" << hr(54, '=') << "\n";
    os << "  OPTIMAL SELECTION  (DP 2-D Knapsack)\n";
    os << hr(54, '=') << "\n";

    if (r.selected.empty()) {
        os << "  No projects fit within the given constraints.\n";
    } else {
        os << std::left  << std::setw(29) << "  Name"
           << std::right << std::setw(8)  << "Cost"
           << std::right << std::setw(8)  << "Time"
           << std::right << std::setw(9)  << "Profit\n";
        os << hr(54, '-') << "\n";
        for (const auto& p : r.selected) {
            os << "  " << p.summary() << "\n";
        }
        os << hr(54, '-') << "\n";
        os << std::left  << std::setw(29) << "  TOTAL"
           << std::right << std::setw(8)  << r.totalCost
           << std::right << std::setw(8)  << r.totalTime
           << std::right << std::setw(9)  << r.totalProfit << "\n";
    }

    os << "\n  Resource Usage:\n";
    os << "    Budget : " << r.totalCost << " / " << maxBudget_
       << "  (" << std::fixed << std::setprecision(1)
       << (maxBudget_ > 0 ? 100.0 * r.totalCost / maxBudget_ : 0.0)
       << "% used)\n";
    os << "    Time   : " << r.totalTime << " / " << maxTime_
       << "  (" << std::fixed << std::setprecision(1)
       << (maxTime_ > 0 ? 100.0 * r.totalTime / maxTime_ : 0.0)
       << "% used)\n";

    if (!r.unselected.empty()) {
        os << "\n  Projects NOT selected:\n";
        for (const auto& p : r.unselected)
            os << "    - " << p.name() << "\n";
    }

    os << hr(54, '=') << "\n\n";
}

void Planner::printComparison(const SolveResult& dp,
                               const NaiveResult& bf,
                               std::ostream& os) const
{
    os << "\n" << hr(54, '=') << "\n";
    os << "  APPROACH COMPARISON\n";
    os << hr(54, '=') << "\n";
    os << std::left  << std::setw(30) << "  Metric"
       << std::right << std::setw(10) << "DP"
       << std::right << std::setw(14) << "Brute Force\n";
    os << hr(54, '-') << "\n";
    os << std::left  << std::setw(30) << "  Total Profit"
       << std::right << std::setw(10) << dp.totalProfit
       << std::right << std::setw(14) << bf.totalProfit << "\n";
    os << std::left  << std::setw(30) << "  Projects selected"
       << std::right << std::setw(10) << dp.selected.size()
       << std::right << std::setw(14) << bf.selected.size() << "\n";
    os << std::left  << std::setw(30) << "  Brute-force time (ms)"
       << std::right << std::setw(10) << "-"
       << std::right << std::setw(14) << std::fixed
       << std::setprecision(3) << bf.elapsedMs << "\n";

    const char* verdict = (dp.totalProfit == bf.totalProfit)
                          ? "MATCH — DP result is optimal."
                          : "MISMATCH — investigate!";
    os << hr(54, '-') << "\n";
    os << "  Verdict: " << verdict << "\n";
    os << hr(54, '=') << "\n\n";
}

} // namespace mcps
