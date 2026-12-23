# Instructions for AI coding agents

## Required project memory

Before starting any task, read these files in this order:

1. `AGENTS.md`
2. `docs/PROJECT_STATE.md`
3. `docs/ROADMAP.md`
4. `docs/ARCHITECTURE.md`
5. `docs/DECISIONS.md`
6. `docs/HARDWARE.md`

Then inspect the actual repository, its current build configuration and the files relevant to the request. Identify the current milestone, read its acceptance criteria, and review relevant decisions before making changes.

## Permanent engineering rules

- Preserve existing working functionality and follow the documented architecture.
- Implement only the milestone the user requested. Do not start a later milestone without explicit user authorization.
- Do not perform unrelated refactoring.
- Treat the verified LCD hardware configuration as fixed. Do not modify it without user approval.
- Never invent hardware details or claim compilation, tests or physical validation that did not occur.
- Never upload firmware without explicit authorization.
- Keep embedded data structures bounded and account for memory use, including optional display buffers.
- Avoid blocking calls in embedded execution paths.
- Keep Neural Constellation generative artwork, not a monitoring dashboard.
- Protect privacy. Collect only the minimum AI event metadata needed by an explicitly approved feature; never expose prompts, source text, credentials, file contents or other sensitive agent data.
- Compile and run relevant tests for meaningful implementation changes when the environment permits. Distinguish build results, automated test results and physical hardware results.
- Update project documentation after every task.

## Documentation update protocol

### Before each task

1. Read the project memory files listed above.
2. Inspect the repository.
3. Identify the requested milestone.
4. Review its acceptance criteria.
5. Check relevant architectural decisions.

### During each task

1. Make incremental changes.
2. Preserve working functionality.
3. Compile and test meaningful changes.
4. Document important architectural decisions.

### After each task

1. Update `docs/PROJECT_STATE.md`.
2. Update `docs/ROADMAP.md`.
3. Append an entry to `docs/DEVELOPMENT_LOG.md`.
4. Update `docs/ARCHITECTURE.md` if the architecture changed.
5. Update `docs/DECISIONS.md` if a technical decision was made.
6. Update relevant module documentation.
7. Report unresolved limitations.
8. Identify the next recommended task.
9. Stop and wait for user authorization before starting another milestone.

A successful compilation alone is not sufficient to mark a milestone physically validated.
