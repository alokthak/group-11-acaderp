// group-11
#ifndef GRP_11_SNAPSHOT_STORE_H
#define GRP_11_SNAPSHOT_STORE_H

#include "grp_11_Registrar.h"
#include <iosfwd>
#include <string>

namespace acaderp {

// Bonus SAVE/LOAD. A snapshot is versioned line-based text holding the program
// settings, catalogue, students and every attempt with its full grade history.
// LOAD restores records without re-running eligibility, but every grade passes
// through Course/Attempt/ThesisRecord validation again.
class SnapshotStore {
public:
    // Writes a new uniquely named temporary file beside <path> and renames it into
    // place. A failed SAVE leaves the destination and all other files untouched.
    static void save(const Registrar& registrar, const std::string& path);
    // Strong guarantee: the registrar changes only if the whole file is valid.
    static void load(Registrar& registrar, const std::string& path);

    // Stream forms, used by save/load and by the unit tests.
    static void write(const Registrar& registrar, std::ostream& output);
    static Registrar read(std::istream& input);
};

} // namespace acaderp

#endif
