CXX      ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra
TARGET   = registration_bench
SRC      = main.cpp
HDRS     = Registration.h LinkedListRegistry.h SortedVectorRegistry.h HashSetRegistry.h BenchmarkEngine.h

.PHONY: all run bench plot clean

all: $(TARGET)

$(TARGET): $(SRC) $(HDRS)
	$(CXX) $(CXXFLAGS) $(SRC) -o $(TARGET)

run: $(TARGET)
	./$(TARGET)

# Runs menu option 3 non-interactively, then exits.
bench: $(TARGET)
	printf '3\n0\n' | ./$(TARGET)

plot:
	python3 plot_charts.py benchmark_results.csv

clean:
	rm -f $(TARGET) benchmark_results.csv time_vs_n_logscale.png memory_vs_n.png special_cases_n10000.png
