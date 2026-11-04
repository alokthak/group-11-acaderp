// group-11
#include "grp_11_Term.h"
#include "grp_11_Exceptions.h"
#include <iomanip>
#include <sstream>

namespace acaderp {

Term::Term(int year, int session) noexcept : year_(year), session_(session) {}

Term Term::parse(std::string_view text) {
    if (text.size() != 6 || text[4] != '-' || text[5] < '1' || text[5] > '3') {
        throw ParseException("Term must have the form YYYY-1, YYYY-2 or YYYY-3");
    }
    int year = 0;
    for (std::size_t index = 0; index < 4; ++index) {
        if (text[index] < '0' || text[index] > '9') {
            throw ParseException("Term year must contain exactly four decimal digits");
        }
        year = year * 10 + (text[index] - '0');
    }
    return Term(year, text[5] - '0');
}

int Term::year() const noexcept { return year_; }
int Term::session() const noexcept { return session_; }

std::string Term::toString() const {
    std::ostringstream text;
    text << std::setfill('0') << std::setw(4) << year_ << '-' << session_;
    return text.str();
}

bool Term::operator==(const Term& other) const noexcept {
    return year_ == other.year_ && session_ == other.session_;
}

bool Term::operator!=(const Term& other) const noexcept { return !(*this == other); }

bool Term::operator<(const Term& other) const noexcept {
    return year_ < other.year_ || (year_ == other.year_ && session_ < other.session_);
}

} // namespace acaderp
