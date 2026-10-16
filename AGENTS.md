# Project continuity

Read `docs/PROGRESS.md` at the start of project work. It is the central current-status and handoff record; older reports retain historical context.

Update that record whenever work changes features, scope, decisions, validation results, limitations, blockers or next steps. Before ending a substantive work session, record completed work and anything unfinished. State which checks actually ran and distinguish historical validation from new results. Keep the current summary accurate and append concise dated milestones; do not invent completed work or future commit hashes.

Before widening scope, preserve a verified working milestone with an annotated Git tag. Use a feature branch for larger changes and merge after relevant regressions pass. Do not move existing milestone tags.

Use project-relative paths in instructions and scripts. Preserve the original Downloads project and historical local evidence/backups. Do not commit commercial game assets, generated headers, binaries, dependencies, credentials or runtime state. New authored files must be added to `scripts/repository-policy.json`; regenerate `.gitignore` with `node scripts/repository-review.cjs` and review the resulting changes.
