CXX := g++
CXXFLAGS := -std=c++20 -Wall -Wextra -Wpedantic -pthread

TARGET := orderbook
SOURCES := main.cpp Orderbook.cpp

.PHONY: all run clean

all: $(TARGET)

$(TARGET): $(SOURCES)
	$(CXX) $(CXXFLAGS) $(SOURCES) -o $(TARGET)

run: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(TARGET)
