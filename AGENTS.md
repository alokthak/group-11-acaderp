<!-- group-11 -->
# Shared agent instructions

Read README.md, docs/design.md, docs/team-workflow.md, docs/decisions.md and
docs/status.md before edits. CLAUDE.md points to these same contracts.

- Current scope is Phase 0 on setup/project-framework. Do not implement later
  features or start parallel phases before their gate passes.
- Follow the owning branch/file boundaries in the workflow. Agree public API
  changes with the teammate before dependent implementation.
- Do not spawn/delegate to other agents unless the user explicitly asks.
- C++17 only; build with -Wall -Wextra -pedantic -Werror. Use grp_11_*.cpp/.h and
  the initial group-11 comments. Makefile and .in/.out fixtures are exempt.
- Do not introduce floating-point GPA, duplicated counting-attempt logic, mutable
  public thesis state or fake-success implementations.
- Every failed domain command must leave state unchanged once implemented.
  Services do not print. Preserve exact errors, outputs and check ordering.
- Do not edit another member's implementations without agreement. Both tools
  work from repository contracts, not independent chat assumptions.
- No compiled outputs or other binary files may be staged/pushed. Inspect diffs;
  run tools/check_repository.py --staged before committing. Do not ignore *.out.
- Run ./run_tests.sh, repository checks and relevant regression checks. Do not
  weaken fixtures, hide failures or claim final functionality from smoke tests.
- Preserve the official sample outside the active suite until G3, then promote
  it unchanged. Add active fixtures only for completed behavior.
- Never publish/merge automatically during local framework preparation. Teammate
  approval is pending. Report what changed, checks, gaps and decisions clearly.
- Human authors must understand and review generated code; follow course policy.
