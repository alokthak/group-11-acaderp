// group-11
#include "grp_11_ThesisRecord.h"
#include "grp_11_Exceptions.h"

namespace acaderp {

namespace {

// Closed states reject every further GRADE or CONVERT.
void requireOpen(ThesisState state) {
    if (state == ThesisState::Terminated) {
        throw ThesisTerminatedException("Thesis attempt has been terminated");
    }
    if (state == ThesisState::Final) {
        throw GradeAlreadyFinalException("Thesis attempt already has a final grade");
    }
}

ThesisState nextState(ThesisState current, GradeSymbol progress) noexcept {
    if (progress == GradeSymbol::S) {
        return ThesisState::InProgress;
    }
    // X: first X puts the thesis at risk; a second consecutive X terminates it.
    return current == ThesisState::AtRisk ? ThesisState::Terminated : ThesisState::AtRisk;
}

} // namespace

ThesisRecord::ThesisRecord(Term startTerm) : startTerm_(startTerm) {}

ThesisState ThesisRecord::state() const noexcept { return state_; }
const Term& ThesisRecord::startTerm() const noexcept { return startTerm_; }

const std::vector<ThesisProgress>& ThesisRecord::progressHistory() const noexcept {
    return progress_;
}

const std::optional<Grade>& ThesisRecord::finalGrade() const noexcept { return finalGrade_; }

void ThesisRecord::submitProgress(const Term& term, const Grade& grade) {
    const auto symbol = grade.symbol();
    if (symbol != GradeSymbol::S && symbol != GradeSymbol::X) {
        throw GradeTypeMismatchException("Thesis progress grade must be S or X");
    }
    requireOpen(state_);
    // A term that already has a progress grade is final for that term; this is
    // checked before chronology so a repeat is E_GRADE_FINAL, not a transition error.
    for (const auto& entry : progress_) {
        if (entry.term == term) {
            throw GradeAlreadyFinalException("Thesis progress already recorded for " +
                                             term.toString());
        }
    }
    if (term < startTerm_) {
        throw InvalidThesisTransitionException("Progress term precedes thesis registration");
    }
    if (!progress_.empty() && !(progress_.back().term < term)) {
        throw InvalidThesisTransitionException("Progress terms must strictly increase");
    }
    const ThesisState next = nextState(state_, symbol);
    // push_back is the only step that can throw; state changes only after it succeeds.
    progress_.push_back(ThesisProgress{term, grade});
    state_ = next;
}

void ThesisRecord::convert(const Grade& grade) {
    if (!grade.points().has_value()) {
        throw GradeTypeMismatchException("Thesis conversion requires a letter grade");
    }
    requireOpen(state_);
    if (state_ != ThesisState::InProgress) {
        throw InvalidThesisTransitionException("Only an IN_PROGRESS thesis can be converted");
    }
    finalGrade_ = grade;
    state_ = ThesisState::Final;
}

} // namespace acaderp
