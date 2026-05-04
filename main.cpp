// =============================================================================
// main.cpp — Multi-Constraint Project Selection System
// =============================================================================
//
// Entry point.  Provides:
//   1. Interactive CLI menu for managing projects and running solvers.
//   2. Pre-loaded demo scenarios so the solver can be exercised immediately.
//
// Build:
//   mkdir build && cd build
//   cmake .. && cmake --build .
// Or directly:
//   g++ -std=c++17 -O2 -o mcps src/main.cpp src/Project.cpp src/Planner.cpp
// =============================================================================

#include "Project.h"
#include "Planner.h"

#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>

using namespace mcps;

// ---------------------------------------------------------------------------
// Helper: safe integer read from stdin
// ---------------------------------------------------------------------------
static int readInt(const std::string& prompt, int minVal = 0) {
    int val = 0;
    while (true) {
        std::cout << prompt;
        if (std::cin >> val) {
            if (val >= minVal) {
                std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                return val;
            }
            std::cerr << "  [!] Value must be >= " << minVal << ". Try again.\n";
        } else {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cerr << "  [!] Invalid input. Please enter an integer.\n";
        }
    }
}

// ---------------------------------------------------------------------------
// Helper: safe string read from stdin
// ---------------------------------------------------------------------------
static std::string readLine(const std::string& prompt) {
    std::string s;
    while (s.empty()) {
        std::cout << prompt;
        std::getline(std::cin, s);
        if (s.empty()) std::cerr << "  [!] Name cannot be empty.\n";
    }
    return s;
}

// ---------------------------------------------------------------------------
// Load a built-in demo scenario so users see results immediately
// ---------------------------------------------------------------------------
static void loadDemo(Planner& planner) {
    planner.clearProjects();
    planner.setMaxBudget(15);
    planner.setMaxTime(12);

    // name                   cost  time  profit
    planner.addProject({"Website Redesign",    4,    3,    7 });
    planner.addProject({"Mobile App v2",       6,    4,   10 });
    planner.addProject({"Data Pipeline",       3,    2,    5 });
    planner.addProject({"AI Chatbot",          7,    5,   12 });
    planner.addProject({"Security Audit",      2,    2,    4 });
    planner.addProject({"CRM Integration",     5,    3,    8 });
    planner.addProject({"Analytics Dashboard", 4,    4,    6 });
    planner.addProject({"Cloud Migration",     8,    6,   13 });

    std::cout << "\n  [Demo loaded]  Budget=15  Time=12  Projects=8\n";
}

// ---------------------------------------------------------------------------
// Interactive menu
// ---------------------------------------------------------------------------
static void printMenu() {
    std::cout << "\n"
              << "  ╔══════════════════════════════════════════╗\n"
              << "  ║  Multi-Constraint Project Selector       ║\n"
              << "  ╠══════════════════════════════════════════╣\n"
              << "  ║  1  List projects                        ║\n"
              << "  ║  2  Add a project                        ║\n"
              << "  ║  3  Remove a project                     ║\n"
              << "  ║  4  Set constraints (budget / time)      ║\n"
              << "  ║  5  Run DP solver                        ║\n"
              << "  ║  6  Run brute-force solver               ║\n"
              << "  ║  7  Run both + compare                   ║\n"
              << "  ║  8  Load demo scenario                   ║\n"
              << "  ║  0  Exit                                 ║\n"
              << "  ╚══════════════════════════════════════════╝\n"
              << "  Choice: ";
}

int main() {
    std::cout << "\n  ===================================================\n"
              << "   Multi-Constraint Project Selection System  v1.0\n"
              << "  ===================================================\n"
              << "  Uses 2-D DP (budget + time) to select the optimal\n"
              << "  subset of projects maximising total profit.\n";

    // Start with a demo scenario pre-loaded
    Planner planner(15, 12);
    loadDemo(planner);

    bool running = true;
    while (running) {
        printMenu();

        int choice = 0;
        if (!(std::cin >> choice)) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            continue;
        }
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

        switch (choice) {
        // ---- 1: List ---------------------------------------------------------
        case 1:
            planner.printProjectTable(std::cout);
            break;

        // ---- 2: Add project --------------------------------------------------
        case 2: {
            std::string name = readLine("  Project name   : ");
            int cost   = readInt("  Budget cost    : ");
            int time   = readInt("  Time required  : ");
            int profit = readInt("  Profit/impact  : ");
            try {
                planner.addProject(Project(name, cost, time, profit));
                std::cout << "  [+] Project \"" << name << "\" added. "
                          << "Total: " << planner.size() << " projects.\n";
            } catch (const std::exception& e) {
                std::cerr << "  [!] " << e.what() << "\n";
            }
            break;
        }

        // ---- 3: Remove project -----------------------------------------------
        case 3: {
            planner.printProjectTable(std::cout);
            if (planner.size() == 0) break;
            std::cout << "  Enter project number to remove (1-"
                      << planner.size() << "): ";
            int idx = 0;
            std::cin >> idx; 
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            try {
                std::string removed = planner.projects()[idx - 1].name();
                planner.removeProject(static_cast<std::size_t>(idx - 1));
                std::cout << "  [-] \"" << removed << "\" removed.\n";
            } catch (const std::exception& e) {
                std::cerr << "  [!] " << e.what() << "\n";
            }
            break;
        }

        // ---- 4: Set constraints ----------------------------------------------
        case 4: {
            int b = readInt("  New max budget : ");
            int t = readInt("  New max time   : ");
            planner.setMaxBudget(b);
            planner.setMaxTime(t);
            std::cout << "  [*] Constraints updated: Budget=" << b
                      << "  Time=" << t << "\n";
            break;
        }

        // ---- 5: DP solver ----------------------------------------------------
        case 5: {
            if (planner.size() == 0) {
                std::cout << "  [!] No projects loaded.\n";
                break;
            }
            auto result = planner.solve();
            planner.printResult(result, std::cout);
            break;
        }

        // ---- 6: Brute-force --------------------------------------------------
        case 6: {
            if (planner.size() == 0) {
                std::cout << "  [!] No projects loaded.\n";
                break;
            }
            if (planner.size() > 25) {
                std::cout << "  [!] Too many projects for brute-force (max 25).\n";
                break;
            }
            auto bf = planner.bruteForce();
            std::cout << "\n  Brute-force result:\n"
                      << "    Total profit : " << bf.totalProfit << "\n"
                      << "    Selected     : ";
            for (const auto& p : bf.selected)
                std::cout << p.name() << "  ";
            std::cout << "\n    Time taken   : " << bf.elapsedMs << " ms\n";
            break;
        }

        // ---- 7: Compare DP vs brute-force ------------------------------------
        case 7: {
            if (planner.size() == 0) {
                std::cout << "  [!] No projects loaded.\n";
                break;
            }
            if (planner.size() > 25) {
                std::cout << "  [!] Too many projects for brute-force comparison.\n";
                break;
            }
            auto dpRes = planner.solve();
            auto bfRes = planner.bruteForce();
            planner.printResult(dpRes, std::cout);
            planner.printComparison(dpRes, bfRes, std::cout);
            break;
        }

        // ---- 8: Load demo ----------------------------------------------------
        case 8:
            loadDemo(planner);
            break;

        // ---- 0: Exit ---------------------------------------------------------
        case 0:
            running = false;
            std::cout << "  Goodbye!\n";
            break;

        default:
            std::cerr << "  [!] Unknown option. Choose 0-8.\n";
        }
    }

    return 0;
}
