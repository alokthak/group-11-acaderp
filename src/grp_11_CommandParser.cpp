// group-11
#include "grp_11_CommandParser.h"
#include "grp_11_Exceptions.h"
#include "grp_11_Grade.h"
#include <algorithm>
#include <charconv>
#include <initializer_list>
#include <string>
#include <utility>
#include <vector>

namespace acaderp {

namespace {

using Tokens = std::vector<std::string_view>;

Tokens tokenize(std::string_view line) {
    Tokens tokens;
    while (true) {
        const auto start = line.find_first_not_of(" \t");
        if (start == std::string_view::npos) {
            return tokens;
        }
        line.remove_prefix(start);
        const auto end = line.find_first_of(" \t");
        tokens.push_back(line.substr(0, end));
        if (end == std::string_view::npos) {
            return tokens;
        }
        line.remove_prefix(end);
    }
}

void requireSize(const Tokens& tokens, std::size_t size) {
    if (tokens.size() != size) {
        throw ParseException("Wrong number of tokens for " + std::string(tokens.front()));
    }
}

bool isDigit(char ch) { return ch >= '0' && ch <= '9'; }

CreditCount parseInteger(std::string_view token, std::string_view field) {
    if (token.size() > 1 && token.front() == '+' && isDigit(token[1])) {
        token.remove_prefix(1);
    }
    CreditCount value = 0;
    const auto end = token.data() + token.size();
    const auto result = std::from_chars(token.data(), end, value);
    if (result.ec != std::errc{} || result.ptr != end) {
        throw ParseException("Invalid integer for " + std::string(field));
    }
    return value;
}

std::pair<std::string_view, std::string_view> parseOption(std::string_view token) {
    const auto equals = token.find('=');
    if (equals == std::string_view::npos || equals == 0 || equals + 1 == token.size() ||
        token.find('=', equals + 1) != std::string_view::npos) {
        throw ParseException("Expected a nonempty key=value option");
    }
    return {token.substr(0, equals), token.substr(equals + 1)};
}

Grade parseOptionGrade(std::string_view token, std::string_view field) {
    try {
        return Grade::fromSymbol(token);
    } catch (const InvalidGradeSymbolException&) {
        throw ParseException("Invalid grade in " + std::string(field));
    }
}

void validateProgramOption(std::string_view key, std::string_view value) {
    if (key == "total" || key == "elective" || key == "thesis_min_credits" || key == "maxload") {
        parseInteger(value, key);
    } else if (key == "mingpa" || key == "thesis_min_gpa") {
        const auto dot = value.find('.');
        if ((dot != 1 && dot != 2) || value.size() != dot + 3 ||
            !std::all_of(value.begin(), value.begin() + dot, isDigit) ||
            !isDigit(value[dot + 1]) || !isDigit(value[dot + 2])) {
            throw ParseException("Expected a GPA with two decimal places for " + std::string(key));
        }
    } else if (key == "thesis_min_grade") {
        if (!parseOptionGrade(value, key).points().has_value()) {
            throw ParseException("thesis_min_grade requires a letter grade");
        }
    } else {
        throw ParseException("Unknown PROGRAM key " + std::string(key));
    }
}

ProgramCommand parseProgram(const Tokens& tokens) {
    if (tokens.size() < 2 || tokens.size() > 8) {
        throw ParseException("PROGRAM expects one to seven options");
    }
    ProgramCommand command;
    for (std::size_t i = 1; i < tokens.size(); ++i) {
        const auto [key, value] = parseOption(tokens[i]);
        validateProgramOption(key, value);
        for (const auto& option : command.options) {
            if (option.first == key) {
                throw ParseException("Duplicate PROGRAM key " + std::string(key));
            }
        }
        command.options.emplace_back(key, value);
    }
    return command;
}

template <typename Enum>
Enum parseChoice(std::string_view token,
                 std::initializer_list<std::pair<std::string_view, Enum>> choices,
                 const char* field) {
    for (const auto& [name, value] : choices) {
        if (token == name) {
            return value;
        }
    }
    throw ParseException("Unknown " + std::string(field) + " " + std::string(token));
}

template <typename AddEntry>
void parseList(std::string_view list, AddEntry addEntry) {
    while (true) {
        const auto comma = list.find(',');
        const auto entry = list.substr(0, comma);
        if (entry.empty()) {
            throw ParseException("Empty entry in course option list");
        }
        addEntry(entry);
        if (comma == std::string_view::npos) {
            return;
        }
        list.remove_prefix(comma + 1);
    }
}

Prerequisite parsePrerequisite(std::string_view entry) {
    const auto colon = entry.find(':');
    const auto code = entry.substr(0, colon);
    if (code.empty()) {
        throw ParseException("Prerequisite course code is empty");
    }
    Prerequisite result{std::string(code), std::nullopt};
    if (colon != std::string_view::npos) {
        result.minimum = parseOptionGrade(entry.substr(colon + 1), "PRE").symbol();
    }
    return result;
}

CourseCommand parseCourse(const Tokens& tokens) {
    if (tokens.size() < 5 || tokens.size() > 7) {
        throw ParseException("COURSE expects four fields and optional PRE and ANTI lists");
    }
    CourseDefinition definition{
        std::string(tokens[1]),
        parseChoice<CourseType>(tokens[2], {{"REGULAR", CourseType::Regular},
                                           {"SU", CourseType::Su},
                                           {"THESIS", CourseType::Thesis}}, "course type"),
        parseInteger(tokens[3], "course credits"),
        parseChoice<CourseCategory>(tokens[4], {{"CORE", CourseCategory::Core},
                                               {"ELECTIVE", CourseCategory::Elective},
                                               {"MANDATORY_SU", CourseCategory::MandatorySu},
                                               {"OPEN", CourseCategory::Open}}, "course category"),
        {}, {}
    };
    for (std::size_t i = 5; i < tokens.size(); ++i) {
        const auto [key, value] = parseOption(tokens[i]);
        if (key == "PRE" && definition.prerequisites.empty()) {
            parseList(value, [&](std::string_view entry) {
                definition.prerequisites.push_back(parsePrerequisite(entry));
            });
        } else if (key == "ANTI" && definition.antiRequisites.empty()) {
            parseList(value, [&](std::string_view entry) {
                if (entry.find(':') != std::string_view::npos) {
                    throw ParseException("ANTI entries contain only course codes");
                }
                definition.antiRequisites.emplace_back(entry);
            });
        } else {
            throw ParseException("Unknown or repeated COURSE option " + std::string(key));
        }
    }
    return CourseCommand{std::move(definition)};
}

template <typename CourseTermCommand>
CourseTermCommand parseCourseTermCommand(const Tokens& tokens) {
    requireSize(tokens, 4);
    return {std::string(tokens[1]), std::string(tokens[2]), Term::parse(tokens[3])};
}

} // namespace

std::optional<Command> CommandParser::parse(std::string_view line) const {
    if (!line.empty() && line.back() == '\r') {
        line.remove_suffix(1);
    }
    const auto first = line.find_first_not_of(" \t");
    if (first == std::string_view::npos || line[first] == '#') {
        return std::nullopt;
    }
    const auto tokens = tokenize(line);
    const auto name = tokens.front();
    if (name == "PROGRAM") {
        return parseProgram(tokens);
    }
    if (name == "COURSE") {
        return parseCourse(tokens);
    }
    if (name == "STUDENT") {
        requireSize(tokens, 3);
        return StudentCommand{std::string(tokens[1]), std::string(tokens[2])};
    }
    if (name == "REGISTER") {
        return parseCourseTermCommand<RegisterCommand>(tokens);
    }
    if (name == "ELIGIBLE") {
        return parseCourseTermCommand<EligibleCommand>(tokens);
    }
    if (name == "GRADE") {
        requireSize(tokens, 5);
        return GradeCommand{std::string(tokens[1]), std::string(tokens[2]),
                            Term::parse(tokens[3]), std::string(tokens[4])};
    }
    if (name == "CONVERT") {
        requireSize(tokens, 4);
        return ConvertCommand{std::string(tokens[1]), std::string(tokens[2]),
                              std::string(tokens[3])};
    }
    if (name == "GPA" || name == "AVG" || name == "GRAD" || name == "TRANSCRIPT") {
        requireSize(tokens, 2);
        const std::string roll(tokens[1]);
        if (name == "GPA") {
            return GpaCommand{roll};
        }
        if (name == "AVG") {
            return AvgCommand{roll};
        }
        if (name == "GRAD") {
            return GradCommand{roll};
        }
        return TranscriptCommand{roll};
    }
    if (name == "SAVE" || name == "LOAD") {
        requireSize(tokens, 2);
        const std::string path(tokens[1]);
        if (name == "SAVE") {
            return SaveCommand{path};
        }
        return LoadCommand{path};
    }
    if (name == "CHANGE") {
        if (tokens.size() < 7) {
            throw ParseException("CHANGE requires authority, roll, course, term, grade and reason");
        }
        std::string reason(tokens[6]);
        for (std::size_t i = 7; i < tokens.size(); ++i) {
            reason += ' ';
            reason += tokens[i];
        }
        return ChangeCommand{std::string(tokens[1]), std::string(tokens[2]),
                             std::string(tokens[3]), Term::parse(tokens[4]),
                             std::string(tokens[5]), std::move(reason)};
    }
    throw ParseException("Unknown command " + std::string(name));
}

} // namespace acaderp
