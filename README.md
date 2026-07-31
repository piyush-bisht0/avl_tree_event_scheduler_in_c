# AVL Tree Interval Scheduler

A high-performance interval scheduler written in C++ that guarantees \(O(\log n)\) latency for both insertions and overlapping conflict detection. 

Unlike standard linear search schedules, this project uses an **augmented AVL Tree** (tracking the `max_end` boundary in every subtree). This allows for deep recursive pruning during overlap queries, making it capable of handling enterprise-scale event scheduling with sub-microsecond latency.

## Architecture & Design Decisions

1. **Augmented AVL Tree (Self-Balancing)**
   * Every node tracks the `max_end` of all intervals within its subtree.
   * Enforces strict height balancing (`Balance Factor ≤ 1`) using LL, RR, LR, and RL rotations.
   * **Outcome:** Prevents O(n) degeneration and guarantees theoretical \(O(\log n)\) bounds for tree depth (Height = 17 for 100,000 nodes).

2. **Recursive Pruning for Conflict Detection**
   * Instead of checking every event to see if it overlaps with a new booking, the scheduler uses the `max_end` values to aggressively prune entire branches of the tree that cannot possibly overlap.
   * **Outcome:** Drops conflict detection latency from \(O(n)\) to \(O(\log n)\). Benchmarked at **0.12µs per query** across a 100K event dataset.

3. **Temporal Hash Buckets**
   * To serve time-range queries (e.g., "Give me all events between 1:00 and 5:00"), traversing the tree is inefficient. The system layers a secondary data structure: `unordered_map<int, vector<Event*>>` dividing time into discrete buckets.
   * **Outcome:** Allows bulk-retrieval of events in a time window to scale linearly with the *results* rather than the *dataset size*. Retrieves 1,000 events in **2.6µs**.

4. **O(1) Name Lookups**
   * A parallel `unordered_map<string, Event*>` provides instant direct access to scheduled events by their identifier.
   * **Outcome:** 136ns lookup latency.

## Benchmark Results

The system includes a comprehensive `benchmark.cpp` suite to validate mathematical bounds and stress-test performance.

| Metric | Result (at 100,000 Events) |
| :--- | :--- |
| **Insert Throughput** | 1.69 Million operations / sec (59ms total) |
| **Tree Height** | 17 (Exactly matches theoretical \(\log_2(100K)\) bound) |
| **Balance Factor** | BF ≤ 1 strictly maintained across 100K nodes |
| **Conflict Query Latency** | 0.12µs (100,000 queries processed in 12ms) |
| **O(1) Hash Lookup** | 136 nanoseconds / query |
| **Range Query (1K results)**| 2.6µs / query |

### Conflict Correctness
Validated against 7 specific edge cases to ensure logical correctness during overlap detection:
* ✅ Exact overlaps rejected
* ✅ Partial left/right overlaps rejected
* ✅ Subset/Superset overlap rejected
* ✅ Boundary touches (adjacent events) accepted
* ✅ Complete gaps accepted

## Getting Started

### Prerequisites
* C++17 compiler (GCC/Clang)

### Build and Run Benchmarks
```bash
# Compile the main benchmark suite
g++ -O2 -std=c++17 -o bench benchmark.cpp

# Execute
./bench
```
