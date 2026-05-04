#pragma once
// =============================================================================
// Planner.h — Core engine: project registry + 2-D knapsack DP solver
// =============================================================================
//
// DP STATE
// --------
//   dp[b][t]  =  maximum total profit achievable using any subset of the
//                projects considered so far, subject to:
//                  • total cost   ≤ b   (budget constraint)
//                  • total time   ≤ t   (time constraint)
//
//   After processing all n projects the answer is dp[maxBudget][maxTime].
//
// TRANSITION LOGIC
// ----------------
//   For each project i (cost=c, time=τ, profit=p) and each (b, t) in
//   reverse order (to ensure each project is counted at most once):
//
//     if b >= c  AND  t >= τ:
//       dp[b][t] = max( dp[b][t],            ← skip project i
//                       dp[b-c][t-τ] + p )   ← include project i
//
// TRACEBACK
// ---------
//   A separate boolean tensor  sel[i][b][t]  records whether project i was
//   included when computing dp[b][t].  Walking it backwards from (n, B, T)
//   recovers the exact subset.
//
// COMPLEXITY
// ----------
//   Let n = number of projects, B = maxBudget, T = maxTime.
//   • Time  : O(n · B · T)
//   • Space : O(n · B · T)  for the traceback table
//             O(B · T)      for the rolling dp table alone
//
// =============================================================================

#include "Project.h"
#include <vector>
#include <string>
#include <optional>

namespace mcps {

// ---------------------------------------------------------------------------
// Result container returned by solve()
// ---------------------------------------------------------------------------
struct SolveResult {
    int                  totalProfit  = 0;
    int                  totalCost    = 0;
    int                  totalTime    = 0;
    std::vector<Project> selected;          // chosen projects
    std::vector<Project> unselected;        // rejected projects
};

// ---------------------------------------------------------------------------
// NaiveResult returned by bruteForce() — exponential, demo purposes only
// ---------------------------------------------------------------------------
struct NaiveResult {
    int                  totalProfit = 0;
    std::vector<Project> selected;
    double               elapsedMs   = 0.0;  // wall-clock time
};

// ---------------------------------------------------------------------------
// Planner — manages the project list and runs solvers
// ---------------------------------------------------------------------------
class Planner {
public:
    // -------------------------------------------------------------------------
    // Constructor — set global constraints
    // -------------------------------------------------------------------------
    explicit Planner(int maxBudget, int maxTime);

    // -------------------------------------------------------------------------
    // Project management
    // -------------------------------------------------------------------------
    void addProject(const Project& p);
    void addProject(Project&& p);

    // Remove by 0-based index. Throws std::out_of_range on bad index.
    void removeProject(std::size_t index);

    // Remove by name (first match). Returns true if found and removed.
    bool removeProjectByName(const std::string& name);

    void clearProjects();

    const std::vector<Project>& projects() const noexcept { return projects_; }
    std::size_t                 size()     const noexcept { return projects_.size(); }

    // -------------------------------------------------------------------------
    // Constraint accessors / mutators
    // -------------------------------------------------------------------------
    int maxBudget() const noexcept { return maxBudget_; }
    int maxTime()   const noexcept { return maxTime_;   }
    void setMaxBudget(int b);
    void setMaxTime(int t);

    // -------------------------------------------------------------------------
    // Solvers
    // -------------------------------------------------------------------------

    // 2-D knapsack DP  — O(n · B · T)
    SolveResult solve() const;

    // Brute-force enumeration — O(2^n · n), for comparison / validation
    // Only feasible for small n (≤ ~20).  Returns empty result if n > 25.
    NaiveResult bruteForce() const;

    // -------------------------------------------------------------------------
    // Pretty-print helpers
    // -------------------------------------------------------------------------
    void printProjectTable(std::ostream& os) const;
    void printResult(const SolveResult& r, std::ostream& os) const;
    void printComparison(const SolveResult& dp,
                         const NaiveResult& bf,
                         std::ostream& os) const;

private:
    std::vector<Project> projects_;
    int                  maxBudget_;
    int                  maxTime_;
};

} // namespace mcps
