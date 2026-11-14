// group-11
#include "grp_11_SnapshotStore.h"
#include "grp_11_CommandParser.h"
#include "grp_11_Exceptions.h"
#include <algorithm>
#include <cerrno>
#include <cstdio>
#include <fstream>
#include <optional>
#include <ostream>
#include <random>
#include <sstream>
#include <stdexcept>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace acaderp {
namespace {

constexpr const char* kHeader = "ACADERP-SNAPSHOT 1";

const char* symbolText(GradeSymbol symbol) {
    switch (symbol) {
    case GradeSymbol::A: return "A";
    case GradeSymbol::AMinus: return "A-";
    case GradeSymbol::B: return "B";
    case GradeSymbol::BMinus: return "B-";
    case GradeSymbol::C: return "C";
    case GradeSymbol::CMinus: return "C-";
    case GradeSymbol::D: return "D";
    case GradeSymbol::E: return "E";
    case GradeSymbol::F: return "F";
    case GradeSymbol::S: return "S";
    case GradeSymbol::X: return "X";
    case GradeSymbol::I: return "I";
    }
    throw std::logic_error("Unknown grade symbol");
}

const char* typeText(CourseType type) {
    switch (type) {
    case CourseType::Regular: return "REGULAR";
    case CourseType::Su: return "SU";
    case CourseType::Thesis: return "THESIS";
    }
    throw std::logic_error("Unknown course type");
}

const char* categoryText(CourseCategory category) {
    switch (category) {
    case CourseCategory::Core: return "CORE";
    case CourseCategory::Elective: return "ELECTIVE";
    case CourseCategory::MandatorySu: return "MANDATORY_SU";
    case CourseCategory::Open: return "OPEN";
    }
    throw std::logic_error("Unknown course category");
}

std::string gpaText(GpaHundredths hundredths) {
    const auto fraction = hundredths % 100;
    return std::to_string(hundredths / 100) + (fraction < 10 ? ".0" : ".") +
           std::to_string(fraction);
}

void writeProgram(const ProgramRules& rules, std::ostream& output) {
    output << "PROGRAM total=" << rules.totalCredits << " elective=" << rules.electiveCredits
           << " mingpa=" << gpaText(rules.minimumGpa)
           << " thesis_min_grade=" << symbolText(rules.thesisMinimumGrade)
           << " thesis_min_credits=" << rules.thesisMinimumCredits
           << " thesis_min_gpa=" << gpaText(rules.thesisMinimumGpa)
           << " maxload=" << rules.maximumTermLoad << '\n';
}

void writeCourse(const Course& course, std::ostream& output) {
    output << "COURSE " << course.code() << ' ' << typeText(course.type()) << ' '
           << course.credits() << ' ' << categoryText(course.category());
    const char* separator = " PRE=";
    for (const auto& requirement : course.prerequisites()) {
        output << separator << requirement.courseCode;
        if (requirement.minimum) {
            output << ':' << symbolText(*requirement.minimum);
        }
        separator = ",";
    }
    separator = " ANTI=";
    for (const auto& code : course.antiRequisites()) {
        output << separator << code;
        separator = ",";
    }
    output << '\n';
}

// Prerequisites must already exist when a COURSE line is replayed, so courses
// are written prerequisites-first (alphabetical among the ready ones).
void writeCatalogue(const CourseCatalogue& catalogue, std::ostream& output) {
    std::vector<std::string> pending;
    for (const auto& entry : catalogue) {
        pending.push_back(entry.first);
    }
    std::sort(pending.begin(), pending.end());
    std::unordered_set<std::string> written;
    while (!pending.empty()) {
        const auto ready = std::find_if(pending.begin(), pending.end(), [&](const auto& code) {
            const auto& requirements = catalogue.at(code)->prerequisites();
            return std::all_of(requirements.begin(), requirements.end(),
                               [&](const Prerequisite& requirement) {
                                   return written.count(requirement.courseCode) != 0;
                               });
        });
        if (ready == pending.end()) {
            throw std::logic_error("Course prerequisites form a cycle");
        }
        writeCourse(*catalogue.at(*ready), output);
        written.insert(*ready);
        pending.erase(ready);
    }
}

void writeAttempt(const std::string& roll, const Attempt& attempt, std::ostream& output) {
    output << "ATTEMPT " << roll << ' ' << attempt.courseCode() << ' '
           << attempt.term().toString() << ' ' << (attempt.isImprovement() ? 1 : 0) << '\n';
    if (const auto& thesis = attempt.thesisRecord()) {
        for (const auto& progress : thesis->progressHistory()) {
            output << "PROGRESS " << progress.term.toString() << ' ' << progress.grade.text()
                   << '\n';
        }
        if (thesis->finalGrade()) {
            output << "CONVERT " << thesis->finalGrade()->text() << '\n';
        }
        return;
    }
    for (const auto& grade : attempt.gradeHistory()) {
        output << "GRADE " << attempt.term().toString() << ' ' << grade.text() << '\n';
    }
}

std::vector<std::string> splitTokens(const std::string& line) {
    std::vector<std::string> tokens;
    std::istringstream stream(line);
    std::string token;
    while (stream >> token) {
        tokens.push_back(token);
    }
    return tokens;
}

// Rebuilds a registrar line by line. PROGRAM, COURSE and STUDENT lines go through
// the normal parser and Registrar validation; attempts are restored directly.
class SnapshotReader {
public:
    SnapshotReader(Registrar& target, const CourseCatalogue& catalogue,
                   std::unordered_map<std::string, Student>& students)
        : target_(target), catalogue_(catalogue), students_(students) {}

    void readLine(std::string line) {
        ++lineNumber_;
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        if (ended_) {
            fail("content after END");
        }
        const auto tokens = splitTokens(line);
        if (!headerSeen_) {
            if (line != kHeader) {
                fail("missing or unsupported snapshot header");
            }
            headerSeen_ = true;
            return;
        }
        if (tokens.empty()) {
            fail("blank line");
        }
        const std::string& kind = tokens.front();
        if (kind == "PROGRAM" || kind == "COURSE" || kind == "STUDENT") {
            flushAttempt();
            applyEntity(kind, line);
        } else if (kind == "ATTEMPT") {
            flushAttempt();
            startAttempt(tokens);
        } else if (kind == "GRADE" || kind == "PROGRESS") {
            applyGrade(tokens);
        } else if (kind == "CONVERT") {
            applyConversion(tokens);
        } else if (kind == "END") {
            requireCount(tokens, 1);
            flushAttempt();
            ended_ = true;
        } else {
            fail("unknown record " + kind);
        }
    }

    void finish() const {
        if (!headerSeen_) {
            throw SnapshotFormatException("Snapshot is empty");
        }
        if (!ended_) {
            throw SnapshotFormatException("Snapshot is truncated: missing END");
        }
    }

    std::size_t lineNumber() const noexcept { return lineNumber_; }

    [[noreturn]] void fail(const std::string& reason) const { failAt(lineNumber_, reason); }

    [[noreturn]] static void failAt(std::size_t line, const std::string& reason) {
        throw SnapshotFormatException("Snapshot line " + std::to_string(line) + ": " + reason);
    }

private:
    void requireCount(const std::vector<std::string>& tokens, std::size_t count) const {
        if (tokens.size() != count) {
            fail("wrong number of fields for " + tokens.front());
        }
    }

    void applyEntity(const std::string& kind, const std::string& line) {
        const auto command = parser_.parse(line);
        if (kind == "PROGRAM") {
            target_.configureProgram(std::get<ProgramCommand>(*command).options);
        } else if (kind == "COURSE") {
            target_.addCourse(std::get<CourseCommand>(*command).definition);
        } else {
            const auto& student = std::get<StudentCommand>(*command);
            target_.addStudent(student.roll, student.name);
        }
    }

    void startAttempt(const std::vector<std::string>& tokens) {
        requireCount(tokens, 5);
        const auto& roll = tokens[1];
        const auto course = catalogue_.find(tokens[2]);
        if (students_.count(roll) == 0) {
            fail("attempt for unknown student " + roll);
        }
        if (course == catalogue_.end()) {
            fail("attempt for unknown course " + tokens[2]);
        }
        if (tokens[4] != "0" && tokens[4] != "1") {
            fail("improvement flag must be 0 or 1");
        }
        attempt_.emplace(tokens[2], course->second->type(), Term::parse(tokens[3]),
                         tokens[4] == "1");
        attemptRoll_ = roll;
        attemptLine_ = lineNumber_;
        attemptCourse_ = course->second.get();
    }

    void applyGrade(const std::vector<std::string>& tokens) {
        requireCount(tokens, 3);
        if (!attempt_) {
            fail(tokens.front() + " without a preceding ATTEMPT");
        }
        const bool thesis = attemptCourse_->type() == CourseType::Thesis;
        if ((tokens.front() == "PROGRESS") != thesis) {
            fail("PROGRESS is for theses and GRADE for other courses");
        }
        const Grade grade = Grade::fromSymbol(tokens[2]);
        attemptCourse_->validateGrade(grade, GradeOperation::Submission);
        attempt_->submitGrade(Term::parse(tokens[1]), grade);
    }

    void applyConversion(const std::vector<std::string>& tokens) {
        requireCount(tokens, 2);
        if (!attempt_) {
            fail("CONVERT without a preceding ATTEMPT");
        }
        const Grade grade = Grade::fromSymbol(tokens[1]);
        attemptCourse_->validateGrade(grade, GradeOperation::Conversion);
        attempt_->convertThesis(grade);
    }

    // History loads without eligibility, but REGISTER's E3 invariant must hold:
    // a student never has two open attempts (pending, I or unfinished thesis)
    // in the same course.
    void flushAttempt() {
        if (!attempt_) {
            return;
        }
        Student& student = students_.at(attemptRoll_);
        if (attempt_->isOpen()) {
            for (const auto& existing : student.attempts()) {
                if (existing.courseCode() == attempt_->courseCode() && existing.isOpen()) {
                    failAt(attemptLine_, "second open attempt for " + attemptRoll_ + " in " +
                                             attempt_->courseCode());
                }
            }
        }
        student.addAttempt(std::move(*attempt_));
        attempt_.reset();
    }

    Registrar& target_;
    const CourseCatalogue& catalogue_;
    std::unordered_map<std::string, Student>& students_;
    const CommandParser parser_{};
    std::size_t lineNumber_ = 0;
    bool headerSeen_ = false;
    bool ended_ = false;
    std::optional<Attempt> attempt_;
    std::string attemptRoll_;
    std::size_t attemptLine_ = 0;
    const Course* attemptCourse_ = nullptr;
};

// Creates a temporary file beside the destination that did not exist before
// ("x" = exclusive create, C11/C++17), so SAVE never overwrites or removes a
// file it did not create. Returns nullptr if no such file can be created.
std::FILE* createUniqueTemporary(const std::string& path, std::string& name) {
    static std::mt19937_64 generator{std::random_device{}()};
    for (int attempt = 0; attempt < 100; ++attempt) {
        std::ostringstream candidate;
        candidate << path << ".tmp-" << std::hex << generator();
        errno = 0;
        if (std::FILE* file = std::fopen(candidate.str().c_str(), "wbx")) {
            name = candidate.str();
            return file;
        }
        if (errno != EEXIST) {
            return nullptr;
        }
    }
    return nullptr;
}

} // namespace

void SnapshotStore::write(const Registrar& registrar, std::ostream& output) {
    output << kHeader << '\n';
    writeProgram(registrar.rules_, output);
    writeCatalogue(registrar.catalogue_, output);
    std::vector<const Student*> students;
    for (const auto& entry : registrar.students_) {
        students.push_back(&entry.second);
    }
    std::sort(students.begin(), students.end(),
              [](const Student* a, const Student* b) { return a->roll() < b->roll(); });
    for (const Student* student : students) {
        output << "STUDENT " << student->roll() << ' ' << student->name() << '\n';
        for (const auto& attempt : student->attempts()) {
            writeAttempt(student->roll(), attempt, output);
        }
    }
    output << "END\n";
}

Registrar SnapshotStore::read(std::istream& input) {
    Registrar restored;
    SnapshotReader reader(restored, restored.catalogue_, restored.students_);
    std::string line;
    try {
        while (std::getline(input, line)) {
            reader.readLine(line);
        }
    } catch (const SnapshotFormatException&) {
        throw;
    } catch (const ErpException& error) {
        // A record that breaks a domain rule makes the whole snapshot malformed.
        reader.fail(std::string(error.code()) + " " + error.what());
    }
    if (input.bad()) {
        throw SnapshotFileException("Failed while reading the snapshot");
    }
    reader.finish();
    return restored;
}

void SnapshotStore::save(const Registrar& registrar, const std::string& path) {
    std::ostringstream text;
    write(registrar, text);
    std::string temporary;
    std::FILE* file = createUniqueTemporary(path, temporary);
    if (!file) {
        throw SnapshotFileException("Cannot create a temporary file for snapshot " + path);
    }
    const std::string data = text.str();
    const bool written = std::fwrite(data.data(), 1, data.size(), file) == data.size();
    const bool closed = std::fclose(file) == 0;
    if (!written || !closed) {
        std::remove(temporary.c_str()); // Only the file this save created.
        throw SnapshotFileException("Cannot write snapshot " + path);
    }
    if (std::rename(temporary.c_str(), path.c_str()) != 0) {
        std::remove(temporary.c_str());
        throw SnapshotFileException("Cannot replace snapshot " + path);
    }
}

void SnapshotStore::load(Registrar& registrar, const std::string& path) {
    std::ifstream input(path, std::ios::binary);
    if (!input) {
        throw SnapshotFileException("Cannot open snapshot " + path);
    }
    Registrar restored = read(input);
    registrar = std::move(restored); // Only reached once the whole file is valid.
}

} // namespace acaderp
