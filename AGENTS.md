# Project continuity

Read `docs/PROGRESS.md` at the start of project work. It is the central current-status and handoff record; older reports retain historical context.

When the user asks about project progress, point them to `docs/PROGRESS.md`. They verified reading it locally in File Explorer/Notepad. Prefer the local path; if needed, explain how to open the repository's `docs` folder in File Explorer and open `PROGRESS.md` with Notepad, since the GitHub link did not work for them.

Update that record whenever work changes features, scope, decisions, validation results, limitations, blockers or next steps. Before ending a substantive work session, record completed work and anything unfinished. State which checks actually ran and distinguish historical validation from new results. Keep the current summary accurate and append concise dated milestones; do not invent completed work or future commit hashes.

Distinguish recovered original behavior, intentional modernizations, temporary approximations and unresolved questions. The user explicitly classified the captured slider-drag improvement as a modernization and will identify intended classifications going forward. Maintain `docs/MODERNIZATIONS.md` with those decisions; never present an intentional modernization as observed original behavior.

Before widening scope, preserve a verified working milestone with an annotated Git tag. Use a feature branch for larger changes and merge after relevant regressions pass. Do not move existing milestone tags.

Interpret the user's phrase "update our working file" as development of the next version: work on a feature branch, make reviewed commits and run appropriate regressions. Keep `main` and existing milestone tags as recovery points while the user tries interaction changes. After acceptance, merge the feature and tag the verified milestone. Prefer Git branches/commits over duplicate temporary source files; do not treat every edit as a major version. Record the active branch and any pending acceptance in `docs/PROGRESS.md`.

Use project-relative paths in instructions and scripts. Preserve the original Downloads project and historical local evidence/backups. Do not commit commercial game assets, generated headers, binaries, dependencies, credentials or runtime state. New authored files must be added to `scripts/repository-policy.json`; regenerate `.gitignore` with `node scripts/repository-review.cjs` and review the resulting changes.
