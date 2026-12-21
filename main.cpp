#include "BenchmarkEngine.h"
#include "HashSetRegistry.h"

#include <chrono>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <limits>
#include <string>
#include <vector>

namespace {

struct OpOutcome {
    bool result;
    long long ns;
    size_t probes;
};

// Times a single operation in nanoseconds and reads its probe count.
template <typename Op>
OpOutcome timedOp(IRegistrationSystem& sys, Op op) {
    sys.resetOperationCount();
    const auto t0 = std::chrono::steady_clock::now();
    const bool r = op(sys);
    const auto t1 = std::chrono::steady_clock::now();
    const auto ns = std::chrono::duration_cast<std::chrono::nanoseconds>(t1 - t0).count();
    return OpOutcome{r, static_cast<long long>(ns), sys.operationCount()};
}

// Reads an unsigned value in [0, maxValue]. Returns false on end of input.
bool readUnsigned(const std::string& prompt, unsigned long long& out, unsigned long long maxValue) {
    while (true) {
        std::cout << prompt;
        if (std::cin >> out && out <= maxValue) {
            return true;
        }
        if (std::cin.eof()) {
            return false;
        }
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Enter a value between 0 and " << maxValue << ".\n";
    }
}

void showStats(const std::vector<IRegistrationSystem*>& systems, const HashSetRegistry& hs) {
    std::cout << "\n  Current state:\n";
    for (const IRegistrationSystem* s : systems) {
        std::cout << "  " << std::left << std::setw(14) << s->name()
                  << " size=" << s->size() << "  memory=" << s->estimatedMemoryBytes() << " B\n";
    }
    std::cout << "  HashSet detail: buckets=" << hs.bucketCount()
              << "  load=" << bench::fmt(hs.loadFactor())
              << "  rehashes=" << hs.rehashCount()
              << "  longest chain=" << hs.longestChain() << "\n";
}

void interactiveDemo() {
    LinkedListRegistry ll;
    SortedVectorRegistry sv;
    HashSetRegistry hs;
    const std::vector<IRegistrationSystem*> systems = {&ll, &sv, &hs};

    std::cout << "\n--- Interactive Demo: every command runs on all three structures ---\n";
    while (true) {
        std::cout << "\n  1) Enroll   2) Drop   3) Check membership   4) Show stats   0) Back\n";
        unsigned long long op = 0;
        if (!readUnsigned("Choice: ", op, 4)) {
            return;
        }
        if (op == 0) {
            return;
        }
        if (op == 4) {
            showStats(systems, hs);
            continue;
        }

        unsigned long long sid = 0;
        unsigned long long cid = 0;
        if (!readUnsigned("Student ID: ", sid, 0xFFFFFFFFULL)) {
            return;
        }
        if (!readUnsigned("Course ID: ", cid, 0xFFFFFFFFULL)) {
            return;
        }
        const uint64_t key = makeKey(static_cast<uint32_t>(sid), static_cast<uint32_t>(cid));
        const char* opLabel = (op == 1) ? "enroll" : (op == 2) ? "drop" : "isEnrolled";

        std::cout << "  Key = 0x" << std::hex << key << std::dec << " (" << opLabel << ")\n";
        for (IRegistrationSystem* s : systems) {
            OpOutcome o{false, 0, 0};
            if (op == 1) {
                o = timedOp(*s, [key](IRegistrationSystem& x) { return x.enroll(key); });
            } else if (op == 2) {
                o = timedOp(*s, [key](IRegistrationSystem& x) { return x.drop(key); });
            } else {
                o = timedOp(*s, [key](IRegistrationSystem& x) { return x.isEnrolled(key); });
            }
            std::cout << "  " << std::left << std::setw(14) << s->name()
                      << " -> " << (o.result ? "true " : "false")
                      << "  time=" << o.ns << " ns"
                      << "  probes=" << o.probes << "\n";
        }
    }
}

} // namespace

int main() {
    std::cout << "=== Campus Course Registration: Data Structure Evaluation (BSSE F25, Project 11) ===\n";

    while (true) {
        std::cout << "\nMain Menu\n"
                  << "  1. Interactive Demo Mode\n"
                  << "  2. Run Correctness Verification Suite\n"
                  << "  3. Run Full Benchmark Suite & Export benchmark_results.csv\n"
                  << "  4. Run Single Quick Stress Test\n"
                  << "  0. Exit\n";

        unsigned long long choice = 0;
        if (!readUnsigned("Select option: ", choice, 4)) {
            break;
        }

        switch (choice) {
            case 1:
                interactiveDemo();
                break;
            case 2:
                bench::runCorrectnessSuite();
                break;
            case 3:
                bench::runFullBenchmark("benchmark_results.csv");
                break;
            case 4: {
                unsigned long long n = 100000;
                if (!readUnsigned("N (1 to 1000000, default 100000): ", n, 1000000ULL)) {
                    return 0;
                }
                if (n == 0) {
                    std::cout << "N must be at least 1.\n";
                    break;
                }
                bench::runQuickStress(static_cast<size_t>(n));
                break;
            }
            case 0:
                return 0;
            default:
                break;
        }
    }
    return 0;
}
