// group-11
#ifndef GRP_11_COMMAND_PARSER_H
#define GRP_11_COMMAND_PARSER_H

#include "grp_11_Command.h"
#include <optional>
#include <string_view>

namespace acaderp {

class CommandParser {
public:
    // Ignored line => nullopt; malformed syntax => ParseException (Phase 1).
    std::optional<Command> parse(std::string_view line) const;
};

} // namespace acaderp

#endif
