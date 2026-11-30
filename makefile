CXX := g++
CXXFLAGS := -std=c++11 -Wall -Wextra -pedantic
TARGET := main.exe

SOURCES := main.cpp
OBJECTS := $(SOURCES:.cpp=.o)

.PHONY: build run clean test

build: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CXX) $(CXXFLAGS) -o $@ $(OBJECTS)

main.o: main.cpp BinarySearchTree.h TreeNode.h BinarySearchTree.cpp TreeNode.cpp

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

run: $(TARGET)
	./$(TARGET)

clean:
	del /Q *.o $(TARGET) 2>NUL || exit /B 0

test:
	@echo "No test target configured."
