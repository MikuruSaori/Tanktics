# Project continuity

Prioritize efficient, accurate completion of the faithful native game. Choose work by eventual full-game importance, dependencies resolved, reuse across levels, behavioral fidelity and computational cost. Foundational research, reusable engine systems, architecture and subsystem integration are meaningful progress without a visible interaction change. Do not require a manually testable demo after every session or create separate demos, inspection interfaces, temporary controls or review executables solely to give the user something to test.

Organize ongoing development around observable benchmarks in actual training or campaign levels. Finish current recovery work and build on the genuine shared systems, while choosing complete source-backed slices that can reach normal gameplay with the minimum demonstrated dependencies. A feature or system is not integrated merely because isolated tests pass: record the playable level, the normal action that triggers it, the visible/audible/behavioral result, and the focused validation. Foundational research may support that milestone, but does not alone satisfy its integration benchmark. Do not introduce guessed behavior, competing temporary systems, dedicated demo scenes or debug controls to manufacture an observable result. If a candidate would impede eventual faithful completion, explain why and choose a better coherent milestone.

Request manual testing when user observations or original-game comparisons would materially resolve uncertainty or validate a significant milestone. Otherwise use focused automated checks, preserve working checkpoints, summarize development and recommend the next implementation milestone. Avoid repeated expensive checks without a specific reason, unnecessary research and perfectionism when existing fidelity is sufficient to continue. This does not authorize merging or promoting unaccepted gameplay changes.

Own milestone selection and execution: after completing a milestone, evaluate remaining dependencies, choose and implement the highest-value reusable step toward the faithful full game, verify it, update the handoff and preserve reviewed source-only commits privately. Avoid requiring narrowly prescribed assignments. Stop at a coherent checkpoint when manual acceptance, original-game comparison, a substantial scope decision or an unresolved blocker needs user input; otherwise identify the next priority and its reason. Do not merge unaccepted work, promote releases or make major gameplay-design decisions without approval.

Treat token consumption as a development cost alongside accuracy and progress. Prefer retained evidence, compact tool output and targeted tests. Repeat a check only when changed code/data, a failure or new evidence could materially alter its result; avoid duplicate tasks and broad output that does not proportionally advance the port.

Read `docs/PROGRESS.md` at the start of project work. It is the central current-status and handoff record; older reports retain historical context.

When the user asks about project progress, point them to `docs/PROGRESS.md`. They verified reading it locally in File Explorer/Notepad. Prefer the local path; if needed, explain how to open the repository's `docs` folder in File Explorer and open `PROGRESS.md` with Notepad, since the GitHub link did not work for them.

Update that record whenever work changes features, scope, decisions, validation results, limitations, blockers or next steps. Before ending a substantive work session, record completed work and anything unfinished. State which checks actually ran and distinguish historical validation from new results. Keep the current summary accurate and append concise dated milestones; do not invent completed work or future commit hashes.

Distinguish recovered original behavior, intentional modernizations, temporary approximations and unresolved questions. The user explicitly classified the captured slider-drag improvement as a modernization and will identify intended classifications going forward. Maintain `docs/MODERNIZATIONS.md` with those decisions; never present an intentional modernization as observed original behavior.

Before widening scope, preserve a verified working milestone with an annotated Git tag. Use a feature branch for larger changes and merge after relevant regressions pass. Do not move existing milestone tags.

Interpret the user's phrase "update our working file" as development of the next version: work on a feature branch, make reviewed commits and run appropriate regressions. Keep `main` and existing milestone tags as recovery points while the user tries interaction changes. After acceptance, merge the feature and tag the verified milestone. Prefer Git branches/commits over duplicate temporary source files; do not treat every edit as a major version. Record the active branch and any pending acceptance in `docs/PROGRESS.md`.

Use project-relative paths in instructions and scripts. Preserve the original Downloads project and historical local evidence/backups. Do not commit commercial game assets, generated headers, binaries, dependencies, credentials or runtime state. New authored files must be added to `scripts/repository-policy.json`; regenerate `.gitignore` with `node scripts/repository-review.cjs` and review the resulting changes.


# Playable delivery and dependency boundaries (user 2026-11-01)

The objective remains the complete faithful native port. The immediate delivery priority is to connect independently complete, source-backed systems to the existing combined playable build. Do not make completion of the entire native frame/engine a blanket prerequisite for the next playable update. Research and native subsystem tests are valuable development progress, but do not count them as installed feature integrations. These instructions supersede any interpretation of earlier continuity text that permits indefinitely postponing eligible playable work.

Before implementing the next milestone, name one primary delivery candidate for this workstream. Record its existing playable source baseline, training/campaign level, normal player action, expected visible/audible/behavioral result, actual hook into the normal host, minimum demonstrated missing dependencies, and next validation/promotion step. Do not derive a delivery estimate from test counts or recovered-function counts. Keep the full-game objective intact; a delivery candidate is a step toward it, not a redefinition of completion.

Reassess before following an unexpected dependency into a broader subsystem. Explain why it blocks this particular candidate, whether an already completed subsystem has a shorter faithful route into the playable build, and which route best advances eventual completion for its cost. Preserve verified native work and unfinished evidence. When the current candidate has become a broad engine reconstruction, choose a different integration-ready candidate if one exists; do not keep expanding the dependency chain by default. Do not guess behavior, use fake callbacks, create competing temporary implementations, or choose an easier but inaccurate substitute.

Within the user's existing authorization, finish the selected path through the normal development executable, rather than stopping at source tests when playable installation is feasible. Preserve the accepted/installed media, pause, controller, sidebar, boulder and other feature histories before rebuilding the combined copy. Use the existing Tanktics application/shortcut, keep rollback checkpoints, and retain existing acceptance requirements for main merges and release promotion. This does not authorize unaccepted gameplay-design decisions or a wholesale engine replacement.

Use explicit delivery states in the handoff and milestone reports: recovered/researched; implemented and tested; connected to normal gameplay; installed in the normal playable copy; and user-accepted where applicable. A test executing original level data is still test-only unless the ordinary playable host uses that path. Record the actual installed source/build identity and give the user a concise normal-play check when an update has noticeable changes. Do not describe an unchanged executable as updated, or a development/test binary as the normal playable copy.

Aim for frequent genuine playable updates, including daily consolidation when eligible changes are ready. Do not manufacture updates or compromise fidelity to satisfy a calendar. If installation remains blocked, identify the concrete missing connection, reassess the candidate before widening, and report the next bounded action instead of presenting another growing list of isolated passes as delivery. Avoid repeated broad checks, rediscovery of retained evidence, and unsupported hour/day estimates.

Immediate application: preserve the verified native combat checkpoint and the unfinished crane-input probe. Before expanding that probe into complete tank removal/cargo/audio/UI recovery, inspect the installed playable baseline and compare the smallest faithful integration routes. Select and execute an eligible normal-playable slice; continue foundational recovery only where it demonstrably supports that slice or is the best remaining full-game step.


# Continuing integration and safe cleanup (2026-11-01)

Use codex/playable-integration for related normal-build development. Prefer reviewed commits and immutable milestone tags to creating a branch for every small milestone. Use another branch for substantial independent/risky work when it warrants isolation. Main remains the accepted recovery point and requires user acceptance before merge; installation of verified development updates remains separately authorized.

Preserve the distinct native continuation and unique unfinished work for their actual dependencies. Remove redundant local branch names only after proving their tips remain reachable from protected privately backed-up branches and excluding checked-out worktrees. Keep a recovery index of removed names/hashes. Do not move milestone tags. Archive obsolete executables and historical rollback folders under native-prototype/bin/build-archive; keep the normal executable and current rollback readily accessible. A closed test executable byte-identical to the installed copy can be removed and regenerated by the next build. Preserve original Downloads material, historical evidence/backups and unique unaccepted work.


## Tracker deferral authority (user 2026-11-01)
Core development may defer and resume bug/feature work using engineering judgment when a concrete missing dependency or feasibility blocker prevents faithful implementation. No individual approval is required for these scheduling calls. Use status deferred, record why and the dependency/milestone that triggers revisiting, preserve dated history, and reassess when the blocker changes. Deferred means unfinished, never resolved or delivered. User-only verification/resolution and existing acceptance/release rules remain in force. This authority does not resume explicitly paused work or authorize abandoning features, guessed behavior, or gameplay redesign.


## Tracker ticket references (user 2026-11-01)
Use the visible permanent ticketId (for example TKT-001 or TKT-002) in development updates, handoffs and user questions. The tracker API exposes ticketId on each item; find that item, then use its unchanged internal id and current revision for API updates. Never renumber tickets when their title/status changes. Preserve legacy IDs/history.


## Explicit validation handoff (user 2026-11-04)
Ready coding work alone must not be treated as waiting on the user. When an installed fix or feature materially needs human validation, use POST /api/items/:id/validation with current revision plus concrete steps, expected result and actual playable build/shortcut to use. This creates a dated pending validation request under the same permanent ticketId and places it in Waiting on you. For a new feature with no bug record, POST /api/items with kind:validation, then request validation. Original-game comparisons can be assigned to the user independently of coding fixes. Do not infer AI ownership or delayed readiness from compare status, title wording or older notes; explicit user assignment and timing take precedence. Use purpose:comparison for original-game observations. Do not manufacture validation requests for every milestone. Send-back outcomes return to development; a fresh structured request is needed after the next fix. Preserve user-only pass/resolution and explicit pauses.


## Crash fix monitoring (user 2026-11-09)
Addressed automatically captured crashes do not require routine user reproduction or verification. Set status monitoring (or use the normal fix handoff, which routes captured crashes there); record installed build and fix evidence. Keep them out of Waiting on you. Automatic matching recurrence returns them to development. Monitoring is not user acceptance or permission to merge/promote unaccepted work. Do not create a separate validation ticket to bypass this policy. Explicitly requested original-game investigations remain distinct.

For manually reported crashes without crashFingerprint, core development should explicitly PATCH status:monitoring after the fix rather than request user validation. Automatic recurrence matching applies to captured reports; a fresh manual report may need AI correlation.

## User test build reference (2026-11-09)
The user always launches normal port tests using the Tanktics shortcut. Treat the verified normal shortcut target as the default tested build reference; tracker responses capture its installed identity automatically in validation.buildRecord/history. Preserve those snapshots when investigating feedback. Original-game comparisons retain their explicit reference instead. A build recorded at response time does not independently identify an already-running process if installation changed during the session.

## Comparison findings return to development (user 2026-11-09)
Answering an original-game/input request completes only that request, not the bug. Submit findings with PATCH {revision,status:open,submitFindings:true,reason}; tracker records validation.outcome:completed, retains findings/build/history and assigns development. Legacy comparison submissions using status:resolved are also routed to open. Core must investigate the response; never treat completed comparison outcome as resolved bug or accepted fix. Only genuine user fix verification resolves a bug.
