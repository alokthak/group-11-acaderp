CXX := g++
CPPFLAGS := -Isrc
CXXFLAGS := -std=c++17 -Wall -Wextra -pedantic -Werror
DEPFLAGS := -MMD -MP

SOURCES := $(wildcard src/*.cpp)
OBJECTS := $(patsubst src/%.cpp,build/%.o,$(SOURCES))
HEADERS := $(wildcard src/*.h)
CONTRACT_TEST := build/framework_contracts

.PHONY: all clean test framework-check headers-check

all: acaderp

acaderp: $(OBJECTS)
	$(CXX) $(CXXFLAGS) $(OBJECTS) -o $@

build/%.o: src/%.cpp | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(DEPFLAGS) -c $< -o $@

build:
	mkdir -p build

$(CONTRACT_TEST): tests/unit/grp_11_FrameworkContracts.cpp $(HEADERS) build/grp_11_Term.o | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $< build/grp_11_Term.o -o $@

headers-check:
	@for header in $(HEADERS); do \
		printf '#include "%s"\n' "$$header" | \
		$(CXX) $(CPPFLAGS) $(CXXFLAGS) -x c++ -fsyntax-only - || exit 1; \
	done

framework-check: headers-check $(CONTRACT_TEST)
	./$(CONTRACT_TEST)

test:
	./run_tests.sh

clean:
	$(RM) $(OBJECTS) $(OBJECTS:.o=.d) $(CONTRACT_TEST) acaderp

-include $(OBJECTS:.o=.d)
