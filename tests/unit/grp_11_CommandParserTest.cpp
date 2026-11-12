// group-11
#include "grp_11_CommandParser.h"
#include "grp_11_Exceptions.h"
#include <iostream>
#include <stdexcept>
#include <string>

namespace {

using namespace acaderp;

void require(bool condition, const char* message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

template <typename CommandType>
CommandType parseAs(const CommandParser& parser, std::string_view line) {
    const auto command = parser.parse(line);
    require(command && std::holds_alternative<CommandType>(*command), "Unexpected command type");
    return std::get<CommandType>(*command);
}

void requireParseError(const CommandParser& parser, std::string_view line) {
    try {
        parser.parse(line);
    } catch (const ParseException& error) {
        require(error.code() == "E_PARSE" && *error.what() != '\0', "Missing parser diagnostic");
        return;
    }
    throw std::runtime_error("Expected E_PARSE for " + std::string(line));
}

void checkValidCommands(const CommandParser& parser) {
    require(!parser.parse("") && !parser.parse(" \t\r") && !parser.parse("\t# ignored\r"),
            "Blank or comment line returned a command");
    const auto program = parseAs<ProgramCommand>(parser, "PROGRAM mingpa=10.00 total=160");
    require(program.options.size() == 2 && program.options[0].first == "mingpa" &&
            program.options[0].second == "10.00", "PROGRAM options were lost");
    const auto course = parseAs<CourseCommand>(
        parser, "COURSE CS4 THESIS +8 ELECTIVE ANTI=CS1,CS2 PRE=CS3:B-,NSS:S,CS0").definition;
    require(course.code == "CS4" && course.type == CourseType::Thesis && course.credits == 8 &&
            course.category == CourseCategory::Elective &&
            course.antiRequisites == std::vector<std::string>{"CS1", "CS2"} &&
            course.prerequisites.size() == 3 && course.prerequisites[0].courseCode == "CS3" &&
            course.prerequisites[0].minimum == GradeSymbol::BMinus &&
            course.prerequisites[1].minimum == GradeSymbol::S &&
            !course.prerequisites[2].minimum, "COURSE fields were lost");
    const auto outOfRange = parseAs<CourseCommand>(parser, "COURSE X REGULAR -1 OPEN");
    require(outOfRange.definition.credits == -1, "Registrar must see numeric credit range errors");
    const auto student = parseAs<StudentCommand>(parser, " \tSTUDENT\tR1  Asha\t\r");
    require(student.roll == "R1" && student.name == "Asha", "STUDENT fields were lost");
    const auto registration = parseAs<RegisterCommand>(parser, "REGISTER R1 CS4 2025-1");
    require(registration.roll == "R1" && registration.courseCode == "CS4" &&
            registration.term.toString() == "2025-1", "REGISTER fields were lost");
    const auto eligible = parseAs<EligibleCommand>(parser, "ELIGIBLE R1 CS4 2025-2");
    require(eligible.term.toString() == "2025-2", "ELIGIBLE term was lost");
    const auto grade = parseAs<GradeCommand>(parser, "GRADE R1 CS4 2025-1 unknown");
    require(grade.symbol == "unknown", "Registrar must see the raw GRADE symbol");
    const auto convert = parseAs<ConvertCommand>(parser, "CONVERT R1 CS4 A-");
    require(convert.courseCode == "CS4" && convert.symbol == "A-", "CONVERT fields were lost");
    require(parseAs<GpaCommand>(parser, "GPA R1").roll == "R1", "GPA roll was lost");
    require(parseAs<AvgCommand>(parser, "AVG R1").roll == "R1", "AVG roll was lost");
    require(parseAs<GradCommand>(parser, "GRAD R1").roll == "R1", "GRAD roll was lost");
    require(parseAs<TranscriptCommand>(parser, "TRANSCRIPT R1").roll == "R1",
            "TRANSCRIPT roll was lost");
}

void checkMalformedCommands(const CommandParser& parser) {
    for (const auto* line : {
             "UNKNOWN", "gpa R1", "GPA", "AVG R1 R2", "STUDENT R1 Asha Rao",
             "REGISTER R1 CS4 2025-4", "GRADE R1 CS4 25-1 A", "CONVERT R1 CS4",
             "ELIGIBLE R1 CS4 2025-01", "PROGRAM", "PROGRAM total=", "PROGRAM x=1",
             "PROGRAM total=1 total=2", "PROGRAM total=4.0", "PROGRAM mingpa=5.0",
             "PROGRAM mingpa=1x.00", "PROGRAM thesis_min_grade=S", "PROGRAM thesis_min_grade=A+",
             "COURSE X LAB 4 CORE", "COURSE X SU 2 REQUIRED", "COURSE X REGULAR 4abc CORE",
             "COURSE X REGULAR 9223372036854775808 CORE", "COURSE X SU 0 CORE PRE=",
             "COURSE X SU 0 CORE PRE=,A", "COURSE X SU 0 CORE PRE=A,,B",
             "COURSE X SU 0 CORE PRE=A:", "COURSE X SU 0 CORE PRE=:A",
             "COURSE X SU 0 CORE PRE=A:A+", "COURSE X SU 0 CORE ANTI=A,",
             "COURSE X SU 0 CORE ANTI=A:B", "COURSE X SU 0 CORE PRE=A PRE=B"}) {
        requireParseError(parser, line);
    }
}

} // namespace

int main() {
    try {
        const acaderp::CommandParser parser;
        checkValidCommands(parser);
        checkMalformedCommands(parser);
        std::cout << "PASS command parser (11 command types and malformed input)\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "FAIL command parser: " << error.what() << '\n';
        return 1;
    }
}
