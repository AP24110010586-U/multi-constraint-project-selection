// =============================================================================
// tests/test_main.cpp — Lightweight unit tests (no external framework)
// =============================================================================
// Run with:   ./mcps_tests
// All assertions print PASS / FAIL.  Exits with 0 on full success.
// =============================================================================

#include "../src/Project.h"
#include "../src/Planner.h"

#include <cassert>
#include <iostream>
#include <stdexcept>
#include <string>

using namespace mcps;

// ---------------------------------------------------------------------------
// Tiny test harness
// ---------------------------------------------------------------------------
static int  gTotal  = 0;
static int  gPassed = 0;
static bool gLastOk = true;

#define TEST_BEGIN(name)                                       \
    do {                                                       \
        ++gTotal;                                              \
        gLastOk = true;                                        \
        std::cout << "  " << (name) << " ... " << std::flush; \
    } while (0)

#define EXPECT_TRUE(expr)                                                \
    do {                                                                 \
        if (!(expr)) {                                                   \
            std::cerr << "\n    FAIL: " #expr " (line " << __LINE__ << ")\n"; \
            gLastOk = false;                                             \
        }                                                                \
    } while (0)

#define EXPECT_EQ(a, b)                                                       \
    do {                                                                       \
        if (!((a) == (b))) {                                                  \
            std::cerr << "\n    FAIL: " #a " == " #b                          \
                      << " -> " << (a) << " != " << (b)                       \
                      << "  (line " << __LINE__ << ")\n";                     \
            gLastOk = false;                                                  \
        }                                                                     \
    } while (0)

#define TEST_END()                      \
    do {                                \
        if (gLastOk) {                  \
            std::cout << "PASS\n";      \
            ++gPassed;                  \
        }                               \
    } while (0)

// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------

// ---- Project construction & accessors ----
static void test_project_basic() {
    TEST_BEGIN("Project: basic construction and accessors");
    Project p("Alpha", 5, 3, 8);
    EXPECT_EQ(p.name(),   std::string("Alpha"));
    EXPECT_EQ(p.cost(),   5);
    EXPECT_EQ(p.time(),   3);
    EXPECT_EQ(p.profit(), 8);
    TEST_END();
}

static void test_project_mutators() {
    TEST_BEGIN("Project: mutators update values");
    Project p("Beta", 1, 1, 1);
    p.setCost(10);
    p.setTime(7);
    p.setProfit(20);
    EXPECT_EQ(p.cost(),   10);
    EXPECT_EQ(p.time(),   7);
    EXPECT_EQ(p.profit(), 20);
    TEST_END();
}

static void test_project_negative_throws() {
    TEST_BEGIN("Project: negative values throw std::invalid_argument");
    bool caught = false;
    try { Project p("X", -1, 0, 0); }
    catch (const std::invalid_argument&) { caught = true; }
    EXPECT_TRUE(caught);

    caught = false;
    try { Project p("X", 0, -1, 0); }
    catch (const std::invalid_argument&) { caught = true; }
    EXPECT_TRUE(caught);

    caught = false;
    try { Project p("X", 0, 0, -1); }
    catch (const std::invalid_argument&) { caught = true; }
    EXPECT_TRUE(caught);
    TEST_END();
}

// ---- Planner management ----
static void test_planner_add_remove() {
    TEST_BEGIN("Planner: add and remove projects");
    Planner pl(10, 10);
    pl.addProject({"A", 1, 1, 1});
    pl.addProject({"B", 2, 2, 2});
    EXPECT_EQ(pl.size(), std::size_t(2));
    pl.removeProject(0);
    EXPECT_EQ(pl.size(), std::size_t(1));
    EXPECT_EQ(pl.projects()[0].name(), std::string("B"));
    TEST_END();
}

static void test_planner_remove_by_name() {
    TEST_BEGIN("Planner: removeProjectByName");
    Planner pl(10, 10);
    pl.addProject({"Alpha", 1, 1, 1});
    pl.addProject({"Beta",  2, 2, 2});
    bool removed = pl.removeProjectByName("Alpha");
    EXPECT_TRUE(removed);
    EXPECT_EQ(pl.size(), std::size_t(1));
    bool notFound = pl.removeProjectByName("Gamma");
    EXPECT_TRUE(!notFound);
    TEST_END();
}

static void test_planner_out_of_range() {
    TEST_BEGIN("Planner: removeProject out-of-range throws");
    Planner pl(10, 10);
    pl.addProject({"A", 1, 1, 1});
    bool caught = false;
    try { pl.removeProject(5); }
    catch (const std::out_of_range&) { caught = true; }
    EXPECT_TRUE(caught);
    TEST_END();
}

// ---- DP correctness ----

// Simple 1-item fits perfectly
static void test_dp_single_item_fits() {
    TEST_BEGIN("DP: single item that fits exactly");
    Planner pl(5, 5);
    pl.addProject({"X", 5, 5, 10});
    auto r = pl.solve();
    EXPECT_EQ(r.totalProfit, 10);
    EXPECT_EQ(r.selected.size(), std::size_t(1));
    TEST_END();
}

// Single item exceeds budget — should not be selected
static void test_dp_single_item_exceeds_budget() {
    TEST_BEGIN("DP: single item exceeds budget => not selected");
    Planner pl(4, 10);
    pl.addProject({"X", 5, 3, 10});
    auto r = pl.solve();
    EXPECT_EQ(r.totalProfit, 0);
    EXPECT_EQ(r.selected.size(), std::size_t(0));
    TEST_END();
}

// Single item exceeds time — should not be selected
static void test_dp_single_item_exceeds_time() {
    TEST_BEGIN("DP: single item exceeds time => not selected");
    Planner pl(10, 4);
    pl.addProject({"X", 3, 5, 10});
    auto r = pl.solve();
    EXPECT_EQ(r.totalProfit, 0);
    TEST_END();
}

// Classic 2-item: pick higher-profit item only
static void test_dp_two_items_pick_best() {
    TEST_BEGIN("DP: two items, budget fits only one => picks higher profit");
    Planner pl(5, 10);
    pl.addProject({"Low",  5, 1, 3});
    pl.addProject({"High", 5, 1, 8});
    auto r = pl.solve();
    EXPECT_EQ(r.totalProfit, 8);
    EXPECT_EQ(r.selected.size(), std::size_t(1));
    EXPECT_EQ(r.selected[0].name(), std::string("High"));
    TEST_END();
}

// Multi-item: known optimal
static void test_dp_multi_known_optimal() {
    TEST_BEGIN("DP: multi-item known-optimal selection");
    // Budget=10, Time=10
    // Items: A(3,3,4), B(4,4,7), C(6,6,9), D(2,2,3)
    // Feasible subsets:
    //   A+B+D : cost=9,  time=9,  profit=14
    //   B+C   : cost=10, time=10, profit=16  <- TRUE OPTIMAL
    Planner pl(10, 10);
    pl.addProject({"A", 3, 3, 4});
    pl.addProject({"B", 4, 4, 7});
    pl.addProject({"C", 6, 6, 9});
    pl.addProject({"D", 2, 2, 3});
    auto r = pl.solve();
    // B+C uses all budget and time: profit=16
    EXPECT_EQ(r.totalProfit, 16);
    EXPECT_TRUE(r.totalCost <= 10);
    EXPECT_TRUE(r.totalTime <= 10);
    TEST_END();
}

// DP must agree with brute force on small instance
static void test_dp_matches_bruteforce() {
    TEST_BEGIN("DP vs brute-force: results match on demo data");
    Planner pl(15, 12);
    pl.addProject({"Website Redesign",     4, 3,  7});
    pl.addProject({"Mobile App v2",        6, 4, 10});
    pl.addProject({"Data Pipeline",        3, 2,  5});
    pl.addProject({"AI Chatbot",           7, 5, 12});
    pl.addProject({"Security Audit",       2, 2,  4});
    pl.addProject({"CRM Integration",      5, 3,  8});
    pl.addProject({"Analytics Dashboard",  4, 4,  6});
    pl.addProject({"Cloud Migration",      8, 6, 13});
    auto dp = pl.solve();
    auto bf = pl.bruteForce();
    EXPECT_EQ(dp.totalProfit, bf.totalProfit);
    TEST_END();
}

// Empty project list => profit 0
static void test_dp_empty() {
    TEST_BEGIN("DP: empty project list => profit 0");
    Planner pl(100, 100);
    auto r = pl.solve();
    EXPECT_EQ(r.totalProfit, 0);
    EXPECT_EQ(r.selected.size(), std::size_t(0));
    TEST_END();
}

// Zero constraints => nothing selected
static void test_dp_zero_constraints() {
    TEST_BEGIN("DP: zero budget+time constraints => nothing selected");
    Planner pl(0, 0);
    pl.addProject({"A", 1, 1, 10});
    auto r = pl.solve();
    EXPECT_EQ(r.totalProfit, 0);
    TEST_END();
}

// Resource usage must not exceed constraints
static void test_dp_respects_constraints() {
    TEST_BEGIN("DP: selected subset never exceeds constraints");
    Planner pl(10, 8);
    pl.addProject({"P1", 3, 2, 5});
    pl.addProject({"P2", 4, 3, 7});
    pl.addProject({"P3", 5, 4, 9});
    pl.addProject({"P4", 6, 5, 10});
    pl.addProject({"P5", 2, 1, 3});
    auto r = pl.solve();
    EXPECT_TRUE(r.totalCost <= 10);
    EXPECT_TRUE(r.totalTime <= 8);
    TEST_END();
}

// ---------------------------------------------------------------------------
// main
// ---------------------------------------------------------------------------
int main() {
    std::cout << "\n  =============================================\n"
              << "   MCPS Unit Tests\n"
              << "  =============================================\n";

    test_project_basic();
    test_project_mutators();
    test_project_negative_throws();
    test_planner_add_remove();
    test_planner_remove_by_name();
    test_planner_out_of_range();
    test_dp_single_item_fits();
    test_dp_single_item_exceeds_budget();
    test_dp_single_item_exceeds_time();
    test_dp_two_items_pick_best();
    test_dp_multi_known_optimal();
    test_dp_matches_bruteforce();
    test_dp_empty();
    test_dp_zero_constraints();
    test_dp_respects_constraints();

    std::cout << "\n  =============================================\n"
              << "   Results: " << gPassed << " / " << gTotal << " passed\n"
              << "  =============================================\n\n";

    return (gPassed == gTotal) ? 0 : 1;
}
