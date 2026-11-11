// group-11
#include "grp_11_Grade.h"
#include "grp_11_Exceptions.h"
#include <string>

namespace acaderp {

namespace {

struct GradeInfo {
    GradeSymbol symbol;
    std::string_view text;
    int points; // -1 means the symbol has no GPA points (S, X, I).
};

// Single table for symbol text and points, so parsing and printing cannot drift.
constexpr GradeInfo kGrades[] = {
    {GradeSymbol::A, "A", 10},      {GradeSymbol::AMinus, "A-", 9},
    {GradeSymbol::B, "B", 8},       {GradeSymbol::BMinus, "B-", 7},
    {GradeSymbol::C, "C", 6},       {GradeSymbol::CMinus, "C-", 5},
    {GradeSymbol::D, "D", 4},       {GradeSymbol::E, "E", 2},
    {GradeSymbol::F, "F", 0},       {GradeSymbol::S, "S", -1},
    {GradeSymbol::X, "X", -1},      {GradeSymbol::I, "I", -1},
};

// Lowest letter that still passes.
constexpr int kPassingPoints = 4; // D

const GradeInfo& infoFor(GradeSymbol symbol) noexcept {
    for (const auto& info : kGrades) {
        if (info.symbol == symbol) {
            return info;
        }
    }
    return kGrades[0]; // Unreachable: every enumerator is in the table.
}

} // namespace

Grade::Grade(GradeSymbol symbol) noexcept : symbol_(symbol) {}

Grade Grade::fromSymbol(std::string_view symbol) {
    for (const auto& info : kGrades) {
        if (info.text == symbol) {
            return Grade(info.symbol);
        }
    }
    throw InvalidGradeSymbolException("Unknown grade symbol '" + std::string(symbol) + "'");
}

GradeSymbol Grade::symbol() const noexcept { return symbol_; }

std::string_view Grade::text() const noexcept { return infoFor(symbol_).text; }

std::optional<int> Grade::points() const noexcept {
    const int value = infoFor(symbol_).points;
    if (value < 0) {
        return std::nullopt;
    }
    return value;
}

bool Grade::isPass() const noexcept {
    if (symbol_ == GradeSymbol::S) {
        return true;
    }
    const auto value = points();
    return value.has_value() && *value >= kPassingPoints;
}

bool Grade::isFinal() const noexcept { return symbol_ != GradeSymbol::I; }

} // namespace acaderp
