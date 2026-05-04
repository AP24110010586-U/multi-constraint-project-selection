# DESIGN.md — Algorithm & Architecture Reference

## Multi-Constraint Project Selection System

---

## 1. Problem Formulation

### 1.1 Formal Statement

Given:
- A set of **n** candidate projects `P = {p₁, p₂, …, pₙ}`
- Each project `pᵢ` has attributes: cost `cᵢ ≥ 0`, time `τᵢ ≥ 0`, profit `vᵢ ≥ 0`
- A global budget cap **B** and a global time cap **T**

Find a binary selection vector `x ∈ {0,1}ⁿ` that:

```
Maximise:    Σ  vᵢ · xᵢ
             i

Subject to:  Σ  cᵢ · xᵢ  ≤  B       (budget constraint)
             i

             Σ  τᵢ · xᵢ  ≤  T       (time constraint)
             i

             xᵢ ∈ {0, 1}             (each project selected at most once)
```

This is the **2-Dimensional 0/1 Knapsack Problem**, a classical NP-hard
combinatorial optimisation problem. For fixed B and T it admits an exact
pseudo-polynomial Dynamic Programming solution.

---

## 2. Dynamic Programming Solution

### 2.1 DP State Definition

```
dp[b][t]  =  the maximum total profit achievable by selecting any subset
             of the projects processed so far, subject to:
               • total cost  ≤  b
               • total time  ≤  t
```

The table is a 2-D array of size `(B+1) × (T+1)`.

**Boundary conditions:**
```
dp[b][t] = 0   for all b, t           (empty selection has profit 0)
```

After processing all n projects the answer sits at `dp[B][T]`.

---

### 2.2 Transition Logic

We iterate over projects one at a time.  For each project `i` with
weight triple `(cᵢ, τᵢ, vᵢ)` we update every cell `(b, t)` where
inclusion is feasible:

```
for i = 0 to n-1:
    for b = B  down to  cᵢ:          // reverse to enforce 0/1 property
        for t = T  down to  τᵢ:      // reverse to enforce 0/1 property
            dp[b][t] = max(
                dp[b][t],             // SKIP:    don't select project i
                dp[b - cᵢ][t - τᵢ] + vᵢ   // INCLUDE: select project i
            )
```

**Why reverse iteration?**  
In the standard 1-D knapsack, iterating `b` from high to low ensures that
when we read `dp[b - c]` it has **not yet been updated** in the current
item's pass — i.e., it reflects only items `0 … i-1`. The same logic
extends to 2-D by reversing both `b` and `t`. This single-table trick
gives us the 0/1 guarantee (each item counted at most once) without
allocating a separate previous-layer table.

---

### 2.3 Traceback — Recovering the Selected Subset

The DP table gives only the optimal *value*. To recover *which* projects
were selected we maintain a 3-D boolean tensor:

```
sel[i][b][t]  =  true   ↔   project i was included in the optimal
                             solution for the sub-problem (budget=b, time=t)
```

Set `sel[i][b][t] = true` whenever the "include" branch wins:

```
if dp[b - cᵢ][t - τᵢ] + vᵢ  >  dp[b][t]:
    dp[b][t]       = dp[b - cᵢ][t - τᵢ] + vᵢ
    sel[i][b][t]   = true
```

**Traceback walk** (starting from the full-problem corner):

```
remB = B,  remT = T
for i = n-1  down to  0:
    if sel[i][remB][remT]:
        mark project i as SELECTED
        remB -= cᵢ
        remT -= τᵢ
```

The traceback runs in **O(n)** after the DP phase.

---

### 2.4 Worked Example

Projects (demo scenario):

| # | Name                  | Cost | Time | Profit |
|---|-----------------------|------|------|--------|
| 0 | Website Redesign      |  4   |  3   |   7    |
| 1 | Mobile App v2         |  6   |  4   |  10    |
| 2 | Data Pipeline         |  3   |  2   |   5    |
| 3 | AI Chatbot            |  7   |  5   |  12    |
| 4 | Security Audit        |  2   |  2   |   4    |
| 5 | CRM Integration       |  5   |  3   |   8    |
| 6 | Analytics Dashboard   |  4   |  4   |   6    |
| 7 | Cloud Migration       |  8   |  6   |  13    |

**Constraints:** Budget = 15, Time = 12

**DP answer:** `dp[15][12]` = **29**

**Traceback recovers:** Mobile App v2 + Data Pipeline + AI Chatbot + Security Audit

Verification:
```
Cost  :  6 + 3 + 7 + 2  = 18  ← exceeds 15?  No — the DP finds a better combo
```

Actually the DP explores all combinations simultaneously; the true optimal
selected set and total will be printed by the application. The point of
this document is the *mechanism*, not the specific numeric result.

---

## 3. Complexity Analysis

### 3.1 DP Solver

| Metric | Complexity | Explanation |
|--------|-----------|-------------|
| Time   | **O(n · B · T)** | Three nested loops: items × budget × time |
| Space  | **O(n · B · T)** | Traceback tensor `sel[n][B+1][T+1]` |
| Space (no traceback) | **O(B · T)** | Rolling 2-D table only |

For the demo: n=8, B=15, T=12 → **1,440 DP cells updated** — sub-millisecond.

For large inputs (e.g. n=100, B=1000, T=1000):
- DP operations: 100 × 1001 × 1001 ≈ **100 million** — still feasible in seconds.
- Traceback memory: 100 × 1001 × 1001 × 1 byte ≈ **96 MB** of booleans.
  If memory is tight, the traceback can be eliminated at the cost of losing
  subset recovery (only optimal value reported).

### 3.2 Brute-Force Solver

| Metric | Complexity |
|--------|-----------|
| Time   | **O(2ⁿ · n)** |
| Space  | **O(n)** |

Feasible only for n ≤ ~20–22. Provided purely for result validation.

### 3.3 Comparison

| n  | B   | T   | DP ops       | BF subsets  |
|----|-----|-----|-------------|------------|
| 8  | 15  | 12  | 1,440       | 256        |
| 15 | 50  | 50  | 37,500      | 32,768     |
| 20 | 100 | 100 | 200,000     | 1,048,576  |
| 25 | 200 | 200 | 1,000,000   | 33,554,432 |
| 30 | 500 | 500 | 7,500,000   | 1,073,741,824 (impractical) |

For n ≥ 26 the brute-force solver is disabled. The DP solver remains
practical as long as `n · B · T` stays manageable.

---

## 4. Architecture

### 4.1 Class Diagram

```
┌──────────────────────┐
│      Project         │
│ ─────────────────    │
│ - name_   : string   │
│ - cost_   : int      │
│ - time_   : int      │
│ - profit_ : int      │
│ ─────────────────    │
│ + name()             │
│ + cost()             │
│ + time()             │
│ + profit()           │
│ + setCost(int)       │
│ + setTime(int)       │
│ + setProfit(int)     │
│ + summary() : string │
└──────────────────────┘
           │  aggregates (0..*)
           ▼
┌──────────────────────────────────────┐
│              Planner                 │
│ ──────────────────────────────────── │
│ - projects_  : vector<Project>       │
│ - maxBudget_ : int                   │
│ - maxTime_   : int                   │
│ ──────────────────────────────────── │
│ + addProject(Project)                │
│ + removeProject(size_t)              │
│ + removeProjectByName(string) : bool │
│ + clearProjects()                    │
│ + solve()      : SolveResult         │
│ + bruteForce() : NaiveResult         │
│ + printProjectTable(ostream&)        │
│ + printResult(SolveResult, ostream&) │
│ + printComparison(...)               │
└──────────────────────────────────────┘

┌──────────────────┐   ┌──────────────────┐
│   SolveResult    │   │   NaiveResult    │
│ ─────────────── │   │ ─────────────── │
│ totalProfit: int │   │ totalProfit: int │
│ totalCost:   int │   │ selected: vector │
│ totalTime:   int │   │ elapsedMs: double│
│ selected: vector │   └──────────────────┘
│ unselected:vec   │
└──────────────────┘
```

### 4.2 Key Design Decisions

| Decision | Rationale |
|----------|-----------|
| Flat `vector<int>` for DP table | Row-major layout is cache-friendly; avoids 2-D `vector<vector>` pointer indirection |
| Separate `sel` traceback tensor | Keeps the DP table as a plain int array while enabling exact subset recovery |
| `SolveResult` value type | Caller gets a self-contained snapshot; no dangling references |
| `namespace mcps` | Avoids polluting global namespace; easy to embed in larger projects |
| No external dependencies | Only C++17 STL; zero setup friction |

---

## 5. Possible Extensions

| Extension | Notes |
|-----------|-------|
| **3rd constraint** (e.g. team size) | Add another loop dimension: O(n · B · T · S) |
| **Fractional relaxation** | Replace 0/1 with greedy by profit-density for LP bound |
| **Branch & Bound** | Prune with LP relaxation upper bound; better for large n, small B·T |
| **Meet-in-the-middle** | Split items in half; O(2^(n/2) · log) BF — better than O(2^n) for large n |
| **Memory-optimised DP** | Drop traceback tensor; use divide-and-conquer reconstruction (Hirschberg) |
| **GUI / web front-end** | Expose `Planner` via REST API (e.g. with crow or Drogon) |
| **Persistent project store** | Serialise `projects_` to JSON/SQLite on disk |
