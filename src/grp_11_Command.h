// group-11
#ifndef GRP_11_COMMAND_H
#define GRP_11_COMMAND_H

#include "grp_11_Course.h"
#include "grp_11_Term.h"
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace acaderp {

struct ProgramCommand { std::vector<std::pair<std::string, std::string>> options; };
struct CourseCommand { CourseDefinition definition; };
struct StudentCommand { std::string roll; std::string name; };
struct RegisterCommand { std::string roll; std::string courseCode; Term term; };
struct GradeCommand { std::string roll; std::string courseCode; Term term; std::string symbol; };
struct ConvertCommand { std::string roll; std::string courseCode; std::string symbol; };
struct GpaCommand { std::string roll; };
struct AvgCommand { std::string roll; };
struct GradCommand { std::string roll; };
struct EligibleCommand { std::string roll; std::string courseCode; Term term; };
struct TranscriptCommand { std::string roll; };
struct SaveCommand { std::string path; };
struct LoadCommand { std::string path; };
struct ChangeCommand {
    std::string authority;
    std::string roll;
    std::string courseCode;
    Term term;
    std::string symbol;
    std::string reason;
};

using Command = std::variant<ProgramCommand, CourseCommand, StudentCommand,
                             RegisterCommand, GradeCommand, ConvertCommand,
                             GpaCommand, AvgCommand, GradCommand,
                             EligibleCommand, TranscriptCommand, SaveCommand,
                             LoadCommand, ChangeCommand>;

} // namespace acaderp

#endif
