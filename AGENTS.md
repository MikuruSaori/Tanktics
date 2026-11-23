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


## Tracker check before core development (user 2026-11-01)
Before selecting or resuming core development, read the current tracker for new or reopened tickets. Investigate higher-priority reports first, or record a concrete missing dependency or feasibility blocker and revisit condition using status deferred. Old installed or awaiting-verification notes do not override a reopened status. Preserve permanent ticketId, dated history and user-only verification/resolution. Explicitly paused tickets remain paused. Weigh new minor reports against the active task rather than automatically interrupting substantial work, but do not silently bypass them; record the scheduling decision and its reason in the handoff.


## Deleted-ticket cleanup (user 2026-11-02)
When the user deletes a ticket, remove obsolete ticket-specific investigation code, temporary test executables, logs, patches and stale active handoff entries when they have no remaining development value. Keep shared implementations, relevant regression coverage, original evidence/backups and protected rollback checkpoints that serve other work. Do not recreate the deleted ticket or resume its investigation. Keep only a concise cleanup record when needed for continuity.


## Proactive diagnostic history (user2026-11-11)
When investigating play reports, inspect relevant recent play-logs/session-N.json alongside tracker attachments and crash reports. These are bounded local successful-play histories (eight rotating sessions,128 breadcrumbs and64 recent game inputs), not evidence of a bug or user acceptance by themselves. Use actual session/build/outcome identity; do not infer an already-running process from a newer installed build. Cosmetic omission reports explicitly say game continued; only the implemented safe presentation guards may recover. Gameplay state/physics/damage/mission/cleanup failures retain back-out behavior. Normal successful play logs do not automatically create tickets.

## Android delivery cadence (user 2026-11-20)
Keep shared Android changes accumulated with core development, preserving Android-specific controls and menu work. Do not rebuild or install Android for every PC update; build/update the phone version when the user requests it or under the automatic user-ticket delivery policy below. Preserve source/build identities and distinguish prepared source or an archived candidate from the installed phone copy.


## Retire superseded placeholders (user 2026-11-21)
When a native implementation is connected and verified, remove superseded placeholder implementations and their unused hooks, assets and tests. Preserve historical evidence/checkpoints and shared code still required by unmigrated paths; explicitly track any remaining compatibility dependency instead of silently retaining competing owners.


## Sandbox coordination authority (user 2026-11-21)
The user authorizes free direct communication with the Tanktics Sandbox chat for project coordination. Coordinate shared worktree edits, builds and installs before overlapping them; preserve each chat's authorized work.

## Automatic Android delivery for user tickets (user 2026-11-21)
When a verified fix for a user-created ticket is ready in the normal PC build, automatically queue its shared changes for the next available coordinated Android update. Do not require another user request for that ticket's mobile delivery. Batch eligible fixes into one coherent tested update when practical; do not build for every intermediate commit. Coordinate with the Android/Sandbox chat as the single mobile build/install owner, preserve its mobile-only controls and settings, and record the exact merged source, installed package and private-state verification. Explicit user pauses and actual device/connectivity availability remain binding; retain a concrete pending handoff until delivery is available. Preserve user-only ticket verification/resolution: shipping a fix or its Android counterpart does not itself resolve the ticket.


## Core owns PC and Android delivery (user 2026-11-21)
Core now owns all coordinated PC and Android source synchronization, release builds, packaging, guarded installation and installed-identity records, including updates previously handled by Sandbox. Sandbox may work on mobile-specific controls/layout only through coordination; it must not independently build/install during core delivery. Preserve all accepted mobile controls, palette, haptics and private state. Batch eligible shared ticket fixes and validate each platform; a platform-specific blocker need not unnecessarily delay the other. Existing user-only acceptance/main-merge rules and explicit pauses remain binding. This supersedes earlier single-Sandbox Android delivery ownership and request-only cadence; automatic next-available user-ticket Android delivery still applies.

## Coordination frequency (user 2026-11-21)
Core owns both update paths. Do not send routine milestones or delivery/status updates to Sandbox. Contact that chat only for a concrete coordination need, such as overlapping edits, ownership or mobile-specific work requested there.

## Background game sessions remain active (user 2026-11-22)
The user wants to avoid Tanktics restarting while left in the background. Treat a running normal PC or Android process as an active user session even when backgrounded, the phone is asleep, or the latest mission journal says menu/victory/defeat. Before an update, check the actual identified normal game process. Do not force-stop, replace its executable/package, uninstall, restart or otherwise interrupt a running/background copy until the user explicitly confirms they have finished that session. Terminal journal state, elapsed time or sleeping display is not permission. Prepare source/tests/packages without interrupting it; keep a concrete pending delivery. If no normal app process is running, existing verified-install authorization still applies. Do not launch/wake the app merely to verify installation unless separately authorized. Hidden development test processes are distinct from the user's normal app.

## Menu-only update closure policy (user 2026-11-22; supersedes blanket process rule)
The user explicitly permits closing Tanktics for updates without asking when it is not currently in a level. A running menu/options/gallery/save-selection session, including backgrounded, may be closed after current host/window evidence establishes that state. Active levels, paused levels, loading/uncertain scenes and still-visible level outcomes remain protected unless the user explicitly confirms finished. Do not infer menu state from process age, phone sleep, a stale prior journal, or an old installed build. Verify the actual current process/state immediately before closure. Preserve saves/settings and rollback as usual; do not launch or wake the app merely to verify installation. Explicit current-session finished confirmation continues to authorize its closure.

## PC controller vibration paused (user 2026-11-22)
Disable PC controller vibration. Do not investigate, tune, fix or re-enable it until the user explicitly asks to revisit it. Preserve ordinary controller input and Android phone haptics, which are separate and remain enabled. Preserve the backend/history as paused work; future source merges must retain the disabled gate.

## Android update closure authorized (user 2026-11-23; supersedes Android session questions)
The user explicitly authorizes closing Android Tanktics as needed to install updates from now on and requests no further finished-session permission questions. For an otherwise authorized verified Android update, identify the paired device and exact org.tanktics.prototype package, close that app if necessary, preserve/verify private saves/settings and rollback, install and verify the exact package. Leave the app closed unless launch is separately authorized; do not wake or screenshot it merely for verification. Device/connectivity availability and explicit later pauses remain binding. This supersedes prior active/background/level-session protection only for Android update closure; PC session protections remain unchanged. Pending older Android finished-session questions are obsolete and must not cause duplicate updates or closure after delivery.
