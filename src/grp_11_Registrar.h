// group-11
#ifndef GRP_11_REGISTRAR_H
#define GRP_11_REGISTRAR_H

#include "grp_11_AcademicAudit.h"
#include "grp_11_Course.h"
#include "grp_11_EligibilityService.h"
#include "grp_11_ProgramRules.h"
#include "grp_11_Student.h"
#include "grp_11_Term.h"
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace acaderp {

class Registrar {
public:
    void configureProgram(const std::vector<std::pair<std::string, std::string>>& options);
    void addCourse(const CourseDefinition& definition);
    void addStudent(const std::string& roll, const std::string& name);
    void registerCourse(const std::string& roll, const std::string& courseCode,
                        const Term& term);
    void submitGrade(const std::string& roll, const std::string& courseCode,
                     const Term& term, const std::string& symbol);
    void convertThesis(const std::string& roll, const std::string& courseCode,
                       const std::string& symbol);
    GpaSummary gpa(const std::string& roll) const;
    GradeSymbol averageGrade(const std::string& roll) const;
    GraduationResult graduation(const std::string& roll) const;
    EligibilityDecision eligible(const std::string& roll,
                                 const std::string& courseCode,
                                 const Term& term) const;
    std::vector<std::string> transcript(const std::string& roll) const;
    // Bonus: whole-state snapshot. LOAD replaces everything or nothing.
    void save(const std::string& path) const;
    void load(const std::string& path);
    void changeGrade(const std::string& authority, const std::string& roll,
                     const std::string& courseCode, const Term& term,
                     const std::string& symbol, const std::string& reason);

private:
    friend class SnapshotStore;
    ProgramRules rules_;
    CourseCatalogue catalogue_;
    std::unordered_map<std::string, Student> students_;
    AcademicAudit audit_;
    EligibilityService eligibility_;
};

} // namespace acaderp

#endif
