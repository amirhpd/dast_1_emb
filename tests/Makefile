# Host-side unit tests for the pure logic in src/core. Usage: make -C tests
CXX      ?= g++
CXXFLAGS ?= -std=c++17 -Wall -Wextra -Werror -O1
CORE     := ../src/core
SRCS     := test_core.cpp $(CORE)/protocol.cpp $(CORE)/joint_math.cpp

.PHONY: test clean
test: build/test_core
	./build/test_core

build/test_core: $(SRCS) $(CORE)/protocol.h $(CORE)/joint_math.h
	@mkdir -p build
	$(CXX) $(CXXFLAGS) -o $@ $(SRCS) -lm

clean:
	rm -rf build
