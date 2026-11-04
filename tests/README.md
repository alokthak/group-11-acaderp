<!-- group-11 -->
# Test organization

- `unit/grp_11_FrameworkContracts.cpp`: verifies shared OOP contracts, all 18
  required leaf exception codes/families, and program defaults.
- `smoke/`: ignored-line and empty-input fixtures for the Phase 0 executable.
  These do **not** count toward the required ten assignment fixtures.
- Root `Tnn.in` / `Tnn.out` pairs: completed end-to-end requirements. The runner
  executes every active pair without silently skipping known failures.
- `tooling/`: source-only compliance checker regression tests (Python, CI only).

T01 is reserved for the supplied official sample. Its unchanged contents stay in
`docs/acceptance/` until G3; move them here when the full sample works. Arjun owns
T10-T49; Alok owns T50-T89. Coordinate before exceeding a reserved range.

Expected stdout must be reasoned independently and reviewed. Error diagnostics
are captured separately from stdout. Each input must have a matching expected
output. Empty expected output files are intentional for ignored-line smoke tests.

The final submission needs at least ten meaningful root fixture pairs covering
the assignment's rules. Passing Phase 0 checks is not final project completion.
