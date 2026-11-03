// group-11
#ifndef GRP_11_ATTEMPT_H
#define GRP_11_ATTEMPT_H

#include "grp_11_Grade.h"
#include "grp_11_Term.h"
#include "grp_11_ThesisRecord.h"
#include "grp_11_Types.h"
#include <optional>
#include <string>
#include <vector>

namespace acaderp {

class Registrar;

class Attempt {
public:
    Attempt(std::string courseCode, CourseType type, Term term, bool improvement);
    const std::string& courseCode() const noexcept;
    CourseType type() const noexcept;
    const Term& term() const noexcept;
    bool isImprovement() const noexcept;
    bool isOpen() const noexcept;
    // TERMINATED is a closed failed attempt, even though it has no final letter.
    bool isFinal() const noexcept;
    bool isFailed() const noexcept;
    const std::optional<Grade>& finalGrade() const noexcept;
    const std::vector<Grade>& gradeHistory() const noexcept;
    const std::optional<ThesisRecord>& thesisRecord() const noexcept;
    // Explicit invariant-preserving operations; Registrar orchestrates commands.
    // Public operations also permit independent domain tests before Registrar exists.
    void submitGrade(const Term& term, const Grade& grade);
    void convertThesis(const Grade& grade);

private:
    friend class Registrar;

    std::string courseCode_;
    CourseType type_;
    Term term_;
    bool improvement_;
    std::vector<Grade> gradeHistory_;
    // Thesis letters live only inside ThesisRecord; finalGrade() delegates there.
    std::optional<Grade> regularOrSuFinalGrade_;
    std::optional<ThesisRecord> thesis_;
};

} // namespace acaderp

#endif
