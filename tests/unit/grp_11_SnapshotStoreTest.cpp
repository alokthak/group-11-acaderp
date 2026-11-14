// group-11
// Bonus SAVE/LOAD checks (Arjun): a saved snapshot restored into a fresh
// Registrar answers every query identically and re-saves byte-for-byte; missing,
// unwritable and malformed files leave the current records untouched.
#include "grp_11_Exceptions.h"
#include "grp_11_Registrar.h"
#include "grp_11_SnapshotStore.h"
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

using namespace acaderp;

int checks = 0;

void require(bool condition, const std::string& message) {
    ++checks;
    if (!condition) {
        throw std::runtime_error(message);
    }
}

void requireCode(const std::function<void()>& action, const std::string& code,
                 const std::string& message) {
    ++checks;
    try {
        action();
    } catch (const ErpException& error) {
        if (error.code() != code) {
            throw std::runtime_error(message + ": got " + error.code());
        }
        return;
    }
    throw std::runtime_error(message + ": no exception");
}

Term t(const char* text) { return Term::parse(text); }

CourseDefinition course(const char* code, CourseType type, CreditCount credits,
                        CourseCategory category, std::vector<Prerequisite> pre = {},
                        std::vector<std::string> anti = {}) {
    return CourseDefinition{code, type, credits, category, std::move(pre), std::move(anti)};
}

// Covers non-default settings, PRE with and without minima, ANTI, SU, I grades,
// improvement, retakes, and theses that are terminated, converted and open.
Registrar buildRegistrar() {
    Registrar r;
    r.configureProgram({{"total", "20"}, {"elective", "3"}, {"mingpa", "5.50"},
                        {"thesis_min_grade", "B-"}, {"thesis_min_credits", "4"},
                        {"thesis_min_gpa", "4.00"}, {"maxload", "30"}});
    const auto R = CourseType::Regular;
    r.addCourse(course("C1", R, 4, CourseCategory::Core));
    r.addCourse(course("C2", R, 4, CourseCategory::Core, {{"C1", GradeSymbol::C}}));
    r.addCourse(course("E1", R, 3, CourseCategory::Elective, {}, {"Z9"}));
    r.addCourse(course("NSS", CourseType::Su, 0, CourseCategory::MandatorySu));
    r.addCourse(course("TH", CourseType::Thesis, 8, CourseCategory::Core, {{"C1", std::nullopt}}));
    r.addCourse(course("A0", R, 2, CourseCategory::Open, {{"NSS", GradeSymbol::S}}));

    r.addStudent("R1", "Ana");
    r.registerCourse("R1", "C1", t("2024-1"));
    r.submitGrade("R1", "C1", t("2024-1"), "I");
    r.submitGrade("R1", "C1", t("2024-1"), "D");
    r.registerCourse("R1", "C1", t("2024-2")); // improvement
    r.submitGrade("R1", "C1", t("2024-2"), "C-");
    r.registerCourse("R1", "NSS", t("2024-1"));
    r.submitGrade("R1", "NSS", t("2024-1"), "X");
    r.registerCourse("R1", "NSS", t("2024-2"));
    r.submitGrade("R1", "NSS", t("2024-2"), "S");
    r.registerCourse("R1", "TH", t("2024-3"));
    r.submitGrade("R1", "TH", t("2024-3"), "X");
    r.submitGrade("R1", "TH", t("2025-1"), "X"); // terminated
    r.registerCourse("R1", "TH", t("2025-2"));
    r.submitGrade("R1", "TH", t("2025-2"), "S");
    r.convertThesis("R1", "TH", "B");
    r.registerCourse("R1", "E1", t("2025-3"));    // pending

    r.addStudent("R2", "Ben");
    r.registerCourse("R2", "C1", t("2024-1"));
    r.submitGrade("R2", "C1", t("2024-1"), "A");
    r.registerCourse("R2", "TH", t("2024-2"));
    r.submitGrade("R2", "TH", t("2024-2"), "X");
    r.submitGrade("R2", "TH", t("2024-3"), "S");  // in progress after recovery

    r.addStudent("R3", "Cy");                     // no records
    return r;
}

std::string snapshotText(const Registrar& registrar) {
    std::ostringstream text;
    SnapshotStore::write(registrar, text);
    return text.str();
}

// Every query result for every student and course, as printable text.
std::string queryFingerprint(const Registrar& r) {
    std::ostringstream out;
    const char* courses[] = {"C1", "C2", "E1", "NSS", "TH", "A0"};
    for (const char* roll : {"R1", "R2", "R3"}) {
        try {
            out << roll << " gpa " << r.gpa(roll).roundedHundredths << " avg "
                << static_cast<int>(r.averageGrade(roll));
        } catch (const ErpException& error) {
            out << roll << ' ' << error.code();
        }
        out << " grad";
        for (const auto rule : r.graduation(roll).failures) {
            out << ' ' << static_cast<int>(rule);
        }
        for (const char* code : courses) {
            const auto decision = r.eligible(roll, code, t("2026-1"));
            out << ' ' << code << '=' << (decision.failure ? static_cast<int>(*decision.failure) : 0)
                << (decision.improvement ? "i" : "");
        }
        for (const auto& entry : r.transcript(roll)) {
            out << " | " << entry;
        }
        out << '\n';
    }
    return out.str();
}

void writeFile(const std::string& path, const std::string& text) {
    std::ofstream(path, std::ios::binary) << text;
}

std::string readFile(const std::string& path) {
    std::ifstream input(path, std::ios::binary);
    std::ostringstream text;
    text << input.rdbuf();
    return text.str();
}

// Temporary files a SAVE to <path> may create are named "<path>.tmp-<hex>".
int leftoverTemporaries(const std::string& path) {
    namespace fs = std::filesystem;
    const fs::path target(path);
    const std::string prefix = target.filename().string() + ".tmp-";
    int count = 0;
    for (const auto& entry : fs::directory_iterator(target.parent_path())) {
        if (entry.path().filename().string().rfind(prefix, 0) == 0) {
            ++count;
        }
    }
    return count;
}

void testRoundTrip() {
    const Registrar original = buildRegistrar();
    const std::string text = snapshotText(original);
    std::istringstream input(text);
    const Registrar restored = SnapshotStore::read(input);
    require(queryFingerprint(restored) == queryFingerprint(original),
            "restored registrar answers every query identically");
    require(snapshotText(restored) == text, "re-saving a restored snapshot is byte-identical");
    require(text.find("ATTEMPT R1 C1 2024-2 1") != std::string::npos,
            "improvement flag is saved");
    require(text.find("GRADE 2024-1 I\nGRADE 2024-1 D") != std::string::npos,
            "I and its replacement are both kept in history");
    require(text.find("PROGRESS 2025-1 X") != std::string::npos,
            "thesis progress history is saved");
    require(text.find("COURSE A0") > text.find("COURSE NSS"),
            "prerequisites are written before dependent courses");

    // A restored improvement attempt still counts as the one improvement.
    require(!restored.eligible("R1", "C1", t("2026-1")).improvement &&
                restored.eligible("R1", "C1", t("2026-1")).failure ==
                    EligibilityFailure::AlreadyPassed,
            "used improvement survives LOAD (E2)");
    // Restored records keep enforcing lifecycle rules.
    std::istringstream again(text);
    Registrar mutableCopy = SnapshotStore::read(again);
    requireCode([&] { mutableCopy.submitGrade("R2", "TH", t("2024-3"), "S"); }, "E_GRADE_FINAL",
                "restored thesis rejects a second grade in a graded term");
    requireCode([&] { mutableCopy.convertThesis("R1", "TH", "A"); }, "E_GRADE_FINAL",
                "restored FINAL thesis rejects a second CONVERT");
    mutableCopy.convertThesis("R2", "TH", "A");
    require(mutableCopy.gpa("R2").roundedHundredths == 1000, "restored open thesis can convert");
}

void testFiles() {
    const std::string path = "build/snapshot_test.snap";
    const std::string missing = "build/snapshot_test_missing.snap";
    const std::string bad = "build/snapshot_test_bad.snap";
    std::remove(missing.c_str());

    const Registrar original = buildRegistrar();
    SnapshotStore::save(original, path);
    Registrar fresh;
    fresh.load(path);
    require(queryFingerprint(fresh) == queryFingerprint(original), "file round trip");
    require(leftoverTemporaries(path) == 0, "no temporary file is left after SAVE");

    Registrar current = buildRegistrar();
    current.addStudent("R9", "Kept");
    const std::string before = snapshotText(current);
    requireCode([&] { current.load(missing); }, "E_FILE", "LOAD of a missing file");
    require(snapshotText(current) == before, "failed LOAD (missing) keeps records");

    std::string truncated = snapshotText(original);
    truncated.erase(truncated.rfind("END"));
    writeFile(bad, truncated);
    requireCode([&] { current.load(bad); }, "E_SNAPSHOT", "LOAD of a truncated file");
    require(snapshotText(current) == before, "failed LOAD (truncated) keeps records");

    requireCode([&] { current.save("build/no_such_dir/x.snap"); }, "E_FILE",
                "SAVE into a missing directory");
    require(snapshotText(current) == before, "failed SAVE keeps records");

    // A file that happens to be named like a temporary is never touched,
    // whether the SAVE succeeds or fails (review regression).
    const std::string ownTmp = path + ".tmp";
    writeFile(ownTmp, "keep me\n");
    SnapshotStore::save(original, path);
    require(readFile(ownTmp) == "keep me\n", "successful SAVE keeps an existing .tmp file");
    const std::string directory = "build/snapshot_test_dir";
    std::filesystem::create_directories(directory);
    writeFile(directory + ".tmp", "keep me too\n");
    requireCode([&] { current.save(directory); }, "E_FILE", "SAVE over a directory");
    require(readFile(directory + ".tmp") == "keep me too\n",
            "failed SAVE keeps an existing .tmp file");
    require(leftoverTemporaries(directory) == 0, "failed SAVE removes its own temporary file");
    require(std::filesystem::is_directory(directory), "failed SAVE leaves the destination");

    // A snapshot with two open attempts for one course is rejected as a whole.
    std::string twoOpen = snapshotText(original);
    const std::string pendingE1 = "ATTEMPT R1 E1 2025-3 0\n";
    twoOpen.insert(twoOpen.find(pendingE1) + pendingE1.size(), "ATTEMPT R1 E1 2026-1 0\n");
    writeFile(bad, twoOpen);
    requireCode([&] { current.load(bad); }, "E_SNAPSHOT", "LOAD with two open attempts");
    require(snapshotText(current) == before, "rejected LOAD (two open attempts) keeps records");

    std::filesystem::remove(directory);
    for (const auto& file : {path, bad, ownTmp, directory + ".tmp"}) {
        std::remove(file.c_str());
    }
}

// The README example must itself be a loadable snapshot (review regression).
void testReadmeExample() {
    const std::string readme = readFile("README.md");
    const auto start = readme.find("ACADERP-SNAPSHOT 1\n");
    require(start != std::string::npos, "README contains a snapshot example");
    const auto end = readme.find("```", start);
    std::istringstream example(readme.substr(start, end - start));
    const Registrar loaded = SnapshotStore::read(example);
    require(loaded.gpa("2023CS01").roundedHundredths == 933,
            "README example loads: (4*10 + 8*9) / 12 = 9.33");
}

void testMalformed() {
    const std::string good = snapshotText(buildRegistrar());
    const auto replaced = [&](const std::string& from, const std::string& to) {
        std::string text = good;
        const auto at = text.find(from);
        require(at != std::string::npos, "test setup: text not found: " + from);
        return text.replace(at, from.size(), to);
    };
    const std::vector<std::pair<std::string, std::string>> cases = {
        {"", "empty file"},
        {replaced("ACADERP-SNAPSHOT 1", "ACADERP-SNAPSHOT 2"), "unsupported version"},
        {replaced("ACADERP-SNAPSHOT 1\n", ""), "missing header"},
        {replaced("END\n", ""), "missing END"},
        {good + "STUDENT R7 Late\n", "content after END"},
        {replaced("STUDENT R3 Cy\n", "STUDENT R3 Cy\nWHAT 1\n"), "unknown record"},
        {replaced("STUDENT R3 Cy\n", "STUDENT R3 Cy\n\n"), "blank line"},
        {replaced("STUDENT R3 Cy\n", "STUDENT R3 Cy\nGRADE 2024-1 A\n"), "GRADE before ATTEMPT"},
        {replaced("ATTEMPT R2 C1", "ATTEMPT R8 C1"), "attempt for unknown student"},
        {replaced("ATTEMPT R2 C1", "ATTEMPT R2 Q1"), "attempt for unknown course"},
        {replaced("ATTEMPT R1 C1 2024-2 1", "ATTEMPT R1 C1 2024-2 2"), "bad improvement flag"},
        {replaced("ATTEMPT R1 C1 2024-2 1", "ATTEMPT R1 C1 2024-4 1"), "bad term"},
        {replaced("GRADE 2024-1 D", "GRADE 2024-1 D\nGRADE 2024-1 A"), "regrading a final grade"},
        {replaced("GRADE 2024-1 D", "GRADE 2024-1 S"), "wrong grade type"},
        {replaced("GRADE 2024-1 D", "GRADE 2024-1 a"), "unknown symbol"},
        {replaced("GRADE 2024-1 D", "GRADE 2024-3 D"), "grade term differs from attempt"},
        {replaced("PROGRESS 2024-3 S", "GRADE 2024-3 S"), "GRADE on a thesis attempt"},
        {replaced("CONVERT B", "CONVERT S"), "CONVERT with a non-letter"},
        {replaced("PROGRESS 2025-1 X", "PROGRESS 2024-3 X"), "duplicate progress term"},
        {replaced("STUDENT R3 Cy", "STUDENT R2 Cy"), "duplicate student"},
        {replaced("ATTEMPT R1 E1 2025-3 0\n", "ATTEMPT R1 E1 2025-3 0\nATTEMPT R1 E1 2026-1 0\n"),
         "two pending attempts in one course"},
        {replaced("STUDENT R3 Cy\n", "ATTEMPT R2 TH 2025-1 0\nSTUDENT R3 Cy\n"),
         "two open attempts of one thesis"},
        {replaced("COURSE C1 REGULAR 4 CORE", "COURSE C1 REGULAR 0 CORE"), "bad course definition"},
        {replaced("PROGRAM total=20", "PROGRAM total=x"), "bad PROGRAM value"},
    };
    for (const auto& entry : cases) {
        const std::string& text = entry.first;
        const std::string& label = entry.second;
        requireCode([&text] {
            std::istringstream input(text);
            SnapshotStore::read(input);
        }, "E_SNAPSHOT", "malformed snapshot: " + label);
    }
    // CRLF line endings are accepted, like command input.
    std::string crlf;
    for (const char ch : good) {
        if (ch == '\n') {
            crlf += '\r';
        }
        crlf += ch;
    }
    std::istringstream input(crlf);
    require(snapshotText(SnapshotStore::read(input)) == good, "CRLF snapshot is accepted");
}

} // namespace

int main() {
    try {
        testRoundTrip();
        testFiles();
        testMalformed();
        testReadmeExample();
        std::cout << "PASS snapshot store (" << checks << " checks)\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "FAIL snapshot store: " << error.what() << '\n';
        return 1;
    }
}
