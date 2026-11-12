// group-11
#include "grp_11_CommandParser.h"
#include "grp_11_Exceptions.h"
#include <cstddef>
#include <exception>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {

void runCommandLoop(std::istream& input, std::ostream& output,
                    std::ostream& diagnostics) {
    const acaderp::CommandParser parser;
    std::string line;
    std::size_t lineNumber = 0;
    while (std::getline(input, line)) {
        ++lineNumber;
        try {
            const auto command = parser.parse(line);
            if (command.has_value()) {
                throw std::logic_error("Command parsed successfully, but Registrar execution is pending");
            }
        } catch (acaderp::ErpException& error) {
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
