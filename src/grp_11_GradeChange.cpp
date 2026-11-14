// group-11
#include "grp_11_Registrar.h"
#include "grp_11_Exceptions.h"
#include "grp_11_SnapshotStore.h"
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <type_traits>

namespace acaderp {
namespace {

namespace fs = std::filesystem;
constexpr char auditPath[] = "grade-changes.log";

class AuditScratch {
public:
    AuditScratch() {
        const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
        for (int i = 0; i < 100; ++i) {
            auto path = fs::path(".acaderp-audit-" + std::to_string(stamp) + "-" +
                                 std::to_string(i));
            if (fs::create_directory(path)) {
                directory_ = std::move(path);
                return;
            }
        }
        throw SnapshotFileException("Could not create temporary audit directory");
    }

    AuditScratch(const AuditScratch&) = delete;
    AuditScratch& operator=(const AuditScratch&) = delete;

    ~AuditScratch() {
        std::error_code ignored;
        fs::remove_all(directory_, ignored);
    }

    fs::path file() const { return directory_ / "log"; }

private:
    fs::path directory_;
};

void copyExistingAudit(std::ostream& output) {
    std::ifstream previous(auditPath, std::ios::binary);
    if (!previous) {
        throw SnapshotFileException("Could not read the grade audit log");
    }
    char buffer[4096];
    char last = '\n';
    while (previous.read(buffer, sizeof buffer) || previous.gcount() != 0) {
        output.write(buffer, previous.gcount());
        last = buffer[previous.gcount() - 1];
    }
    if (previous.bad() || !previous.eof()) {
        throw SnapshotFileException("Could not copy the grade audit log");
    }
    if (last != '\n') {
        output.put('\n');
    }
}

void recordChange(const std::string& roll, const std::string& courseCode,
                  const Term& term, const Grade& previous, const Grade& replacement,
                  const std::string& reason) {
    try {
        const auto status = fs::symlink_status(auditPath);
        const bool exists = fs::exists(status);
        if (exists && !fs::is_regular_file(status)) {
            throw SnapshotFileException("Grade audit log must be a regular file");
        }
        const AuditScratch scratch;
        const auto temporary = scratch.file();
        std::ofstream output(temporary, std::ios::binary);
        if (!output) {
            throw SnapshotFileException("Could not open the temporary grade audit log");
        }
        if (exists) {
            copyExistingAudit(output);
        }
        const auto seconds = std::chrono::duration_cast<std::chrono::seconds>(
            std::chrono::system_clock::now().time_since_epoch()).count();
        output << seconds << " DEAN " << std::quoted(roll) << ' ' << std::quoted(courseCode)
               << ' ' << term.toString() << ' ' << previous.text() << ' ' << replacement.text()
               << ' ' << std::quoted(reason) << '\n';
        output.close();
        if (!output) {
            throw SnapshotFileException("Could not write the grade audit log");
        }
        fs::rename(temporary, auditPath);
    } catch (const fs::filesystem_error& error) {
        throw SnapshotFileException(error.what());
    }
}

} // namespace

void Registrar::save(const std::string& path) const {
    if (path.find('\0') != std::string::npos) {
        throw SnapshotFileException("Invalid snapshot path");
    }
    try {
        if (fs::weakly_canonical(fs::absolute(path)) ==
            fs::weakly_canonical(fs::absolute(auditPath))) {
            throw SnapshotFileException("SAVE cannot replace the grade audit log");
        }
    } catch (const fs::filesystem_error& error) {
        throw SnapshotFileException(error.what());
    }
    SnapshotStore::save(*this, path);
}

void Registrar::changeGrade(const std::string& authority, const std::string& roll,
                            const std::string& courseCode, const Term& term,
                            const std::string& symbol, const std::string& reason) {
    if (authority != "DEAN") {
        throw ChangeAuthorizationException("CHANGE requires the DEAN token");
    }
    if (reason.find_first_not_of(" \t\r\n") == std::string::npos ||
        reason.find_first_of("\r\n") != std::string::npos ||
        reason.find('\0') != std::string::npos) {
        throw ParseException("CHANGE requires a nonempty single-line reason");
    }
    const auto student = students_.find(roll);
    if (student == students_.end()) {
        throw UnknownStudentException("Unknown student " + roll);
    }
    const auto courseEntry = catalogue_.find(courseCode);
    if (courseEntry == catalogue_.end()) {
        throw UnknownCourseException("Unknown course " + courseCode);
    }
    const Course& course = *courseEntry->second;
    const Grade grade = Grade::fromSymbol(symbol);
    course.validateGrade(grade, course.type() == CourseType::Thesis
                                    ? GradeOperation::Conversion : GradeOperation::Submission);
    if (!grade.isFinal()) {
        throw ChangeStateException("CHANGE requires a final replacement grade");
    }

    Attempt* attempt = nullptr;
    for (auto& entry : student->second.attempts_) {
        if (entry.courseCode() == courseCode && entry.term() == term) {
            attempt = &entry;
        }
    }
    if (!attempt) {
        throw NotRegisteredException("No registration for " + courseCode + " in " + term.toString());
    }
    if (!attempt->finalGrade()) {
        throw ChangeStateException("CHANGE requires an existing final grade");
    }

    const Grade previous = *attempt->finalGrade();
    if (attempt->thesis_) {
        ThesisRecord revised(term);
        for (const auto& progress : attempt->thesis_->progressHistory()) {
            revised.submitProgress(progress.term, progress.grade);
        }
        revised.convert(grade);
        static_assert(std::is_nothrow_move_assignable_v<ThesisRecord>);
        recordChange(roll, courseCode, term, previous, grade, reason);
        *attempt->thesis_ = std::move(revised);
    } else {
        static_assert(std::is_nothrow_copy_assignable_v<Grade>);
        recordChange(roll, courseCode, term, previous, grade, reason);
        attempt->gradeHistory_.back() = grade;
        *attempt->regularOrSuFinalGrade_ = grade;
    }
}

} // namespace acaderp
