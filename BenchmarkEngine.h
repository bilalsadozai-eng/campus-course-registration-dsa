#ifndef BENCHMARK_ENGINE_H
#define BENCHMARK_ENGINE_H

#include "Registration.h"
#include "LinkedListRegistry.h"
#include "SortedVectorRegistry.h"
#include "HashSetRegistry.h"

#include <algorithm>
#include <cassert>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <functional>
#include <iomanip>
#include <iostream>
#include <memory>
#include <numeric>
#include <random>
#include <sstream>
#include <string>
#include <unordered_set>
#include <vector>

namespace bench {

constexpr uint64_t kBaseSeed = 20261219ULL;            // fixed seed: fully reproducible runs
constexpr int kTrials = 5;                             // independent trials per configuration
constexpr double kQuadraticComparisonBudget = 2.0e8;   // safety guard for O(n^2) configurations

enum class Pattern { Random, Sorted, ReverseSorted, CollisionHeavy, RepeatedKeys };
enum class Structure { LinkedList, SortedVector, HashSet };

inline const char* patternName(Pattern p) {
    switch (p) {
        case Pattern::Random:         return "Random";
        case Pattern::Sorted:         return "Sorted";
        case Pattern::ReverseSorted:  return "ReverseSorted";
        case Pattern::CollisionHeavy: return "CollisionHeavy";
        case Pattern::RepeatedKeys:   return "RepeatedKeys";
    }
    return "Unknown";
}

inline const char* structureName(Structure s) {
    switch (s) {
        case Structure::LinkedList:   return "LinkedList";
        case Structure::SortedVector: return "SortedVector";
        case Structure::HashSet:      return "HashSet";
    }
    return "Unknown";
}

inline std::unique_ptr<IRegistrationSystem> makeSystem(Structure s) {
    switch (s) {
        case Structure::LinkedList:   return std::make_unique<LinkedListRegistry>();
        case Structure::SortedVector: return std::make_unique<SortedVectorRegistry>();
        case Structure::HashSet:      return std::make_unique<HashSetRegistry>(false);
    }
    return nullptr;
}

// Generates n distinct composite keys using the supplied RNG.
inline std::vector<uint64_t> distinctRandomKeys(size_t n, std::mt19937_64& rng) {
    std::uniform_int_distribution<uint32_t> studentDist(1u, 0x7FFFFFFFu);
    std::uniform_int_distribution<uint32_t> courseDist(1u, 999999u);
    std::unordered_set<uint64_t> seen;
    seen.reserve(n * 2);
    std::vector<uint64_t> out;
    out.reserve(n);
    while (out.size() < n) {
        const uint32_t sid = studentDist(rng);   // separate statements: argument order is unspecified
        const uint32_t cid = courseDist(rng);
        const uint64_t key = makeKey(sid, cid);
        if (seen.insert(key).second) {
            out.push_back(key);
        }
    }
    return out;
}

// Workload generator for the five required patterns.
inline std::vector<uint64_t> generateKeys(Pattern p, size_t n, uint64_t seed) {
    std::mt19937_64 rng(seed);

    if (p == Pattern::Random) {
        return distinctRandomKeys(n, rng);
    }
    if (p == Pattern::Sorted) {
        auto keys = distinctRandomKeys(n, rng);
        std::sort(keys.begin(), keys.end());
        return keys;
    }
    if (p == Pattern::ReverseSorted) {
        auto keys = distinctRandomKeys(n, rng);
        std::sort(keys.begin(), keys.end(), std::greater<uint64_t>());
        return keys;
    }

    std::vector<uint64_t> keys;
    keys.reserve(n);

    if (p == Pattern::CollisionHeavy) {
        // Every key has courseID = 1, so the identity-hash bucket (key & mask) is always 1.
        for (size_t i = 0; i < n; ++i) {
            keys.push_back(makeKey(static_cast<uint32_t>(i + 1), 1u));
        }
        std::shuffle(keys.begin(), keys.end(), rng);
        return keys;
    }

    // RepeatedKeys: n draws with replacement from a pool of n/10 distinct keys.
    const size_t poolSize = std::max<size_t>(1, n / 10);
    const auto pool = distinctRandomKeys(poolSize, rng);
    std::uniform_int_distribution<size_t> pick(0, poolSize - 1);
    for (size_t i = 0; i < n; ++i) {
        keys.push_back(pool[pick(rng)]);
    }
    return keys;
}

// Same seed for every structure at a given (N, pattern, trial): fair comparison.
inline uint64_t configSeed(size_t n, Pattern p, int trial) {
    return kBaseSeed + 1000003ULL * static_cast<uint64_t>(n)
         + 7919ULL * static_cast<uint64_t>(p)
         + 104729ULL * static_cast<uint64_t>(trial);
}

struct TrialResult {
    double timeMs = 0.0;      // enroll + lookup + drop phases; no console I/O inside
    size_t memoryBytes = 0;   // estimatedMemoryBytes() right after the enroll phase
    size_t operations = 0;    // comparisons / probes counted by the structure
    size_t checksum = 0;      // successful operations; keeps the optimizer honest
};

// Timed workload: enroll every key, look up every key, drop every key.
inline TrialResult runWorkload(IRegistrationSystem& sys, const std::vector<uint64_t>& keys) {
    using Clock = std::chrono::steady_clock;
    sys.clear();
    sys.resetOperationCount();

    size_t hits = 0;
    const auto start = Clock::now();
    for (uint64_t k : keys) {
        hits += sys.enroll(k) ? 1u : 0u;
    }
    const size_t mem = sys.estimatedMemoryBytes();
    for (uint64_t k : keys) {
        hits += sys.isEnrolled(k) ? 1u : 0u;
    }
    for (uint64_t k : keys) {
        hits += sys.drop(k) ? 1u : 0u;
    }
    const auto end = Clock::now();

    const auto elapsedUs = std::chrono::duration_cast<std::chrono::microseconds>(end - start).count();
    TrialResult r;
    r.timeMs = static_cast<double>(elapsedUs) / 1000.0;   // microsecond precision, reported in ms
    r.memoryBytes = mem;
    r.operations = sys.operationCount();
    r.checksum = hits;
    return r;
}

// Safety guard. Two configurations are quadratic on this workload:
//  - LinkedList (every pattern): each operation scans about n/2 nodes.
//  - HashSet under Collision-Heavy (identity hash): every key sits in one chain.
// Their estimated comparison count is 3 * n^2 / 2. Configurations above the budget
// are skipped and the exact reason is printed and recorded in the CSV.
inline double estimatedQuadraticComparisons(size_t n) {
    const double dn = static_cast<double>(n);
    return 3.0 * dn * dn / 2.0;
}

inline bool isQuadratic(Structure s, Pattern p) {
    return s == Structure::LinkedList || (s == Structure::HashSet && p == Pattern::CollisionHeavy);
}

inline bool guardAllows(Structure s, Pattern p, size_t n, std::string& reason) {
    if (!isQuadratic(s, p)) {
        return true;
    }
    const double est = estimatedQuadraticComparisons(n);
    if (est <= kQuadraticComparisonBudget) {
        return true;
    }
    std::ostringstream os;
    os << "SKIPPED: " << structureName(s) << " " << patternName(p)
       << " O(n^2) estimate " << std::scientific << std::setprecision(1) << est
       << " comparisons exceeds budget " << kQuadraticComparisonBudget
       << " - guard prevents multi-minute hang";
    reason = os.str();
    return false;
}

struct Stats {
    double mean = 0.0;
    double median = 0.0;
    double stddev = 0.0;  // sample standard deviation (n - 1)
};

inline double meanOf(const std::vector<double>& v) {
    if (v.empty()) {
        return 0.0;
    }
    return std::accumulate(v.begin(), v.end(), 0.0) / static_cast<double>(v.size());
}

inline Stats computeStats(std::vector<double> v) {
    Stats s;
    if (v.empty()) {
        return s;
    }
    std::sort(v.begin(), v.end());
    const size_t n = v.size();
    s.mean = meanOf(v);
    s.median = (n % 2 == 1) ? v[n / 2] : 0.5 * (v[n / 2 - 1] + v[n / 2]);
    if (n > 1) {
        double acc = 0.0;
        for (double x : v) {
            acc += (x - s.mean) * (x - s.mean);
        }
        s.stddev = std::sqrt(acc / static_cast<double>(n - 1));
    }
    return s;
}

inline std::string fmt(double value, int precision = 3) {
    std::ostringstream os;
    os << std::fixed << std::setprecision(precision) << value;
    return os.str();
}

inline void writeRow(std::ostream& out, const std::vector<std::string>& fields) {
    for (size_t i = 0; i < fields.size(); ++i) {
        if (i > 0) {
            out << ',';
        }
        out << fields[i];
    }
    out << '\n';
}

// Verifies that all structures return identical booleans and sizes on identical
// random operation sequences. Failures abort via assert.
inline void runCorrectnessSuite() {
    std::cout << "\n[Correctness] Verifying identical results across all structures...\n";
    std::mt19937_64 rng(kBaseSeed);
    std::uniform_int_distribution<int> opDist(0, 2);           // 0 enroll, 1 drop, 2 isEnrolled
    std::uniform_int_distribution<uint32_t> idDist(1u, 20u);   // small universe forces duplicates and misses

    constexpr int kRounds = 5;
    constexpr size_t kOpsPerRound = 5000;
    size_t totalOps = 0;

    for (int round = 0; round < kRounds; ++round) {
        std::vector<std::unique_ptr<IRegistrationSystem>> sys;
        sys.push_back(std::make_unique<LinkedListRegistry>());
        sys.push_back(std::make_unique<SortedVectorRegistry>());
        sys.push_back(std::make_unique<HashSetRegistry>(false));
        sys.push_back(std::make_unique<HashSetRegistry>(true));

        for (size_t i = 0; i < kOpsPerRound; ++i) {
            const int op = opDist(rng);
            const uint32_t sid = idDist(rng);
            const uint32_t cid = idDist(rng);
            const uint64_t key = makeKey(sid, cid);

            bool reference = false;   // result from the Linked List (the oracle)
            for (size_t j = 0; j < sys.size(); ++j) {
                bool r = false;
                if (op == 0) {
                    r = sys[j]->enroll(key);
                } else if (op == 1) {
                    r = sys[j]->drop(key);
                } else {
                    r = sys[j]->isEnrolled(key);
                }
                if (j == 0) {
                    reference = r;
                } else if (r != reference) {
                    std::cerr << "Mismatch: " << sys[j]->name() << " disagrees with LinkedList at op "
                              << i << " of round " << round << "\n";
                }
                assert(r == reference && "structures returned different booleans");
            }
            ++totalOps;
        }

        for (size_t j = 1; j < sys.size(); ++j) {
            assert(sys[j]->size() == sys[0]->size() && "structures disagree on size");
        }
    }

    std::cout << "  " << totalOps << " random operations x 4 structure variants: all booleans identical.\n";
    std::cout << "  [PASS] All correctness assertions passed.\n";
}

inline void runQuickStress(size_t n) {
    std::cout << "\n[Quick Stress] N = " << n << " (Random pattern, single trial)\n";
    const auto keys = generateKeys(Pattern::Random, n, kBaseSeed);
    const std::vector<Structure> structures = {Structure::LinkedList, Structure::SortedVector, Structure::HashSet};

    for (Structure s : structures) {
        std::string reason;
        if (!guardAllows(s, Pattern::Random, n, reason)) {
            std::cout << "  " << structureName(s) << ": " << reason << "\n";
            continue;
        }
        auto sys = makeSystem(s);
        const TrialResult r = runWorkload(*sys, keys);
        std::cout << "  " << std::left << std::setw(14) << structureName(s)
                  << "time=" << fmt(r.timeMs) << " ms  memory=" << r.memoryBytes
                  << " B  operations=" << r.operations << "\n";
    }
}

// Full experiment: sizes x patterns x structures x 5 trials. Exports all rows to CSV.
inline void runFullBenchmark(const std::string& csvPath) {
    runCorrectnessSuite();  // correctness is verified before any timing

    const std::vector<size_t> sizes = {100, 1000, 10000, 100000};
    const std::vector<Pattern> patterns = {Pattern::Random, Pattern::Sorted, Pattern::ReverseSorted,
                                           Pattern::CollisionHeavy, Pattern::RepeatedKeys};
    const std::vector<Structure> structures = {Structure::LinkedList, Structure::SortedVector, Structure::HashSet};

    std::ofstream csv(csvPath);
    if (!csv) {
        std::cerr << "Error: cannot open " << csvPath << " for writing\n";
        return;
    }
    writeRow(csv, {"record_type", "structure", "n", "pattern", "trial", "time_ms", "mean_ms",
                   "median_ms", "stddev_ms", "memory_bytes", "operations", "status"});

    const auto wallStart = std::chrono::steady_clock::now();

    for (size_t n : sizes) {
        for (Pattern p : patterns) {
            for (Structure s : structures) {
                const std::string sName = structureName(s);
                const std::string pName = patternName(p);

                std::string reason;
                if (!guardAllows(s, p, n, reason)) {
                    std::cout << "[" << sName << " N=" << n << " " << pName << "] " << reason << "\n";
                    writeRow(csv, {"summary", sName, std::to_string(n), pName,
                                   "", "", "", "", "", "", "", reason});
                    continue;
                }

                std::vector<double> times;
                std::vector<double> mems;
                std::vector<double> ops;

                for (int t = 0; t < kTrials; ++t) {
                    const auto keys = generateKeys(p, n, configSeed(n, p, t));
                    auto sys = makeSystem(s);
                    const TrialResult r = runWorkload(*sys, keys);

                    times.push_back(r.timeMs);
                    mems.push_back(static_cast<double>(r.memoryBytes));
                    ops.push_back(static_cast<double>(r.operations));

                    writeRow(csv, {"trial", sName, std::to_string(n), pName, std::to_string(t + 1),
                                   fmt(r.timeMs), "", "", "", std::to_string(r.memoryBytes),
                                   std::to_string(r.operations), "OK"});
                }

                const Stats st = computeStats(times);
                writeRow(csv, {"summary", sName, std::to_string(n), pName, "", "",
                               fmt(st.mean), fmt(st.median), fmt(st.stddev),
                               fmt(meanOf(mems), 0), fmt(meanOf(ops), 0), "OK"});

                // Console I/O happens after timing is complete.
                std::cout << std::left << std::setw(13) << sName
                          << " N=" << std::setw(7) << n
                          << std::setw(15) << pName
                          << " mean=" << fmt(st.mean) << " ms  median=" << fmt(st.median)
                          << " ms  sd=" << fmt(st.stddev) << " ms\n";
            }
        }
    }

    const double wallSecs = std::chrono::duration<double>(std::chrono::steady_clock::now() - wallStart).count();
    std::cout << "\nWrote " << csvPath << " in " << fmt(wallSecs, 1) << " s (wall clock, includes console output).\n";
}

} // namespace bench

#endif // BENCHMARK_ENGINE_H
