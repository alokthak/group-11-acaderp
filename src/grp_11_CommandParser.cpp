// group-11
#include "grp_11_CommandParser.h"
#include <stdexcept>

namespace acaderp {

std::optional<Command> CommandParser::parse(std::string_view line) const {
    const auto first = line.find_first_not_of(" \t\r");
    if (first == std::string_view::npos || line[first] == '#') {
        return std::nullopt;
    }
    // Deliberate scaffold boundary, not a domain/parse error or fake success.
    throw std::logic_error("Phase 0 framework: command parsing and execution are not implemented");
}

} // namespace acaderp
