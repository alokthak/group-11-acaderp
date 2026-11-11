// group-11
#include "grp_11_Student.h"
#include <utility>

namespace acaderp {

Student::Student(std::string roll, std::string name)
    : roll_(std::move(roll)), name_(std::move(name)) {}

const std::string& Student::roll() const noexcept { return roll_; }
const std::string& Student::name() const noexcept { return name_; }
const std::vector<Attempt>& Student::attempts() const noexcept { return attempts_; }

// The one counting-attempt rule used by GPA, credits, eligibility and graduation:
// the final attempt with the latest term; equal terms resolve to the later
// registration. Open attempts (pending, I, active thesis) never displace a result.
const Attempt* Student::countingAttempt(const std::string& courseCode) const noexcept {
    const Attempt* counting = nullptr;
    for (const auto& attempt : attempts_) {
        if (attempt.courseCode() != courseCode || !attempt.isFinal()) {
            continue;
        }
        if (counting == nullptr || !(attempt.term() < counting->term())) {
            counting = &attempt;
        }
    }
    return counting;
}

bool Student::hasUsedImprovement(const std::string& courseCode) const noexcept {
    for (const auto& attempt : attempts_) {
        if (attempt.courseCode() == courseCode && attempt.isImprovement()) {
            return true;
        }
    }
    return false;
}

void Student::addAttempt(Attempt attempt) { attempts_.push_back(std::move(attempt)); }

} // namespace acaderp
