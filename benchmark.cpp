/*
 * benchmark.cpp — AVL Event Scheduler benchmark
 *
 * Tests:
 *  1. Insert throughput at N = 1K, 10K, 50K, 100K (non-conflicting)
 *  2. AVL balance verification (BF <= 1 at every node)
 *  3. Tree height vs theoretical O(log N) bound
 *  4. Conflict detection latency (us per query)
 *  5. Name lookup latency (ns per query — O(1) hash map)
 *  6. Time-range query latency
 *  7. Conflict detection correctness (known overlap pairs)
 */

#include "scheduler.h"
#include <ctime>
#include <cstdint>
#include <cmath>
#include <cstdio>
#include <cstdlib>

static inline uint64_t ns_now() {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (uint64_t)t.tv_sec * 1000000000ULL + t.tv_nsec;
}

/* ── TEST 1: Insert throughput scaling ─────────────────────────────────── */
void test_insert_throughput() {
    printf("\n=== TEST 1: Insert Throughput (non-conflicting events) ===\n");
    printf("  %-8s  %-14s  %-14s  %-12s\n", "N", "Time (ms)", "Ops/sec", "Height");
    printf("  %-8s  %-14s  %-14s  %-12s\n", "------", "------------", "------------", "--------");

    int sizes[] = {1000, 10000, 50000, 100000, 0};

    for (int si = 0; sizes[si]; si++) {
        int N = sizes[si];
        EventScheduler sched;

        uint64_t t0 = ns_now();
        for (int i = 0; i < N; i++) {
            /* stride-10 so no conflicts, unique names */
            sched.scheduleEvent(i * 10, i * 10 + 5, "E" + std::to_string(i));
        }
        double ms   = (ns_now() - t0) / 1e6;
        int    h    = sched.treeHeight();
        double logN = std::log2((double)N);

        printf("  %-8d  %-14.2f  %-14.0f  %d (log2=%d)\n",
               N, ms, N / (ms / 1000.0), h, (int)logN);
    }
}

/* ── TEST 2: AVL balance verification ──────────────────────────────────── */
void test_avl_balance() {
    printf("\n=== TEST 2: AVL Balance Factor Verification ===\n");

    int sizes[] = {1000, 10000, 100000, 0};
    for (int si = 0; sizes[si]; si++) {
        int N = sizes[si];
        EventScheduler sched;
        for (int i = 0; i < N; i++)
            sched.scheduleEvent(i * 10, i * 10 + 5, "E" + std::to_string(i));

        int count = 0;
        bool ok = sched.verifyAVL(sched.root.get(), count);
        int  h  = sched.treeHeight();
        printf("  N=%-7d  nodes=%d  height=%d  BF<=1 everywhere: %s\n",
               N, count, h, ok ? "[PASS]" : "[FAIL]");
    }
}

/* ── TEST 3: Conflict detection latency ────────────────────────────────── */
void test_conflict_latency() {
    printf("\n=== TEST 3: Conflict Detection Latency ===\n");

    int sizes[] = {1000, 10000, 100000, 0};
    const int QUERIES = 5000;

    for (int si = 0; sizes[si]; si++) {
        int N = sizes[si];
        EventScheduler sched;
        for (int i = 0; i < N; i++)
            sched.scheduleEvent(i * 10, i * 10 + 5, "E" + std::to_string(i));

        /* Query with non-conflicting events (worst-case path through tree) */
        uint64_t t0 = ns_now();
        int hits = 0;
        for (int q = 0; q < QUERIES; q++) {
            /* Probe at gaps (i*10+6 to i*10+9) — no conflicts expected */
            Event probe = {q * 10 + 6, q * 10 + 9, "probe"};
            if (sched.hasConflict(sched.root.get(), probe)) hits++;
        }
        double us_per_q = (ns_now() - t0) / 1e3 / QUERIES;
        printf("  N=%-7d  %.2f us/query  (conflict hits: %d/%d)\n",
               N, us_per_q, hits, QUERIES);
    }
}

/* ── TEST 4: Name lookup latency (O(1) hash map) ───────────────────────── */
void test_name_lookup_latency() {
    printf("\n=== TEST 4: Name Lookup Latency (hash map, O(1)) ===\n");

    const int N = 100000;
    const int QUERIES = 100000;
    EventScheduler sched;
    for (int i = 0; i < N; i++)
        sched.scheduleEvent(i * 10, i * 10 + 5, "E" + std::to_string(i));

    /* Warm-up */
    sched.findEventByName("E0");

    uint64_t t0 = ns_now();
    int found = 0;
    for (int q = 0; q < QUERIES; q++) {
        if (sched.findEventByName("E" + std::to_string(q % N))) found++;
    }
    double ns_per_q = (double)(ns_now() - t0) / QUERIES;
    printf("  N=100K, %d queries: %.1f ns/query (found %d/%d)\n",
           QUERIES, ns_per_q, found, QUERIES);
}

/* ── TEST 5: Time-range query latency ──────────────────────────────────── */
void test_range_query() {
    printf("\n=== TEST 5: Time-Range Query Latency (hash buckets) ===\n");

    const int N = 100000;
    EventScheduler sched;
    for (int i = 0; i < N; i++)
        sched.scheduleEvent(i * 10, i * 10 + 5, "E" + std::to_string(i));

    struct { int s, e, expected_label; } queries[] = {
        {0,    100,   10},    /* narrow: ~10 events */
        {0,    1000,  100},   /* medium: ~100 events */
        {0,    10000, 1000},  /* wide: ~1000 events */
    };

    for (auto& q : queries) {
        const int REPS = 1000;
        uint64_t t0 = ns_now();
        int total = 0;
        for (int r = 0; r < REPS; r++)
            total += (int)sched.findEventsInTimeRange(q.s, q.e).size();
        double us = (ns_now() - t0) / 1e3 / REPS;
        printf("  Range [%d,%d]: %.2f us/query  (avg %d events returned)\n",
               q.s, q.e, us, total / REPS);
    }
}

/* ── TEST 6: Conflict detection correctness ────────────────────────────── */
void test_conflict_correctness() {
    printf("\n=== TEST 6: Conflict Detection Correctness ===\n");

    EventScheduler sched;
    int pass = 0, fail = 0;

    auto check = [&](bool result, bool expected, const char* label) {
        bool ok = (result == expected);
        printf("  %-40s %s\n", label, ok ? "[PASS]" : "[FAIL]");
        ok ? pass++ : fail++;
    };

    /* Seed with known events */
    sched.scheduleEvent(10, 20, "A");   /* [10,20] */
    sched.scheduleEvent(30, 40, "B");   /* [30,40] */
    sched.scheduleEvent(50, 60, "C");   /* [50,60] */

    /* Exact overlap */
    check(!sched.scheduleEvent(10, 20, "X"), false, "Exact overlap [10,20] rejected");
    /* Partial overlap left */
    check(!sched.scheduleEvent(5, 15, "X"),  false, "Partial overlap [5,15] rejected");
    /* Partial overlap right */
    check(!sched.scheduleEvent(15, 25, "X"), false, "Partial overlap [15,25] rejected");
    /* Contains A */
    check(!sched.scheduleEvent(5, 25, "X"),  false, "Superset [5,25] rejected");
    /* Within A */
    check(!sched.scheduleEvent(12, 18, "X"), false, "Subset [12,18] rejected");
    /* Boundary touch (adjacent, no overlap) */
    check(sched.scheduleEvent(20, 30, "D"),  true,  "Boundary [20,30] accepted");
    /* Gap between A and B */
    check(sched.scheduleEvent(21, 29, "E"),  true,  "Gap [21,29] accepted");

    printf("  Result: %d passed, %d failed\n", pass, fail);
}

/* ── MAIN ──────────────────────────────────────────────────────────────── */
int main() {
    printf("==============================================\n");
    printf("  AVL Event Scheduler — Benchmark\n");
    printf("==============================================\n");

    test_insert_throughput();
    test_avl_balance();
    test_conflict_latency();
    test_name_lookup_latency();
    test_range_query();
    test_conflict_correctness();

    printf("\n==============================================\n");
    printf("  All tests complete.\n");
    printf("==============================================\n");
    return 0;
}
