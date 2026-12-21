# Campus Course Registration System — C++17 DSA Benchmark & Live Dashboard

<p align="center">
  <a href="https://bilalsadozai-eng.github.io/campus-course-registration-dsa/">
    <img src="https://img.shields.io/badge/Live_Dashboard-GitHub_Pages-15803d?style=for-the-badge&logo=github" alt="Live Dashboard" />
  </a>
  <img src="https://img.shields.io/badge/C%2B%2B-17-00599C?style=for-the-badge&logo=cplusplus" alt="C++17" />
  <img src="https://img.shields.io/badge/Python-3.x-3776AB?style=for-the-badge&logo=python&logoColor=white" alt="Python" />
  <img src="https://img.shields.io/badge/Status-Complete-1e3a8a?style=for-the-badge" alt="Status" />
</p>

An empirical **C++17 benchmarking engine**, interactive **web dashboard**, and **publication-grade visualization suite** evaluating **Singly Linked List**, **Sorted Vector**, and **Chained Hash Set** under simulated peak campus course registration workloads (up to **100,000 registrations**).

Developed as **Project 11 (Data Structures & Algorithms)** at the **International Islamic University, Islamabad (IIUI-ISB)**.

---

## 🌐 Live Demo

* **Interactive Dashboard (GitHub Pages):** [https://bilalsadozai-eng.github.io/campus-course-registration-dsa/](https://bilalsadozai-eng.github.io/campus-course-registration-dsa/)
  * Live **Registration Console** (Enroll, Drop, Check Membership across all 3 structures side-by-side)
  * **Benchmark Results** explorer with Chart.js visualizations & drag-and-drop CSV loader
  * Interactive **Weighted Decision Matrix** (`sum(w × rating) / 5`)

---

## 📊 Key Findings & Architecture

Each `(studentID, courseID)` registration pair is packed into a unique 64-bit key: `(uint64_t(studentID) << 32) | uint64_t(courseID)` behind a unified `IRegistrationSystem` interface.

### Theoretical Complexity

| Data Structure | Lookup | Insert | Delete | Memory (64-bit) | Decision Score |
| :--- | :---: | :---: | :---: | :---: | :---: |
| **Linked List** | $O(n)$ | $O(n)^*$ | $O(n)$ | `count × 16 B` | `0.40` |
| **Sorted Vector** | $O(\log n)$ | $O(n)$ | $O(n)$ | `capacity × 8 B` | `0.66` |
| **Hash Set (Chaining)** | $O(1)$ avg | $O(1)$ avg | $O(1)$ avg | `buckets × 8 B + count × 16 B` | **`0.74`** |

*\*Linked List insert is $O(n)$ due to duplicate scanning prior to $O(1)$ head insertion.*

### Generated Benchmark Charts

| Execution Time vs. N (Log Scale) | Memory Usage vs. N | Special Cases (N = 10,000) |
| :---: | :---: | :---: |
| ![Time vs N](time_vs_n_logscale.png) | ![Memory vs N](memory_vs_n.png) | ![Special Cases](special_cases_n10000.png) |

---

## 🗂️ Repository Structure

```text
campus-course-registration-dsa/
├── index.html                  # Live GitHub Pages dashboard
├── dashboard.html              # Interactive evaluation dashboard
├── main.cpp                    # 4-option C++17 CLI menu
├── Makefile                    # Build script (-O2 -Wall -Wextra)
├── Registration.h              # 64-bit key packing & IRegistrationSystem interface
├── LinkedListRegistry.h        # Approach A: Singly Linked List
├── SortedVectorRegistry.h      # Approach B: Sorted Vector (std::lower_bound)
├── HashSetRegistry.h           # Approach C: Chained Hash Set (rehashing @ LF 0.75)
├── BenchmarkEngine.h           # Seeded workloads, assertions, timing & CSV export
├── benchmark_results.csv       # Raw & summary benchmark dataset
├── plot_charts.py              # Python matplotlib chart generator (300 DPI)
├── time_vs_n_logscale.png      # Execution time chart
├── memory_vs_n.png             # Memory footprint chart
├── special_cases_n10000.png    # Workload pattern comparison chart
├── Project11_Report.pdf        # Full technical lab report
└── Campus_Course_Registration_System_VIP.pptx  # Presentation slides

🚀 Build & Run Locally
Prerequisites
g++ supporting C++17 (MinGW-w64 / GCC / Clang)

Python 3 with matplotlib (optional, for regenerating PNG charts)

Compile & Execute C++ Benchmark Engine
Bash
# Compile with optimizations and warnings
make

# Or compile manually
g++ -std=c++17 -O2 -Wall -Wextra main.cpp -o course_reg

# Run the interactive CLI
./course_reg
Regenerate Charts
Bash
python plot_charts.py
💻 Test Environment
OS: Windows

CPU: Intel Core (4 cores, 8 logical processors, 2.11 GHz base, 6.0 MB L3 cache)

RAM: 8.0 GB DDR4 (2667 MT/s)

Storage: NVMe SSD

👥 Team & Credits
M Bilal Waheed (015450) — @bilalsadozai-eng

M Anas (015452)

Instructor: Shakeel Ahmad

Institution: International Islamic University, Islamabad (IIUI-ISB) · BSSE F25
