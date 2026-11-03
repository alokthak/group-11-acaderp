// group-11
#ifndef GRP_11_STUDENT_H
#define GRP_11_STUDENT_H

#include "grp_11_Attempt.h"
#include <string>
#include <vector>

namespace acaderp {

class Registrar;

class Student {
public:
    Student(std::string roll, std::string name);
    const std::string& roll() const noexcept;
    const std::string& name() const noexcept;
    const std::vector<Attempt>& attempts() const noexcept;
    // Non-owning view; never retain across a mutation of this Student.
    const Attempt* countingAttempt(const std::string& courseCode) const noexcept;
    bool hasUsedImprovement(const std::string& courseCode) const noexcept;
    // Append a validated registration/record; catalogue eligibility belongs to Registrar.
    // No mutable container access is exposed.
    void addAttempt(Attempt attempt);

private:
    friend class Registrar;
    std::string roll_;
    std::string name_;
    std::vector<Attempt> attempts_;
};

} // namespace acaderp

#endif
