// group-11
#ifndef GRP_11_TERM_H
#define GRP_11_TERM_H

#include <string>
#include <string_view>

namespace acaderp {

// Shared validated value type, implemented at G0 to unblock both workstreams.
class Term {
public:
    static Term parse(std::string_view text);
    int year() const noexcept;
    int session() const noexcept;
    std::string toString() const;
    bool operator==(const Term& other) const noexcept;
    bool operator!=(const Term& other) const noexcept;
    bool operator<(const Term& other) const noexcept;

private:
    Term(int year, int session) noexcept;
    int year_;
    int session_;
};

} // namespace acaderp

#endif
