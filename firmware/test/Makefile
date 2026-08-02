# Host-side tests for the photographic math. No hardware, no PlatformIO.
#
#   make && ./test_exposure

CXX      ?= g++
CXXFLAGS ?= -std=c++17 -Wall -Wextra -I../src
SRC       = test_exposure.cpp ../src/exposure.cpp ../src/body_profile.cpp

test_exposure: $(SRC) ../src/exposure.h ../src/body_profile.h
	$(CXX) $(CXXFLAGS) $(SRC) -o $@

.PHONY: check clean
check: test_exposure
	./test_exposure

clean:
	rm -f test_exposure
