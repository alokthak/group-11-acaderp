// group-11
#ifndef GRP_11_THESIS_RECORD_H
#define GRP_11_THESIS_RECORD_H

#include "grp_11_Grade.h"
#include "grp_11_Term.h"
#include "grp_11_Types.h"
#include <optional>
#include <vector>

namespace acaderp {

struct ThesisProgress {
    Term term;
    Grade grade;
};

class ThesisRecord {
public:
    explicit ThesisRecord(Term startTerm);
    ThesisState state() const noexcept;
    const Term& startTerm() const noexcept;
    const std::vector<ThesisProgress>& progressHistory() const noexcept;
    const std::optional<Grade>& finalGrade() const noexcept;
    void submitProgress(const Term& term, const Grade& grade);
    void convert(const Grade& grade);

private:
    Term startTerm_;
    ThesisState state_ = ThesisState::Registered;
    std::vector<ThesisProgress> progress_;
    std::optional<Grade> finalGrade_;
};

} // namespace acaderp

#endif
