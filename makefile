CXX := g++
CXXFLAGS := -std=c++11 -Wall -Wextra -pedantic -pthread

SEQ_TARGET := seq.exe
PARALLEL_TARGET := parallel.exe
SEQ_OBJECT := seq/main.o
PARALLEL_OBJECT := parallel/main.o
PARALLEL_TEST_TARGET := parallel-tests.exe
PARALLEL_TEST_OBJECT := parallel/BinarySearchTreeTest.o
GTEST_ROOT ?= $(subst \,/,$(USERPROFILE))/.local/gtest
GTEST_LIBS ?= -lgtest_main -lgtest

.PHONY: build run build-seq build-parallel build-all run-seq run-parallel clean test

build: build-parallel
run: run-parallel

build-all: build-seq build-parallel

build-seq: $(SEQ_TARGET)

$(SEQ_TARGET): $(SEQ_OBJECT)
	$(CXX) $(CXXFLAGS) -o $@ $(SEQ_OBJECT)

$(SEQ_OBJECT): seq/main.cpp seq/BinarySearchTree.h seq/TreeNode.h seq/BinarySearchTree.cpp seq/TreeNode.cpp
	$(CXX) $(CXXFLAGS) -c seq/main.cpp -o $@

build-parallel: $(PARALLEL_TARGET)

$(PARALLEL_TARGET): $(PARALLEL_OBJECT)
	$(CXX) $(CXXFLAGS) -o $@ $(PARALLEL_OBJECT)

$(PARALLEL_OBJECT): parallel/main.cpp parallel/BinarySearchTree.h parallel/TreeNode.h parallel/BinarySearchTree.cpp parallel/TreeNode.cpp
	$(CXX) $(CXXFLAGS) -c parallel/main.cpp -o $@

run-seq: build-seq
	./$(SEQ_TARGET)

run-parallel: build-parallel
	./$(PARALLEL_TARGET)

clean:
	@if exist seq\*.o del /Q seq\*.o
	@if exist parallel\*.o del /Q parallel\*.o
	@if exist $(SEQ_TARGET) del /Q $(SEQ_TARGET)
	@if exist $(PARALLEL_TARGET) del /Q $(PARALLEL_TARGET)
	@if exist $(PARALLEL_TEST_TARGET) del /Q $(PARALLEL_TEST_TARGET)

$(PARALLEL_TEST_TARGET): $(PARALLEL_TEST_OBJECT)
	$(CXX) $(CXXFLAGS) -o $@ $(PARALLEL_TEST_OBJECT) -L"$(GTEST_ROOT)/lib" $(GTEST_LIBS)

$(PARALLEL_TEST_OBJECT): parallel/BinarySearchTreeTest.cpp parallel/BinarySearchTree.h parallel/TreeNode.h parallel/BinarySearchTree.cpp parallel/TreeNode.cpp
	$(CXX) $(CXXFLAGS) -I"$(GTEST_ROOT)/include" -c parallel/BinarySearchTreeTest.cpp -o $@

test: $(PARALLEL_TEST_TARGET)
	./$(PARALLEL_TEST_TARGET)
