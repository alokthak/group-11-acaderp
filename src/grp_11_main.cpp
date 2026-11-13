// group-11
#include "grp_11_CommandParser.h"
#include "grp_11_Exceptions.h"
#include "grp_11_Registrar.h"
#include <cstddef>
#include <exception>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {

using namespace acaderp;

const char* letterText(GradeSymbol symbol) {
    switch (symbol) {
    case GradeSymbol::A: return "A";
    case GradeSymbol::AMinus: return "A-";
    case GradeSymbol::B: return "B";
    case GradeSymbol::BMinus: return "B-";
    case GradeSymbol::C: return "C";
    case GradeSymbol::CMinus: return "C-";
    case GradeSymbol::D: return "D";
    case GradeSymbol::E: return "E";
    case GradeSymbol::F: return "F";
    case GradeSymbol::I:
    case GradeSymbol::S:
    case GradeSymbol::X:
        break;
    }
    throw std::logic_error("AVG must return a letter grade");
}

struct ExecuteCommand {
    Registrar& registrar;
    std::ostream& output;

    void operator()(const ProgramCommand& command) const {
        registrar.configureProgram(command.options);
    }
    void operator()(const CourseCommand& command) const {
        registrar.addCourse(command.definition);
    }
    void operator()(const StudentCommand& command) const {
        registrar.addStudent(command.roll, command.name);
    }
    void operator()(const RegisterCommand& command) const {
        registrar.registerCourse(command.roll, command.courseCode, command.term);
    }
    void operator()(const GradeCommand& command) const {
        registrar.submitGrade(command.roll, command.courseCode, command.term, command.symbol);
    }
    void operator()(const ConvertCommand& command) const {
        registrar.convertThesis(command.roll, command.courseCode, command.symbol);
    }
    void operator()(const GpaCommand& command) const {
        const auto hundredths = registrar.gpa(command.roll).roundedHundredths;
        const auto fraction = hundredths % 100;
        output << "GPA " << command.roll << ' ' << hundredths / 100 << '.'
               << (fraction < 10 ? "0" : "") << fraction << '\n';
    }
    void operator()(const AvgCommand& command) const {
        const auto letter = letterText(registrar.averageGrade(command.roll));
        output << "AVG " << command.roll << ' ' << letter << '\n';
    }
    void operator()(const EligibleCommand&) const {
        throw std::logic_error("ELIGIBLE execution is pending");
    }
    void operator()(const GradCommand&) const {
        throw std::logic_error("GRAD execution is pending");
    }
    void operator()(const TranscriptCommand&) const {
        throw std::logic_error("TRANSCRIPT execution is pending");
    }
};

void runCommandLoop(std::istream& input, std::ostream& output,
                    std::ostream& diagnostics) {
    const CommandParser parser;
    Registrar registrar;
    std::string line;
    std::size_t lineNumber = 0;
    while (std::getline(input, line)) {
        ++lineNumber;
        try {
            const auto command = parser.parse(line);
            if (command.has_value()) {
                std::visit(ExecuteCommand{registrar, output}, *command);
            }
        } catch (const ErpException& error) {
            output << "ERROR " << lineNumber << ' ' << error.code() << '\n';
            diagnostics << error.what() << '\n';
        }
    }
    if (input.bad()) {
        throw std::runtime_error("Failed to read the command stream");
    }
}

} // namespace

int main() {
    try {
        runCommandLoop(std::cin, std::cout, std::cerr);
        return 0;
    } catch (std::exception& error) {
        std::cout << "FATAL\n";
        std::cerr << error.what() << '\n';
        return 2;
    } catch (...) {
        std::cout << "FATAL\n";
        std::cerr << "Unexpected non-standard exception\n";
        return 2;
    }
}
