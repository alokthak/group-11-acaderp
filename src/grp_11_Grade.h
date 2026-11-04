// group-11
#ifndef GRP_11_GRADE_H
#define GRP_11_GRADE_H

#include "grp_11_Types.h"
#include <optional>
#include <string_view>

namespace acaderp {

// No public constructor or setters: creation must validate the symbol.
class Grade {
public:
    static Grade fromSymbol(std::string_view symbol);
    GradeSymbol symbol() const noexcept;
    std::string_view text() const noexcept;
    std::optional<int> points() const noexcept;
    bool isPass() const noexcept;
    bool isFinal() const noexcept;

private:
    explicit Grade(GradeSymbol symbol) noexcept;
    GradeSymbol symbol_;
};

} // namespace acaderp

#endif
