CXX := g++
CPPFLAGS := -Isrc
CXXFLAGS := -std=c++17 -Wall -Wextra -pedantic -Werror
DEPFLAGS := -MMD -MP

SOURCES := $(wildcard src/*.cpp)
OBJECTS := $(patsubst src/%.cpp,build/%.o,$(SOURCES))
HEADERS := $(wildcard src/*.h)
CONTRACT_TEST := build/framework_contracts
DOMAIN_TEST := build/domain_model
DOMAIN_OBJECTS := $(addprefix build/grp_11_,Term.o Grade.o Course.o ThesisRecord.o Attempt.o Student.o CourseMaterial.o AcademicAudit.o EligibilityService.o)
PARSER_TEST := build/command_parser
PARSER_OBJECTS := $(addprefix build/grp_11_,CommandParser.o Grade.o Term.o)
SNAPSHOT_TEST := build/snapshot_store
SNAPSHOT_OBJECTS := $(filter-out build/grp_11_main.o,$(OBJECTS))

.PHONY: all clean test framework-check headers-check domain-check parser-check snapshot-check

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

$(DOMAIN_TEST): tests/unit/grp_11_DomainModel.cpp $(HEADERS) $(DOMAIN_OBJECTS) | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $< $(DOMAIN_OBJECTS) -o $@

domain-check: $(DOMAIN_TEST)
	./$(DOMAIN_TEST)

$(PARSER_TEST): tests/unit/grp_11_CommandParserTest.cpp $(HEADERS) $(PARSER_OBJECTS) | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $< $(PARSER_OBJECTS) -o $@

parser-check: $(PARSER_TEST)
	./$(PARSER_TEST)

$(SNAPSHOT_TEST): tests/unit/grp_11_SnapshotStoreTest.cpp $(HEADERS) $(SNAPSHOT_OBJECTS) | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $< $(SNAPSHOT_OBJECTS) -o $@

snapshot-check: $(SNAPSHOT_TEST)
	./$(SNAPSHOT_TEST)

framework-check: headers-check $(CONTRACT_TEST) domain-check parser-check snapshot-check
	./$(CONTRACT_TEST)

test:
	./run_tests.sh

clean:
	$(RM) $(OBJECTS) $(OBJECTS:.o=.d) $(CONTRACT_TEST) $(DOMAIN_TEST) $(PARSER_TEST) $(SNAPSHOT_TEST) acaderp

-include $(OBJECTS:.o=.d)
