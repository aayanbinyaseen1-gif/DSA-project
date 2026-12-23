CXX      = g++
CXXFLAGS = -std=c++11 -Wall -O2
SOURCES  = $(wildcard backend/*/*.cpp)
HEADERS  = $(wildcard backend/*/*.h)

foodrescue: $(SOURCES) $(HEADERS)
	$(CXX) $(CXXFLAGS) $(SOURCES) -o foodrescue

run: foodrescue
	./foodrescue

# Edge case tests: everything except main.cpp, plus the test program
test: edgecases
	./edgecases

edgecases: tests/EdgeCases.cpp $(SOURCES) $(HEADERS)
	$(CXX) $(CXXFLAGS) tests/EdgeCases.cpp $(filter-out %/main.cpp,$(SOURCES)) -o edgecases

clean:
	rm -f foodrescue foodrescue.exe edgecases
