CXX      ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra
SANITIZE  = -std=c++17 -O1 -g -Wall -Wextra -fsanitize=address,undefined -fno-omit-frame-pointer

.PHONY: all asan test test-asan clean

all: cvfs

cvfs: cvfs.cpp
	$(CXX) $(CXXFLAGS) -o $@ $<

asan: cvfs-asan

cvfs-asan: cvfs.cpp
	$(CXX) $(SANITIZE) -o $@ $<

test: cvfs
	./tests/run_tests.sh ./cvfs

test-asan: cvfs-asan
	./tests/run_tests.sh ./cvfs-asan

clean:
	rm -f cvfs cvfs-asan
