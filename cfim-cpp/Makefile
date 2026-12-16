# CFIM — Counterfactual Flow Identification & Intervention Model
# Dependency-free C++17. Two binaries: the certified pipeline and the serving engine.
CXX      ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra
INC      := -Iinclude

.PHONY: all run selftest server clean

all: bin/cfim_selftest bin/cfim_run bin/cfim_server

bin:
	mkdir -p bin checkpoints

bin/cfim_selftest: src/cfim_selftest.cpp include/cfim/*.h | bin
	$(CXX) $(CXXFLAGS) $(INC) src/cfim_selftest.cpp -o $@

bin/cfim_run: src/cfim_run.cpp include/cfim/*.h | bin
	$(CXX) $(CXXFLAGS) $(INC) src/cfim_run.cpp -o $@

bin/cfim_server: src/cfim_server.cpp src/cfim_page.cpp include/cfim/*.h | bin
	$(CXX) $(CXXFLAGS) $(INC) src/cfim_server.cpp src/cfim_page.cpp -o $@

# Full certification pipeline: trains both scenarios, runs all 13 gates + 5
# adversarial controls, writes results.json / REPORT.html / checkpoints/.
# Exit code 0 = SHIP (all gates green). ~4 minutes single-threaded.
run: bin/cfim_run
	./bin/cfim_run

selftest: bin/cfim_selftest
	./bin/cfim_selftest

# Interactive decision engine on the certified checkpoint (default port 8080).
# Serve scenario B with: make server ARGS="8080 checkpoints/model_scmB.txt"
server: bin/cfim_server
	./bin/cfim_server $(ARGS)

clean:
	rm -rf bin
