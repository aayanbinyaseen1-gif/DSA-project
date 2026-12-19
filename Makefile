CXX      = g++
CXXFLAGS = -std=c++11 -Wall -O2
SOURCES  = backend/main.cpp backend/FoodRescueSystem.cpp backend/HttpServer.cpp
HEADERS  = $(wildcard backend/*.h)

foodrescue: $(SOURCES) $(HEADERS)
	$(CXX) $(CXXFLAGS) $(SOURCES) -o foodrescue

run: foodrescue
	./foodrescue

clean:
	rm -f foodrescue foodrescue.exe
