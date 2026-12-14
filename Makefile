CXX ?= c++
CXXFLAGS ?= -std=c++17 -O2 -Wall

naisim: src/naisim.cpp src/nai3x3_mc.h src/nai3x3_data.ipp
	$(CXX) $(CXXFLAGS) -o $@ src/naisim.cpp

# the tables, from reference/data (tools/fetch-data.sh fetches it)
tables:
	python3 -I tools/mkdetdata.py > src/nai3x3_data.ipp

check:
	python3 tests/detector.py

.PHONY: tables check
